<#
Builds and runs every unit test in tests/, each from its tests/<name>.args the way the repository says (cl @tests\<name>.args from the
repository's root, 32-bit, the same as the editor). GitHub runs this (.github/workflows/build.yml), and it works the same on any machine
with Visual Studio's C++ tools, in Windows PowerShell or PowerShell 7.

A test passes when it builds, its program gives back 0 within its time, and it prints no FAILED line. A test that says it was given
nothing to test fails.

A test whose tests/<name>.runargs asks for the game's own levels or models ({LEVELS}, {MODELS}, {LEVEL:Name}) needs Rebellion's files,
which a public machine must never hold. It is not run here and never counted as passed: it is listed by name, as one that runs on a
machine where the game is installed (the team runs every one of them there before each hand-over). Without those, its runargs may ask
only for {OUT}: a scratch folder of the test's own, made afresh; any other word fails the test, as one this runner can't give.

A test whose tests/<name>.args includes the libraries vcpkg builds (vcpkg_installed/) needs them built first. -Libraries says which
tests run: all (the default), without (only those that don't need them; the others are listed by name, for a run that has them) or
with (only those that do). GitHub runs "without" in its Unit tests job, beside the build, and "with" in the build job, after vcpkg.
Such a test runs with the libraries' own DLL folder (vcpkg_installed\x86-windows\bin) first on its path, so a library built as a DLL
(OpenAL Soft's OpenAL32.dll) is found when the program starts.

-Sanitize builds and runs every test with the ADDRESS SANITIZER (2026-11-24, after a looping "gun reload" sound, a
heap-use-after-free that no test saw; AvPx runs its own tests the same way). The sanitizer watches every read and write of the code it
was compiled into, and stops the program at the first one outside what that code was given: a test fails when it stops one, with its
report's summary in this run's words, as when the test itself fails. As AvPx's tests/takeouts/sanitize.ps1 does, a test that LINKS
vcpkg's libraries is built from a copy of its settings that takes them from their copy built with the sanitizer
(vcpkg_installed/x86-windows-asan, AvPx's triplet), so their code is watched too; a test that takes only their headers keeps the ordinary
folder, as no library code goes into it. A test that would link any other library or object of the repository's, which this can't know
was compiled with the sanitizer, fails, naming it.

-Part <n> -Parts <count> runs only every count-th test of the sorted list, starting at the n-th, so several machines can share the tests
(GitHub runs 4 parts side by side). Every test is in exactly one part.

-SelfTest tries this runner's rule of the rows a test may leave out under the sanitizer (below) on made-up test output, and builds and runs
nothing: the last line counts the checks, and it gives back 1 when any failed. It needs no Visual Studio (checks.yml runs it), in PowerShell 7
and in Windows PowerShell 5.1.

Usage: tools/run-unit-tests.ps1 [-OutFolder <folder>] [-Only <test name>[,<test name>...]] [-Libraries all|without|with] [-Part <n> -Parts <count>] [-Sanitize]
       tools/run-unit-tests.ps1 -SelfTest
Written 2026-11-17 for AVP_OpenInteng.
#>
param(
    [string]$OutFolder = (Join-Path ([IO.Path]::GetTempPath()) 'avp-openinteng-tests'),
    [string[]]$Only = @(),
    [ValidateSet('all', 'without', 'with')]
    [string]$Libraries = 'all',
    [ValidateRange(1, 16)]
    [int]$Part = 1,
    [ValidateRange(1, 16)]
    [int]$Parts = 1,
    [switch]$Sanitize,
    [switch]$SelfTest
)
if ($Part -gt $Parts) { throw "-Part $Part is more than -Parts $Parts" }
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repository = Split-Path -Parent $PSScriptRoot

# THE ROWS A TEST MAY LEAVE OUT UNDER THE SANITIZER, and the rule that refuses every other. A few rows cannot be run under the sanitizer, by their own
# design, and are proven by the plain parts of the same tests, where they stay a gate. The test itself says so, in one line of its output, and the list of the
# rows that may be left out is tests/sanitizer-skips.txt, the one list of both systems (it says how a row is written, and what else reads it): its windows rows
# are read here. A row left out that is not named, the same row left out twice, a line that only looks like that one (other letters, other spaces) and ANY
# row left out in a plain run are refused: the runner fails that test. So a skip can never come in silently, and the run's last lines count the ones taken.
# -SelfTest tries the rule (below). A row of the list that is not <system> | <test> | <row> | <why> stops the run, in words
$skipList = Join-Path $repository 'tests/sanitizer-skips.txt'
$UnitTestSanitizerSkips = @(Get-Content -LiteralPath $skipList | Where-Object { $_ -notmatch '^\s*(#|$)' } | ForEach-Object {
    $field = @($_ -split ' \| ', 4)
    if ($field.Count -ne 4 -or @('windows', 'linux') -cnotcontains $field[0] -or -not $field[1] -or -not $field[2] -or -not $field[3]) {
        throw "tests/sanitizer-skips.txt: a row that is not <system> | <test> | <row> | <why>: $_"
    }
    if ($field[0] -ceq 'windows') { @{ Test = $field[1]; Row = $field[2]; Why = $field[3] } }
})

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
        if ($named.Count -ne 1) { $refused.Add("a row left out that the list of skips (tests/sanitizer-skips.txt) does not name: $row"); continue }
        $key = "$Test $($named[0].Row.Trim())"   # the row as the list names it: one key for each row named
        if (-not $seen.Add($key)) { $refused.Add("the same row left out twice: $row"); continue }
        $taken.Add($key)
    }
    return @{ Taken = $taken; Refused = $refused }
}

# -SELFTEST: the rule above, tried on made-up test output: a row the list names is taken under the sanitizer and only there, and every other row left out
# is refused. Before Visual Studio is looked for, so it needs none
if ($SelfTest) {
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
}

# The compiler isn't on the path until Visual Studio has been set up, so find Visual Studio. Its own PowerShell module sets the compiler up
# in this window (nothing is written to disk to run it). vswhere goes on the path first, because the setup looks for it there.
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$visualStudio = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $visualStudio) { throw 'Visual Studio with the C++ tools was not found' }
$env:PATH = "$(Split-Path -Parent $vswhere);$env:PATH"
Import-Module (Join-Path $visualStudio 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
# THE ONE COMPILER, AvPx's (avpx/projects/windows/msvc-pin.props): the tests are built with the same exact MSVC as the editor (-vcvars_ver). On GitHub's runner
# it is installed first, from Microsoft's own installer (avpx/tools/install-msvc-pin.ps1); anywhere else, the tests stop if it isn't there.
. (Join-Path $repository 'avpx/tools/msvc-pin-version.ps1')
$msvcPin = Get-MsvcPinVersion (Join-Path $repository 'avpx')
if ($env:GITHUB_ACTIONS -eq 'true')
{
    & (Join-Path $repository 'avpx/tools/install-msvc-pin.ps1')
    if ($LASTEXITCODE -ne 0) { throw "MSVC $msvcPin could not be installed (avpx/tools/install-msvc-pin.ps1 said why, above)" }
}
Get-MsvcPinFolder $visualStudio $msvcPin | Out-Null
Enter-VsDevShell -VsInstallPath $visualStudio -SkipAutomaticLocation -DevCmdArguments "-arch=x86 -host_arch=amd64 -no_logo -vcvars_ver=$msvcPin" | Out-Null
Set-Location -LiteralPath $repository

# THE SANITIZER'S OWN DLL (-Sanitize): a program built with /fsanitize=address needs clang_rt.asan_dynamic-i386.dll when it starts. It comes with
# this same MSVC, in the folder of the 32-bit tools a 64-bit machine runs, which goes first on each test's path. Without it nothing runs, so
# that stops the run here, saying so.
$sanitizerFolder = ''
if ($Sanitize) {
    $sanitizerFolder = Join-Path "$env:VCToolsInstallDir" 'bin\Hostx64\x86'
    if (-not $env:VCToolsInstallDir -or -not (Test-Path -LiteralPath (Join-Path $sanitizerFolder 'clang_rt.asan_dynamic-i386.dll') -PathType Leaf)) {
        throw "-Sanitize: the address sanitizer's DLL isn't with MSVC $msvcPin (looked for clang_rt.asan_dynamic-i386.dll in '$sanitizerFolder')"
    }
}

New-Item -ItemType Directory -Force $OutFolder | Out-Null
$noInput = Join-Path $OutFolder 'no-input.txt'
Set-Content -LiteralPath $noInput -Value '' -NoNewline

# THE OBJECT CACHE (added 2026-12-21): many tests compile the same files with the same options (on 2026-12-21, 367 tests compiled 6,238 files, of 1,320 different
# file-and-options pairs), so each pair is compiled once in a run and its object kept here, named by a hash of all that makes it: the test's compile options (its
# .args without its sources), the file's path and bytes, the MSVC, and whether the sanitizer is on. A later test with the same pair links that object.
# ONE CACHE PER RUN: the folder is object-cache-<this run's process number>, made empty at its start and deleted at its end, so an object never outlives the headers
# it was compiled against (they are not in its name), and two runs given the same -OutFolder at the same time (two parts, a -Only beside a full run) never empty or
# fill each other's. A cache left by a run that was stopped (its process is gone) is deleted at the next run's start.
# Deleted by .NET's own delete, as the scratch folders are below (Remove-Item -Recurse can follow a junction under Windows PowerShell 5.1).
# TWO RUNS STARTING TOGETHER would both find the same left cache and delete it at once (measured: each was refused files the other was deleting, and one run
# stopped). So the left caches are looked for and deleted by one run at a time, under a lock of this Windows SESSION's (a named mutex in Local\: runs of the same
# signed-in user, as on GitHub's runner and the team's PC; runs in another session don't share it): the next run waits for it, then finds them gone. A run that died
# holding the lock leaves it "abandoned", which Windows hands to the next one (tried on 2026-12-22: PowerShell 5.1 catches it by its type), and that is fine here.
# The wait is bounded: deleting a few left caches takes seconds, so a lock held for 5 minutes means a run is stuck holding it, and this run stops, saying so.
$cacheLock = New-Object System.Threading.Mutex($false, 'Local\AVP_OpenInteng-run-unit-tests-object-caches')
$lockHeld = $false
try { $lockHeld = $cacheLock.WaitOne([TimeSpan]::FromMinutes(5)) } catch [System.Threading.AbandonedMutexException] { $lockHeld = $true }
if (-not $lockHeld) {
    $cacheLock.Dispose()
    throw "Another run of run-unit-tests.ps1 has held the lock on the left object caches for 5 minutes (it deletes them at its start, which takes seconds): it is stuck. Stop it, then run this again."
}
try {
    foreach ($left in @(Get-ChildItem -LiteralPath $OutFolder -Directory -Filter 'object-cache-*')) {
        # The number is read with TryParse: a name whose number doesn't fit (object-cache-99999999999) is no cache of this script's and is left alone, where
        # [int] would throw and stop every run from starting
        $number = 0
        if ($left.Name -cmatch '^object-cache-([0-9]+)$' -and [int]::TryParse($Matches[1], [ref]$number) -and -not (Get-Process -Id $number -ErrorAction SilentlyContinue)) {
            [System.IO.Directory]::Delete($left.FullName, $true)
        }
    }
} finally {
    $cacheLock.ReleaseMutex()
    $cacheLock.Dispose()
}
$objectCache = Join-Path $OutFolder "object-cache-$PID"
if (Test-Path -LiteralPath $objectCache) { [System.IO.Directory]::Delete($objectCache, $true) }
New-Item -ItemType Directory -Force $objectCache | Out-Null
$hasher = [System.Security.Cryptography.SHA256]::Create()
$markedObjects = New-Object System.Collections.Generic.HashSet[string]   # cached objects whose sanitizer mark was already read
$compiledCount = 0
$reusedCount = 0

$passed = New-Object System.Collections.Generic.List[string]
$failed = New-Object System.Collections.Generic.List[string]
$needsGame = New-Object System.Collections.Generic.List[string]
$elsewhere = New-Object System.Collections.Generic.List[string]
$leftOut = New-Object System.Collections.Generic.List[string]   # the rows left out under the sanitizer, each one the list names
$tests = @(Get-ChildItem -LiteralPath (Join-Path $repository 'tests') -Filter '*.args' | Where-Object { $Only.Count -eq 0 -or $Only -ccontains $_.BaseName } | Sort-Object Name)
if ($tests.Count -eq 0) { throw "No test found in tests/ (named $($Only -join ', '))" }
$tests = @(for ($i = 0; $i -lt $tests.Count; $i++) { if ($i % $Parts -eq $Part - 1) { $tests[$i] } })
"Part $Part of ${Parts}: $($tests.Count) tests$(if ($Sanitize) { ', each built and run with the address sanitizer' })"

foreach ($test in $tests) {
    $name = $test.BaseName
    if ($name -cnotmatch '^[A-Za-z0-9_]+$') { $failed.Add("$name (a test's name is letters, digits and _ only)"); continue }

    # Whether it needs the libraries vcpkg builds, and whether this run is the one for it
    $needsLibraries = [System.IO.File]::ReadAllText($test.FullName).Contains('vcpkg_installed')
    if ($Libraries -ceq 'without' -and $needsLibraries) { $elsewhere.Add($name); continue }
    if ($Libraries -ceq 'with' -and -not $needsLibraries) { continue }

    # The time a test gets, whether it needs the game's own files, and its arguments: its tests/<name>.runargs says
    $seconds = 120
    $outs = 0
    $runargs = Join-Path $repository "tests\$name.runargs"
    if (Test-Path -LiteralPath $runargs) {
        $lines = @(Get-Content -LiteralPath $runargs)
        $words = @($lines | Where-Object { $_ -notmatch '^#' } | Select-Object -First 1)
        if ($words.Count -gt 0 -and "$($words[0])" -match '\{LEVELS\}|\{MODELS\}|\{LEVEL:') { $needsGame.Add($name); continue }
        # {OUT} is a scratch folder of the test's own, made afresh for each run (as the team's tools/hicks/run-editor-tests.sh gives it: Frost,
        # 2026-11-23, the card, CI run 45216374248 failed host_shape_import_read_test and host_shape_search_test, whose runargs is "{OUT}"
        # alone). Any other argument isn't known here, and a test run without what it asks for would test nothing, so it fails.
        $unknown = @()
        if ($words.Count -gt 0) {
            foreach ($word in @("$($words[0])".Trim() -split '\s+' | Where-Object { $_ })) {
                if ($word -ceq '{OUT}') { $outs++ } else { $unknown += $word }
            }
        }
        if ($unknown.Count -gt 0) { $failed.Add("$name (its tests/$name.runargs asks for arguments this runner doesn't know: $($unknown -join ' '))"); continue }
        $timeout = @($lines | Where-Object { $_ -match '^# timeout ([0-9]+)\s*$' } | Select-Object -First 1)
        if ($timeout.Count -gt 0) { $seconds = [int]($timeout[0] -replace '^# timeout ([0-9]+)\s*$', '$1') }
    }

    # Under the sanitizer a test runs slower (it checks every read and write), so it gets three times its seconds: a test that ran out of time
    # would fail for the wrong reason (as the team's run-units-asan.sh gives it, 2026-11-27)
    if ($Sanitize) { $seconds *= 3 }

    $folder = Join-Path $OutFolder $name
    New-Item -ItemType Directory -Force $folder | Out-Null
    $program = Join-Path $folder "$name.exe"
    if (Test-Path -LiteralPath $program) { Remove-Item -LiteralPath $program -Force }

    # Its arguments: each {OUT} is the test's scratch folder, emptied first, so nothing an earlier run left there is read as this run's. Quoted,
    # with no backslash at its end (a backslash before the closing quote would be read as a quote).
    $arguments = @()
    if ($outs -gt 0) {
        $scratch = Join-Path $folder 'scratch'
        # Emptied by .NET's own delete, never Remove-Item: under Windows PowerShell 5.1, Remove-Item -Recurse can follow a junction inside the
        # folder and empty what it points at, and a test killed part way can leave one there (the review, 11-23). Directory.Delete takes a
        # junction away without going through it. A folder that can't be emptied fails this test, in words, and the run goes on.
        try {
            if (Test-Path -LiteralPath $scratch) { [System.IO.Directory]::Delete($scratch, $true) }
        } catch {
            $failed.Add("$name (its scratch folder from an earlier run couldn't be emptied: $($_.Exception.Message))")
            continue
        }
        New-Item -ItemType Directory -Force $scratch | Out-Null
        for ($k = 0; $k -lt $outs; $k++) { $arguments += '"' + $scratch.TrimEnd('\') + '"' }
    }

    # UNDER THE SANITIZER (-Sanitize): its settings copied into its folder, and the copy built from. A test that LINKS one of vcpkg's libraries (a .lib
    # or .obj in vcpkg_installed/x86-windows/) takes them all from their copy built with the sanitizer (the trailing / tells vcpkg_installed/x86-windows/
    # from vcpkg_installed/x86-windows-asan/, as AvPx's sanitize.ps1 says), so the library's code is watched too. A test that takes only their HEADERS
    # keeps the ordinary folder: a header's code is compiled into the test with the test's own options, the sanitizer's among them, and no library code
    # goes in (measured 2026-12-22: edge_asleep_test, the one such test a public machine runs, builds and passes with the headers alone, no library and
    # no DLL). Any other library or object named with a folder is one of the repository's, which this can't know was compiled with the sanitizer: its
    # code would run unwatched, so the test fails, naming it. One named without a folder is one of Windows' own (user32.lib), found on LIB.
    # "LINKS" IS READ WIDELY, so it can't be dodged (2026-12-22, a review found two ways round a narrower check): the copy's \ are made / first (settings are
    # written with / anyway; no test's .args has a \ today), and ANY word that names vcpkg_installed and isn't an include folder (/I, /external:I, /FI) counts as
    # linking: a /LIBPATH:vcpkg_installed/... with a library named bare after it, a library named with its folder, anything else. NOT SEEN: a library a source
    # file asks for itself (#pragma comment(lib, "...")), which no word of the .args names; reading the built program's imports (dumpbin /dependents) would see it.
    $settingsFile = "tests\$name.args"
    $sanitizedCopy = $false
    if ($Sanitize) {
        $settings = [System.IO.File]::ReadAllText($test.FullName).Replace('\', '/')
        $linksLibraries = @($settings -split '\s+' | Where-Object { $_.Contains('vcpkg_installed') -and $_ -cnotmatch '\A[/-](I|external:I|FI)' }).Count -gt 0
        if ($linksLibraries) {
            $sanitizedCopy = $true
            if (-not (Test-Path -LiteralPath (Join-Path $repository 'vcpkg_installed\x86-windows-asan') -PathType Container)) {
                $failed.Add("$name (it links vcpkg's libraries, and under the sanitizer it needs their copy built with it, in vcpkg_installed/x86-windows-asan, which isn't here: build them with AvPx's triplet x86-windows-asan, as AvPx's sanitizer job does)")
                "FAILED        $name (no vcpkg_installed/x86-windows-asan)"
                continue
            }
            $settings = $settings.Replace('vcpkg_installed/x86-windows/', 'vcpkg_installed/x86-windows-asan/')
        }
        # what it would link from a folder of the repository's: a library or object named with its folder, and (the same dodge as above, for this check) a
        # /LIBPATH: to any folder but the sanitized libraries', after which a library named bare would be taken from there and not from Windows' own
        $unwatched = @($settings -split '\s+' | Where-Object {
            ($_ -imatch '\.(obj|lib)\z' -and $_.Contains('/') -and -not $_.StartsWith('vcpkg_installed/x86-windows-asan/')) -or
            ($_ -imatch '\A[/-]LIBPATH:' -and $_ -inotmatch '\A[/-]LIBPATH:vcpkg_installed/x86-windows-asan/')
        })
        if ($unwatched.Count -gt 0) {
            $failed.Add("$name (under the sanitizer it would link code not known to be built with it: $($unwatched -join ' '))")
            "FAILED        $name (it would link $($unwatched -join ' '), not known to be built with the sanitizer)"
            continue
        }
        $settingsFile = Join-Path $folder 'settings.args'
        [System.IO.File]::WriteAllText($settingsFile, $settings)
    }

    # The test's program goes to the test's own folder; its objects go to the run's object cache (below). A forward slash
    # ends a folder's name, so no backslash sits before a closing quote (which Windows would read as a quote).
    $buildLog = Join-Path $folder 'build.txt'
    if (Test-Path -LiteralPath $buildLog) { Remove-Item -LiteralPath $buildLog -Force }

    # ITS SETTINGS, TAKEN APART: written with / and no quotes, one word at a time (tests/<name>.args). Everything after /link goes to the linker. Before
    # it, a word ending in .c or .cpp that isn't an option is a file to compile; a .obj or .lib is something to link; every other word is a compile option.
    $settingsPath = if ([System.IO.Path]::IsPathRooted($settingsFile)) { $settingsFile } else { Join-Path $repository $settingsFile }
    $words = @([System.IO.File]::ReadAllText($settingsPath) -split '\s+' | Where-Object { $_ })
    $linkAt = [Array]::FindIndex([string[]]$words, [Predicate[string]]{ param($w) $w -ieq '/link' })
    $compileWords = if ($linkAt -gt 0) { @($words[0..($linkAt - 1)]) } elseif ($linkAt -eq 0) { @() } else { $words }
    $linkWords = if ($linkAt -ge 0) { @($words[$linkAt..($words.Count - 1)]) } else { @() }
    $sources = @($compileWords | Where-Object { -not $_.StartsWith('/') -and $_ -imatch '\.(c|cpp|cc)\z' })
    $inputs = @($compileWords | Where-Object { -not $_.StartsWith('/') -and $_ -imatch '\.(obj|lib)\z' })
    $options = @($compileWords | Where-Object { $_.StartsWith('/') -or -not ($_ -imatch '\.(c|cpp|cc|obj|lib)\z') })
    # Under the sanitizer its options come first, ahead of the settings. /Z7 puts each object's debug information inside it (an object here is
    # shared by many tests, so it can't write into one test's .pdb), for the reports' file and line.
    $sanitizerWords = if ($Sanitize) { @('/fsanitize=address', '/Z7') } else { @() }
    $optionsFile = Join-Path $folder 'compile-options.args'
    [System.IO.File]::WriteAllText($optionsFile, (@($sanitizerWords + $options) -join "`r`n"))

    # Each file's object, by its name in the cache: compiled now only when no earlier test of this run compiled the same file with the same options
    $optionsKey = (@($options) -join "`n") + "`n" + $msvcPin + "`n" + $(if ($Sanitize) { 'sanitize' } else { 'plain' })
    $objects = New-Object System.Collections.Generic.List[string]
    $missing = New-Object System.Collections.Generic.List[object]
    foreach ($source in $sources) {
        $sourcePath = Join-Path $repository $source
        if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf)) { $missing.Add(@{ source = $source; cached = '' }); continue }   # the compiler will say it is missing
        $head = [System.Text.Encoding]::UTF8.GetBytes("$optionsKey`n$source`n")
        $body = [System.IO.File]::ReadAllBytes($sourcePath)
        $all = New-Object byte[] ($head.Length + $body.Length)
        [Array]::Copy($head, 0, $all, 0, $head.Length)
        [Array]::Copy($body, 0, $all, $head.Length, $body.Length)
        $key = -join ($hasher.ComputeHash($all) | ForEach-Object { $_.ToString('x2') })
        $cached = Join-Path $objectCache "$key.obj"
        $objects.Add($cached)
        if (Test-Path -LiteralPath $cached -PathType Leaf) { $reusedCount++ } else { $missing.Add(@{ source = $source; cached = $cached }) }
    }

    # /LARGEADDRESSAWARE, given to the linker through its LINK variable for this build only: the sanitizer keeps a shadow of the program's memory
    # and needs room for it, and a 32-bit sanitizer build ran out of room on the team's PC (2026-11-24). With it, Windows gives a 32-bit
    # program 4 GB of addresses instead of 2 (as the team's run-units-asan.sh links them)
    $keptLink = $env:LINK
    if ($Sanitize) { $env:LINK = '/LARGEADDRESSAWARE' }
    $built = $true

    # THE FILES NO EARLIER TEST COMPILED, into a folder of this test's own and then into the cache. One compile for all of them when their file names
    # differ (the compiler names each object after its file); one at a time when two share a name.
    if ($missing.Count -gt 0) {
        $fresh = Join-Path $folder 'fresh'
        if (Test-Path -LiteralPath $fresh) { [System.IO.Directory]::Delete($fresh, $true) }
        New-Item -ItemType Directory -Force $fresh | Out-Null
        $baseNames = @($missing | ForEach-Object { [System.IO.Path]::GetFileNameWithoutExtension($_.source).ToLowerInvariant() })
        $batches = New-Object System.Collections.Generic.List[object]
        if (@($baseNames | Select-Object -Unique).Count -eq $baseNames.Count) { $batches.Add($missing.ToArray()) } else { foreach ($one in $missing) { $batches.Add([object[]]@($one)) } }
        foreach ($batch in $batches) {
            & cl /nologo /c "@$optionsFile" @($batch | ForEach-Object { $_.source }) "/Fo:$fresh/" >> $buildLog 2>&1
            if ($LASTEXITCODE -ne 0) { $built = $false; break }
            foreach ($one in $batch) {
                $made = Join-Path $fresh ([System.IO.Path]::GetFileNameWithoutExtension($one.source) + '.obj')
                if (-not $one.cached -or -not (Test-Path -LiteralPath $made -PathType Leaf)) { $built = $false; break }
                Move-Item -LiteralPath $made -Destination $one.cached -Force
                $compiledCount++
            }
            if (-not $built) { break }
        }
    }

    # THE LINK, with the test's own options as before (the compiler picks the libraries the options ask for, the sanitizer's among them), its objects
    # from the cache, what its settings link, and everything after its /link. /LINK AND ITS WORDS ARE ONE LINE of the file: in a response file cl passes on to
    # the linker only what follows /link on the same line, and reads a linker option on a line of its own as one of its own (measured 2026-12-22: with one word
    # a line, host_track_player_test's /FORCE:UNRESOLVED was "D8021 invalid numeric argument", in CI and here, and a /LIBPATH: was "D9002 ignoring unknown option")
    if ($built) {
        $linkFile = Join-Path $folder 'link.args'
        $lines = @($sanitizerWords + $options + @($objects | ForEach-Object { "`"$_`"" }) + $inputs + @("`"/Fe:$program`""))
        if (@($linkWords).Count -gt 0) { $lines += (@($linkWords) -join ' ') }   # @(): with no /link, $linkWords is $null
        [System.IO.File]::WriteAllText($linkFile, ($lines -join "`r`n"))
        & cl /nologo "@$linkFile" >> $buildLog 2>&1
        if ($LASTEXITCODE -ne 0) { $built = $false }
    }
    $env:LINK = $keptLink
    if (-not $built -or -not (Test-Path -LiteralPath $program)) {
        $failed.Add("$name (it didn't build)")
        "BUILD FAILED  $name"
        Get-Content -LiteralPath $buildLog | Select-String -Pattern 'error' | Select-Object -First 8 | ForEach-Object { "    $($_.Line)" }
        continue
    }

    # EVERY OBJECT IT MADE CARRIES THE SANITIZER'S MARK (as AvPx's tests/takeouts/sanitize.ps1 checks, its SANITIZE-RUN-1). The settings come after
    # /fsanitize=address, and the compiler has a switch, /fno-sanitize=address, that turns it off again for what follows, so a test could be
    # built with part of its code unwatched and pass. The compiler writes the mark below among the orders to the linker of each object it
    # compiles with the sanitizer, even one that reads no memory, and into none compiled without it; dumpbin /directives shows them. No
    # object at all proves nothing either.
    # The objects are the test's own from the cache (each read once a run: one already read and marked is not read again).
    if ($Sanitize) {
        $unmarked = @($objects | Select-Object -Unique | Where-Object { -not $markedObjects.Contains($_) } | Where-Object {
            $directives = @(& dumpbin /nologo /directives $_ 2>&1 | ForEach-Object { "$_".Trim() })
            if ($directives -contains '/INCLUDE:___you_must_link_with_VCAsan_lib') { [void]$markedObjects.Add($_); $false } else { $true }
        } | ForEach-Object { Split-Path -Leaf $_ })
        if ($objects.Count -eq 0 -or $unmarked.Count -gt 0) {
            $why = if ($objects.Count -eq 0) { 'the build made no object to read for the sanitizer''s mark' } else { "$($unmarked -join ', ') compiled without the sanitizer: something in its settings turned it off" }
            $failed.Add("$name ($why)")
            "FAILED        $name ($why)"
            continue
        }
    }

    $says = Join-Path $folder 'run.txt'
    $saysAsError = Join-Path $folder 'run-errors.txt'

    # ITS PATH AND THE SANITIZER'S OPTIONS, for this program only (it takes a copy of them when it starts, and they are put back at once after):
    # the libraries' DLL folder for a test that uses them, and under the sanitizer its own DLL's folder, and its report written to the test's
    # folder (asan.<process number>), where it is looked for below; any report from an earlier run is taken away first. halt_on_error: stop at the first.
    $keptPath = $env:PATH
    $keptSanitizerOptions = $env:ASAN_OPTIONS
    $firstOnPath = @()
    if ($needsLibraries) { $firstOnPath += Join-Path $repository $(if ($sanitizedCopy) { 'vcpkg_installed\x86-windows-asan\bin' } else { 'vcpkg_installed\x86-windows\bin' }) }
    if ($Sanitize) {
        $firstOnPath += $sanitizerFolder
        Get-ChildItem -LiteralPath $folder -Filter 'asan.*' -File | Remove-Item -Force
        $env:ASAN_OPTIONS = "log_path=`"$($folder.Replace('\', '/'))/asan`":halt_on_error=1"
    }
    if ($firstOnPath.Count -gt 0) { $env:PATH = (@($firstOnPath) + $keptPath) -join ';' }
    if ($arguments.Count -gt 0) {
        $process = Start-Process -FilePath $program -ArgumentList $arguments -WorkingDirectory $repository -NoNewWindow -PassThru `
            -RedirectStandardInput $noInput -RedirectStandardOutput $says -RedirectStandardError $saysAsError
    } else {
        $process = Start-Process -FilePath $program -WorkingDirectory $repository -NoNewWindow -PassThru `
            -RedirectStandardInput $noInput -RedirectStandardOutput $says -RedirectStandardError $saysAsError
    }
    $env:PATH = $keptPath
    $env:ASAN_OPTIONS = $keptSanitizerOptions
    $null = $process.Handle    # without asking for this, Windows PowerShell can't read the exit code afterwards
    if (-not $process.WaitForExit($seconds * 1000)) {
        & taskkill /T /F /PID $process.Id | Out-Null
        $failed.Add("$name (still running after $seconds seconds)")
        "FAILED        $name (still running after $seconds seconds)"
        continue
    }
    $process.WaitForExit()
    $code = $process.ExitCode

    # A report from the sanitizer fails the test whatever else it said: its summary, and the lines that say where, go into this run's words
    if ($Sanitize) {
        $reports = @(Get-ChildItem -LiteralPath $folder -Filter 'asan.*' -File)
        if ($reports.Count -gt 0) {
            $report = @(Get-Content -LiteralPath $reports[0].FullName)
            $summary = @($report | Where-Object { $_ -match '^SUMMARY: AddressSanitizer' } | Select-Object -First 1)
            $failed.Add("$name (the address sanitizer stopped it: $(if ($summary.Count -gt 0) { $summary[0] } else { 'its report has no summary line' }))")
            "FAILED        $name (the address sanitizer stopped it, exit $code)"
            $report | Select-Object -First 24 | ForEach-Object { "    $_" }
            continue
        }

        # and if no report file was written (its folder refused, or the sanitizer wrote to the error stream instead), what it said there counts the same
        if ((Test-Path -LiteralPath $saysAsError) -and @(Select-String -LiteralPath $saysAsError -Pattern 'ERROR: AddressSanitizer' -SimpleMatch).Count -gt 0) {
            $failed.Add("$name (the address sanitizer stopped it: see its error stream)")
            "FAILED        $name (the address sanitizer stopped it, exit $code)"
            Get-Content -LiteralPath $saysAsError | Select-Object -First 24 | ForEach-Object { "    $_" }
            continue
        }
    }

    $output = @(Get-Content -LiteralPath $says)
    $oks = @($output | Where-Object { $_ -match '^\s*ok\s' }).Count
    $bads = @($output | Where-Object { $_ -match '^\s*FAILED\s' })

    # A ROW LEFT OUT is taken only under the sanitizer, and only when the list names it (tests/sanitizer-skips.txt); any other fails the test, so none comes in silently
    $skips = UnitTestSkips_Judge $name $output ([bool]$Sanitize)
    if ($skips.Refused.Count -gt 0) {
        $failed.Add("$name ($($skips.Refused[0]))")
        "FAILED        $name (it left out $($skips.Refused.Count) row(s) the runner does not let it leave out)"
        $skips.Refused | ForEach-Object { "    $_" }
        continue
    }
    foreach ($one in $skips.Taken) { $leftOut.Add($one) }
    if (@($output | Where-Object { $_ -match 'nothing was tested|nothing was checked|nothing to run|nothing to check|^usage:|no level was named' }).Count -gt 0) {
        $failed.Add("$name (it tested nothing)")
        "FAILED        $name (it says it was given nothing to test)"
        continue
    }
    if ($code -eq 0 -and $bads.Count -eq 0) {
        $passed.Add($name)
        "passed        $name ($oks ok)"
    } else {
        $failed.Add("$name (exit $code, $($bads.Count) FAILED)")
        "FAILED        $name (exit $code, $($bads.Count) FAILED, $oks ok)"
        $bads | Select-Object -First 8 | ForEach-Object { "    $_" }
    }
}

''
"Run on a machine with the game's own files ($($needsGame.Count), not counted as passed): $($needsGame -join ', ')"
if ($Libraries -ceq 'without') { "Run where the libraries are built (-Libraries with; $($elsewhere.Count), not counted here): $($elsewhere -join ', ')" }
"Objects: $compiledCount compiled, $reusedCount taken from an earlier test of this run"
if ($Sanitize) {
    # the rows left out, counted where the job's summary says it, so the count can never grow unseen
    $leftOutLine = "Rows left out under the address sanitizer: $($leftOut.Count), each named in tests/sanitizer-skips.txt and run by the plain parts$(if ($leftOut.Count -gt 0) { ': ' + ($leftOut -join '; ') })"
    $leftOutLine
    if ($env:GITHUB_STEP_SUMMARY) { Add-Content -LiteralPath $env:GITHUB_STEP_SUMMARY -Value $leftOutLine }
}
[System.IO.Directory]::Delete($objectCache, $true)   # this run's cache goes with it (above)
"$($passed.Count) passed, $($failed.Count) failed$(if ($Sanitize) { ', under the address sanitizer' })"
foreach ($line in $failed) { "::error::$line" }
if ($failed.Count -gt 0 -or $passed.Count -eq 0) { exit 1 }
exit 0
