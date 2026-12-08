/* GSK - The GIMP Toolkit
 * Copyright (C) 2011 Benjamin Otte <otte@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitcsstokenizerprivate.h"

#include "sitcssenums.h"
#include "sitcsserror.h"
#include "sitcsslocationprivate.h"

#include <math.h>
#include <string.h>

struct _SitCssTokenizer
{
  int                    ref_count;
  GBytes                *bytes;
  GString               *name_buffer;

  const char            *data;
  const char            *end;

  SitCssLocation         position;

  SitCssLocation         saved_position;
  const char            *saved_data;
};

void
sit_css_token_clear (SitCssToken *token)
{
  switch (token->type)
    {
    case SIT_CSS_TOKEN_STRING:
    case SIT_CSS_TOKEN_IDENT:
    case SIT_CSS_TOKEN_FUNCTION:
    case SIT_CSS_TOKEN_AT_KEYWORD:
    case SIT_CSS_TOKEN_HASH_UNRESTRICTED:
    case SIT_CSS_TOKEN_HASH_ID:
    case SIT_CSS_TOKEN_URL:
      if (token->string.len >= 16)
        g_free (token->string.u.string);
      break;

    case SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNED_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_DIMENSION:
    case SIT_CSS_TOKEN_EOF:
    case SIT_CSS_TOKEN_WHITESPACE:
    case SIT_CSS_TOKEN_OPEN_PARENS:
    case SIT_CSS_TOKEN_CLOSE_PARENS:
    case SIT_CSS_TOKEN_OPEN_SQUARE:
    case SIT_CSS_TOKEN_CLOSE_SQUARE:
    case SIT_CSS_TOKEN_OPEN_CURLY:
    case SIT_CSS_TOKEN_CLOSE_CURLY:
    case SIT_CSS_TOKEN_COMMA:
    case SIT_CSS_TOKEN_COLON:
    case SIT_CSS_TOKEN_SEMICOLON:
    case SIT_CSS_TOKEN_CDC:
    case SIT_CSS_TOKEN_CDO:
    case SIT_CSS_TOKEN_DELIM:
    case SIT_CSS_TOKEN_SIGNED_INTEGER:
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER:
    case SIT_CSS_TOKEN_SIGNED_NUMBER:
    case SIT_CSS_TOKEN_SIGNLESS_NUMBER:
    case SIT_CSS_TOKEN_PERCENTAGE:
    case SIT_CSS_TOKEN_INCLUDE_MATCH:
    case SIT_CSS_TOKEN_DASH_MATCH:
    case SIT_CSS_TOKEN_PREFIX_MATCH:
    case SIT_CSS_TOKEN_SUFFIX_MATCH:
    case SIT_CSS_TOKEN_SUBSTRING_MATCH:
    case SIT_CSS_TOKEN_COLUMN:
    case SIT_CSS_TOKEN_BAD_STRING:
    case SIT_CSS_TOKEN_BAD_URL:
    case SIT_CSS_TOKEN_COMMENT:
      break;

    default:
      g_assert_not_reached ();
    }

  token->type = SIT_CSS_TOKEN_EOF;
}

static void
sit_css_token_init (SitCssToken     *token,
                    SitCssTokenType  type)
{
  token->type = type;

  switch ((guint)type)
    {
    case SIT_CSS_TOKEN_EOF:
    case SIT_CSS_TOKEN_WHITESPACE:
    case SIT_CSS_TOKEN_OPEN_PARENS:
    case SIT_CSS_TOKEN_CLOSE_PARENS:
    case SIT_CSS_TOKEN_OPEN_SQUARE:
    case SIT_CSS_TOKEN_CLOSE_SQUARE:
    case SIT_CSS_TOKEN_OPEN_CURLY:
    case SIT_CSS_TOKEN_CLOSE_CURLY:
    case SIT_CSS_TOKEN_COMMA:
    case SIT_CSS_TOKEN_COLON:
    case SIT_CSS_TOKEN_SEMICOLON:
    case SIT_CSS_TOKEN_CDC:
    case SIT_CSS_TOKEN_CDO:
    case SIT_CSS_TOKEN_INCLUDE_MATCH:
    case SIT_CSS_TOKEN_DASH_MATCH:
    case SIT_CSS_TOKEN_PREFIX_MATCH:
    case SIT_CSS_TOKEN_SUFFIX_MATCH:
    case SIT_CSS_TOKEN_SUBSTRING_MATCH:
    case SIT_CSS_TOKEN_COLUMN:
    case SIT_CSS_TOKEN_BAD_STRING:
    case SIT_CSS_TOKEN_BAD_URL:
    case SIT_CSS_TOKEN_COMMENT:
      break;
    default:
      g_assert_not_reached ();
    }
}

static void
append_ident (GString    *string,
              const char *ident)
{
  /* XXX */
  g_string_append (string, ident);
}

static void
append_string (GString    *string,
               const char *s)
{
  g_string_append_c (string, '"');
  /* XXX */
  g_string_append (string, s);
  g_string_append_c (string, '"');
}

/*
 * sit_css_token_is_finite:
 * @token: a `SitCssToken`
 *
 * A token is considered finite when it would stay the same no matter
 * what bytes follow it in the data stream.
 *
 * An obvious example for this is the ';' token.
 *
 * Returns: %TRUE if the token is considered finite.
 **/
gboolean
sit_css_token_is_finite (const SitCssToken *token)
{
  switch (token->type)
    {
    case SIT_CSS_TOKEN_EOF:
    case SIT_CSS_TOKEN_STRING:
    case SIT_CSS_TOKEN_FUNCTION:
    case SIT_CSS_TOKEN_URL:
    case SIT_CSS_TOKEN_PERCENTAGE:
    case SIT_CSS_TOKEN_OPEN_PARENS:
    case SIT_CSS_TOKEN_CLOSE_PARENS:
    case SIT_CSS_TOKEN_OPEN_SQUARE:
    case SIT_CSS_TOKEN_CLOSE_SQUARE:
    case SIT_CSS_TOKEN_OPEN_CURLY:
    case SIT_CSS_TOKEN_CLOSE_CURLY:
    case SIT_CSS_TOKEN_COMMA:
    case SIT_CSS_TOKEN_COLON:
    case SIT_CSS_TOKEN_SEMICOLON:
    case SIT_CSS_TOKEN_CDC:
    case SIT_CSS_TOKEN_CDO:
    case SIT_CSS_TOKEN_INCLUDE_MATCH:
    case SIT_CSS_TOKEN_DASH_MATCH:
    case SIT_CSS_TOKEN_PREFIX_MATCH:
    case SIT_CSS_TOKEN_SUFFIX_MATCH:
    case SIT_CSS_TOKEN_SUBSTRING_MATCH:
    case SIT_CSS_TOKEN_COLUMN:
    case SIT_CSS_TOKEN_COMMENT:
      return TRUE;

    default:
      g_assert_not_reached ();
    case SIT_CSS_TOKEN_WHITESPACE:
    case SIT_CSS_TOKEN_IDENT:
    case SIT_CSS_TOKEN_AT_KEYWORD:
    case SIT_CSS_TOKEN_HASH_UNRESTRICTED:
    case SIT_CSS_TOKEN_HASH_ID:
    case SIT_CSS_TOKEN_DELIM:
    case SIT_CSS_TOKEN_SIGNED_INTEGER:
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER:
    case SIT_CSS_TOKEN_SIGNED_NUMBER:
    case SIT_CSS_TOKEN_SIGNLESS_NUMBER:
    case SIT_CSS_TOKEN_BAD_STRING:
    case SIT_CSS_TOKEN_BAD_URL:
    case SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNED_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_DIMENSION:
      return FALSE;
    }
}

/*
 * sit_css_token_is_preserved:
 * @token: a `SitCssToken`
 * @out_closing: (nullable): Type of the token that closes a block
 *   started with this token
 *
 * A token is considered preserved when it does not start a block.
 *
 * Tokens that start a block require different error recovery when parsing,
 * so CSS parsers want to look at this function
 *
 * Returns: %TRUE if the token is considered preserved.
 */
gboolean
sit_css_token_is_preserved (const SitCssToken *token,
                            SitCssTokenType   *out_closing)
{
  switch (token->type)
    {
    case SIT_CSS_TOKEN_FUNCTION:
    case SIT_CSS_TOKEN_OPEN_PARENS:
      if (out_closing)
        *out_closing = SIT_CSS_TOKEN_CLOSE_PARENS;
      return FALSE;

    case SIT_CSS_TOKEN_OPEN_SQUARE:
      if (out_closing)
        *out_closing = SIT_CSS_TOKEN_CLOSE_SQUARE;
      return FALSE;

    case SIT_CSS_TOKEN_OPEN_CURLY:
      if (out_closing)
        *out_closing = SIT_CSS_TOKEN_CLOSE_CURLY;
      return FALSE;

    default:
      g_assert_not_reached ();
    case SIT_CSS_TOKEN_EOF:
    case SIT_CSS_TOKEN_WHITESPACE:
    case SIT_CSS_TOKEN_STRING:
    case SIT_CSS_TOKEN_URL:
    case SIT_CSS_TOKEN_PERCENTAGE:
    case SIT_CSS_TOKEN_CLOSE_PARENS:
    case SIT_CSS_TOKEN_CLOSE_SQUARE:
    case SIT_CSS_TOKEN_CLOSE_CURLY:
    case SIT_CSS_TOKEN_COMMA:
    case SIT_CSS_TOKEN_COLON:
    case SIT_CSS_TOKEN_SEMICOLON:
    case SIT_CSS_TOKEN_CDC:
    case SIT_CSS_TOKEN_CDO:
    case SIT_CSS_TOKEN_INCLUDE_MATCH:
    case SIT_CSS_TOKEN_DASH_MATCH:
    case SIT_CSS_TOKEN_PREFIX_MATCH:
    case SIT_CSS_TOKEN_SUFFIX_MATCH:
    case SIT_CSS_TOKEN_SUBSTRING_MATCH:
    case SIT_CSS_TOKEN_COLUMN:
    case SIT_CSS_TOKEN_COMMENT:
    case SIT_CSS_TOKEN_IDENT:
    case SIT_CSS_TOKEN_AT_KEYWORD:
    case SIT_CSS_TOKEN_HASH_UNRESTRICTED:
    case SIT_CSS_TOKEN_HASH_ID:
    case SIT_CSS_TOKEN_DELIM:
    case SIT_CSS_TOKEN_SIGNED_INTEGER:
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER:
    case SIT_CSS_TOKEN_SIGNED_NUMBER:
    case SIT_CSS_TOKEN_SIGNLESS_NUMBER:
    case SIT_CSS_TOKEN_BAD_STRING:
    case SIT_CSS_TOKEN_BAD_URL:
    case SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNED_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_DIMENSION:
      if (out_closing)
        *out_closing = SIT_CSS_TOKEN_EOF;
      return TRUE;
    }
}

gboolean
sit_css_token_is_ident (const SitCssToken *token,
                        const char        *ident)
{
  return sit_css_token_is (token, SIT_CSS_TOKEN_IDENT)
      && (g_ascii_strcasecmp (sit_css_token_get_string (token), ident) == 0);
}

gboolean
sit_css_token_is_function (const SitCssToken *token,
                           const char        *ident)
{
  return sit_css_token_is (token, SIT_CSS_TOKEN_FUNCTION)
      && (g_ascii_strcasecmp (sit_css_token_get_string (token), ident) == 0);
}

gboolean
sit_css_token_is_delim (const SitCssToken *token,
                        gunichar           delim)
{
  return sit_css_token_is (token, SIT_CSS_TOKEN_DELIM)
      && token->delim.delim == delim;
}

void
sit_css_token_print (const SitCssToken *token,
                     GString           *string)
{
  char buf[G_ASCII_DTOSTR_BUF_SIZE];

  switch (token->type)
    {
    case SIT_CSS_TOKEN_STRING:
      append_string (string, sit_css_token_get_string (token));
      break;

    case SIT_CSS_TOKEN_IDENT:
      append_ident (string, sit_css_token_get_string (token));
      break;

    case SIT_CSS_TOKEN_URL:
      g_string_append (string, "url(");
      append_ident (string, sit_css_token_get_string (token));
      g_string_append (string, ")");
      break;

    case SIT_CSS_TOKEN_FUNCTION:
      append_ident (string, sit_css_token_get_string (token));
      g_string_append_c (string, '(');
      break;

    case SIT_CSS_TOKEN_AT_KEYWORD:
      g_string_append_c (string, '@');
      append_ident (string, sit_css_token_get_string (token));
      break;

    case SIT_CSS_TOKEN_HASH_UNRESTRICTED:
    case SIT_CSS_TOKEN_HASH_ID:
      g_string_append_c (string, '#');
      append_ident (string, sit_css_token_get_string (token));
      break;

    case SIT_CSS_TOKEN_DELIM:
      g_string_append_unichar (string, token->delim.delim);
      break;

    case SIT_CSS_TOKEN_SIGNED_INTEGER:
    case SIT_CSS_TOKEN_SIGNED_NUMBER:
      if (token->number.number >= 0)
        g_string_append_c (string, '+');
      G_GNUC_FALLTHROUGH;
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER:
    case SIT_CSS_TOKEN_SIGNLESS_NUMBER:
      g_ascii_dtostr (buf, G_ASCII_DTOSTR_BUF_SIZE, token->number.number);
      g_string_append (string, buf);
      break;

    case SIT_CSS_TOKEN_PERCENTAGE:
      g_ascii_dtostr (buf, G_ASCII_DTOSTR_BUF_SIZE, token->number.number);
      g_string_append (string, buf);
      g_string_append_c (string, '%');
      break;

    case SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNED_DIMENSION:
      if (token->dimension.value >= 0)
        g_string_append_c (string, '+');
      G_GNUC_FALLTHROUGH;
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_DIMENSION:
      g_ascii_dtostr (buf, G_ASCII_DTOSTR_BUF_SIZE, token->dimension.value);
      g_string_append (string, buf);
      append_ident (string, token->dimension.dimension);
      break;

    case SIT_CSS_TOKEN_EOF:
      break;

    case SIT_CSS_TOKEN_WHITESPACE:
      g_string_append (string, " ");
      break;

    case SIT_CSS_TOKEN_OPEN_PARENS:
      g_string_append (string, "(");
      break;

    case SIT_CSS_TOKEN_CLOSE_PARENS:
      g_string_append (string, ")");
      break;

    case SIT_CSS_TOKEN_OPEN_SQUARE:
      g_string_append (string, "[");
      break;

    case SIT_CSS_TOKEN_CLOSE_SQUARE:
      g_string_append (string, "]");
      break;

    case SIT_CSS_TOKEN_OPEN_CURLY:
      g_string_append (string, "{");
      break;

    case SIT_CSS_TOKEN_CLOSE_CURLY:
      g_string_append (string, "}");
      break;

    case SIT_CSS_TOKEN_COMMA:
      g_string_append (string, ",");
      break;

    case SIT_CSS_TOKEN_COLON:
      g_string_append (string, ":");
      break;

    case SIT_CSS_TOKEN_SEMICOLON:
      g_string_append (string, ";");
      break;

    case SIT_CSS_TOKEN_CDO:
      g_string_append (string, "<!--");
      break;

    case SIT_CSS_TOKEN_CDC:
      g_string_append (string, "-->");
      break;

    case SIT_CSS_TOKEN_INCLUDE_MATCH:
      g_string_append (string, "~=");
      break;

    case SIT_CSS_TOKEN_DASH_MATCH:
      g_string_append (string, "|=");
      break;

    case SIT_CSS_TOKEN_PREFIX_MATCH:
      g_string_append (string, "^=");
      break;

    case SIT_CSS_TOKEN_SUFFIX_MATCH:
      g_string_append (string, "$=");
      break;

    case SIT_CSS_TOKEN_SUBSTRING_MATCH:
      g_string_append (string, "*=");
      break;

    case SIT_CSS_TOKEN_COLUMN:
      g_string_append (string, "||");
      break;

    case SIT_CSS_TOKEN_BAD_STRING:
      g_string_append (string, "\"\n");
      break;

    case SIT_CSS_TOKEN_BAD_URL:
      g_string_append (string, "url(bad url)");
      break;

    case SIT_CSS_TOKEN_COMMENT:
      g_string_append (string, "/* comment */");
      break;

    default:
      g_assert_not_reached ();
      break;
    }
}

char *
sit_css_token_to_string (const SitCssToken *token)
{
  GString *string;

  string = g_string_new (NULL);
  sit_css_token_print (token, string);
  return g_string_free (string, FALSE);
}

static void
sit_css_token_init_string (SitCssToken     *token,
                           SitCssTokenType  type,
                           GString         *string)
{
  token->type = type;

  switch ((guint)type)
    {
    case SIT_CSS_TOKEN_STRING:
    case SIT_CSS_TOKEN_IDENT:
    case SIT_CSS_TOKEN_FUNCTION:
    case SIT_CSS_TOKEN_AT_KEYWORD:
    case SIT_CSS_TOKEN_HASH_UNRESTRICTED:
    case SIT_CSS_TOKEN_HASH_ID:
    case SIT_CSS_TOKEN_URL:
      token->string.len = string->len;
      if (string->len < 16)
        g_strlcpy (token->string.u.buf, string->str, 16);
      else
        token->string.u.string = g_strdup (string->str);
      break;
    default:
      g_assert_not_reached ();
    }
}

static void
sit_css_token_init_delim (SitCssToken *token,
                          gunichar     delim)
{
  token->type = SIT_CSS_TOKEN_DELIM;
  token->delim.delim = delim;
}

static void
sit_css_token_init_number (SitCssToken     *token,
                           SitCssTokenType  type,
                           double           value)
{
  token->type = type;

  switch ((guint)type)
    {
    case SIT_CSS_TOKEN_SIGNED_INTEGER:
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER:
    case SIT_CSS_TOKEN_SIGNED_NUMBER:
    case SIT_CSS_TOKEN_SIGNLESS_NUMBER:
    case SIT_CSS_TOKEN_PERCENTAGE:
      token->number.number = value;
      break;
    default:
      g_assert_not_reached ();
    }
}

static void
sit_css_token_init_dimension (SitCssToken     *token,
                              SitCssTokenType  type,
                              double           value,
                              GString         *string)
{
  token->type = type;

  switch ((guint)type)
    {
    case SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_INTEGER_DIMENSION:
    case SIT_CSS_TOKEN_SIGNED_DIMENSION:
    case SIT_CSS_TOKEN_SIGNLESS_DIMENSION:
      token->dimension.value = value;
      g_strlcpy (token->dimension.dimension, string->str, 8);
      break;
    default:
      g_assert_not_reached ();
    }
}

SitCssTokenizer *
sit_css_tokenizer_new (GBytes *bytes)
{
  return sit_css_tokenizer_new_for_range (bytes, 0, g_bytes_get_size (bytes));
}

SitCssTokenizer *
sit_css_tokenizer_new_for_range (GBytes *bytes,
                                 gsize   offset,
                                 gsize   length)
{
  SitCssTokenizer *tokenizer;

  tokenizer = g_new0 (SitCssTokenizer, 1);
  tokenizer->ref_count = 1;
  tokenizer->bytes = g_bytes_ref (bytes);
  tokenizer->name_buffer = g_string_new (NULL);

  tokenizer->data = g_bytes_get_region (bytes, 1, offset, length);
  tokenizer->end = tokenizer->data + length;

  sit_css_location_init (&tokenizer->position);

  return tokenizer;
}

SitCssTokenizer *
sit_css_tokenizer_ref (SitCssTokenizer *tokenizer)
{
  tokenizer->ref_count++;
  
  return tokenizer;
}

void
sit_css_tokenizer_unref (SitCssTokenizer *tokenizer)
{
  tokenizer->ref_count--;
  if (tokenizer->ref_count > 0)
    return;

  g_string_free (tokenizer->name_buffer, TRUE);
  g_bytes_unref (tokenizer->bytes);
  g_free (tokenizer);
}

GBytes *
sit_css_tokenizer_get_bytes (SitCssTokenizer *tokenizer)
{
  return tokenizer->bytes;
}

const SitCssLocation *
sit_css_tokenizer_get_location (SitCssTokenizer *tokenizer)
{
  return &tokenizer->position;
}

static void G_GNUC_PRINTF(2, 3)
sit_css_tokenizer_parse_error (GError     **error,
                               const char  *format,
                               ...)
{
  va_list args;

  va_start (args, format);
  if (error)
    {
      *error = g_error_new_valist (SIT_CSS_PARSER_ERROR,
                                   SIT_CSS_PARSER_ERROR_SYNTAX,
                                   format, args);
    }
  else
    {
      char *s = g_strdup_vprintf (format, args);
      g_print ("error: %s\n", s);
      g_free (s);
    }
  va_end (args);
}

static inline gboolean
is_newline (char c)
{
  return c == '\n'
      || c == '\r'
      || c == '\f';
}

static inline gboolean
is_whitespace (char c)
{
  return is_newline (c)
      || c == '\t'
      || c == ' ';
}

static inline gboolean
is_multibyte (char c)
{
  return c & 0x80;
}

static inline gboolean
is_name_start (char c)
{
   return is_multibyte (c)
       || g_ascii_isalpha (c)
       || c == '_';
}

static inline gboolean
is_name (char c)
{
  return is_name_start (c)
      || g_ascii_isdigit (c)
      || c == '-';
}

static inline gboolean
is_non_printable (char c)
{
  return (c >= 0 && c <= 0x08)
      || c == 0x0B
      || c == 0x0E
      || c == 0x1F
      || c == 0x7F;
}

static inline gboolean
is_valid_escape (const char *data,
                 const char *end)
{
  switch (end - data)
    {
      default:
        if (is_newline (data[1]))
          return FALSE;
        G_GNUC_FALLTHROUGH;

      case 1:
        return data[0] == '\\';

      case 0:
        return FALSE;
    }
}

static inline gsize
sit_css_tokenizer_remaining (SitCssTokenizer *tokenizer)
{
  return tokenizer->end - tokenizer->data;
}

static inline gboolean
sit_css_tokenizer_has_valid_escape (SitCssTokenizer *tokenizer)
{
  return is_valid_escape (tokenizer->data, tokenizer->end);
}

static gboolean
sit_css_tokenizer_has_identifier (SitCssTokenizer *tokenizer)
{
  const char *data = tokenizer->data;

  if (data == tokenizer->end)
    return FALSE;

  if (*data == '-')
    {
      data++;
      if (data == tokenizer->end)
        return FALSE;
      if (*data == '-')
        return TRUE;
    }

  if (is_name_start (*data))
    return TRUE;

  if (*data == '\\')
    {
      data++;
      if (data == tokenizer->end)
        return TRUE; /* really? */
      if (is_newline (*data))
        return FALSE;
      return TRUE;
    }

  return FALSE;
}

static gboolean
sit_css_tokenizer_has_number (SitCssTokenizer *tokenizer)
{
  const char *data = tokenizer->data;

  if (data == tokenizer->end)
    return FALSE;

  if (*data == '-' || *data == '+')
    {
      data++;
      if (data == tokenizer->end)
        return FALSE;
    }

  if (*data == '.')
    {
      data++;
      if (data == tokenizer->end)
        return FALSE;
    }

  return g_ascii_isdigit (*data);
}

static void
sit_css_tokenizer_consume_newline (SitCssTokenizer *tokenizer)
{
  gsize n;

  if (sit_css_tokenizer_remaining (tokenizer) > 1 &&
      tokenizer->data[0] == '\r' && tokenizer->data[1] == '\n')
    n = 2;
  else
    n = 1;
  
  tokenizer->data += n;
  sit_css_location_advance_newline (&tokenizer->position, n == 2 ? TRUE : FALSE);
}

static inline void
sit_css_tokenizer_consume (SitCssTokenizer *tokenizer,
                           gsize            n_bytes,
                           gsize            n_characters)
{
  /* NB: must not contain newlines! */
  tokenizer->data += n_bytes;

  sit_css_location_advance (&tokenizer->position, n_bytes, n_characters);
}

static inline void
sit_css_tokenizer_consume_ascii (SitCssTokenizer *tokenizer)
{
  /* NB: must not contain newlines! */
  sit_css_tokenizer_consume (tokenizer, 1, 1);
}

static inline void
sit_css_tokenizer_consume_whitespace (SitCssTokenizer *tokenizer)
{
  if (is_newline (*tokenizer->data))
    sit_css_tokenizer_consume_newline (tokenizer);
  else
    sit_css_tokenizer_consume_ascii (tokenizer);
}

static inline void
sit_css_tokenizer_consume_char (SitCssTokenizer *tokenizer,
                                GString         *string)
{
  if (is_newline (*tokenizer->data))
    sit_css_tokenizer_consume_newline (tokenizer);
  else
    {
      gsize char_size = g_utf8_next_char (tokenizer->data) - tokenizer->data;

      if (string)
        g_string_append_len (string, tokenizer->data, char_size);
      sit_css_tokenizer_consume (tokenizer, char_size, 1);
    }
}

static void
sit_css_tokenizer_read_whitespace (SitCssTokenizer *tokenizer,
                                   SitCssToken     *token)
{
  do {
    sit_css_tokenizer_consume_whitespace (tokenizer);
  } while (tokenizer->data != tokenizer->end &&
           is_whitespace (*tokenizer->data));

  sit_css_token_init (token, SIT_CSS_TOKEN_WHITESPACE);
}

static gunichar 
sit_css_tokenizer_read_escape (SitCssTokenizer *tokenizer)
{
  gunichar value = 0;
  guint i;

  sit_css_tokenizer_consume (tokenizer, 1, 1);

  for (i = 0; i < 6 && tokenizer->data < tokenizer->end && g_ascii_isxdigit (*tokenizer->data); i++)
    {
      value = value * 16 + g_ascii_xdigit_value (*tokenizer->data);
      sit_css_tokenizer_consume (tokenizer, 1, 1);
    }

  if (i == 0)
    {
      gsize remaining = sit_css_tokenizer_remaining (tokenizer);
      if (remaining == 0)
        return 0xFFFD;

      value = g_utf8_get_char_validated (tokenizer->data, remaining);
      if (value == (gunichar) -1 || value == (gunichar) -2)
        value = 0;

      sit_css_tokenizer_consume_char (tokenizer, NULL);
    }
  else
    {
      if (is_whitespace (*tokenizer->data))
        sit_css_tokenizer_consume_ascii (tokenizer);
    }

  if (!g_unichar_validate (value) || g_unichar_type (value) == G_UNICODE_SURROGATE)
    return 0xFFFD;

  return value;
}

static void
sit_css_tokenizer_read_name (SitCssTokenizer *tokenizer)
{
  g_string_set_size (tokenizer->name_buffer, 0);

  do {
      if (*tokenizer->data == '\\')
        {
          if (sit_css_tokenizer_has_valid_escape (tokenizer))
            {
              gunichar value = sit_css_tokenizer_read_escape (tokenizer);
              g_string_append_unichar (tokenizer->name_buffer, value);
            }
          else
            {
              sit_css_tokenizer_consume_ascii (tokenizer);

              if (tokenizer->data == tokenizer->end)
                {
                  g_string_append_unichar (tokenizer->name_buffer, 0xFFFD);
                  break;
                }

              sit_css_tokenizer_consume_char (tokenizer, tokenizer->name_buffer);
            }
        }
      else if (is_name (*tokenizer->data))
        {
          sit_css_tokenizer_consume_char (tokenizer, tokenizer->name_buffer);
        }
      else
        {
          break;
        }
    }
  while (tokenizer->data != tokenizer->end);
}

static void
sit_css_tokenizer_read_bad_url (SitCssTokenizer  *tokenizer,
                                SitCssToken      *token)
{
  while (tokenizer->data < tokenizer->end && *tokenizer->data != ')')
    {
      if (sit_css_tokenizer_has_valid_escape (tokenizer))
        sit_css_tokenizer_read_escape (tokenizer);
      else
        sit_css_tokenizer_consume_char (tokenizer, NULL);
    }
  
  if (tokenizer->data < tokenizer->end)
    sit_css_tokenizer_consume_ascii (tokenizer);

  sit_css_token_init (token, SIT_CSS_TOKEN_BAD_URL);
}

static gboolean
sit_css_tokenizer_read_url (SitCssTokenizer  *tokenizer,
                            SitCssToken      *token,
                            GError          **error)
{
  GString *url = g_string_new (NULL);

  while (tokenizer->data < tokenizer->end && is_whitespace (*tokenizer->data))
    sit_css_tokenizer_consume_whitespace (tokenizer);

  while (tokenizer->data < tokenizer->end)
    {
      if (*tokenizer->data == ')')
        {
          sit_css_tokenizer_consume_ascii (tokenizer);
          break;
        }
      else if (is_whitespace (*tokenizer->data))
        {
          do
            sit_css_tokenizer_consume_whitespace (tokenizer);
          while (tokenizer->data < tokenizer->end && is_whitespace (*tokenizer->data));
          
          if (*tokenizer->data == ')')
            {
              sit_css_tokenizer_consume_ascii (tokenizer);
              break;
            }
          else if (tokenizer->data >= tokenizer->end)
            {
              break;
            }
          else
            {
              sit_css_tokenizer_read_bad_url (tokenizer, token);
              sit_css_tokenizer_parse_error (error, "Whitespace only allowed at start and end of url");
              g_string_free (url, TRUE);
              return FALSE;
            }
        }
      else if (is_non_printable (*tokenizer->data))
        {
          sit_css_tokenizer_read_bad_url (tokenizer, token);
          g_string_free (url, TRUE);
          sit_css_tokenizer_parse_error (error, "Nonprintable character 0x%02X in url", *tokenizer->data);
          return FALSE;
        }
      else if (*tokenizer->data == '"' ||
               *tokenizer->data == '\'' ||
               *tokenizer->data == '(')
        {
          sit_css_tokenizer_read_bad_url (tokenizer, token);
          sit_css_tokenizer_parse_error (error, "Invalid character %c in url", *tokenizer->data);
          g_string_free (url, TRUE);
          return FALSE;
        }
      else if (sit_css_tokenizer_has_valid_escape (tokenizer))
        {
          g_string_append_unichar (url, sit_css_tokenizer_read_escape (tokenizer));
        }
      else if (*tokenizer->data == '\\')
        {
          sit_css_tokenizer_read_bad_url (tokenizer, token);
          sit_css_tokenizer_parse_error (error, "Newline may not follow '\' escape character");
          g_string_free (url, TRUE);
          return FALSE;
        }
      else
        {
          sit_css_tokenizer_consume_char (tokenizer, url);
        }
    }

  sit_css_token_init_string (token, SIT_CSS_TOKEN_URL, url);
  g_string_free (url, TRUE);

  return TRUE;
}

static gboolean
sit_css_tokenizer_read_ident_like (SitCssTokenizer  *tokenizer,
                                   SitCssToken      *token,
                                   GError          **error)
{
  sit_css_tokenizer_read_name (tokenizer);

  if (sit_css_tokenizer_remaining (tokenizer) > 0 && *tokenizer->data == '(')
    {
      sit_css_tokenizer_consume_ascii (tokenizer);
      if (g_ascii_strcasecmp (tokenizer->name_buffer->str, "url") == 0)
        {
          const char *data = tokenizer->data;

          while (is_whitespace (*data))
            data++;

          if (*data != '"' && *data != '\'')
            return sit_css_tokenizer_read_url (tokenizer, token, error);
        }

      sit_css_token_init_string (token, SIT_CSS_TOKEN_FUNCTION, tokenizer->name_buffer);
      return TRUE;
    }
  else
    {
      sit_css_token_init_string (token, SIT_CSS_TOKEN_IDENT, tokenizer->name_buffer);
      return TRUE;
    }
}

static inline double
exp10i (gint64 exp)
{
  switch (exp)
    {
    case -6: return 0.000001;
    case -5: return 0.00001;
    case -4: return 0.0001;
    case -3: return 0.001;
    case -2: return 0.01;
    case -1: return 0.1;
    case 0: return 1;
    case 1: return 10;
    case 2: return 100;
    case 3: return 1000;
    case 4: return 10000;
    case 5: return 100000;
    case 6: return 1000000;
    default: return pow (10, exp);
    }
}

static void
sit_css_tokenizer_read_numeric (SitCssTokenizer *tokenizer,
                                SitCssToken     *token)
{
  int sign = 1, exponent_sign = 1;
  gint64 integer, fractional = 0, fractional_length = 1, exponent = 0;
  gboolean is_int = TRUE, has_sign = FALSE;
  const char *data = tokenizer->data;
  double value;

  if (*data == '-')
    {
      has_sign = TRUE;
      sign = -1;
      data++;
    }
  else if (*data == '+')
    {
      has_sign = TRUE;
      data++;
    }

  for (integer = 0; data < tokenizer->end && g_ascii_isdigit (*data); data++)
    {
      /* check for overflow here? */
      integer = 10 * integer + g_ascii_digit_value (*data);
    }

  if (data + 1 < tokenizer->end && *data == '.' && g_ascii_isdigit (data[1]))
    {
      is_int = FALSE;
      data++;

      fractional = g_ascii_digit_value (*data);
      fractional_length = 10;
      data++;

      while (data < tokenizer->end && g_ascii_isdigit (*data))
        {
          if (fractional_length < G_MAXINT64 / 10)
            {
              fractional = 10 * fractional + g_ascii_digit_value (*data);
              fractional_length *= 10;
            }
          data++;
        }
    }

  if (data + 1 < tokenizer->end && (*data == 'e' || *data == 'E') &&
      (g_ascii_isdigit (data[1]) ||
       (data + 2 < tokenizer->end && (data[1] == '+' || data[1] == '-') && g_ascii_isdigit (data[2]))))
    {
      is_int = FALSE;
      data++;

      if (*data == '-')
        {
          exponent_sign = -1;
          data++;
        }
      else if (*data == '+')
        {
          data++;
        }

      while (data < tokenizer->end && g_ascii_isdigit (*data))
        {
          exponent = 10 * exponent + g_ascii_digit_value (*data);
          data++;
        }
    }

  sit_css_tokenizer_consume (tokenizer, data - tokenizer->data, data - tokenizer->data);

  value = sign * (integer + ((double) fractional / fractional_length)) * exp10i (exponent_sign * exponent);

  if (sit_css_tokenizer_has_identifier (tokenizer))
    {
      SitCssTokenType type;

      if (is_int)
        type = has_sign ? SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION : SIT_CSS_TOKEN_SIGNLESS_INTEGER_DIMENSION;
      else
        type = has_sign ? SIT_CSS_TOKEN_SIGNED_DIMENSION : SIT_CSS_TOKEN_SIGNLESS_DIMENSION;

      sit_css_tokenizer_read_name (tokenizer);
      sit_css_token_init_dimension (token, type, value, tokenizer->name_buffer);
    }
  else if (sit_css_tokenizer_remaining (tokenizer) > 0 && *tokenizer->data == '%')
    {
      sit_css_token_init_number (token, SIT_CSS_TOKEN_PERCENTAGE, value);
      sit_css_tokenizer_consume_ascii (tokenizer);
    }
  else
    {
      SitCssTokenType type;

      if (is_int)
        type = has_sign ? SIT_CSS_TOKEN_SIGNED_INTEGER : SIT_CSS_TOKEN_SIGNLESS_INTEGER;
      else
        type = has_sign ? SIT_CSS_TOKEN_SIGNED_NUMBER : SIT_CSS_TOKEN_SIGNLESS_NUMBER;

      sit_css_token_init_number (token, type, value);
    }
}

static void
sit_css_tokenizer_read_delim (SitCssTokenizer *tokenizer,
                              SitCssToken     *token)
{
  sit_css_token_init_delim (token, g_utf8_get_char (tokenizer->data));
  sit_css_tokenizer_consume_char (tokenizer, NULL);
}

static gboolean
sit_css_tokenizer_read_dash (SitCssTokenizer  *tokenizer,
                             SitCssToken      *token,
                             GError          **error)
{
  if (sit_css_tokenizer_remaining (tokenizer) == 1)
    {
      sit_css_tokenizer_read_delim (tokenizer, token);
      return TRUE;
    }
  else if (sit_css_tokenizer_has_number (tokenizer))
    {
      sit_css_tokenizer_read_numeric (tokenizer, token);
      return TRUE;
    }
  else if (sit_css_tokenizer_remaining (tokenizer) >= 3 &&
           tokenizer->data[1] == '-' &&
           tokenizer->data[2] == '>')
    {
      sit_css_token_init (token, SIT_CSS_TOKEN_CDC);
      sit_css_tokenizer_consume (tokenizer, 3, 3);
      return TRUE;
    }
  else if (sit_css_tokenizer_has_identifier (tokenizer))
    {
      return sit_css_tokenizer_read_ident_like (tokenizer, token, error);
    }
  else
    {
      sit_css_tokenizer_read_delim (tokenizer, token);
      return TRUE;
    }
}

static gboolean
sit_css_tokenizer_read_string (SitCssTokenizer  *tokenizer,
                               SitCssToken      *token,
                               GError          **error)
{
  g_string_set_size (tokenizer->name_buffer, 0);

  char end = *tokenizer->data;

  sit_css_tokenizer_consume_ascii (tokenizer);

  while (tokenizer->data < tokenizer->end)
    {
      if (*tokenizer->data == end)
        {
          sit_css_tokenizer_consume_ascii (tokenizer);
          break;
        }
      else if (*tokenizer->data == '\\')
        {
          if (sit_css_tokenizer_remaining (tokenizer) == 1)
            {
              sit_css_tokenizer_consume_ascii (tokenizer);
              break;
            }
          else if (is_newline (tokenizer->data[1]))
            {
              sit_css_tokenizer_consume_ascii (tokenizer);
              sit_css_tokenizer_consume_newline (tokenizer);
            }
          else
            {
              g_string_append_unichar (tokenizer->name_buffer, sit_css_tokenizer_read_escape (tokenizer));
            }
        }
      else if (is_newline (*tokenizer->data))
        {
          sit_css_token_init (token, SIT_CSS_TOKEN_BAD_STRING);
          sit_css_tokenizer_parse_error (error, "Newlines inside strings must be escaped");
          return FALSE;
        }
      else
        {
          sit_css_tokenizer_consume_char (tokenizer, tokenizer->name_buffer);
        }
    }

  sit_css_token_init_string (token, SIT_CSS_TOKEN_STRING, tokenizer->name_buffer);

  return TRUE;
}

static gboolean
sit_css_tokenizer_read_comment (SitCssTokenizer  *tokenizer,
                                SitCssToken      *token,
                                GError          **error)
{
  sit_css_tokenizer_consume (tokenizer, 2, 2);

  while (tokenizer->data < tokenizer->end)
    {
      if (sit_css_tokenizer_remaining (tokenizer) > 1 &&
          tokenizer->data[0] == '*' && tokenizer->data[1] == '/')
        {
          sit_css_tokenizer_consume (tokenizer, 2, 2);
          sit_css_token_init (token, SIT_CSS_TOKEN_COMMENT);
          return TRUE;
        }
      sit_css_tokenizer_consume_char (tokenizer, NULL);
    }

  sit_css_token_init (token, SIT_CSS_TOKEN_COMMENT);
  sit_css_tokenizer_parse_error (error, "Comment not terminated at end of document.");
  return FALSE;
}

static void
sit_css_tokenizer_read_match (SitCssTokenizer *tokenizer,
                              SitCssToken     *token,
                              SitCssTokenType  type)
{
  if (sit_css_tokenizer_remaining (tokenizer) > 1 && tokenizer->data[1] == '=')
    {
      sit_css_token_init (token, type);
      sit_css_tokenizer_consume (tokenizer, 2, 2);
    }
  else
    {
      sit_css_tokenizer_read_delim (tokenizer, token);
    }
}

gboolean
sit_css_tokenizer_read_token (SitCssTokenizer  *tokenizer,
                              SitCssToken      *token,
                              GError          **error)
{
  if (tokenizer->data == tokenizer->end)
    {
      sit_css_token_init (token, SIT_CSS_TOKEN_EOF);
      return TRUE;
    }

  if (tokenizer->data[0] == '/' && sit_css_tokenizer_remaining (tokenizer) > 1 &&
      tokenizer->data[1] == '*')
    return sit_css_tokenizer_read_comment (tokenizer, token, error);

  switch (*tokenizer->data)
    {
    case '\n':
    case '\r':
    case '\t':
    case '\f':
    case ' ':
      sit_css_tokenizer_read_whitespace (tokenizer, token);
      return TRUE;

    case '"':
      return sit_css_tokenizer_read_string (tokenizer, token, error);

    case '#':
      sit_css_tokenizer_consume_ascii (tokenizer);
      if (sit_css_tokenizer_remaining (tokenizer) > 0 &&
          (is_name (*tokenizer->data) || sit_css_tokenizer_has_valid_escape (tokenizer)))
        {
          SitCssTokenType type;

          if (sit_css_tokenizer_has_identifier (tokenizer))
            type = SIT_CSS_TOKEN_HASH_ID;
          else
            type = SIT_CSS_TOKEN_HASH_UNRESTRICTED;

          sit_css_tokenizer_read_name (tokenizer);
          sit_css_token_init_string (token, type, tokenizer->name_buffer);
        }
      else
        {
          sit_css_token_init_delim (token, '#');
        }
      return TRUE;

    case '$':
      sit_css_tokenizer_read_match (tokenizer, token, SIT_CSS_TOKEN_SUFFIX_MATCH);
      return TRUE;

    case '\'':
      return sit_css_tokenizer_read_string (tokenizer, token, error);

    case '(':
      sit_css_token_init (token, SIT_CSS_TOKEN_OPEN_PARENS);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case ')':
      sit_css_token_init (token, SIT_CSS_TOKEN_CLOSE_PARENS);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case '*':
      sit_css_tokenizer_read_match (tokenizer, token, SIT_CSS_TOKEN_SUBSTRING_MATCH);
      return TRUE;

    case '+':
      if (sit_css_tokenizer_has_number (tokenizer))
        sit_css_tokenizer_read_numeric (tokenizer, token);
      else
        sit_css_tokenizer_read_delim (tokenizer, token);
      return TRUE;

    case ',':
      sit_css_token_init (token, SIT_CSS_TOKEN_COMMA);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case '-':
      return sit_css_tokenizer_read_dash (tokenizer, token, error);

    case '.':
      if (sit_css_tokenizer_has_number (tokenizer))
        sit_css_tokenizer_read_numeric (tokenizer, token);
      else
        sit_css_tokenizer_read_delim (tokenizer, token);
      return TRUE;

    case ':':
      sit_css_token_init (token, SIT_CSS_TOKEN_COLON);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case ';':
      sit_css_token_init (token, SIT_CSS_TOKEN_SEMICOLON);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case '<':
      if (sit_css_tokenizer_remaining (tokenizer) >= 4 &&
          tokenizer->data[1] == '!' &&
          tokenizer->data[2] == '-' &&
          tokenizer->data[3] == '-')
        {
          sit_css_token_init (token, SIT_CSS_TOKEN_CDO);
          sit_css_tokenizer_consume (tokenizer, 4, 4);
        }
      else
        {
          sit_css_tokenizer_read_delim (tokenizer, token);
        }
      return TRUE;

    case '@':
      sit_css_tokenizer_consume_ascii (tokenizer);
      if (sit_css_tokenizer_has_identifier (tokenizer))
        {
          sit_css_tokenizer_read_name (tokenizer);
          sit_css_token_init_string (token, SIT_CSS_TOKEN_AT_KEYWORD, tokenizer->name_buffer);
        }
      else
        {
          sit_css_token_init_delim (token, '@');
        }
      return TRUE;

    case '[':
      sit_css_token_init (token, SIT_CSS_TOKEN_OPEN_SQUARE);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case '\\':
      if (sit_css_tokenizer_has_valid_escape (tokenizer))
        {
          return sit_css_tokenizer_read_ident_like (tokenizer, token, error);
        }
      else
        {
          sit_css_token_init_delim (token, '\\');
          sit_css_tokenizer_consume_ascii (tokenizer);
          sit_css_tokenizer_parse_error (error, "Newline may not follow '\' escape character");
          return FALSE;
        }

    case ']':
      sit_css_token_init (token, SIT_CSS_TOKEN_CLOSE_SQUARE);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case '^':
      sit_css_tokenizer_read_match (tokenizer, token, SIT_CSS_TOKEN_PREFIX_MATCH);
      return TRUE;

    case '{':
      sit_css_token_init (token, SIT_CSS_TOKEN_OPEN_CURLY);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case '}':
      sit_css_token_init (token, SIT_CSS_TOKEN_CLOSE_CURLY);
      sit_css_tokenizer_consume_ascii (tokenizer);
      return TRUE;

    case '|':
      if (sit_css_tokenizer_remaining (tokenizer) > 1 && tokenizer->data[1] == '|')
        {
          sit_css_token_init (token, SIT_CSS_TOKEN_COLUMN);
          sit_css_tokenizer_consume (tokenizer, 2, 2);
        }
      else
        {
          sit_css_tokenizer_read_match (tokenizer, token, SIT_CSS_TOKEN_DASH_MATCH);
        }
      return TRUE;

    case '~':
      sit_css_tokenizer_read_match (tokenizer, token, SIT_CSS_TOKEN_INCLUDE_MATCH);
      return TRUE;

    default:
      if (g_ascii_isdigit (*tokenizer->data))
        {
          sit_css_tokenizer_read_numeric (tokenizer, token);
          return TRUE;
        }
      else if (is_name_start (*tokenizer->data))
        {
          return sit_css_tokenizer_read_ident_like (tokenizer, token, error);
        }
      else
        {
          sit_css_tokenizer_read_delim (tokenizer, token);
          return TRUE;
        }
    }
}

void
sit_css_tokenizer_save (SitCssTokenizer *tokenizer)
{
  g_assert (!tokenizer->saved_data);

  tokenizer->saved_position = tokenizer->position;
  tokenizer->saved_data = tokenizer->data;
}

void
sit_css_tokenizer_restore (SitCssTokenizer *tokenizer)
{
  g_assert (tokenizer->saved_data);

  tokenizer->position = tokenizer->saved_position;
  tokenizer->data = tokenizer->saved_data;

  sit_css_location_init (&tokenizer->saved_position);
  tokenizer->saved_data = NULL;
}
