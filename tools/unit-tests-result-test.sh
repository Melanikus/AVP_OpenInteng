#!/usr/bin/env bash
# unit-tests-result-test.sh: tries the result job of build.yml named "Unit tests" (the one name the release and the proof read for the unit tests) against each answer
# the four parts can give. Written 2026-12-21 for AVP_OpenInteng.
#
# That job is a required check, and a skipped job counts as passed for GitHub, so what it does with "skipped" is the whole gate: a push to main skips the parts only when its
# pull request proved the same code (tools/ci-proven.sh), and then it must pass; in any other case a skipped, failed or cancelled part must fail it. This takes its own script out of
# build.yml (the step "Say how it went" of the job unit-tests-result), runs it with the answers set the way GitHub sets them, and says whether it passed or failed, against what each
# case should give. Needs bash and awk only.
#
# Run it from the top of the repository:  bash tools/unit-tests-result-test.sh
set -u

workflow=".github/workflows/build.yml"
[ -f "$workflow" ] || { echo "unit-tests-result-test: $workflow isn't here (run this from the top of the repository)"; exit 2; }

failures=0
cases=0

# The script of the job's step "Say how it went": its run: block, taken out of the workflow and moved left
script_of() {
  awk -v job="  $1:" '
    { sub(/\r$/, "") }
    $0 == job { inJob = 1; next }
    inJob && /^  [a-z][a-z0-9-]*:$/ { exit }
    inJob && /^        run: \|$/ { inRun = 1; next }
    inJob && inRun {
      if ($0 ~ /^          / || $0 == "") { sub(/^          /, ""); print; next }
      exit
    }' "$workflow"
}

tmp=$(mktemp -d) || exit 2
trap 'rm -r -- "$tmp"' EXIT

# try <expected: pass|fail> <what> then the answers as NAME=value words
try() {
  local expected="$1" what="$2"
  shift 2
  local script code want
  script=$(script_of unit-tests-result)
  if [ -z "$script" ]; then echo "FAILED  unit-tests-result: its script isn't in $workflow"; failures=$((failures + 1)); return; fi
  cases=$((cases + 1))
  printf '%s\n' "$script" > "$tmp/script.sh"
  env -i PATH="$PATH" "$@" bash "$tmp/script.sh" > "$tmp/said.txt" 2>&1
  code=$?
  if [ "$expected" = "pass" ]; then want=0; else want=1; fi
  if [ "$code" -eq "$want" ]; then
    echo "ok      $what -> $expected"
  else
    echo "FAILED  $what -> exit $code, wanted $expected"
    sed 's/^/          /' "$tmp/said.txt"
    failures=$((failures + 1))
  fi
}

# PARTS is the result of the matrix job (success when every part passed), PROVEN what the first job said
try pass "every part passed, nothing proven" PARTS=success PROVEN=false
try pass "every part passed on a push the first job gave no answer for" PARTS=success PROVEN=
try pass "proven by the pull request, and the parts skipped" PARTS=skipped PROVEN=true
try fail "the parts skipped, but nothing proven (the first job said no)" PARTS=skipped PROVEN=false
try fail "the parts skipped, and the first job gave no answer" PARTS=skipped PROVEN=
try fail "proven, but a part failed" PARTS=failure PROVEN=true
try fail "proven, but the run was cancelled" PARTS=cancelled PROVEN=true
try fail "a part failed" PARTS=failure PROVEN=false
try fail "the run was cancelled" PARTS=cancelled PROVEN=false

echo "unit-tests-result-test: $cases cases, $failures failed"
[ "$failures" -eq 0 ]
