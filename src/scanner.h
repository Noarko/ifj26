/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: scanner.h
 * Popis: Lexikální analyzátor (konečný automat).
 * Autoři: Terézia Mizeráková (xmizert00), Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>

#include "token.h"

/** AI (Codex)*/
typedef struct ScannerInterpolation ScannerInterpolation;

/** Stav čtení jednoho vstupu a paměť sdílená po dobu platnosti tokenu. */
typedef struct {
  FILE *input; /**< Vypůjčený soubor. Scanner jej nezavírá. */
  char *text;  /**< Vlastní vyrovnávací paměť pro text tokenu. */
  size_t text_capacity;
  size_t text_length;
  int lookahead[2]; /**< Předem načtené znaky od aktuální pozice. */
  size_t lookahead_count;
  size_t line;
  size_t column;
  size_t parenthesis_depth; /**< Hloubka kulatých a hranatých závorek. */
  size_t comment_depth;
  size_t logical_indentation; /**< Odsazení aktuálního logického řádku. */
  bool at_line_start;
  bool line_break_pending; /**< Před dalším tokenem se vyskytl fyzický LF. */
  // AI (Codex)
  ScannerInterpolation
      *interpolation; /**< Nejvnitřnější otevřená interpolace. */
} Scanner;

/** Inicializuje nový nebo uvolněný scanner bez čtení ze vstupu. */
ErrorCode scanner_init(Scanner *scanner, FILE *input);

/** Vrátí aktuální nebo následující znak bez posunu. EOF je platná hodnota. */
ErrorCode scanner_peek(Scanner *scanner, size_t distance, int *out);

/** Spotřebuje znak a aktualizuje jeho pozici. Po dosažení EOF už ji nemění. */
ErrorCode scanner_take(Scanner *scanner, int *out);

/** Vyprázdní text lexému a ponechá přidělenou paměť. */
void scanner_text_clear(Scanner *scanner);

/** Připojí bajt a ukončovací nulu. Podle potřeby zvětší kapacitu paměti. */
ErrorCode scanner_text_append(Scanner *scanner, int ch);

/** Načte token pro TokenSource. Kontext musí ukazovat na Scanner. */
ErrorCode scanner_next(void *context, Token *out);

/** Uvolní paměť scanneru. Vstupní soubor zůstane otevřený. */
void scanner_destroy(Scanner *scanner);

#endif // SCANNER_H
