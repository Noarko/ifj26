# Testy sémantickej analýzy

Testy pripravené podľa Specifikace IFJ26 (sekcie 2, 3, 4 a 6) pre end-to-end
spúšťanie cez `tests/run_tests.sh semantic/`.

AI: testy napísané s Claude, prompt: "testy sémantických chýb IFJ26 – pre každý
chybový kód 3, 4, 5, 6, 7 niekoľko jednoznačných prípadov podľa špecifikácie
a správne programy na prekrývanie premenných, volanie pred definíciou,
vzájomnú rekurziu a implicitnú konverziu Int -> Double".

## Konvencia
- `ok_*` – správny program, prekladač vráti 0, výstup sa porovná s `.out`
- `errN_*` – program s chybou, prekladač musí vrátiť kód N (súbor `.rc`)

## Prehľad
| Súbor | Čo testuje | Kód | Zdroj (špecifikácia) |
|---|---|---|---|
| ok_shadowing | prekrytie premennej v podbloku | 0 | 2.2 |
| ok_forward_call | volanie funkcie pred jej definíciou | 0 | 2.3 |
| ok_mutual_recursion | vzájomná rekurzia | 0 | 2.3 |
| ok_int_to_double | implicitná konverzia Int -> Double | 0 | 1.3, 3 |
| ok_var_reassign | priradenie do var rovnakého typu | 0 | 2.2 |
| ok_same_names_in_functions | rovnaké mená premenných v rôznych funkciách | 0 | 2.2 |
| ok_val_in_loop | val v tele cyklu (nová v každej iterácii) | 0 | 2.5 |
| err3_undefined_variable | nedefinovaná premenná | 3 | 2.2, 6 |
| err3_undefined_function | nedefinovaná funkcia | 3 | 6 |
| err3_out_of_scope | premenná mimo svojho bloku | 3 | 2.2 |
| err3_use_before_definition | použitie pred definíciou | 3 | 2.2 |
| err3_missing_main | chýba funkcia @main | 3 | 2, 6 |
| err4_redefine_variable | dvakrát val v tom istom bloku | 4 | 2.2 |
| err4_redefine_function | dve funkcie s rovnakým menom | 4 | 2.3 |
| err4_multiple_main | dve funkcie @main | 4 | 2 |
| err5_wrong_arg_count | zlý počet argumentov | 5 | 2.3, 4 |
| err5_wrong_arg_type | zlý typ argumentu | 5 | 2.3, 4 |
| err5_builtin_wrong_type | zlý typ argumentu vstavanej funkcie | 5 | 4 |
| err5_main_with_params | @main s parametrom | 5 | 2 |
| err6_string_plus_int | String + Int | 6 | 3 |
| err6_assign_other_type | priradenie iného typu do var | 6 | 2.2 |
| err6_double_to_int | Double do premennej typu Int | 6 | 1.3 |
| err6_return_wrong_type | návratová hodnota nezodpovedá typu | 6 | 2.3 |
| err6_main_not_unit | @main nevracia Unit | 6 | 2 |
| err6_compare_int_string | porovnanie Int a String | 6 | 3 |
| err6_recursion_without_type | rekurzia bez uvedeného návratového typu | 6 | 2.3 |
| err7_assign_val | priradenie do val | 7 | 2.2 |
| err7_assign_param | priradenie do parametra | 7 | 2.3 |
