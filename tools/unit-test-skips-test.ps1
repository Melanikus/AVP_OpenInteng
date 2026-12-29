<#
unit-test-skips-test.ps1: the rule of tools/unit-test-skips.ps1, tried on made-up test output: a row the list names is taken under the sanitizer and only there, and
every other row left out is refused. Written 2026-12-29 for AVP_OpenInteng. Runs in PowerShell 7 and in Windows PowerShell 5.1; the last line counts the checks, and
it gives back 1 when any failed.
#>
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'unit-test-skips.ps1')

$script:checks = 0
$script:failedChecks = 0
function Check([bool]$good, [string]$what) {
    $script:checks++
    if (-not $good) { $script:failedChecks++ }
    "  $(if ($good) { 'ok' } else { 'FAILED' })  $what"
}

$guard17 = '  SKIPPED UNDER THE SANITIZER (17) the address space all taken: the plain parts run it'
$guard18 = '  SKIPPED UNDER THE SANITIZER (18) its red control: the plain parts run it'
$counters = '  SKIPPED UNDER THE SANITIZER the private bytes after reading the counters 200 times: the plain parts run it'

$j = UnitTestSkips_Judge 'host_oom_guard_test' @('  ok  (16) one refusable action', $guard17, $guard18, '27 checks, 0 failed') $true
Check ($j.Taken.Count -eq 2 -and $j.Refused.Count -eq 0) 'the guard''s rows 17 and 18, under the sanitizer: both taken'
$j = UnitTestSkips_Judge 'host_process_counters_test' @($counters) $true
Check ($j.Taken.Count -eq 1 -and $j.Refused.Count -eq 0) 'the counters'' private bytes after 200 reads, under the sanitizer: taken'
$j = UnitTestSkips_Judge 'host_oom_guard_test' @('  ok  (17) the address space all taken', '27 checks, 0 failed') $true
Check ($j.Taken.Count -eq 0 -and $j.Refused.Count -eq 0) 'a test that leaves nothing out: nothing taken, nothing refused'

$j = UnitTestSkips_Judge 'host_oom_guard_test' @($guard17) $false
Check ($j.Taken.Count -eq 0 -and $j.Refused.Count -eq 1) 'a named row left out in a PLAIN run: refused (the plain parts are where it is proven)'
$j = UnitTestSkips_Judge 'host_oom_guard_test' @('  SKIPPED UNDER THE SANITIZER (19) a crash handed on: slow') $true
Check ($j.Taken.Count -eq 0 -and $j.Refused.Count -eq 1) 'a row of a named test that the list does not name: refused'
$j = UnitTestSkips_Judge 'host_oom_guard_test' @('  SKIPPED UNDER THE SANITIZER (170) a row whose number starts like one named') $true
Check ($j.Refused.Count -eq 1) 'a row whose words only start like a named one''s ((170) for (17)): refused'
$j = UnitTestSkips_Judge 'host_gizmo_test' @('  SKIPPED UNDER THE SANITIZER (17) the address space all taken') $true
Check ($j.Taken.Count -eq 0 -and $j.Refused.Count -eq 1) 'a named row''s words in another test: refused (a row is named with its test)'
$j = UnitTestSkips_Judge 'host_oom_guard_test' @($guard17, $guard17) $true
Check ($j.Taken.Count -eq 1 -and $j.Refused.Count -eq 1) 'the same row left out twice: the second refused'
$j = UnitTestSkips_Judge 'host_oom_guard_test' @('  skipped under the sanitizer (17) the address space all taken') $true
Check ($j.Taken.Count -eq 0 -and $j.Refused.Count -eq 1) 'the same words in other letters: refused, not passed as a check''s line'
$j = UnitTestSkips_Judge 'host_oom_guard_test' @('  SKIPPED  UNDER THE SANITIZER (17) the address space all taken') $true
Check ($j.Refused.Count -eq 1) 'the words with other spaces: refused'
Check (@($UnitTestSanitizerSkips).Count -eq 3) "the list names three rows, and only those ($(@($UnitTestSanitizerSkips).Count))"
Check (@($UnitTestSanitizerSkips | Where-Object { -not $_.Why }).Count -eq 0) 'each row the list names says why'

"$script:checks checks, $script:failedChecks failed"
if ($script:failedChecks -gt 0) { exit 1 }
exit 0
