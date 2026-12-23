#!/bin/bash
# Check that source files still compile to their reference objects.
#
#   bash tools/check_all.sh                  every src/**/*.c
#   bash tools/check_all.sh src/main/a.c ... only these files
#   JOBS=4 bash tools/check_all.sh           number of checks run at once (default 10)
#
# Prints one FAIL line per file that does not give OBJECT MATCH, then a summary. Exit status 1 if any failed.
# The reference objects in build/ref come from the last `python3 tools/check_func.py --snapshot`, which must only
# be run right after a full build whose ROM hash matched.
cd "$(dirname "$0")/.." || exit 1
files=("$@")
[ ${#files[@]} -eq 0 ] && mapfile -t files < <(find src -name '*.c' | sort)
check_one() {
  out=$(python3 tools/check_func.py "$1" 2>&1 | tail -2 | tr '\n' ' ')
  case "$out" in
    *"OBJECT MATCH"*) ;;
    *) echo "FAIL $1 :: $out" ;;
  esac
}
export -f check_one
failures=$(printf '%s\0' "${files[@]}" | xargs -0 -P "${JOBS:-10}" -I{} bash -c 'check_one "$1"' _ {} | sort)
bad=0
[ -n "$failures" ] && { echo "$failures"; bad=$(echo "$failures" | wc -l); }
echo "checked ${#files[@]} files, $bad failing"
[ "$bad" -eq 0 ]
