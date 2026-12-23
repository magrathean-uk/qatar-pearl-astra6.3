#!/bin/bash
# The compiler front end of tests/run.sh (tests/cxx-shared.sh) on a small made-up source tree: a plain src file is
# compiled once per set of flags, warnings and exit codes stay as they are, and a patched copy or an unknown option
# goes to the real compiler. Needs flock, as run.sh does before it uses the front end. Seconds.
set -euo pipefail
cd "$(dirname "$0")/.."
command -v flock >/dev/null || { echo "cxxshared: skipped, no flock on this system"; exit 0; }
real=$(command -v "${CXX:-c++}")
out=$(cd "$(mktemp -d "${TMPDIR:-/tmp}/pearl-cxxshared.XXXXXXXX")" && pwd)
trap 'rm -rf "$out"' EXIT
mkdir -p "$out/tests" "$out/src" "$out/objects" "$out/patched"
cp tests/cxx-shared.sh "$out/tests/"
cd "$out"
# A compiler that notes every call before it runs the real one.
printf '#!/bin/bash\nprintf "%%s\\n" "$*" >> %q\nexec %q "$@"\n' "$out/calls" "$real" > cc; chmod +x cc
printf '#define VALUE 1\n' > src/Value.hpp
printf '#define VALUE 2\n' > patched/Value.hpp
printf '#include "Value.hpp"\nint value() { return VALUE; }\n' | tee src/Value.cpp > patched/Value.cpp
printf 'int noisy() { int unused; return 3; }\n' > src/Noisy.cpp
printf 'int value();\nint main() { return value(); }\n' > tests/Test.cpp
fails=0
expect() { if [[ $2 == "$3" ]]; then echo "ok   $1"; else echo "FAIL $1: $2, expected $3"; fails=1; fi; }
cxx() { rc=0; bash "$out/tests/cxx-shared.sh" "$out/objects" "$out/cc" "$@" 2> "$out/messages" || rc=$?; }
compiled() { grep -c -- "-c .*$1" "$out/calls" || true; }
result() { local got=0; "$1" || got=$?; echo "$got"; }
flags=(-std=c++23 -O1 -Wall -Wextra)

for n in 1 2 3; do cxx "${flags[@]}" -Isrc tests/Test.cpp src/Value.cpp -o "one$n" & done; wait
expect "three builds at once compile the file once" "$(compiled src/Value.cpp)" 1
expect "the linked program runs" "$(result ./one1)$(result ./one2)$(result ./one3)" 111
cxx -Isrc "${flags[@]}" -c src/Value.cpp -o Value.o
expect "-c takes the same object" "$rc $(compiled src/Value.cpp)" "0 1"
cxx "${flags[@]}" -Isrc -Werror Value.o src/Noisy.cpp -o bad
expect "a warning under -Werror fails" "$((rc != 0)) $(grep -c unused messages | sed 's/^[1-9].*/some/')" "1 some"
for n in 1 2; do
  cxx "${flags[@]}" -Isrc -c src/Noisy.cpp -o Noisy.o
  expect "warning shown to check $n" "$rc $(grep -c "warning: unused" messages)" "0 1"
done
cxx "${flags[@]}" -O0 -Isrc tests/Test.cpp src/Value.cpp -o two
expect "two levels go through unchanged" "$rc $(tail -n 1 calls)" "0 ${flags[*]} -O0 -Isrc tests/Test.cpp src/Value.cpp -o two"
cxx "${flags[@]}" -fsanitize=undefined -Isrc -c src/Value.cpp -o ub.o
expect "a sanitizer goes through unchanged" "$rc $(tail -n 1 calls)" "0 ${flags[*]} -fsanitize=undefined -Isrc -c src/Value.cpp -o ub.o"
cxx "${flags[@]}" "-I$out/patched" -Isrc tests/Test.cpp "$out/patched/Value.cpp" -o patched/test
expect "a patched copy keeps its own source" "$rc $(result patched/test)" "0 2"
cxx "${flags[@]}" -DEXTRA=1 -Isrc tests/Test.cpp src/Value.cpp -o defined
expect "another define is another set of flags" "$rc $(grep -c -- '-DEXTRA=1 -c src/Value.cpp' calls)" "0 1"
cxx "${flags[@]}" -Isrc src/Value.cpp -x c++ - -o piped < tests/Test.cpp
expect "a test read from standard input" "$rc $(result ./piped)" "0 1"
cxx "${flags[@]}" -Isrc Value.o src/Missing.cpp -o missing
expect "a missing file fails" "$((rc != 0))" 1
(( fails == 0 )) && echo "cxxshared: ok"
exit $fails
