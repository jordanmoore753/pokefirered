#!/usr/bin/env bash
#
# Builds the game, then runs the battle AI regression tests against it.
# Run with --help for usage.

set -u
set -o pipefail

usage() {
    cat <<'USAGE'
Usage: tests/run_tests.sh [options] [FUNCTION [TEST NAME]]

  tests/run_tests.sh                         run everything
  tests/run_tests.sh Cmd_if_effect           run one function's tests
  tests/run_tests.sh Cmd_if_effect "jumps"   ...only those whose name contains "jumps"
  tests/run_tests.sh battle_ai_switch_items  run one folder

The game is rebuilt with make first, so edits to the source are always picked up.

Options:
  -l, --list       list the tests without running them
  -v, --verbose    also show each passing test (the default for a single function)
  -c, --coverage   show how much of each function under test was executed
      --no-color   plain output (also when NO_COLOR is set or output isn't a terminal)
      --color      force color
  -h, --help       show this help
USAGE
}

list= verbose= coverage= target= filter=
color=
if [ -t 1 ] && [ -z "${NO_COLOR:-}" ]; then color=1; fi

for arg in "$@"; do
    case $arg in
        -l|--list) list=1 ;;
        -v|--verbose) verbose=1 ;;
        -c|--coverage) coverage=1 ;;
        --color) color=1 ;;
        --no-color) color= ;;
        -h|--help) usage; exit 0 ;;
        -*) echo "Unknown option: $arg" >&2; usage >&2; exit 2 ;;
        *) if [ -z "$target" ]; then target=$arg
           elif [ -z "$filter" ]; then filter=$arg
           else usage >&2; exit 2; fi ;;
    esac
done

if [ -n "$color" ]; then
    red=$'\033[1;31m' green=$'\033[1;32m' yellow=$'\033[33m' cyan=$'\033[1;36m' dim=$'\033[2m' reset=$'\033[0m'
else
    red= green= yellow= cyan= dim= reset=
fi
die() { printf '%s\n' "${red}error:${reset} $*" >&2; exit 2; }

cd "$(dirname "$0")/.." || exit 2

SOURCES="battle_ai_switch_items battle_ai_script_commands"
OBJ_DIR=build/firered
ELF=pokefirered.elf
MAP=pokefirered.map
OUT=build/tests
AGBCC=tools/agbcc/bin/agbcc
JOBS=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)

# ---------- choose test files ----------

files=()
if [ -z "$target" ]; then
    files=(tests/*/test_*.c)
elif [ -d "tests/$target" ]; then
    files=("tests/$target"/test_*.c)
else
    name=$(basename "$target" .c)
    name=${name#test_}
    for f in tests/*/test_"$name".c; do [ -f "$f" ] && files+=("$f"); done
    if [ ${#files[@]} -eq 0 ]; then
        # Not a file name. It may be a helper that's tested along with its caller.
        while IFS= read -r f; do files+=("$f"); done < <(grep -lw -- "$name" tests/*/test_*.c 2>/dev/null)
        [ ${#files[@]} -eq 0 ] && die "no tests found for '$target'. Use --list to see them all."
    fi
    verbose=1
fi

# ---------- build the game ----------

[ -n "${DEVKITARM:-}" ] && [ -d "$DEVKITARM/bin" ] && PATH=$DEVKITARM/bin:$PATH
export PATH
command -v arm-none-eabi-as >/dev/null || die "arm-none-eabi-as not found. Install devkitARM as described in INSTALL.md."
[ -f "$AGBCC" ] || die "$AGBCC not found. Install agbcc as described in INSTALL.md."
"$AGBCC" -version </dev/null >/dev/null 2>&1
[ $? -eq 126 ] && die "$AGBCC was built for a different operating system. Rebuild agbcc on this one."

mkdir -p "$OUT/obj" || exit 2
printf '%s' "${dim}Building the game... ${reset}"
# The Makefile does this too, but make 3.81, which macOS comes with, carries on if
# it fails. The real error then drowns in others about missing tools.
# The tools find libpng through pkg-config. Not every pkg-config on a Mac looks
# where Homebrew puts it, so point the compiler there as well. Only for this step,
# as the game's compiler would use these variables too.
case "$(uname -s)-$(uname -m)" in
    Darwin-arm64) png=/opt/homebrew/opt/libpng ;;
    Darwin-*)     png=/usr/local/opt/libpng ;;
    *)            png= ;;
esac
tool_env=(env)
if [ -n "$png" ] && [ -f "$png/include/png.h" ]; then
    tool_env+=("CPATH=$png/include${CPATH:+:$CPATH}" "LIBRARY_PATH=$png/lib${LIBRARY_PATH:+:$LIBRARY_PATH}")
fi
if ! "${tool_env[@]}" make -f make_tools.mk -j"$JOBS" >"$OUT/make.log" 2>&1; then
    printf '%s\n\n' "${red}failed${reset}"
    grep -nE 'error|Error|undefined|not found' "$OUT/make.log" | head -20
    printf '\n%s\n' "The build tools in tools/ don't compile, so no tests were run. Full log: $OUT/make.log"
    if grep -qE "png\.h|-lpng|library '?png" "$OUT/make.log"; then
        printf '%s\n' "${yellow}The compiler can't find libpng${png:+ (looked in $png)}. On a Mac: brew install libpng. Otherwise, see INSTALL.md.${reset}"
    fi
    exit 2
fi
if ! make -j"$JOBS" "$ELF" MODERN=0 GAME_VERSION=FIRERED GAME_REVISION=0 >"$OUT/make.log" 2>&1; then
    printf '%s\n\n' "${red}failed${reset}"
    grep -nE 'error|Error|undefined|warning:' "$OUT/make.log" | head -20
    printf '\n%s\n' "The game doesn't build, so no tests were run. Full log: $OUT/make.log"
    exit 2
fi
printf '%s\n' "${dim}done${reset}"

# ---------- build the tests ----------

# Named per platform, as this folder may be shared between a Mac and a container.
EMULATOR=$OUT/emulator-$(uname -s)-$(uname -m)
if [ ! -x "$EMULATOR" ] || [ tests/harness/emulator.c -nt "$EMULATOR" ]; then
    ${HOSTCC:-cc} -O2 -std=c99 -o "$EMULATOR" tests/harness/emulator.c || die "couldn't build the test emulator"
fi

if command -v arm-none-eabi-cpp >/dev/null; then CPP=arm-none-eabi-cpp; else CPP="${CC:-cc} -E"; fi
export CPP OUT AGBCC EMULATOR ELF

# Same steps and flags as the C rule in the Makefile.
compile() {
    local src=$1 obj=$2
    $CPP -iquote include -iquote tests/harness -Wno-trigraphs \
        -DFIRERED -DREVISION=0 -DENGLISH -DMODERN=0 \
        -I tools/agbcc/include -I tools/agbcc -nostdinc -undef -std=gnu89 "$src" \
        | tools/preproc/preproc -i "$src" charmap.txt \
        | "$AGBCC" -mthumb-interwork -Wimplicit -Wparentheses -O2 -fhex-asm -o - - \
        | { cat; printf '.text\n\t.align\t2, 0\n'; } \
        | arm-none-eabi-as -mcpu=arm7tdmi -o "$obj" -
}
export -f compile

object_of() { # tests/dir/test_Name.c -> build/tests/obj/dir.test_Name.o
    local f=${1#tests/}
    printf '%s/obj/%s.o' "$OUT" "$(printf '%s' "${f%.c}" | tr / .)"
}
export -f object_of

# Always start clean, so that a stale result can never be mistaken for a new one.
rm -f "$OUT"/obj/*

compile_test() {
    local obj; obj=$(object_of "$1")
    compile "$1" "$obj" 2>"$obj.log" || rm -f "$obj"
}
export -f compile_test
compile tests/harness/test.c "$OUT/obj/harness.o" || die "couldn't compile tests/harness/test.c"
printf '%s\0' "${files[@]}" | xargs -0 -P "$JOBS" -I{} bash -c 'compile_test "$1"' _ {}

awk_args=(kind=map "$MAP")
for s in $SOURCES; do
    arm-none-eabi-objdump -t "$OBJ_DIR/src/$s.o" >"$OUT/obj/$s.symbols" || die "couldn't read $s.o"
    awk_args+=(kind=object object="src/$s.o" "$OUT/obj/$s.symbols")
done
find "$OUT/obj" -name '*.o' -print0 | xargs -0 arm-none-eabi-nm -u >"$OUT/obj/needed.txt"
arm-none-eabi-nm "$ELF" >"$OUT/obj/game.txt" || die "couldn't read $ELF"
awk -f tests/harness/link_symbols.awk kind=needed "$OUT/obj/needed.txt" "${awk_args[@]}" \
    kind=game "$OUT/obj/game.txt" >"$OUT/obj/symbols.s" || die "couldn't look up the game's symbols"
arm-none-eabi-as -mcpu=arm7tdmi -o "$OUT/obj/symbols.o" "$OUT/obj/symbols.s" || die "couldn't assemble $OUT/obj/symbols.s"

# ---------- run ----------

# Prints the results for one test file to <object>.txt
run_test() {
    local src=$1 obj base name
    obj=$(object_of "$src"); base=${obj%.o}
    name=$(basename "$src" .c); name=${name#test_}
    if [ ! -f "$obj" ]; then
        { printf '%s %s\n' "${red}FAIL${reset}" "$name"
          printf '        %s\n' "${red}the test file doesn't compile:${reset}"
          sed 's/^/        /' "$obj.log"; } >"$base.txt"
        echo "0 1" >"$base.result"; return
    fi
    if ! arm-none-eabi-ld -T tests/harness/test.ld -o "$base.elf" "$obj" \
            "$OUT/obj/harness.o" "$OUT/obj/symbols.o" 2>"$obj.log"; then
        { printf '%s %s\n' "${red}FAIL${reset}" "$name"
          printf '        %s\n' "${red}uses something the game no longer has:${reset}"
          grep -o 'undefined reference to.*' "$obj.log" | sort -u | sed 's/^/        /'; } >"$base.txt"
        echo "0 1" >"$base.result"; return
    fi
    "$EMULATOR" --name "$name" --result "$base.result" \
        ${filter:+--filter "$filter"} ${verbose:+--verbose} ${color:+--color} \
        ${coverage:+--coverage "$base.coverage"} ${list:+--list} \
        "$ELF" "$base.elf" >"$base.txt" 2>&1
    # The emulator itself failing (exit 2) must count as a failure.
    if [ $? -gt 1 ]; then
        { printf '%s %s\n' "${red}FAIL${reset}" "$name"; } | cat - "$base.txt" >"$base.tmp"
        mv "$base.tmp" "$base.txt"
        echo "0 1" >"$base.result"
    fi
}
export -f run_test
export filter verbose color coverage list red green yellow reset
printf '%s\0' "${files[@]}" | xargs -0 -P "$JOBS" -I{} bash -c 'run_test "$1"' _ {}

# ---------- report ----------

passed=0 failed=0 dir= failing=()
for f in "${files[@]}"; do
    obj=$(object_of "$f"); base=${obj%.o}
    name=$(basename "$f" .c); name=${name#test_}
    [ -s "$base.txt" ] || [ -f "$base.result" ] || die "no result for $f"
    d=$(basename "$(dirname "$f")")
    if [ "$d" != "$dir" ] && [ -s "$base.txt" ]; then
        printf '\n%s\n' "${cyan}$d${reset}"
        dir=$d
    fi
    if [ -n "$list" ]; then
        printf '%s\n' "$name"
        cat "$base.txt"
        continue
    fi
    sed 's/^/  /' "$base.txt"
    read -r p n <"$base.result"
    passed=$((passed + p)) failed=$((failed + n))
    [ "$n" -gt 0 ] && failing+=("$name")
done
[ -n "$list" ] && exit 0

if [ -n "$coverage" ]; then
    printf '\n%s\n' "${cyan}coverage${reset}"
    cat "$OUT"/obj/*.coverage | sort -u >"$OUT/obj/coverage.txt"
    for s in $SOURCES; do
        arm-none-eabi-objdump -d --disassemble-zeroes -j .text --no-show-raw-insn "$OBJ_DIR/src/$s.o" >"$OUT/obj/$s.dis"
        awk -v object="src/$s.o" -v red="$red" -v green="$green" -v reset="$reset" \
            -f tests/harness/coverage.awk kind=map "$MAP" kind=coverage "$OUT/obj/coverage.txt" kind=code "$OUT/obj/$s.dis"
    done
fi

echo
if [ $((passed + failed)) -eq 0 ]; then
    die "no test matched"
elif [ "$failed" -gt 0 ]; then
    printf '%s\n' "${red}$failed failed${reset}, ${green}$passed passed${reset}"
    for name in "${failing[@]}"; do printf '  %s\n' "${yellow}tests/run_tests.sh $name${reset}"; done
    exit 1
fi
if [ "$passed" -eq 1 ]; then summary="1 test passed"; else summary="All $passed tests passed"; fi
printf '%s\n' "${green}$summary${reset}"
