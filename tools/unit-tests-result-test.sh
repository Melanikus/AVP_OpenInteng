#!/usr/bin/env bash
# unit-tests-result-test.sh: tries each RESULT JOB of build.yml (a job with a name that is the same every time, which the release and the proof read in place of a matrix job's
# parts: "Unit tests", "Unit tests under the address sanitizer") against each answer the parts can give. Written 2026-12-21 for AVP_OpenInteng.
#
# Such a job is a required check, and a skipped job counts as passed for GitHub, so what it does with "skipped" is the whole gate: a push to main skips the parts only when its
# pull request proved the same code (tools/ci-proven.sh), and then it must pass; in any other case a skipped, failed or cancelled part must fail it. This takes the job's own script
# out of build.yml (its step "Say how it went"), runs it with the answers set the way GitHub sets them, and says whether it passed or failed, against what each case should give.
# Needs bash and awk only.
#
# Run it from the top of the repository:  bash tools/unit-tests-result-test.sh [job id ...]
#   With no job id it tries every job in the list below. With job ids it tries those only.
#   Either way it FAILS when build.yml has a result job (a job whose "if:" is always()) that the list below doesn't name: a new result job gets its row here, so it is tested too.
set -u

workflow=".github/workflows/build.yml"
[ -f "$workflow" ] || { echo "unit-tests-result-test: $workflow isn't here (run this from the top of the repository)"; exit 2; }

# THE RESULT JOBS THIS TEST KNOWS: one row each, the job's id in build.yml
known=(
  unit-tests-result
  unit-tests-sanitizer-result
)

failures=0
cases=0

# The script of a job's step "Say how it went": its run: block, taken out of the workflow and moved left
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

# Every job of build.yml whose "if:" is always(): the jobs that answer for others, whatever happened to them
result_jobs() {
  awk '
    { sub(/\r$/, "") }
    /^  [a-z][a-z0-9-]*:$/ { job = substr($1, 1, length($1) - 1); next }
    /^    if: always\(\)/ && job != "" { print job }' "$workflow"
}

# A result job in build.yml that the list doesn't name fails the test: it would be a gate nothing tries
for job in $(result_jobs); do
  row=no
  for k in "${known[@]}"; do [ "$k" = "$job" ] && row=yes; done
  if [ "$row" = no ]; then
    echo "FAILED  build.yml has the result job $job (its if: is always()), and this test has no row for it: add it to the list at the top"
    failures=$((failures + 1))
  fi
done

if [ $# -gt 0 ]; then jobs=("$@"); else jobs=("${known[@]}"); fi

tmp=$(mktemp -d) || exit 2
trap 'rm -r -- "$tmp"' EXIT

# try <job> <expected: pass|fail> <what> then the answers as NAME=value words
try() {
  local job="$1" expected="$2" what="$3"
  shift 3
  local script code want
  script=$(script_of "$job")
  if [ -z "$script" ]; then echo "FAILED  $job: its script isn't in $workflow"; failures=$((failures + 1)); return; fi
  cases=$((cases + 1))
  printf '%s\n' "$script" > "$tmp/script.sh"
  env -i PATH="$PATH" "$@" bash "$tmp/script.sh" > "$tmp/said.txt" 2>&1
  code=$?
  if [ "$expected" = "pass" ]; then want=0; else want=1; fi
  if [ "$code" -eq "$want" ]; then
    echo "ok      $job: $what -> $expected"
  else
    echo "FAILED  $job: $what -> exit $code, wanted $expected"
    sed 's/^/          /' "$tmp/said.txt"
    failures=$((failures + 1))
  fi
}

# PARTS is the result of the matrix job (success when every part passed), PROVEN what the first job said
for job in "${jobs[@]}"; do
  try "$job" pass "every part passed, nothing proven" PARTS=success PROVEN=false
  try "$job" pass "every part passed on a push the first job gave no answer for" PARTS=success PROVEN=
  try "$job" pass "proven by the pull request, and the parts skipped" PARTS=skipped PROVEN=true
  try "$job" fail "the parts skipped, but nothing proven (the first job said no)" PARTS=skipped PROVEN=false
  try "$job" fail "the parts skipped, and the first job gave no answer" PARTS=skipped PROVEN=
  try "$job" fail "proven, but a part failed" PARTS=failure PROVEN=true
  try "$job" fail "proven, but the run was cancelled" PARTS=cancelled PROVEN=true
  try "$job" fail "a part failed" PARTS=failure PROVEN=false
  try "$job" fail "the run was cancelled" PARTS=cancelled PROVEN=false
done

echo "unit-tests-result-test: ${#jobs[@]} result jobs, $cases cases, $failures failed"
[ "$failures" -eq 0 ]
