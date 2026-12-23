#!/bin/bash
# Teatro posts control comparison: the passing build, then mutants of later
# placements, instances and templates that must each fail. Portable C++20, Linux test lane.
set -euo pipefail
cd "$(dirname "$0")/.."
out=$(mktemp -d "${TMPDIR:-/tmp}/pearl-teatroproof.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
export out CXX=${CXX:-c++}
jobs=${HOSTMAN_JOBS:-2}
[[ $jobs =~ ^[1-9][0-9]*$ ]] || exit 2
if (( jobs > 4 )); then jobs=4; fi
mkdir "$out/obj" "$out/mut"
printf '%s\n' tests/TeatroPostsTest.cpp src/{Map,Roads,Signs,SignsModels,Motion,StreetLife,StreetLifeModels}.cpp |
  xargs -P "$jobs" -n 1 bash -ec '
    "$CXX" -std=c++23 -O1 -Wall -Wextra -Werror -Isrc -c "$1" -o "$out/obj/${1##*/}.o"
  ' _
"$CXX" "$out"/obj/*.o -o "$out/check"
"$out/check" >/dev/null
echo "control comparison passes"

teatro='std::any_of(p.out.begin(),p.out.end(),[](const Placement& q){return q.key.starts_with("teatro_");})'
later='ids.count("teatro_hump") && !p.key.starts_with("teatro_")'
eastline='  eastspeed::append(map,p.out,[&](Vec3 q,float margin) { return p.clear(q,margin); });'
meshline='      Mesh m = makeTemplate(p.key); if (m.i.empty()) { ids[p.key] = UINT32_MAX; continue; }'
tintline='    in.tint = {a, a, a};'
mutant() { # name, anchor line, inserted line, expected failure
  local name=$1 anchor=$2 add=$3 want=$4 got
  ANCHOR=$anchor ADD=$add perl -0pe 's/\Q$ENV{ANCHOR}\E\n/$ENV{ANCHOR}\n$ENV{ADD}\n/ or die "anchor missing\n"' src/Signs.cpp >"$out/mut/Signs.cpp"
  "$CXX" -std=c++23 -O1 -Isrc -c "$out/mut/Signs.cpp" -o "$out/mut/Signs.o"
  "$CXX" $(ls "$out"/obj/*.o | grep -v '/Signs.cpp.o$') "$out/mut/Signs.o" -o "$out/mut/check"
  if got=$("$out/mut/check" 2>&1 >/dev/null); then echo "FAIL mutant $name passed"; exit 1; fi
  [[ $got == *"FAIL Teatro posts: $want"* ]] || { echo "FAIL mutant $name: $got"; exit 1; }
  echo "mutant $name caught: $want"
}
mutant later-placement-nudge "$eastline" "  if ($teatro) p.out.back().p.x+=.01f;" "unrelated placement changed"
mutant later-placement-swap "$eastline" "  if ($teatro) std::swap(p.out[p.out.size()-1],p.out[p.out.size()-2]);" "unrelated placement changed"
mutant later-placement-drop "$eastline" "  if ($teatro) p.out.pop_back();" "site size or placement count"
mutant later-template-vertex "$meshline" "      if ($later) m.v[0].p.y+=.001f;" "unrelated mesh changed"
mutant later-template-index "$meshline" "      if ($later) m.i[0]=m.i[1];" "unrelated mesh changed"
mutant later-instance-range "$tintline" "    if ($later) in.farD+=1;" "unrelated instance changed"
echo "all teatroproof mutants caught"
