#!/usr/bin/env bash
# release-check-test.sh: runs the release's own check ("Refuse anything that may not be released", the step of .github/workflows/release.yml that reads the checks of the
# commit) against a STAND-IN GitHub, with the answers a push to main gives when it skipped its heavy jobs because its pull request had proved the same code.
# Written 2026-12-21 for AVP_OpenInteng.
#
# WHY: the first proven push to main (run 50873356753) showed that a skipped matrix job is listed under its UNEXPANDED name ("Unit tests (${{ matrix.part }} of 4)"), so
# no check called "Unit tests (1 of 4)" existed and the release would have refused for a missing check. The release now asks for the one result job, "Unit tests". This
# takes the step's real script out of release.yml (nothing is copied here), gives it a stand-in gh and a stand-in proof (tools/ci-proven.sh) and tries it on that very answer
# shape, and on the ones that must still be refused: a skipped check with no proof, a check that never ran, a failed check, the old four names alone.
#
# Run it from the top of the repository:  bash tools/release-check-test.sh. It needs bash, awk and PowerShell (pwsh; Windows PowerShell on a machine of ours).
set -u

workflow="${RELEASE_WORKFLOW:-.github/workflows/release.yml}"   # the setting is only for trying the test against another copy
[ -f "$workflow" ] || { echo "release-check-test: $workflow isn't here (run this from the top of the repository)"; exit 2; }

# PowerShell on a terminal-like input writes cursor and keypad escape codes (ESC [?1h, ESC =) before each line, which a count of lines that start with "ok" never matches (found 2026-12-21 on
# the first Ubuntu run). So: plain output is asked for, and every escape sequence is taken out of what it said before it is read or counted.
export TERM=dumb
ESC=$(printf '\033')
plain() { sed "s/${ESC}\[[0-9;?]*[ -\/]*[@-~]//g; s/${ESC}[=>]//g; s/\r$//"; }

shell_for_powershell=$(command -v pwsh || command -v powershell || command -v powershell.exe) || { echo "release-check-test: no pwsh or powershell on this machine"; exit 2; }

# The step's script: its run: block, moved left
step=$(awk '
  { sub(/\r$/, "") }
  /^      - name: Refuse anything that may not be released$/ { inStep = 1; next }
  inStep && /^        run: \|$/ { inRun = 1; next }
  inStep && inRun { if ($0 ~ /^          / || $0 == "") { sub(/^          /, ""); print; next } exit }' "$workflow")
[ -n "$step" ] || { echo "release-check-test: the step 'Refuse anything that may not be released' isn't in $workflow"; exit 2; }

driver=$(cat <<'PS'
$ErrorActionPreference = 'Stop'
if ($PSStyle) { $PSStyle.OutputRendering = 'PlainText' }
$sha = 'a' * 40
$env:GITHUB_REF = 'refs/heads/main'
$env:GITHUB_SHA = $sha
$env:GITHUB_REPOSITORY = 'account/repo'
$env:GH_TOKEN = 'stand-in'
$env:VERSION = '1.0.0-beta.0'
$env:GITHUB_OUTPUT = [System.IO.Path]::GetTempFileName()

# The names the release asks for: the quoted words of its $required line
$line = @($releaseText -split "`n" | Where-Object { $_ -match '^\s*\$required\s*=' })[0]
# (a name in single quotes holds a quote written twice, as PowerShell does; a name in double quotes is read as it stands)
$q = [string][char]39; $dq = [string][char]34
$pattern = "$q((?:[^$q]|$q$q)*)$q|$dq([^$dq]*)$dq"
$names = @([regex]::Matches($line.Substring($line.IndexOf('=') + 1), $pattern) | ForEach-Object { if ($_.Groups[1].Success) { $_.Groups[1].Value.Replace("$q$q", $q) } else { $_.Groups[2].Value } })
if ($names.Count -eq 0) { throw 'no names in $required' }

# The stand-in GitHub: the tip of main is this commit, the checks are $global:rows, there is no tag yet
function gh { $said = $args -join ' '
  $global:LASTEXITCODE = 0
  if ($said -match 'commits/main') { return $env:GITHUB_SHA }
  if ($said -match 'check-runs') { return $global:rows }
  if ($said -match '/tags') { return @('v0.0.1') }
  $global:LASTEXITCODE = 1 }
# The stand-in proof (bash tools/ci-proven.sh ...): it holds, or it doesn't
function bash { if ($global:proofHolds) { $global:LASTEXITCODE = 0; return "proven $('b' * 40) 230" } else { $global:LASTEXITCODE = 1; return 'not proven: stand-in' } }

function Row([string]$name, [string]$status, [string]$conclusion) { return "$name`t$status`t$conclusion" }

# Runs the step's own script; says what it did
function Try-It([string]$what, [string]$want, [string]$wantWords) {
  $got = 'passed'; $said = ''
  try { & $global:release | Out-Null } catch { $got = 'refused'; $said = "$($_.Exception.Message)" }
  $good = ($got -ceq $want) -and ($wantWords -eq '' -or $said.Contains($wantWords))
  if ($good) { "ok      $what -> $got" } else { "FAILED  $what -> $got ($said), wanted $want $wantWords" }
}

# The shape of main's own run on a proven push: every part of the unit tests is ONE skipped check under its unexpanded name, the builds are skipped, the result job and the scans are green
function Proven-Rows { $r = @()
  foreach ($n in $names) { if ($n -clike 'Unit tests (*') { continue }; if ($n -clike 'Build the editor*') { $r += Row $n 'completed' 'skipped' } else { $r += Row $n 'completed' 'success' } }
  $r += Row 'Unit tests (${{ matrix.part }} of 4)' 'completed' 'skipped'
  $r += Row 'Was this code proven by its pull request?' 'completed' 'success'
  return $r }

$global:rows = Proven-Rows; $global:proofHolds = $true
Try-It 'a proven push: the builds skipped, the four parts one skipped check under its unexpanded name, the result job green' 'passed' ''

$global:rows = @(Proven-Rows | Where-Object { $_ -notlike 'Unit tests (*' }); $global:proofHolds = $true
Try-It 'and with no check of the parts at all' 'passed' ''

$global:rows = Proven-Rows; $global:proofHolds = $false
Try-It 'a skipped build the proof does not hold for' 'refused' 'nothing proves it ran on this code'

$global:rows = @(Proven-Rows | Where-Object { $_ -notlike 'Unit tests*' -or $_ -like 'Unit tests (*' }); $global:proofHolds = $true
Try-It 'the result job missing (only the unexpanded name of the parts there)' 'refused' "The check 'Unit tests' never ran"

$global:rows = @(Proven-Rows | ForEach-Object { if ($_ -clike "Unit tests`t*") { Row 'Unit tests' 'completed' 'failure' } else { $_ } }); $global:proofHolds = $true
Try-It 'the result job failed' 'refused' "is completed, failure"

$global:rows = @(Proven-Rows | ForEach-Object { if ($_ -clike "Unit tests`t*") { Row 'Unit tests' 'completed' 'skipped' } else { $_ } }); $global:proofHolds = $false
Try-It 'the result job skipped with no proof' 'refused' 'nothing proves it ran on this code'

$global:rows = @($names | ForEach-Object { Row $_ 'completed' 'success' }); $global:proofHolds = $false
Try-It 'every check run and green, nothing skipped, no proof needed' 'passed' ''

$global:rows = @($names | ForEach-Object { if ($_ -ceq 'Build the editor') { Row $_ 'in_progress' '' } else { Row $_ 'completed' 'success' } }); $global:proofHolds = $true
Try-It 'a check still running' 'refused' 'is in_progress'
PS
)

program="\$releaseText = @'
$(tr -d '\r' < "$workflow")
'@
\$global:release = {
$step
}
$driver"

# The filter is tried first, on a line made as Ubuntu's PowerShell made them: if it did not give back "ok ..." the count below would be 0 for a reason that is not the cases
escaped=$(printf '%s[?1h%s=ok      a line with escapes in front%s[?1l%s>\n' "$ESC" "$ESC" "$ESC" "$ESC" | plain)
if [ "$escaped" != "ok      a line with escapes in front" ]; then echo "release-check-test: FAILED: the escape filter gave back '$escaped'"; exit 1; fi
echo "ok      a line with escape codes in front of it is read as the line it is, once they are taken out"

# Every case is one Try-It line of the program: the same number of "ok" lines must come back, not just one
wanted=$(printf '%s\n' "$driver" | grep -c '^Try-It ')
out=$(printf '%s\n' "$program" | "$shell_for_powershell" -NoProfile -NonInteractive -Command - 2>&1 | plain)
printf '%s\n' "$out"
if printf '%s\n' "$out" | grep -q '^FAILED'; then echo "release-check-test: FAILED"; exit 1; fi
gotten=$(printf '%s\n' "$out" | grep -c '^ok ')
if [ "$gotten" -ne "$wanted" ]; then echo "release-check-test: FAILED: $wanted cases were asked for and $gotten said ok"; exit 1; fi
echo "release-check-test: all $wanted cases passed"
