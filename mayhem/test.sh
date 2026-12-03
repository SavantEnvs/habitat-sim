#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Known-answer checks: mayhem/build.sh builds hs_oracle (mayhem/fuzz/hs_oracle.cpp) against the
# same habitat_sim library the harnesses fuzz; each check compares its output to a golden line.
ORACLE="$SRC/mayhem/build/None/bin/hs_oracle"
[ -x "$ORACLE" ] || { echo "hs_oracle missing — mayhem/build.sh did not build it" >&2; emit_ctrf hs-oracle 0 1; exit 1; }
TMPD="$(mktemp -d "${TMPDIR:-/tmp}/hs-test.XXXXXX")"
trap 'rm -rf "$TMPD"' EXIT
passed=0; failed=0
check() {  # check <name> <expected line> <oracle args...>
  local name="$1" want="$2"; shift 2
  local got; got="$("$ORACLE" "$@" 2>/dev/null | tail -n 1)"
  if [ "$got" = "$want" ]; then echo "PASS $name"; passed=$((passed+1));
  else echo "FAIL $name: got '$got', want '$want'"; failed=$((failed+1)); fi
}
check navmesh_build_save_load_path "islands=1 found=1 dist=10.0 navigable_mid=1 navigable_out=0" navmesh "$TMPD/floor.navmesh"
check urdf_prim_chain "name=prim_chain links=4 joints=3 roots=1" urdf data/test_assets/urdf/prim_chain.urdf
check urdf_fixed_base "name=fixed_base_test links=3 joints=2 roots=1" urdf data/test_assets/urdf/fixed_base_test.urdf
check urdf_kuka_iiwa "name=lbr_iiwa links=8 joints=7 roots=1" urdf data/test_assets/urdf/kuka_iiwa/model_free_base.urdf
check replay_keyframes "keyframes=2" replay mayhem/fuzz_gfx_replay/testsuite/two_frames.json
emit_ctrf hs-oracle "$passed" "$failed"
