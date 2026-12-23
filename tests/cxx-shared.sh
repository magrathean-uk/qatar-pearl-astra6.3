#!/bin/bash
# Compiler front end for tests/run.sh. Most checks compile the same src/*.cpp files with the same flags, so this
# compiles each such file once per set of flags into a shared folder and hands out the object from there. The rest of
# the command (the test itself, the link) still goes to the real compiler, with its files in the same order.
# Usage: cxx-shared.sh <object folder> <real compiler> <compiler arguments>
#
# Only a plain command is touched: src files named from the repository root or by its full path, include folders of
# this repository, and the flags listed below. Anything else (a patched copy of src, a sanitizer, an unknown option, a
# response file) reaches the real compiler unchanged. So does a command whose shared compile fails, which keeps its
# messages and its exit code. The warnings of a shared compile are repeated for every check that uses it.
# The folder lasts for one run of the suite: do not edit src/ while it runs.
set -u
store=$1 real=$2
shift 2
root=${BASH_SOURCE[0]%/*}
[[ $root == /* ]] || root=$PWD/$root
root=${root%/tests}
plain() { exec "$real" "$@"; }

# True for a repository file or folder written as <root>/<path>, or as <path> from the root. A link or a copy is not.
inside() {
  local p=$1
  if [[ $p == /* ]]; then [[ $p == "$root"/* ]] || return 1; p=${p#"$root"/}
  else [[ $PWD == "$root" ]] || return 1; fi
  [[ $p != *..* && $p =~ $2 ]]
}

std= opt= warn= compile=0 out= language=0 shared=0 other=0
include=() define=() access=() rest=()
want=
for a in "$@"; do
  if [[ $want == o ]]; then out=$a want=; rest+=("$a"); continue; fi
  if [[ $want == x ]]; then want=; rest+=("$a"); continue; fi
  case $a in
    -o) [[ -z $out ]] || plain "$@"; want=o ;;
    -x) want=x language=1 other=1 ;;  # names the language of the files after it, which must not become objects
    -c) compile=1 ;;
    -std=*) [[ -z $std ]] || plain "$@"; std=$a ;;
    -O[0-3s]) [[ -z $opt ]] || plain "$@"; opt=$a ;;
    -Wall | -Wextra | -Werror) [[ " $warn " == *" $a "* ]] || warn="$warn $a" ;;
    -I?*) inside "${a#-I}" '^(src|tests|tools/[a-z]+)$' || plain "$@"; include+=("$a") ;;
    -D?*) define+=("$a") ;;
    -fno-access-control) access=("$a") ;;
    -l?* | *.o) ;;
    -) other=1 ;;
    -* | @*) plain "$@" ;;
    *.cpp)
      if inside "$a" '^src/[A-Za-z0-9]+\.cpp$'; then
        (( language )) && plain "$@"
        shared=$((shared + 1))
      else other=1; fi ;;
    *) plain "$@" ;;
  esac
  rest+=("$a")
done
(( shared )) && [[ -z $want && -n $out ]] || plain "$@"
if (( compile )) && (( shared != 1 || other )); then plain "$@"; fi
# The order of the warning flags does not matter to the compiler, so it does not make another set of flags.
flags=(${std:+"$std"} ${opt:+"$opt"})
for w in -Wall -Wextra -Werror; do [[ " $warn " != *" $w "* ]] || flags+=("$w"); done
flags+=(${access[@]+"${access[@]}"} ${include[@]+"${include[@]}"} ${define[@]+"${define[@]}"})

# Sets object to the shared object of one src file. The first process compiles it; others wait for the lock, which
# the system releases if its holder is stopped.
object=
share() {
  local key
  key=$(printf '%s\n' "$real" "$PWD" "$1" "${flags[@]}" | sha256sum) || return 1
  key=${1##*/}-${key%% *}
  object=$store/$key.o
  if [[ ! -e $object ]]; then
    {
      flock 9 || return 1
      if [[ ! -e $object ]]; then
        "$real" "${flags[@]}" -c "$1" -o "$store/$key.part" 2> "$store/$key.txt" < /dev/null 9>&- || return 1
        mv "$store/$key.part" "$object" || return 1
      fi
    } 9> "$store/$key.lock"
  fi
  [[ ! -s $store/$key.txt ]] || cat "$store/$key.txt" >&2
}

if (( compile )); then
  for a in "$@"; do
    if [[ $a == *.cpp && $a != "$out" ]]; then share "$a" || plain "$@"; fi
  done
  cp "$object" "$out" || plain "$@"
  exit 0
fi
link=() previous=
for a in "${rest[@]}"; do
  if [[ $previous != -o && $a == *.cpp ]] && inside "$a" '^src/[A-Za-z0-9]+\.cpp$'; then
    share "$a" || plain "$@"
    link+=("$object")
  elif (( other )); then link+=("$a")
  else
    # Nothing is left to compile, and some compilers warn about compile flags on a pure link.
    case $a in -std=* | -W* | -I* | -D* | -f*) ;; *) link+=("$a") ;; esac
  fi
  previous=$a
done
exec "$real" "${link[@]}"
