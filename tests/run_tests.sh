#!/usr/bin/env bash
# Projekt: Implementace překladače imperativního jazyka IFJ26
# End-to-end testy: přeloží každý tests/**/*.ifj, porovná návratový kód
# překladače a (při úspěchu) spustí ic26int a porovná stdout.
# Skript vygenerován AI (Claude), prompt: "napíš testovací skript pre IFJ26,
# ktorý porovná návratový kód prekladača a výstup interpretu cez diff".
# AI (Codex), prompt: "Umožni ověřit návratové kódy samostatně přes FRONTEND_ONLY."
#
# Konvence souborů (vedle sebe, stejné jméno):
#   name.ifj  zdrojový kód IFJ26 (povinné)
#   name.in   standardní vstup programu (nepovinné)
#   name.out  očekávaný stdout programu (nepovinné, jinak se nekontroluje)
#   name.rc   očekávaný návratový kód překladače (nepovinné, výchozí 0)
#   name.irc  očekávaný návratový kód interpretu (nepovinné, výchozí 0)
# Použití: tests/run_tests.sh [filtr]   např. tests/run_tests.sh errors/

set -u
ROOT=$(cd -- "$(dirname -- "$0")/.." && pwd)
COMPILER=${COMPILER:-$ROOT/ifj26}
INTERP=${IC26INT:-$ROOT/tools/ic26int-linux-x86_64}
FILTER=${1:-}
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT

pass=0; fail=0; failed=()
while IFS= read -r src; do
    rel=${src#"$ROOT/tests/"}; base=${src%.ifj}
    [[ -n $FILTER && $rel != *"$FILTER"* ]] && continue
    exp_rc=0; [[ -f $base.rc ]] && exp_rc=$(tr -d '[:space:]' < "$base.rc")
    exp_irc=0; [[ -f $base.irc ]] && exp_irc=$(tr -d '[:space:]' < "$base.irc")
    input=/dev/null; [[ -f $base.in ]] && input=$base.in

    "$COMPILER" < "$src" > "$TMP/code" 2> "$TMP/cerr"; rc=$?
    if [[ $rc != "$exp_rc" ]]; then
        fail=$((fail+1)); failed+=("$rel (překladač vrátil $rc, očekáváno $exp_rc)"); continue
    fi
    # AI (Codex): V režimu FRONTEND_ONLY se ověřuje jen návratový kód.
    if [[ $rc == 0 && ${FRONTEND_ONLY:-0} != 1 ]]; then
        "$INTERP" "$TMP/code" < "$input" > "$TMP/out" 2> "$TMP/ierr"; irc=$?
        if [[ $irc != "$exp_irc" ]]; then
            fail=$((fail+1)); failed+=("$rel (interpret vrátil $irc, očekáváno $exp_irc)"); continue
        fi
        if [[ -f $base.out ]] && ! diff -q "$base.out" "$TMP/out" > /dev/null; then
            fail=$((fail+1)); failed+=("$rel (rozdílný výstup)")
            diff "$base.out" "$TMP/out" | head -n 10 | sed 's/^/    /'
            continue
        fi
    fi
    pass=$((pass+1))
done < <(find "$ROOT/tests" -name '*.ifj' | sort)

for f in "${failed[@]+"${failed[@]}"}"; do echo "FAIL: $f"; done
echo "Prošlo: $pass, selhalo: $fail"
[[ $fail == 0 ]]
