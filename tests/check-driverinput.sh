#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-driverinput.XXXXXXXX")
trap 'rm -f "$out/check"; rmdir "$out"' EXIT
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Isrc -x c++ -o "$out/check" - <<'CPP'
#include "CaptureOptions.hpp"
#include <cassert>
using namespace pearl::capture;
int main() {
  Options normal, slow, explicit60, manifestLine;
  assert(parse({}, normal) && normal.liveFps == 60 && normal.fps == 30);
  assert(normal.width == 1280 && normal.height == 720);
  assert(parse({"--30fps", "--fps", "24"}, slow));
  assert(slow.liveFps == 30 && slow.fps == 24);
  assert(parse({"--30fps", "--60fps"}, explicit60) && explicit60.liveFps == 60);
  assert(!parse({"--30fps"}, manifestLine, true));
}
CPP
"$out/check"
echo "Live and capture frame rates passed"
