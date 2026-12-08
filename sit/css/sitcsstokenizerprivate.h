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

#pragma once

#include <glib.h>

#include <sit/css/sitcsslocation.h>

G_BEGIN_DECLS

typedef enum {
  /* no content */
  SIT_CSS_TOKEN_EOF,
  SIT_CSS_TOKEN_WHITESPACE,
  SIT_CSS_TOKEN_OPEN_PARENS,
  SIT_CSS_TOKEN_CLOSE_PARENS,
  SIT_CSS_TOKEN_OPEN_SQUARE,
  SIT_CSS_TOKEN_CLOSE_SQUARE,
  SIT_CSS_TOKEN_OPEN_CURLY,
  SIT_CSS_TOKEN_CLOSE_CURLY,
  SIT_CSS_TOKEN_COMMA,
  SIT_CSS_TOKEN_COLON,
  SIT_CSS_TOKEN_SEMICOLON,
  SIT_CSS_TOKEN_CDO,
  SIT_CSS_TOKEN_CDC,
  SIT_CSS_TOKEN_INCLUDE_MATCH,
  SIT_CSS_TOKEN_DASH_MATCH,
  SIT_CSS_TOKEN_PREFIX_MATCH,
  SIT_CSS_TOKEN_SUFFIX_MATCH,
  SIT_CSS_TOKEN_SUBSTRING_MATCH,
  SIT_CSS_TOKEN_COLUMN,
  SIT_CSS_TOKEN_BAD_STRING,
  SIT_CSS_TOKEN_BAD_URL,
  SIT_CSS_TOKEN_COMMENT,
  /* delim */
  SIT_CSS_TOKEN_DELIM,
  /* string */
  SIT_CSS_TOKEN_STRING,
  SIT_CSS_TOKEN_IDENT,
  SIT_CSS_TOKEN_FUNCTION,
  SIT_CSS_TOKEN_AT_KEYWORD,
  SIT_CSS_TOKEN_HASH_UNRESTRICTED,
  SIT_CSS_TOKEN_HASH_ID,
  SIT_CSS_TOKEN_URL,
  /* number */
  SIT_CSS_TOKEN_SIGNED_INTEGER,
  SIT_CSS_TOKEN_SIGNLESS_INTEGER,
  SIT_CSS_TOKEN_SIGNED_NUMBER,
  SIT_CSS_TOKEN_SIGNLESS_NUMBER,
  SIT_CSS_TOKEN_PERCENTAGE,
  /* dimension */
  SIT_CSS_TOKEN_SIGNED_INTEGER_DIMENSION,
  SIT_CSS_TOKEN_SIGNLESS_INTEGER_DIMENSION,
  SIT_CSS_TOKEN_SIGNED_DIMENSION,
  SIT_CSS_TOKEN_SIGNLESS_DIMENSION
} SitCssTokenType;

typedef union _SitCssToken SitCssToken;
typedef struct _SitCssTokenizer SitCssTokenizer;

typedef struct _SitCssStringToken SitCssStringToken;
typedef struct _SitCssDelimToken SitCssDelimToken;
typedef struct _SitCssNumberToken SitCssNumberToken;
typedef struct _SitCssDimensionToken SitCssDimensionToken;

struct _SitCssStringToken {
  SitCssTokenType  type;
  int len;
  union {
    char             buf[16];
    char            *string;
  } u;
};

struct _SitCssDelimToken {
  SitCssTokenType  type;
  gunichar         delim;
};

struct _SitCssNumberToken {
  SitCssTokenType  type;
  double           number;
};

struct _SitCssDimensionToken {
  SitCssTokenType  type;
  double           value;
  char             dimension[8];
};

union _SitCssToken {
  SitCssTokenType type;
  SitCssStringToken string;
  SitCssDelimToken delim;
  SitCssNumberToken number;
  SitCssDimensionToken dimension;
};

static inline const char *
sit_css_token_get_string (const SitCssToken *token)
{
  if (token->string.len < 16)
    return token->string.u.buf;
  else
    return token->string.u.string;
}

void                    sit_css_token_clear                     (SitCssToken            *token);

gboolean                sit_css_token_is_finite                 (const SitCssToken      *token) G_GNUC_PURE;
gboolean                sit_css_token_is_preserved              (const SitCssToken      *token,
                                                                 SitCssTokenType        *out_closing) G_GNUC_PURE;
#define sit_css_token_is(token, _type) ((token)->type == (_type))
gboolean                sit_css_token_is_ident                  (const SitCssToken      *token,
                                                                 const char             *ident) G_GNUC_PURE;
gboolean                sit_css_token_is_function               (const SitCssToken      *token,
                                                                 const char             *ident) G_GNUC_PURE;
gboolean                sit_css_token_is_delim                  (const SitCssToken      *token,
                                                                 gunichar                delim) G_GNUC_PURE;

void                    sit_css_token_print                     (const SitCssToken      *token,
                                                                 GString                *string);
char *                  sit_css_token_to_string                 (const SitCssToken      *token);

SitCssTokenizer *       sit_css_tokenizer_new                   (GBytes                 *bytes);
SitCssTokenizer *       sit_css_tokenizer_new_for_range         (GBytes                 *bytes,
                                                                 gsize                   offset,
                                                                 gsize                   length);

SitCssTokenizer *       sit_css_tokenizer_ref                   (SitCssTokenizer        *tokenizer);
void                    sit_css_tokenizer_unref                 (SitCssTokenizer        *tokenizer);

GBytes *                sit_css_tokenizer_get_bytes             (SitCssTokenizer        *tokenizer);
const SitCssLocation *  sit_css_tokenizer_get_location          (SitCssTokenizer        *tokenizer) G_GNUC_CONST;

gboolean                sit_css_tokenizer_read_token            (SitCssTokenizer        *tokenizer,
                                                                 SitCssToken            *token,
                                                                 GError                **error);

void                     sit_css_tokenizer_save                 (SitCssTokenizer        *tokenizer);
void                     sit_css_tokenizer_restore              (SitCssTokenizer        *tokenizer);

G_END_DECLS

