#!/bin/sh
# Spustí prekladač na každom .ifj v tomto priečinku a porovná návratový kód s .rc.
# Použitie: tests/syntax/run.sh ./ifj26
# Testy vytvorené s pomocou AI (Claude), prompt: "daj mi testy na ktorych si to testoval".
COMPILER=${1:-./ifj26}
DIR=$(dirname "$0")
pass=0; fail=0
for f in "$DIR"/*.ifj; do
  expected=$(cat "${f%.ifj}.rc")
  "$COMPILER" < "$f" > /dev/null 2>&1
  got=$?
  if [ "$got" = "$expected" ]; then
    pass=$((pass + 1))
  else
    fail=$((fail + 1))
    echo "FAIL $(basename "$f"): ocakavane $expected, dostal $got"
  fi
done
echo "OK: $pass  FAIL: $fail"
[ "$fail" = 0 ]
