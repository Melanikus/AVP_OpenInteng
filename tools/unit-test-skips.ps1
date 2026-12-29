<#
unit-test-skips.ps1: THE ROWS A UNIT TEST MAY LEAVE OUT UNDER THE ADDRESS SANITIZER, and the rule that refuses every other. Read by tools/run-unit-tests.ps1, and tried
by tools/unit-test-skips-test.ps1. Written 2026-12-29 for AVP_OpenInteng.

A few rows cannot be run under the sanitizer, by their own design, and are proven by the plain parts of the same tests, where they stay a gate. The test itself says so,
told by the build's own sanitizer macro (__SANITIZE_ADDRESS__), never by a word of the job a job could forget, in one line of its output:

    SKIPPED UNDER THE SANITIZER <the row's own words>: <why>

Each row that may be left out is named below, by its test and the start of its words, with why. A row left out that is not named, the same row left out twice, a line
that only looks like that one (other letters, other spaces) and ANY row left out in a plain run are refused: the runner fails that test. So a skip can never come in
silently, and the run's last lines count the ones taken.
#>

$UnitTestSanitizerSkips = @(
    @{ Test = 'host_oom_guard_test'; Row = '(17) '; Why = 'the case takes every address there is, and the sanitizer then has none for its own memory: it stops with "Failed to mmap"' }
    @{ Test = 'host_oom_guard_test'; Row = '(18) '; Why = 'the same case, its red control' }
    @{ Test = 'host_process_counters_test'; Row = 'the private bytes after reading the counters 200 times'; Why = 'the sanitizer keeps freed blocks back on purpose (its quarantine), so the private bytes grow with nothing leaked' }
)

# The rows one test's output leaves out: Taken, each named by the list ("<test> <row>"), and Refused, each with why it is refused
function UnitTestSkips_Judge([string]$Test, [string[]]$Output, [bool]$Sanitize) {
    $taken = New-Object System.Collections.Generic.List[string]
    $refused = New-Object System.Collections.Generic.List[string]
    $seen = New-Object 'System.Collections.Generic.HashSet[string]'
    foreach ($line in @($Output)) {
        if ($line -inotmatch '^\s*skipped\s+under\s+the\s+sanitizer\b') { continue }   # every form of the words is looked at, so another form cannot pass unjudged
        if ($line -cnotmatch '^\s*SKIPPED UNDER THE SANITIZER (.+)$') { $refused.Add("a row left out, not in the words the runner reads: $($line.Trim())"); continue }
        $row = $Matches[1]
        if (-not $Sanitize) { $refused.Add("a row left out in a plain run, where it is proven: $row"); continue }
        $named = @($UnitTestSanitizerSkips | Where-Object { $_.Test -ceq $Test -and $row.StartsWith($_.Row, [System.StringComparison]::Ordinal) })
        if ($named.Count -ne 1) { $refused.Add("a row left out that the list of skips (tools/unit-test-skips.ps1) does not name: $row"); continue }
        $key = "$Test $($named[0].Row.Trim())"   # the row as the list names it: one key for each row named
        if (-not $seen.Add($key)) { $refused.Add("the same row left out twice: $row"); continue }
        $taken.Add($key)
    }
    return @{ Taken = $taken; Refused = $refused }
}
