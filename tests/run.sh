#!/bin/bash
set -eu

# Mac shell tools on a synthetic checkout with a stub toolchain: no Xcode, Metal or launcher.
check_mac_tools() (
  work=$(mktemp -d "${TMPDIR:-/tmp}/pearl-mac-tools.XXXXXX")
  trap 'rm -rf "$work"' EXIT
  repo="$work/repo"
  fail() { echo "mac-tools: FAIL $*" >&2; exit 1; }
  quietly() { "$@" > "$work/log" 2>&1 || { cat "$work/log" >&2; fail "$*"; }; }

  mkdir -p "$work/bin" "$work/builds" "$repo/src" "$repo/assets" "$repo/tools" "$repo/tests"
  cp tools/build.sh tools/native-test.sh tools/native-fixtures.sh "$repo/tools/"
  : > "$repo/src/One.cpp"
  : > "$repo/src/Pearl.metal"
  for stub in plutil codesign ditto; do printf '#!/bin/bash\n' > "$work/bin/$stub"; done
  printf '#!/bin/bash\necho Darwin\n' > "$work/bin/uname"
  printf '#!/bin/bash\ncat > /dev/null\necho synthetic\n' > "$work/bin/shasum"
  printf '#!/bin/bash\necho "launcher called" >&2\nexit 127\n' > "$work/bin/hostload"
  # Every compiler output becomes an empty script that succeeds.
  cat > "$work/bin/xcrun" <<'STUB'
#!/bin/bash
while [[ $# -gt 0 ]]; do
  if [[ $1 == -o ]]; then printf '#!/bin/bash\n' > "$2"; chmod +x "$2"; fi
  shift
done
STUB
  chmod +x "$work"/bin/*
  # The same hand-over the real fixtures use.
  cat > "$repo/tests/native-one.sh" <<'FIXTURE'
#!/bin/bash
if [[ -z ${PLAN_XCODE_HELD:-} ]]; then exec hostload run -- bash "$0"; fi
FIXTURE
  unset PLAN_XCODE_HELD PEARL_OUT RECESS_VALIDATION GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE
  export PATH="$work/bin:$PATH" CLEAN_DEV_BUILDS="$work/builds"

  # The release gate and a named fixture both run without the launcher.
  quietly bash "$repo/tools/native-test.sh" --all
  grep -q '1 passed, 0 failed of 1' "$work/log" || fail "--all did not run the fixture"
  quietly bash "$repo/tools/native-fixtures.sh" one
  grep -q '1 passed, 0 failed of 1' "$work/log" || fail "the named fixture did not run"

  # Info.plist carries the version, build number and commit of the checkout.
  plist="$work/out/The Pearl Qatar.app/Contents/Info.plist"
  stamped() {
    quietly env PEARL_OUT="$work/out" bash "$repo/tools/build.sh"
    grep -qF "<key>CFBundleShortVersionString</key><string>$1</string>" "$plist" || fail "version is not $1"
    grep -qF "<key>CFBundleVersion</key><string>$2</string>" "$plist" || fail "build number is not $2"
    grep -qF "<key>PearlSourceCommit</key><string>$3</string>" "$plist" || fail "commit is not $3"
  }
  stamped 1.0 1 unknown
  if command -v git > /dev/null; then
    export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1
    export GIT_AUTHOR_NAME=Test GIT_AUTHOR_EMAIL=test@example.invalid
    export GIT_COMMITTER_NAME=Test GIT_COMMITTER_EMAIL=test@example.invalid
    quietly git init "$repo"
    cd "$repo"
    git add .
    git commit -qm one
    git tag named
    stamped 1.0 1 "$(git rev-parse HEAD)"
    git commit -q --allow-empty -m two
    git tag v1.2
    stamped 1.2 2 "$(git rev-parse HEAD)"
    echo '// edit' >> src/One.cpp
    stamped 1.2 2 "$(git rev-parse HEAD)-modified"
  else
    echo "mac-tools: git not found, commit stamping not checked"
  fi
  echo "mac-tools: ok"
)

check_mac_tools
for t in tests/check-*.sh; do [ -e "$t" ] || continue; bash "$t"; done
