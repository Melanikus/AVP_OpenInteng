#!/usr/bin/env bash
# check-pin-test.sh: tests tools/check-pin.sh's step 3 (the checks on AvPx's pinned commit) with a STAND-IN gh that gives back the text in a file for each address, in a made-up repository whose avpx/ is pinned
# to a made-up commit. Written 2026-12-21 for AVP_OpenInteng. What it tries: a required check that is a success passes as it always did; one that is only SKIPPED on the pin passes with the proof of
# tools/ci-proven.sh (the pull request's last commit has the success) and says where the answer came from, and fails without it, or with another kind of answer. The stand-in does not read the --jq text.
#   bash tools/check-pin-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
t=$(mktemp -d); trap 'rm -rf -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }
R=Melanikus/AvP
PIN=1111111111111111111111111111111111111111; HEAD=2222222222222222222222222222222222222222; PARENT=3333333333333333333333333333333333333333; TREE=4444444444444444444444444444444444444444
mkdir -p "$t/repo/tools" "$t/bin"
cp "$here/check-pin.sh" "$here/ci-proven.sh" "$t/repo/tools/"
printf 'Unit tests\nBuild the game\n' > "$t/repo/tools/avpx-required-checks.txt"
printf '[submodule "avpx"]\n\tpath = avpx\n\turl = https://github.com/%s.git\n' "$R" > "$t/repo/.gitmodules"
( cd "$t/repo" && git init -q && git add .gitmodules tools && git update-index --add --cacheinfo "160000,$PIN,avpx" && git -c user.name=t -c user.email=t@t commit -q -m pin )
cat > "$t/bin/gh" <<'G'
#!/usr/bin/env bash
[ "$1" = api ] || exit 9
shift
[ "${1:-}" = "--paginate" ] && shift
key=$(printf '%s' "$1" | sed 's#[^A-Za-z0-9]#_#g')
[ -f "$FAKE_DIR/$key" ] || { echo "gh: no answer for $1" >&2; exit 1; }
cat "$FAKE_DIR/$key"
G
chmod +x "$t/bin/gh"
key() { printf '%s' "$1" | sed 's#[^A-Za-z0-9]#_#g'; }
world() {   # the pin is behind avpx_main; its checks: <pin rows given as $1>; the pull request that proved it has the head <$2 rows>
	rm -rf "$t/fake"; mkdir "$t/fake"
	printf 'behind\n' > "$t/fake/$(key "repos/$R/compare/avpx_main...$PIN")"
	printf '%b' "$1" > "$t/fake/$(key "repos/$R/commits/$PIN/check-runs?filter=latest&per_page=100")"
	printf '9 %s\n' "$HEAD" > "$t/fake/$(key "repos/$R/commits/$PIN/pulls")"
	printf '%s\n' "$TREE" > "$t/fake/$(key "repos/$R/git/commits/$PIN")"
	printf '%s\n' "$TREE" > "$t/fake/$(key "repos/$R/git/commits/$HEAD")"
	printf '%s\n' "$PARENT" > "$t/fake/$(key "repos/$R/commits/$PIN")"
	printf 'ahead\n' > "$t/fake/$(key "repos/$R/compare/$PARENT...$HEAD")"
	printf '%b' "$2" > "$t/fake/$(key "repos/$R/commits/$HEAD/check-runs?filter=latest&per_page=100")"
}
run() {   # <name> <expect: pass | words> 
	local out rc=0
	out=$(cd "$t/repo" && PATH="$t/bin:$PATH" FAKE_DIR="$t/fake" bash tools/check-pin.sh 2>&1) || rc=$?
	if [ "$2" = pass ]; then [ "$rc" -eq 0 ] && ok "$1" || bad "$1 (exit $rc): $out"
	else if [ "$rc" -ne 0 ] && printf '%s' "$out" | grep -qF -- "$2"; then ok "$1"; else bad "$1 (exit $rc, wanted '$2'): $out"; fi; fi
}
ok3='Unit tests\tcompleted\tsuccess\nBuild the game\tcompleted\tsuccess\n'
head4='Unit tests\tcompleted\tsuccess\tgithub-actions\nBuild the game\tcompleted\tsuccess\tgithub-actions\n'
world "$ok3" "$head4"; run "every required check a success: passes, as it always did" pass
world 'Unit tests\tcompleted\tsuccess\nBuild the game\tcompleted\tskipped\n' "$head4"; run "a required check only skipped on the pin, proved by the pull request: passes and says where the answer came from" pass
world 'Unit tests\tcompleted\tsuccess\nBuild the game\tcompleted\tskipped\n' "$head4"; out=$(cd "$t/repo" && PATH="$t/bin:$PATH" FAKE_DIR="$t/fake" bash tools/check-pin.sh 2>&1) && printf '%s' "$out" | grep -qF "took its answer from AvPx's #9, last commit $HEAD" && ok "and its log names the pull request and the commit" || bad "the log did not say where the answer came from: $out"
world 'Unit tests\tcompleted\tsuccess\nBuild the game\tcompleted\tskipped\n' "$head4"; rm "$t/fake/$(key "repos/$R/commits/$PIN/pulls")"; run "skipped with no pull request to prove it: fails" "nothing proves it ran on this code"
world 'Unit tests\tcompleted\tsuccess\nBuild the game\tcompleted\tskipped\n' 'Unit tests\tcompleted\tsuccess\tgithub-actions\nBuild the game\tcompleted\tfailure\tgithub-actions\n'; run "skipped, and the pull request's own answer is a failure: fails" "nothing proves it ran on this code"
world 'Unit tests\tcompleted\tsuccess\nBuild the game\tcompleted\tskipped\n' "$head4"; printf 'diverged\n' > "$t/fake/$(key "repos/$R/compare/$PARENT...$HEAD")"; run "skipped, and the pull request's head did not hold the branch: fails" "nothing proves it ran on this code"
world 'Unit tests\tcompleted\tsuccess\nBuild the game\tcompleted\tfailure\n' "$head4"; run "a check that failed on the pin: fails, as it always did" "Not every check on the pin passed"
world 'Unit tests\tcompleted\tsuccess\n' "$head4"; run "a required check that never ran on the pin: fails, as it always did" "didn't pass on the pin"
world 'Unit tests\tcompleted\tsuccess\nBuild the game\tcompleted\tskipped\nBuild the game\tcompleted\tneutral\n' "$head4"; run "a name that is skipped in one run and something else in another: fails" "Not every check on the pin passed"
if [ "$fails" -ne 0 ]; then echo "check-pin-test: $fails FAILED" >&2; exit 1; fi
echo "check-pin-test: all passed"
