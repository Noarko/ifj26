/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: token.c
 * Popis: Sdílený kurzor nad zdrojem tokenů.
 * Autoři: Marek Drábek (xdrabem00)
 *
 * Kostra souboru vygenerována AI (Claude), prompt: "priprav kostru
 * repozitára pre projekt IFJ26 s modulmi podľa rozdelenia práce".
 */

#include "token.h"

#include <stdlib.h>
#include <string.h>

/** Posune proud právě o jeden token, případně použije token uložený při peek.
 */
ErrorCode token_stream_advance(TokenStream *stream) {
  if (stream == NULL || stream->next == NULL)
    return ERR_INTERNAL;
  if (stream->error != ERR_OK)
    return stream->error;
  if (stream->started && stream->current.kind == TOKEN_EOF)
    return ERR_OK;

  if (stream->has_lookahead) {
    // Následující token už jsme načetli při peek, scanner znovu nevoláme.
    free(stream->saved_text);
    stream->saved_text = NULL;
    stream->current = stream->lookahead;
    stream->has_lookahead = false;
    return ERR_OK;
  }

  Token token = {0};
  stream->error = stream->next(stream->context, &token);
  if (stream->error == ERR_OK) {
    stream->current = token;
    stream->started = true;
  }
  return stream->error;
}

/** Načte první token; při dalším použití už všichni pracují s current. */
ErrorCode token_stream_init(TokenStream *stream, TokenSource next,
                            void *context) {
  if (stream == NULL)
    return ERR_INTERNAL;
  *stream = (TokenStream){.next = next, .context = context};
  return token_stream_advance(stream);
}

ErrorCode token_stream_peek(TokenStream *stream, TokenKind *out) {
  if (stream == NULL || out == NULL || stream->next == NULL)
    return ERR_INTERNAL;
  if (stream->error != ERR_OK)
    return stream->error;
  if (!stream->started)
    return ERR_INTERNAL;

  // Za EOF nic dalšího není; opakovaným nahlížením nevoláme zdroj.
  if (stream->current.kind == TOKEN_EOF) {
    *out = TOKEN_EOF;
    return ERR_OK;
  }

  if (!stream->has_lookahead) {
    // Scanner může používat jediný buffer pro všechna jména a řetězce.
    // Než jej požádáme o další token, zachráníme proto text current.
    if (stream->current.text != NULL) {
      size_t size = strlen(stream->current.text) + 1;
      stream->saved_text = malloc(size);
      if (stream->saved_text == NULL) {
        stream->error = ERR_INTERNAL;
        return stream->error;
      }
      memcpy(stream->saved_text, stream->current.text, size);
      stream->current.text = stream->saved_text;
    }
    stream->error = stream->next(stream->context, &stream->lookahead);
    if (stream->error != ERR_OK)
      return stream->error;
    stream->has_lookahead = true;
  }
  *out = stream->lookahead.kind;
  return ERR_OK;
}

void token_stream_destroy(TokenStream *stream) {
  if (stream == NULL)
    return;
  free(stream->saved_text);
  *stream = (TokenStream){0};
}
