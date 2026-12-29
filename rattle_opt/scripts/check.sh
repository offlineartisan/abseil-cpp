#!/usr/bin/env bash
# End-to-end verification script for rattle_opt/ (branch rattle-opt).
# Caps build parallelism to -j2 / --jobs=2 and runs `bazel shutdown` on exit.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
RATTLE_DIR="${REPO_ROOT}/rattle_opt"
DISK_CACHE="${HOME}/.cache/rattle-bazel-disk-cache"

echo "[1/5] Checking zero axioms/admit/sorry in rattle_opt/ .antt files..."
if grep -rnE '\b(axiom|admit|sorry)\b' "${RATTLE_DIR}/base" "${RATTLE_DIR}/opt" "${RATTLE_DIR}/proofs" | grep -vE ':[0-9]+:--'; then
  echo "ERROR: Found axiom/admit/sorry in proof files!" >&2
  exit 1
fi

echo "[2/5] Running dup_scan.py against @rattle_dsp_proofs//dsp_core..."
python3 /home/offlineartisan/rattle/docs/dsp/tools/dup_scan.py --min 2 --extra "${RATTLE_DIR}"

echo "[3/5] Running Rattle proofs & building libabseil_b64_rattle.so (jobs=2, ram=2048)..."
(
  cd "${RATTLE_DIR}"
  trap 'bazel shutdown >/dev/null 2>&1 || true' EXIT
  bazel test --jobs=2 --local_resources=memory=2048 --disk_cache="${DISK_CACHE}" \
    --nocache_test_results \
    @rattle_dsp_proofs//dsp_core:dsp_core_test \
    //base:abseil_b64_base_test \
    //opt:abseil_b64_opt_test
  bazel build --jobs=2 --local_resources=memory=2048 --disk_cache="${DISK_CACHE}" \
    //:abseil_b64_bridge //:libabseil_b64_rattle.so
  mkdir -p "${RATTLE_DIR}/build"
  cp -f bazel-bin/libabseil_b64_rattle.so "${RATTLE_DIR}/build/libabseil_b64_rattle.so"
  chmod 755 "${RATTLE_DIR}/build/libabseil_b64_rattle.so"
)

echo "[4/5] Auditing disassembly of libabseil_b64_rattle.so (0 ud2, SIMD present)..."
for fn in b64_encode_blocks_opt b64_encode_web_blocks_opt b64_decode_blocks_opt b64_decode_web_blocks_opt; do
  ud2_cnt=$(objdump -d "${RATTLE_DIR}/build/libabseil_b64_rattle.so" | awk "/<.*${fn}>:/,/^$/" | grep -c "ud2" || true)
  shuf_cnt=$(objdump -d "${RATTLE_DIR}/build/libabseil_b64_rattle.so" | awk "/<.*${fn}>:/,/^$/" | grep -cE "pshufb|vpshufb" || true)
  echo "  ${fn}: ud2=${ud2_cnt} pshufb/vpshufb=${shuf_cnt}"
  if [ "${ud2_cnt}" -ne 0 ] || [ "${shuf_cnt}" -eq 0 ]; then
    echo "ERROR: Unexpected disassembly for ${fn}" >&2
    exit 1
  fi
done

echo "[5/5] Verifying clean topic branch perf/simd-base64 has zero rattle_opt/ leakage..."
if git -C "${REPO_ROOT}" rev-parse --verify perf/simd-base64 >/dev/null 2>&1; then
  if git -C "${REPO_ROOT}" ls-tree -r --name-only perf/simd-base64 | grep -qE '(^|/)rattle_opt/|\.rt$|\.antt$|FLOW_LEDGER|TARGET_SHEET|HANDOFF'; then
    echo "ERROR: Rattle leakage detected on perf/simd-base64!" >&2
    exit 1
  fi
  echo "  perf/simd-base64 leakage check: CLEAN"
fi

echo "ALL_RATTLE_CHECKS_PASSED"
