/*
 * Copyright © 2019 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */


#include "config.h"

#include "sitcssparserprivate.h"

#include "sitcssenums.h"
#include "sitcsserror.h"
#include "sitcsslocationprivate.h"

/* We cannot include sitdebug.h, so we must keep this in sync */
extern unsigned int sit_get_debug_flags (void);
#define DEBUG_CHECK_CSS ((sit_get_debug_flags () & SIT_CSS_PARSER_DEBUG_CSS) != 0)

static void clear_ref (SitCssVariableValueReference *ref);

#define SIT_ARRAY_NAME sit_css_parser_references
#define SIT_ARRAY_TYPE_NAME SitCssParserReferences
#define SIT_ARRAY_ELEMENT_TYPE SitCssVariableValueReference
#define SIT_ARRAY_BY_VALUE 1
#define SIT_ARRAY_NO_MEMSET 1
#define SIT_ARRAY_FREE_FUNC clear_ref
#include "sit/display/sitarrayimpl.c"

typedef struct _SitCssParserBlock SitCssParserBlock;

struct _SitCssParserBlock
{
  SitCssLocation start_location;
  SitCssTokenType end_token;
  SitCssTokenType inherited_end_token;
  SitCssTokenType alternative_token;
};

#define SIT_ARRAY_NAME sit_css_parser_blocks
#define SIT_ARRAY_TYPE_NAME SitCssParserBlocks
#define SIT_ARRAY_ELEMENT_TYPE SitCssParserBlock
#define SIT_ARRAY_PREALLOC 12
#define SIT_ARRAY_NO_MEMSET 1
#include "sit/display/sitarrayimpl.c"

static inline SitCssParserBlock *
sit_css_parser_blocks_get_last (SitCssParserBlocks *blocks)
{
  return sit_css_parser_blocks_index (blocks, sit_css_parser_blocks_get_size (blocks) - 1);
}

static inline void
sit_css_parser_blocks_drop_last (SitCssParserBlocks *blocks)
{
  sit_css_parser_blocks_set_size (blocks, sit_css_parser_blocks_get_size (blocks) - 1);
}

typedef struct _SitCssTokenizerData SitCssTokenizerData;

struct _SitCssTokenizerData
{
  SitCssTokenizer *tokenizer;
  char *var_name;
  SitCssVariableValue *variable;
};

static void
sit_css_tokenizer_data_clear (gpointer data)
{
  SitCssTokenizerData *td = data;

  sit_css_tokenizer_unref (td->tokenizer);
  if (td->var_name)
    g_free (td->var_name);
  if (td->variable)
    sit_css_variable_value_unref (td->variable);
}

#define SIT_ARRAY_NAME sit_css_tokenizers
#define SIT_ARRAY_TYPE_NAME SitCssTokenizers
#define SIT_ARRAY_ELEMENT_TYPE SitCssTokenizerData
#define SIT_ARRAY_FREE_FUNC sit_css_tokenizer_data_clear
#define SIT_ARRAY_BY_VALUE 1
#define SIT_ARRAY_PREALLOC 16
#define SIT_ARRAY_NO_MEMSET 1
#include "sit/display/sitarrayimpl.c"

static inline SitCssTokenizerData *
sit_css_tokenizers_get_last (SitCssTokenizers *tokenizers)
{
  return sit_css_tokenizers_index (tokenizers, sit_css_tokenizers_get_size (tokenizers) - 1);
}

static inline void
sit_css_tokenizers_drop_last (SitCssTokenizers *tokenizers)
{
  sit_css_tokenizers_set_size (tokenizers, sit_css_tokenizers_get_size (tokenizers) - 1);
}

struct _SitCssParser
{
  volatile int ref_count;

  SitCssTokenizers tokenizers;
  GFile *file;
  GFile *directory;
  SitCssParserErrorFunc error_func;
  gpointer user_data;
  GDestroyNotify user_destroy;

  SitCssParserBlocks blocks;
  SitCssLocation location;
  SitCssToken token;

  SitCssVariableValue **refs;
  gsize n_refs;
  gsize next_ref;
  gboolean var_fallback;
};

static inline SitCssTokenizer *
get_tokenizer (SitCssParser *self)
{
  return sit_css_tokenizers_get_last (&self->tokenizers)->tokenizer;
}

static SitCssParser *
sit_css_parser_new (SitCssTokenizer       *tokenizer,
                    SitCssVariableValue   *value,
                    GFile                 *file,
                    SitCssParserErrorFunc  error_func,
                    gpointer               user_data,
                    GDestroyNotify         user_destroy)
{
  SitCssParser *self;

  self = g_new0 (SitCssParser, 1);

  self->ref_count = 1;

  sit_css_tokenizers_init (&self->tokenizers);
  sit_css_tokenizers_append (&self->tokenizers,
                             &(SitCssTokenizerData) {
                               sit_css_tokenizer_ref (tokenizer),
                               NULL,
                               value ? sit_css_variable_value_ref (value) : NULL });

  if (file)
    self->file = g_object_ref (file);

  self->error_func = error_func;
  self->user_data = user_data;
  self->user_destroy = user_destroy;
  sit_css_parser_blocks_init (&self->blocks);

  return self;
}

SitCssParser *
sit_css_parser_new_for_file (GFile                 *file,
                             SitCssParserErrorFunc  error_func,
                             gpointer               user_data,
                             GDestroyNotify         user_destroy,
                             GError               **error)
{
  GBytes *bytes;
  SitCssParser *result;

  bytes = g_file_load_bytes (file, NULL, NULL, error);
  if (bytes == NULL)
    return NULL;

  result = sit_css_parser_new_for_bytes (bytes, file, error_func, user_data, user_destroy);

  g_bytes_unref (bytes);

  return result;
}

SitCssParser *
sit_css_parser_new_for_bytes (GBytes                *bytes,
                              GFile                 *file,
                              SitCssParserErrorFunc  error_func,
                              gpointer               user_data,
                              GDestroyNotify         user_destroy)
{
  SitCssTokenizer *tokenizer;
  SitCssParser *result;

  tokenizer = sit_css_tokenizer_new (bytes);
  result = sit_css_parser_new (tokenizer, NULL, file, error_func, user_data, user_destroy);
  sit_css_tokenizer_unref (tokenizer);

  return result;
}

SitCssParser *
sit_css_parser_new_for_token_stream (SitCssVariableValue    *value,
                                     GFile                  *file,
                                     SitCssVariableValue   **refs,
                                     gsize                   n_refs,
                                     SitCssParserErrorFunc   error_func,
                                     gpointer                user_data,
                                     GDestroyNotify          user_destroy)
{
  SitCssTokenizer *tokenizer;
  SitCssParser *result;

  tokenizer = sit_css_tokenizer_new_for_range (value->bytes, value->offset,
                                               value->end_offset - value->offset);
  result = sit_css_parser_new (tokenizer, value, file, error_func, user_data, user_destroy);
  sit_css_tokenizer_unref (tokenizer);

  result->refs = refs;
  result->n_refs = n_refs;
  result->next_ref = 0;

  return result;
}

static void
sit_css_parser_finalize (SitCssParser *self)
{
  if (self->user_destroy)
    self->user_destroy (self->user_data);

  sit_css_tokenizers_clear (&self->tokenizers);
  g_clear_object (&self->file);
  g_clear_object (&self->directory);
  if (sit_css_parser_blocks_get_size (&self->blocks) > 0)
    g_critical ("Finalizing CSS parser with %" G_GSIZE_FORMAT " remaining blocks", sit_css_parser_blocks_get_size (&self->blocks));
  sit_css_parser_blocks_clear (&self->blocks);

  g_free (self);
}

SitCssParser *
sit_css_parser_ref (SitCssParser *self)
{
  g_atomic_int_inc (&self->ref_count);

  return self;
}

void
sit_css_parser_unref (SitCssParser *self)
{
  if (g_atomic_int_dec_and_test (&self->ref_count))
    sit_css_parser_finalize (self);
}

/**
 * sit_css_parser_get_file:
 * @self: a `SitCssParser`
 *
 * Gets the file being parsed. If no file is associated with @self -
 * for example when raw data is parsed - %NULL is returned.
 *
 * Returns: (nullable) (transfer none): The file being parsed
 */
GFile *
sit_css_parser_get_file (SitCssParser *self)
{
  return self->file;
}

GBytes *
sit_css_parser_get_bytes (SitCssParser *self)
{
  return sit_css_tokenizer_get_bytes (sit_css_tokenizers_get (&self->tokenizers, 0)->tokenizer);
}

/**
 * sit_css_parser_resolve_url:
 * @self: a `SitCssParser`
 * @url: the URL to resolve
 *
 * Resolves a given URL against the parser's location.
 *
 * Returns: (nullable) (transfer full): a new `GFile` for the
 *   resolved URL
 */
GFile *
sit_css_parser_resolve_url (SitCssParser *self,
                            const char   *url)
{
  char *scheme;

  scheme = g_uri_parse_scheme (url);
  if (scheme != NULL)
    {
      GFile *file = g_file_new_for_uri (url);
      g_free (scheme);
      return file;
    }

  if (self->directory == NULL)
    {
      if (self->file)
        self->directory = g_file_get_parent (self->file);
      if (self->directory == NULL)
        return NULL;
    }

  return g_file_resolve_relative_path (self->directory, url);
}

/**
 * sit_css_parser_get_start_location:
 * @self: a `SitCssParser`
 *
 * Queries the location of the current token.
 *
 * This function will return the location of the start of the
 * current token. In the case a token has been consumed, but no
 * new token has been queried yet via sit_css_parser_peek_token()
 * or sit_css_parser_get_token(), the previous token's start
 * location will be returned.
 *
 * This function may return the same location as
 * sit_css_parser_get_end_location() - in particular at the
 * beginning and end of the document.
 *
 * Returns: the start location
 **/
const SitCssLocation *
sit_css_parser_get_start_location (SitCssParser *self)
{
  return &self->location;
}

/**
 * sit_css_parser_get_end_location:
 * @self: a `SitCssParser`
 * @out_location: (caller-allocates) Place to store the location
 *
 * Queries the location of the current token.
 *
 * This function will return the location of the end of the
 * current token. In the case a token has been consumed, but no
 * new token has been queried yet via sit_css_parser_peek_token()
 * or sit_css_parser_get_token(), the previous token's end location
 * will be returned.
 *
 * This function may return the same location as
 * sit_css_parser_get_start_location() - in particular at the
 * beginning and end of the document.
 *
 * Returns: the end location
 **/
const SitCssLocation *
sit_css_parser_get_end_location (SitCssParser *self)
{
  return sit_css_tokenizer_get_location (get_tokenizer (self));
}

/**
 * sit_css_parser_get_block_location:
 * @self: a `SitCssParser`
 *
 * Queries the start location of the token that started the current
 * block that is being parsed.
 *
 * If no block is currently parsed, the beginning of the document
 * is returned.
 *
 * Returns: The start location of the current block
 */
const SitCssLocation *
sit_css_parser_get_block_location (SitCssParser *self)
{
  const SitCssParserBlock *block;

  if (sit_css_parser_blocks_get_size (&self->blocks) == 0)
    {
      static const SitCssLocation start_of_document = { 0, };
      return &start_of_document;
    }

  block = sit_css_parser_blocks_get_last (&self->blocks);
  return &block->start_location;
}

static void
sit_css_parser_ensure_token (SitCssParser *self)
{
  GError *error = NULL;
  SitCssTokenizer *tokenizer;

  if (!sit_css_token_is (&self->token, SIT_CSS_TOKEN_EOF))
    return;

  tokenizer = get_tokenizer (self);
  self->location = *sit_css_tokenizer_get_location (tokenizer);
  if (!sit_css_tokenizer_read_token (tokenizer, &self->token, &error))
    {
      /* We ignore the error here, because the resulting token will
       * likely already trigger an error in the parsing code and
       * duplicate errors are rather useless.
       */
      g_clear_error (&error);
    }

  if (sit_css_tokenizers_get_size (&self->tokenizers) > 1 && sit_css_token_is (&self->token, SIT_CSS_TOKEN_EOF))
    {
      sit_css_tokenizers_drop_last (&self->tokenizers);
      sit_css_parser_ensure_token (self);
      return;
    }

  /* Resolve var(--name): skip it and insert the resolved reference instead */
  if (self->n_refs > 0 && sit_css_token_is_function (&self->token, "var") && self->var_fallback == 0)
    {
      SitCssVariableValue *ref;
      SitCssTokenizer *ref_tokenizer;

      sit_css_parser_start_block (self);

      g_assert (sit_css_parser_has_token (self, SIT_CSS_TOKEN_IDENT));

      char *var_name = sit_css_parser_consume_ident (self);
      g_assert (var_name[0] == '-' && var_name[1] == '-');

      /* If we encounter var() in a fallback when we can already resolve the
       * actual variable, skip it */
      self->var_fallback++;
      sit_css_parser_skip (self);
      sit_css_parser_end_block (self);
      self->var_fallback--;

      g_assert (self->next_ref < self->n_refs);

      ref = self->refs[self->next_ref++];
      ref_tokenizer = sit_css_tokenizer_new_for_range (ref->bytes, ref->offset,
                                                       ref->end_offset - ref->offset);
      sit_css_tokenizers_append (&self->tokenizers,
                                 &(SitCssTokenizerData) {
                                   ref_tokenizer,
                                   g_strdup (var_name),
                                   sit_css_variable_value_ref (ref)
                                 });

      sit_css_parser_ensure_token (self);
      g_free (var_name);
    }
}

const SitCssToken *
sit_css_parser_peek_token (SitCssParser *self)
{
  static const SitCssToken eof_token = { SIT_CSS_TOKEN_EOF, };

  sit_css_parser_ensure_token (self);

  if (sit_css_parser_blocks_get_size (&self->blocks) > 0)
    {
      const SitCssParserBlock *block = sit_css_parser_blocks_get_last (&self->blocks);
      if (sit_css_token_is (&self->token, block->end_token) ||
          sit_css_token_is (&self->token, block->inherited_end_token) ||
          sit_css_token_is (&self->token, block->alternative_token))
        return &eof_token;
    }

  return &self->token;
}

const SitCssToken *
sit_css_parser_get_token (SitCssParser *self)
{
  const SitCssToken *token;

  for (token = sit_css_parser_peek_token (self);
       sit_css_token_is (token, SIT_CSS_TOKEN_COMMENT) ||
       sit_css_token_is (token, SIT_CSS_TOKEN_WHITESPACE);
       token = sit_css_parser_peek_token (self))
    {
      sit_css_parser_consume_token (self);
    }

  return token;
}

void
sit_css_parser_consume_token (SitCssParser *self)
{
  sit_css_parser_ensure_token (self);

  /* unpreserved tokens MUST be consumed via start_block() */
  g_assert (sit_css_token_is_preserved (&self->token, NULL));

  /* Don't consume any tokens at the end of a block */
  if (!sit_css_token_is (sit_css_parser_peek_token (self), SIT_CSS_TOKEN_EOF))
    sit_css_token_clear (&self->token);
}

void
sit_css_parser_start_block (SitCssParser *self)
{
  SitCssParserBlock block;

  sit_css_parser_ensure_token (self);

  if (sit_css_token_is_preserved (&self->token, &block.end_token))
    {
      g_critical ("sit_css_parser_start_block() may only be called for non-preserved tokens");
      return;
    }

  block.inherited_end_token = SIT_CSS_TOKEN_EOF;
  block.alternative_token = SIT_CSS_TOKEN_EOF;
  block.start_location = self->location;
  sit_css_parser_blocks_append (&self->blocks, block);

  sit_css_token_clear (&self->token);
}

void
sit_css_parser_start_semicolon_block (SitCssParser    *self,
                                      SitCssTokenType  alternative_token)
{
  SitCssParserBlock block;

  block.end_token = SIT_CSS_TOKEN_SEMICOLON;
  if (sit_css_parser_blocks_get_size (&self->blocks) > 0)
    block.inherited_end_token = sit_css_parser_blocks_get_last (&self->blocks)->end_token;
  else
    block.inherited_end_token = SIT_CSS_TOKEN_EOF;
  block.alternative_token = alternative_token;
  block.start_location = self->location;
  sit_css_parser_blocks_append (&self->blocks, block);
}

void
sit_css_parser_end_block_prelude (SitCssParser *self)
{
  SitCssParserBlock *block;

  g_return_if_fail (sit_css_parser_blocks_get_size (&self->blocks) > 0);

  block = sit_css_parser_blocks_get_last (&self->blocks);

  if (block->alternative_token == SIT_CSS_TOKEN_EOF)
    return;

  sit_css_parser_skip_until (self, SIT_CSS_TOKEN_EOF);

  if (sit_css_token_is (&self->token, block->alternative_token))
    {
      if (sit_css_token_is_preserved (&self->token, &block->end_token))
        {
          g_critical ("alternative token is not preserved");
          return;
        }
      block->alternative_token = SIT_CSS_TOKEN_EOF;
      block->inherited_end_token = SIT_CSS_TOKEN_EOF;
      sit_css_token_clear (&self->token);
    }
}

void
sit_css_parser_end_block (SitCssParser *self)
{
  SitCssParserBlock *block;

  g_return_if_fail (sit_css_parser_blocks_get_size (&self->blocks) > 0);

  sit_css_parser_skip_until (self, SIT_CSS_TOKEN_EOF);

  block = sit_css_parser_blocks_get_last (&self->blocks);

  if (sit_css_token_is (&self->token, SIT_CSS_TOKEN_EOF))
    {
      sit_css_parser_warn (self,
                           SIT_CSS_PARSER_WARNING_SYNTAX,
                           sit_css_parser_get_block_location (self),
                           sit_css_parser_get_start_location (self),
                           "Unterminated block at end of document");
      sit_css_parser_blocks_drop_last (&self->blocks);
    }
  else if (sit_css_token_is (&self->token, block->inherited_end_token))
    {
      g_assert (block->end_token == SIT_CSS_TOKEN_SEMICOLON);
      sit_css_parser_warn (self,
                           SIT_CSS_PARSER_WARNING_SYNTAX,
                           sit_css_parser_get_block_location (self),
                           sit_css_parser_get_start_location (self),
                           "Expected ';' at end of block");
      sit_css_parser_blocks_drop_last (&self->blocks);
    }
  else
    {
      sit_css_parser_blocks_drop_last (&self->blocks);
      if (sit_css_token_is_preserved (&self->token, NULL))
        {
          sit_css_token_clear (&self->token);
        }
      else
        {
          sit_css_parser_start_block (self);
          sit_css_parser_end_block (self);
        }
    }
}

/*
 * sit_css_parser_skip:
 * @self: a `SitCssParser`
 *
 * Skips a component value.
 *
 * This means that if the token is a preserved token, only
 * this token will be skipped. If the token starts a block,
 * the whole block will be skipped.
 **/
void
sit_css_parser_skip (SitCssParser *self)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);
  if (sit_css_token_is_preserved (token, NULL))
    {
      sit_css_parser_consume_token (self);
    }
  else
    {
      sit_css_parser_start_block (self);
      sit_css_parser_end_block (self);
    }
}

/*
 * sit_css_parser_skip_until:
 * @self: a `SitCssParser`
 * @token_type: type of token to skip to
 *
 * Repeatedly skips a token until a certain type is reached.
 * After this called, sit_css_parser_get_token() will either
 * return a token of this type or the eof token.
 *
 * This function is useful for resyncing a parser after encountering
 * an error.
 *
 * If you want to skip until the end, use %SIT_TOKEN_TYPE_EOF
 * as the token type.
 **/
void
sit_css_parser_skip_until (SitCssParser    *self,
                           SitCssTokenType  token_type)
{
  const SitCssToken *token;

  for (token = sit_css_parser_get_token (self);
       !sit_css_token_is (token, token_type) &&
       !sit_css_token_is (token, SIT_CSS_TOKEN_EOF);
       token = sit_css_parser_get_token (self))
    {
      sit_css_parser_skip (self);
    }
}

void
sit_css_parser_skip_whitespace (SitCssParser *self)
{
  const SitCssToken *token;

  for (token = sit_css_parser_peek_token (self);
       sit_css_token_is (token, SIT_CSS_TOKEN_WHITESPACE);
       token = sit_css_parser_peek_token (self))
    {
      sit_css_parser_consume_token (self);
    }
}

void
sit_css_parser_emit_error (SitCssParser         *self,
                           const SitCssLocation *start,
                           const SitCssLocation *end,
                           const GError         *error)
{
  if (self->error_func)
    self->error_func (self, start, end, error, self->user_data);
}

void
sit_css_parser_error (SitCssParser         *self,
                      SitCssParserError     code,
                      const SitCssLocation *start,
                      const SitCssLocation *end,
                      const char           *format,
                      ...)
{
  va_list args;
  GError *error;

  va_start (args, format);
  error = g_error_new_valist (SIT_CSS_PARSER_ERROR,
                              code,
                              format, args);
  sit_css_parser_emit_error (self, start, end, error);
  g_error_free (error);
  va_end (args);
}

void
sit_css_parser_error_syntax (SitCssParser *self,
                             const char   *format,
                             ...)
{
  va_list args;
  GError *error;

  va_start (args, format);
  error = g_error_new_valist (SIT_CSS_PARSER_ERROR,
                              SIT_CSS_PARSER_ERROR_SYNTAX,
                              format, args);
  sit_css_parser_emit_error (self,
                             sit_css_parser_get_start_location (self),
                             sit_css_parser_get_end_location (self),
                             error);
  g_error_free (error);
  va_end (args);
}

void
sit_css_parser_error_value (SitCssParser *self,
                            const char   *format,
                            ...)
{
  va_list args;
  GError *error;

  va_start (args, format);
  error = g_error_new_valist (SIT_CSS_PARSER_ERROR,
                              SIT_CSS_PARSER_ERROR_UNKNOWN_VALUE,
                              format, args);
  sit_css_parser_emit_error (self,
                             sit_css_parser_get_start_location (self),
                             sit_css_parser_get_end_location (self),
                             error);
  g_error_free (error);
  va_end (args);
}

void
sit_css_parser_error_import (SitCssParser *self,
                             const char   *format,
                             ...)
{
  va_list args;
  GError *error;

  va_start (args, format);
  error = g_error_new_valist (SIT_CSS_PARSER_ERROR,
                              SIT_CSS_PARSER_ERROR_IMPORT,
                              format, args);
  sit_css_parser_emit_error (self,
                             sit_css_parser_get_start_location (self),
                             sit_css_parser_get_end_location (self),
                             error);
  g_error_free (error);
  va_end (args);
}

void
sit_css_parser_warn (SitCssParser         *self,
                     SitCssParserWarning   code,
                     const SitCssLocation *start,
                     const SitCssLocation *end,
                     const char           *format,
                     ...)
{
  va_list args;
  GError *error;

  va_start (args, format);
  error = g_error_new_valist (SIT_CSS_PARSER_WARNING,
                              code,
                              format, args);
  sit_css_parser_emit_error (self, start, end, error);
  g_error_free (error);
  va_end (args);
}

void
sit_css_parser_warn_syntax (SitCssParser *self,
                            const char   *format,
                            ...)
{
  va_list args;
  GError *error;

  va_start (args, format);
  error = g_error_new_valist (SIT_CSS_PARSER_WARNING,
                              SIT_CSS_PARSER_WARNING_SYNTAX,
                              format, args);
  sit_css_parser_emit_error (self,
                             sit_css_parser_get_start_location (self),
                             sit_css_parser_get_end_location (self),
                             error);
  g_error_free (error);
  va_end (args);
}

void
sit_css_parser_warn_deprecated (SitCssParser *self,
                                 const char   *format,
                                 ...)
{
  if (DEBUG_CHECK_CSS)
    {
      va_list args;
      GError *error;

      va_start (args, format);
      error = g_error_new_valist (SIT_CSS_PARSER_WARNING,
                                  SIT_CSS_PARSER_WARNING_DEPRECATED,
                                  format, args);
      sit_css_parser_emit_error (self,
                                 sit_css_parser_get_start_location (self),
                                 sit_css_parser_get_end_location (self),
                                 error);
      g_error_free (error);
      va_end (args);
    }
}

gboolean
sit_css_parser_consume_function (SitCssParser *self,
                                 guint         min_args,
                                 guint         max_args,
                                 guint (* parse_func) (SitCssParser *, guint, gpointer),
                                 gpointer      data)
{
  const SitCssToken *token;
  gboolean result = FALSE;
  char function_name[64];
  guint arg;

  token = sit_css_parser_get_token (self);
  g_return_val_if_fail (sit_css_token_is (token, SIT_CSS_TOKEN_FUNCTION), FALSE);

  g_strlcpy (function_name, sit_css_token_get_string (token), 64);
  sit_css_parser_start_block (self);

  arg = 0;
  while (TRUE)
    {
      token = sit_css_parser_get_token (self);
      if (!sit_css_token_is (token, SIT_CSS_TOKEN_EOF))
        {
          guint parse_args = parse_func (self, arg, data);
          if (parse_args == 0)
            break;
          arg += parse_args;
        }

      token = sit_css_parser_get_token (self);
      if (sit_css_token_is (token, SIT_CSS_TOKEN_EOF))
        {
          if (arg < min_args)
            {
              sit_css_parser_error_syntax (self, "%s() requires at least %u arguments", function_name, min_args);
              break;
            }
          else
            {
              result = TRUE;
              break;
            }
        }
      else if (sit_css_token_is (token, SIT_CSS_TOKEN_COMMA))
        {
          if (arg >= max_args)
            {
              sit_css_parser_error_syntax (self, "Expected ')' at end of %s()", function_name);
              break;
            }

          sit_css_parser_consume_token (self);
          continue;
        }
      else
        {
          sit_css_parser_error_syntax (self, "Unexpected data at end of %s() argument", function_name);
          break;
        }

    }

  sit_css_parser_end_block (self);

  return result;
}

/**
 * sit_css_parser_has_token:
 * @self: a `SitCssParser`
 * @token_type: type of the token to check
 *
 * Checks if the next token is of @token_type.
 *
 * Returns: %TRUE if the next token is of @token_type
 **/
gboolean
sit_css_parser_has_token (SitCssParser    *self,
                          SitCssTokenType  token_type)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  return sit_css_token_is (token, token_type);
}

/**
 * sit_css_parser_has_ident:
 * @self: a `SitCssParser`
 * @ident: name of identifier
 *
 * Checks if the next token is an identifier with the given @name.
 *
 * Returns: %TRUE if the next token is an identifier with the given @name
 **/
gboolean
sit_css_parser_has_ident (SitCssParser *self,
                          const char   *ident)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  return sit_css_token_is (token, SIT_CSS_TOKEN_IDENT) &&
         g_ascii_strcasecmp (sit_css_token_get_string (token), ident) == 0;
}

gboolean
sit_css_parser_has_integer (SitCssParser *self)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  return sit_css_token_is (token, SIT_CSS_TOKEN_SIGNED_INTEGER) ||
         sit_css_token_is (token, SIT_CSS_TOKEN_SIGNLESS_INTEGER);
}

gboolean
sit_css_parser_has_percentage (SitCssParser *self)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  return sit_css_token_is (token, SIT_CSS_TOKEN_PERCENTAGE);
}

/**
 * sit_css_parser_has_function:
 * @self: a `SitCssParser`
 * @name: name of function
 *
 * Checks if the next token is a function with the given @name.
 *
 * Returns: %TRUE if the next token is a function with the given @name
 */
gboolean
sit_css_parser_has_function (SitCssParser *self,
                             const char   *name)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  return sit_css_token_is (token, SIT_CSS_TOKEN_FUNCTION) &&
         g_ascii_strcasecmp (sit_css_token_get_string (token), name) == 0;
}

/**
 * sit_css_parser_try_delim:
 * @self: a `SitCssParser`
 * @codepoint: unicode character codepoint to check
 *
 * Checks if the current token is a delimiter matching the given
 * @codepoint. If that is the case, the token is consumed and
 * %TRUE is returned.
 *
 * Keep in mind that not every unicode codepoint can be a delim
 * token.
 *
 * Returns: %TRUE if the token matched and was consumed.
 **/
gboolean
sit_css_parser_try_delim (SitCssParser *self,
                          gunichar      codepoint)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  if (!sit_css_token_is (token, SIT_CSS_TOKEN_DELIM) ||
      codepoint != token->delim.delim)
    return FALSE;

  sit_css_parser_consume_token (self);
  return TRUE;
}

/**
 * sit_css_parser_try_ident:
 * @self: a `SitCssParser`
 * @ident: identifier to check for
 *
 * Checks if the current token is an identifier matching the given
 * @ident string. If that is the case, the token is consumed
 * and %TRUE is returned.
 *
 * Returns: %TRUE if the token matched and was consumed.
 **/
gboolean
sit_css_parser_try_ident (SitCssParser *self,
                          const char   *ident)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  if (!sit_css_token_is (token, SIT_CSS_TOKEN_IDENT) ||
      g_ascii_strcasecmp (sit_css_token_get_string (token), ident) != 0)
    return FALSE;

  sit_css_parser_consume_token (self);
  return TRUE;
}

/**
 * sit_css_parser_try_at_keyword:
 * @self: a `SitCssParser`
 * @keyword: name of keyword to check for
 *
 * Checks if the current token is an at-keyword token with the
 * given @keyword. If that is the case, the token is consumed
 * and %TRUE is returned.
 *
 * Returns: %TRUE if the token matched and was consumed.
 **/
gboolean
sit_css_parser_try_at_keyword (SitCssParser *self,
                               const char   *keyword)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  if (!sit_css_token_is (token, SIT_CSS_TOKEN_AT_KEYWORD) ||
      g_ascii_strcasecmp (sit_css_token_get_string (token), keyword) != 0)
    return FALSE;

  sit_css_parser_consume_token (self);
  return TRUE;
}

/**
 * sit_css_parser_try_token:
 * @self: a `SitCssParser`
 * @token_type: type of token to try
 *
 * Consumes the next token if it matches the given @token_type.
 *
 * This function can be used in loops like this:
 * do {
 *   ... parse one element ...
 * } while (sit_css_parser_try_token (parser, SIT_CSS_TOKEN_COMMA);
 *
 * Returns: %TRUE if a token was consumed
 **/
gboolean
sit_css_parser_try_token (SitCssParser    *self,
                          SitCssTokenType  token_type)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);

  if (!sit_css_token_is (token, token_type))
    return FALSE;

  sit_css_parser_consume_token (self);
  return TRUE;
}

/**
 * sit_css_parser_consume_ident:
 * @self: a `SitCssParser`
 *
 * If the current token is an identifier, consumes it and returns
 * its name.
 *
 * If the current token is not an identifier, an error is emitted
 * and %NULL is returned.
 *
 * Returns: (transfer full): the name of the consumed identifier
 */
char *
sit_css_parser_consume_ident (SitCssParser *self)
{
  const SitCssToken *token;
  char *ident;

  token = sit_css_parser_get_token (self);

  if (!sit_css_token_is (token, SIT_CSS_TOKEN_IDENT))
    {
      sit_css_parser_error_syntax (self, "Expected an identifier");
      return NULL;
    }

  ident = g_strdup (sit_css_token_get_string (token));
  sit_css_parser_consume_token (self);

  return ident;
}

/**
 * sit_css_parser_consume_string:
 * @self: a `SitCssParser`
 *
 * If the current token is a string, consumes it and return the string.
 *
 * If the current token is not a string, an error is emitted
 * and %NULL is returned.
 *
 * Returns: (transfer full): the name of the consumed string
 **/
char *
sit_css_parser_consume_string (SitCssParser *self)
{
  const SitCssToken *token;
  char *ident;

  token = sit_css_parser_get_token (self);

  if (!sit_css_token_is (token, SIT_CSS_TOKEN_STRING))
    {
      sit_css_parser_error_syntax (self, "Expected a string");
      return NULL;
    }

  ident = g_strdup (sit_css_token_get_string (token));
  sit_css_parser_consume_token (self);

  return ident;
}

static guint
sit_css_parser_parse_url_arg (SitCssParser *parser,
                              guint         arg,
                              gpointer      data)
{
  char **out_url = data;

  *out_url = sit_css_parser_consume_string (parser);
  if (*out_url == NULL)
    return 0;

  return 1;
}

gboolean
sit_css_parser_has_url (SitCssParser *self)
{
  return sit_css_parser_has_token (self, SIT_CSS_TOKEN_URL)
      || sit_css_parser_has_token (self, SIT_CSS_TOKEN_BAD_URL)
      || sit_css_parser_has_function (self, "url");
}

/**
 * sit_css_parser_consume_url:
 * @self: a `SitCssParser`
 *
 * If the parser matches the `<url>` token from the [CSS
 * specification](https://drafts.csswg.org/css-values-4/#url-value),
 * consumes it, resolves the URL and returns the resulting `GFile`.
 * On failure, an error is emitted and %NULL is returned.
 *
 * Returns: (nullable) (transfer full): the resulting URL
 **/
char *
sit_css_parser_consume_url (SitCssParser *self)
{
  const SitCssToken *token;
  char *url;

  token = sit_css_parser_get_token (self);

  if (sit_css_token_is (token, SIT_CSS_TOKEN_URL))
    {
      url = g_strdup (sit_css_token_get_string (token));
      sit_css_parser_consume_token (self);
    }
  else if (sit_css_token_is_function (token, "url"))
    {
      if (!sit_css_parser_consume_function (self, 1, 1, sit_css_parser_parse_url_arg, &url))
        return NULL;
    }
  else
    {
      sit_css_parser_error_syntax (self, "Expected a URL");
      return NULL;
    }

  return url;
}

gboolean
sit_css_parser_has_number (SitCssParser *self)
{
  return sit_css_parser_has_token (self, SIT_CSS_TOKEN_SIGNED_NUMBER)
      || sit_css_parser_has_token (self, SIT_CSS_TOKEN_SIGNLESS_NUMBER)
      || sit_css_parser_has_token (self, SIT_CSS_TOKEN_SIGNED_INTEGER)
      || sit_css_parser_has_token (self, SIT_CSS_TOKEN_SIGNLESS_INTEGER);
}

gboolean
sit_css_parser_consume_number (SitCssParser *self,
                               double       *number)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);
  if (sit_css_token_is (token, SIT_CSS_TOKEN_SIGNED_NUMBER) ||
      sit_css_token_is (token, SIT_CSS_TOKEN_SIGNLESS_NUMBER) ||
      sit_css_token_is (token, SIT_CSS_TOKEN_SIGNED_INTEGER) ||
      sit_css_token_is (token, SIT_CSS_TOKEN_SIGNLESS_INTEGER))
    {
      *number = token->number.number;
      sit_css_parser_consume_token (self);
      return TRUE;
    }

  sit_css_parser_error_syntax (self, "Expected a number");
  /* FIXME: Implement calc() */
  return FALSE;
}

gboolean
sit_css_parser_consume_integer (SitCssParser *self,
                                int          *number)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);
  if (sit_css_token_is (token, SIT_CSS_TOKEN_SIGNED_INTEGER) ||
      sit_css_token_is (token, SIT_CSS_TOKEN_SIGNLESS_INTEGER))
    {
      *number = token->number.number;
      sit_css_parser_consume_token (self);
      return TRUE;
    }

  sit_css_parser_error_syntax (self, "Expected an integer");
  /* FIXME: Implement calc() */
  return FALSE;
}

gboolean
sit_css_parser_consume_percentage (SitCssParser *self,
                                   double       *number)
{
  const SitCssToken *token;

  token = sit_css_parser_get_token (self);
  if (sit_css_token_is (token, SIT_CSS_TOKEN_PERCENTAGE))
    {
      *number = token->number.number;
      sit_css_parser_consume_token (self);
      return TRUE;
    }

  sit_css_parser_error_syntax (self, "Expected a percentage");
  /* FIXME: Implement calc() */
  return FALSE;
}

gboolean
sit_css_parser_consume_number_or_percentage (SitCssParser *parser,
                                             double        min,
                                             double        max,
                                             double       *value)
{
  double number = 0;

  if (sit_css_parser_has_percentage (parser))
    {
      if (sit_css_parser_consume_percentage (parser, &number))
        {
          *value = min + (number / 100.0) * (max - min);
          return TRUE;
        }
    }
  else if (sit_css_parser_has_number (parser))
    {
      if (sit_css_parser_consume_number (parser, &number))
        {
          *value = number;
          return TRUE;
        }
    }

  sit_css_parser_error_syntax (parser, "Expected a number or percentage");
  return FALSE;
}

gsize
sit_css_parser_consume_any (SitCssParser            *parser,
                            const SitCssParseOption *options,
                            gsize                    n_options,
                            gpointer                 user_data)
{
  gsize result;
  gsize i;

  g_return_val_if_fail (parser != NULL, 0);
  g_return_val_if_fail (options != NULL, 0);
  g_return_val_if_fail (n_options < sizeof (gsize) * 8 - 1, 0);

  result = 0;
  while (result != (1u << n_options) - 1u)
    {
      for (i = 0; i < n_options; i++)
        {
          if (result & (1 << i))
            continue;
          if (options[i].can_parse && !options[i].can_parse (parser, options[i].data, user_data))
            continue;
          if (!options[i].parse (parser, options[i].data, user_data))
            return 0;
          result |= 1 << i;
          break;
        }
      if (i == n_options)
        break;
    }

  if (result == 0)
    {
      sit_css_parser_error_syntax (parser, "No valid value given");
      return result;
    }

  return result;
}

gboolean
sit_css_parser_has_references (SitCssParser *self)
{
  SitCssTokenizer *tokenizer = get_tokenizer (self);
  gboolean ret = FALSE;
  int inner_blocks = 0, i;

  /* We don't want sit_css_parser_ensure_token to expand references on us here */
  g_assert (self->n_refs == 0);

  sit_css_tokenizer_save (tokenizer);

  do {
      const SitCssToken *token;

      token = sit_css_parser_get_token (self);

      if (inner_blocks == 0)
        {
          if (sit_css_token_is (token, SIT_CSS_TOKEN_EOF))
            break;

          if (sit_css_token_is (token, SIT_CSS_TOKEN_CLOSE_PARENS) ||
              sit_css_token_is (token, SIT_CSS_TOKEN_CLOSE_SQUARE))
            {
              goto done;
            }
        }

      if (sit_css_token_is_preserved (token, NULL))
        {
          if (inner_blocks > 0 && sit_css_token_is (token, SIT_CSS_TOKEN_EOF))
            {
              sit_css_parser_end_block (self);
              inner_blocks--;
            }
          else
            {
              sit_css_parser_consume_token (self);
            }
        }
      else
        {
          gboolean is_var = sit_css_token_is_function (token, "var");

          inner_blocks++;
          sit_css_parser_start_block (self);

          if (is_var)
            {
              token = sit_css_parser_get_token (self);

              if (sit_css_token_is (token, SIT_CSS_TOKEN_IDENT))
                {
                  const char *var_name = sit_css_token_get_string (token);

                  if (strlen (var_name) < 3 || var_name[0] != '-' || var_name[1] != '-')
                    goto done;

                  sit_css_parser_consume_token (self);

                  if (!sit_css_parser_has_token (self, SIT_CSS_TOKEN_EOF) &&
                      !sit_css_parser_has_token (self, SIT_CSS_TOKEN_COMMA))
                    goto done;

                  ret = TRUE;
                  /* We got our answer. Now get it out as fast as possible! */
                  goto done;
                }
            }
        }
    }
  while (!sit_css_parser_has_token (self, SIT_CSS_TOKEN_SEMICOLON) &&
         !sit_css_parser_has_token (self, SIT_CSS_TOKEN_CLOSE_CURLY));

done:
  for (i = 0; i < inner_blocks; i++)
    sit_css_parser_end_block (self);

  g_assert (tokenizer == get_tokenizer (self));

  sit_css_tokenizer_restore (tokenizer);
  self->location = *sit_css_tokenizer_get_location (tokenizer);
  sit_css_tokenizer_read_token (tokenizer, &self->token, NULL);

  return ret;
}

static void
clear_ref (SitCssVariableValueReference *ref)
{
  g_free (ref->name);
  if (ref->fallback)
    sit_css_variable_value_unref (ref->fallback);
}

#define SIT_ARRAY_NAME sit_css_parser_references
#define SIT_ARRAY_TYPE_NAME SitCssParserReferences
#define SIT_ARRAY_ELEMENT_TYPE SitCssVariableValueReference

SitCssVariableValue *
sit_css_parser_parse_value_into_token_stream (SitCssParser *self)
{
  GBytes *bytes = sit_css_tokenizer_get_bytes (get_tokenizer (self));
  const SitCssToken *token;
  gsize offset;
  gsize length = 0;
  SitCssParserReferences refs;
  int inner_blocks = 0, i;
  gboolean is_initial = FALSE;

  for (token = sit_css_parser_peek_token (self);
       sit_css_token_is (token, SIT_CSS_TOKEN_WHITESPACE);
       token = sit_css_parser_peek_token (self))
    {
      sit_css_parser_consume_token (self);
    }

  sit_css_parser_references_init (&refs);

  offset = self->location.bytes;

  do {
      token = sit_css_parser_get_token (self);

      if (length == 0 && sit_css_token_is_ident (token, "initial"))
        is_initial = TRUE;

      if (sit_css_token_is (token, SIT_CSS_TOKEN_BAD_STRING) ||
          sit_css_token_is (token, SIT_CSS_TOKEN_BAD_URL))
        {
          sit_css_parser_error_syntax (self, "Invalid property value");
          goto error;
        }

      if (inner_blocks == 0)
        {
          if (sit_css_token_is (token, SIT_CSS_TOKEN_EOF))
            break;

          if (sit_css_token_is (token, SIT_CSS_TOKEN_CLOSE_PARENS) ||
              sit_css_token_is (token, SIT_CSS_TOKEN_CLOSE_SQUARE))
            {
              sit_css_parser_error_syntax (self, "Invalid property value");
              goto error;
            }
        }

      if (sit_css_token_is_preserved (token, NULL))
        {
          if (inner_blocks > 0 && sit_css_token_is (token, SIT_CSS_TOKEN_EOF))
            {
              length++;
              sit_css_parser_end_block (self);

              inner_blocks--;
            }
          else
            {
              length++;
              sit_css_parser_consume_token (self);
            }
        }
      else
        {
          gboolean is_var = sit_css_token_is_function (token, "var");

          length++;
          inner_blocks++;

          sit_css_parser_start_block (self);

          if (is_var)
            {
              token = sit_css_parser_get_token (self);

              if (sit_css_token_is (token, SIT_CSS_TOKEN_IDENT))
                {
                  SitCssVariableValueReference ref;
                  char *var_name = g_strdup (sit_css_token_get_string (token));

                  if (strlen (var_name) < 3 || var_name[0] != '-' || var_name[1] != '-')
                    {
                      sit_css_parser_error_syntax (self, "Invalid variable name: %s", var_name);
                      g_free (var_name);
                      goto error;
                    }

                  length++;
                  sit_css_parser_consume_token (self);

                  if (!sit_css_parser_has_token (self, SIT_CSS_TOKEN_EOF) &&
                      !sit_css_parser_has_token (self, SIT_CSS_TOKEN_COMMA))
                    {
                      sit_css_parser_error_syntax (self, "Invalid property value");
                      g_free (var_name);
                      goto error;
                    }

                  ref.name = var_name;

                  if (sit_css_parser_has_token (self, SIT_CSS_TOKEN_EOF))
                    {
                      ref.length = 3;
                      ref.fallback = NULL;
                    }
                  else
                    {
                      length++;
                      sit_css_parser_consume_token (self);

                      ref.fallback = sit_css_parser_parse_value_into_token_stream (self);

                      if (ref.fallback == NULL)
                        {
                          sit_css_parser_error_value (self, "Invalid fallback for: %s", var_name);
                          g_free (var_name);
                          goto error;
                        }

                      ref.length = 4 + ref.fallback->length;
                      length += ref.fallback->length;
                    }

                  sit_css_parser_references_append (&refs, &ref);
                }
              else
                {
                  if (sit_css_token_is (token, SIT_CSS_TOKEN_EOF))
                    {
                      sit_css_parser_error_syntax (self, "Missing variable name");
                    }
                  else
                    {
                      char *s = sit_css_token_to_string (token);
                      sit_css_parser_error_syntax (self, "Expected a variable name, not %s", s);
                      g_free (s);
                    }
                  goto error;
                }
            }
        }
    }
  while (!sit_css_parser_has_token (self, SIT_CSS_TOKEN_SEMICOLON) &&
         !sit_css_parser_has_token (self, SIT_CSS_TOKEN_CLOSE_CURLY));

  if (inner_blocks > 0)
    {
      sit_css_parser_error_syntax (self, "Invalid property value");
      goto error;
    }

  if (is_initial && length == 1)
    {
      sit_css_parser_references_clear (&refs);

      return sit_css_variable_value_new_initial (bytes,
                                                 offset,
                                                 self->location.bytes);
    }
  else
    {
      SitCssVariableValueReference *out_refs;
      gsize n_refs;

      n_refs = sit_css_parser_references_get_size (&refs);
      out_refs = sit_css_parser_references_steal (&refs);

      return sit_css_variable_value_new (bytes,
                                         offset,
                                         self->location.bytes,
                                         length,
                                         out_refs,
                                         n_refs);
    }

error:
  for (i = 0; i < inner_blocks; i++)
    sit_css_parser_end_block (self);

  sit_css_parser_references_clear (&refs);

  return NULL;
}

void
sit_css_parser_get_expanding_variables (SitCssParser          *self,
                                        SitCssVariableValue ***variables,
                                        char                ***variable_names,
                                        gsize                 *n_variables)
{
  gsize len = sit_css_tokenizers_get_size (&self->tokenizers);
  SitCssVariableValue **vars = NULL;
  char **names = NULL;
  gsize n;

  if (variables)
    vars = g_new0 (SitCssVariableValue *, len + 1);
  if (variable_names)
    names = g_new0 (char *, len + 1);

  n = 0;
  for (gsize i = 0; i < sit_css_tokenizers_get_size (&self->tokenizers); i++)
    {
      SitCssTokenizerData *data = sit_css_tokenizers_index (&self->tokenizers, i);
      if (variables && data->variable)
        vars[n] = sit_css_variable_value_ref (data->variable);
      if (variable_names)
        names[n] = g_strdup (data->var_name);
      n++;
    }

  if (variables)
    *variables = vars;

  if (variable_names)
    *variable_names = names;

  if (n_variables)
    *n_variables = n;
}
