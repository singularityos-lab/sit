/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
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

#include "sitcssstringvalueprivate.h"
#include "sit/css/sitcssserializerprivate.h"

#include <string.h>

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  char *string;
};

static void
sit_css_value_string_free (SitCssValue *value)
{
  g_free (value->string);
  g_free (value);
}

static SitCssValue *
sit_css_value_string_compute (SitCssValue          *value,
                              guint                 property_id,
                              SitCssComputeContext *context)
{
  return sit_css_value_ref (value);
}

static gboolean
sit_css_value_string_equal (const SitCssValue *value1,
                            const SitCssValue *value2)
{
  return g_strcmp0 (value1->string, value2->string) == 0;
}

static SitCssValue *
sit_css_value_string_transition (SitCssValue *start,
                                 SitCssValue *end,
                                 guint        property_id,
                                 double       progress)
{
  return NULL;
}

static void
sit_css_value_string_print (const SitCssValue *value,
                            GString           *str)
{
  if (value->string == NULL)
    {
      g_string_append (str, "none");
      return;
    }

  sit_css_print_string (str, value->string, FALSE);
}

static void
sit_css_value_ident_print (const SitCssValue *value,
                            GString           *str)
{
  char *string = value->string;
  gsize len;

  do {
    len = strcspn (string, "\"\n\r\f");
    g_string_append_len (str, string, len);
    string += len;
    switch (*string)
      {
      case '\0':
        goto out;
      case '\n':
        g_string_append (str, "\\A ");
        break;
      case '\r':
        g_string_append (str, "\\D ");
        break;
      case '\f':
        g_string_append (str, "\\C ");
        break;
      case '\"':
        g_string_append (str, "\\\"");
        break;
      case '\'':
        g_string_append (str, "\\'");
        break;
      case '\\':
        g_string_append (str, "\\\\");
        break;
      default:
        g_assert_not_reached ();
        break;
      }
    string++;
  } while (*string);

out:
  ;
}

static const SitCssValueClass SIT_CSS_VALUE_STRING = {
  "SitCssStringValue",
  sit_css_value_string_free,
  sit_css_value_string_compute,
  NULL,
  sit_css_value_string_equal,
  sit_css_value_string_transition,
  NULL,
  NULL,
  sit_css_value_string_print
};

static const SitCssValueClass SIT_CSS_VALUE_IDENT = {
  "SitCssIdentValue",
  sit_css_value_string_free,
  sit_css_value_string_compute,
  NULL,
  sit_css_value_string_equal,
  sit_css_value_string_transition,
  NULL,
  NULL,
  sit_css_value_ident_print
};

SitCssValue *
_sit_css_string_value_new (const char *string)
{
  return _sit_css_string_value_new_take (g_strdup (string));
}

SitCssValue *
_sit_css_string_value_new_take (char *string)
{
  SitCssValue *result;

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_STRING);
  result->string = string;
  result->is_computed = TRUE;

  return result;
}

SitCssValue *
_sit_css_string_value_parse (SitCssParser *parser)
{
  char *s;

  g_return_val_if_fail (parser != NULL, NULL);

  s = sit_css_parser_consume_string (parser);
  if (s == NULL)
    return NULL;
  
  return _sit_css_string_value_new_take (s);
}

const char *
_sit_css_string_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value != NULL, NULL);
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_STRING, NULL);

  return value->string;
}

SitCssValue *
_sit_css_ident_value_new (const char *ident)
{
  return _sit_css_ident_value_new_take (g_strdup (ident));
}

SitCssValue *
_sit_css_ident_value_new_take (char *ident)
{
  SitCssValue *result;

  result = sit_css_value_new (SitCssValue, &SIT_CSS_VALUE_IDENT);
  result->string = ident;
  result->is_computed = TRUE;

  return result;
}

SitCssValue *
_sit_css_ident_value_try_parse (SitCssParser *parser)
{
  char *ident;

  g_return_val_if_fail (parser != NULL, NULL);

  if (!sit_css_parser_has_token (parser, SIT_CSS_TOKEN_IDENT))
    return NULL;

  ident = sit_css_parser_consume_ident (parser);
  if (ident == NULL)
    {
      g_assert_not_reached ();
    }
  
  return _sit_css_ident_value_new_take (ident);
}

const char *
_sit_css_ident_value_get (const SitCssValue *value)
{
  g_return_val_if_fail (value != NULL, NULL);
  g_return_val_if_fail (value->class == &SIT_CSS_VALUE_IDENT, NULL);

  return value->string;
}


