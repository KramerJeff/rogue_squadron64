#!/bin/bash
# Check that source files still compile to their reference objects.
#
#   bash tools/check_all.sh                  every src/**/*.c
#   bash tools/check_all.sh src/main/a.c ... only these files
#
# Prints one FAIL line per file that does not give OBJECT MATCH, then a summary. Exit status 1 if any failed.
# The reference objects in build/ref come from the last `python3 tools/check_func.py --snapshot`, which must only
# be run right after a full build whose ROM hash matched.
cd "$(dirname "$0")/.." || exit 1
files=("$@")
[ ${#files[@]} -eq 0 ] && mapfile -t files < <(find src -name '*.c' | sort)
bad=0
for f in "${files[@]}"; do
  out=$(python3 tools/check_func.py "$f" 2>&1 | tail -2 | tr '\n' ' ')
  case "$out" in
    *"OBJECT MATCH"*) ;;
    *) bad=$((bad + 1)); echo "FAIL $f :: $out" ;;
  esac
done
echo "checked ${#files[@]} files, $bad failing"
[ "$bad" -eq 0 ]
