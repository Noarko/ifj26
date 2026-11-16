/**
 * Projekt: Implementace překladače imperativního jazyka IFJ26
 * Soubor: token.c
 * Popis: Sdílený kurzor nad zdrojem tokenů.
 * Autoři: TODO jméno (xlogin00)
 */

#include "token.h"

/** Advances only while the source has not reached EOF or returned an error. */
ErrorCode token_stream_advance(TokenStream *stream) {
  if (stream == NULL || stream->next == NULL)
    return ERR_INTERNAL;
  if (stream->error != ERR_OK)
    return stream->error;
  if (stream->started && stream->current.kind == TOKEN_EOF)
    return ERR_OK;

  Token token = {0};
  stream->error = stream->next(stream->context, &token);
  if (stream->error == ERR_OK) {
    stream->current = token;
    stream->started = true;
  }
  return stream->error;
}

/** Primes the cursor so consumers share one current token from the start. */
ErrorCode token_stream_init(TokenStream *stream, TokenSource next,
                            void *context) {
  if (stream == NULL)
    return ERR_INTERNAL;
  *stream = (TokenStream){.next = next, .context = context};
  return token_stream_advance(stream);
}
