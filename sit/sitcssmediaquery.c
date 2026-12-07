/* GTK - The GIMP Toolkit
 * Copyright (C) 2025 Arjan Molenaar <amolenaarg@gnome.org>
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

#include "sitcssmediaqueryprivate.h"

/*
 * The Media Query parser is based on
 * https://www.w3.org/TR/mediaqueries-5/
 */


static gboolean parse_media_condition (SitCssParser *parser, GArray *media_features);

/*
 * sit_css_media_query_parse:
 *
 * Returns: TRUE if the query matches with the provided media features.
 */
gboolean
sit_css_media_query_parse (SitCssParser *parser, GArray *media_features)
{
  gboolean result = parse_media_condition (parser, media_features);

  while (sit_css_parser_try_token (parser, SIT_CSS_TOKEN_COMMA))
    result |= parse_media_condition (parser, media_features);

  return result;
}

/*
 * A feature, without parens: `<feature-name>: <feature-value>`.
 */
static gboolean
parse_media_feature (SitCssParser *parser, GArray *media_features)
{
  const SitCssToken *token;
  int i;
  SitCssDiscreteMediaFeature *media_feature = NULL;

  token = sit_css_parser_get_token (parser);

  for (i = 0; i < media_features->len; i++)
    {
      SitCssDiscreteMediaFeature *mf = &g_array_index (media_features, SitCssDiscreteMediaFeature, i);
      if (sit_css_token_is_ident (token, mf->name))
        {
          media_feature = mf;
          break;
        }
    }

  if (media_feature == NULL)
    sit_css_parser_warn_syntax (parser, "Undefined @media feature '%s'", sit_css_token_to_string (token));

  if (sit_css_token_is (token, SIT_CSS_TOKEN_IDENT))
    sit_css_parser_consume_token (parser);

  if (!sit_css_parser_try_token (parser, SIT_CSS_TOKEN_COLON))
    {
      sit_css_parser_error_syntax (parser, "Expected ':' after @media feature name");
      return FALSE;
    }

  return (media_feature != NULL) && sit_css_parser_try_ident (parser, media_feature->value);
}

/*
 * ( <media-condition> | <media-feature> )
 */
static gboolean
parse_media_in_parens (SitCssParser *parser, GArray *media_features)
{
  gboolean result;

  if (!sit_css_parser_has_token (parser, SIT_CSS_TOKEN_OPEN_PARENS))
    {
      sit_css_parser_error_syntax (parser, "Expected '(' after @media query");
      return FALSE;
    }

  sit_css_parser_start_block (parser);

  if (sit_css_parser_has_ident (parser, "not") ||
      sit_css_parser_has_token (parser, SIT_CSS_TOKEN_OPEN_PARENS))
    result = parse_media_condition (parser, media_features);
  else
    result = parse_media_feature (parser, media_features);

  sit_css_parser_end_block (parser);

  return result;
}

/*
 * not <media-in-parens> | <media-in-parens> [ <and <media-in-parens>>* | <or <media-in-parens>>* ]
 */
static gboolean
parse_media_condition (SitCssParser *parser, GArray *media_features)
{
  gboolean result;
  gboolean is_and;

  if (sit_css_parser_try_ident (parser, "not"))
    result = !parse_media_in_parens (parser, media_features);
  else
    result = parse_media_in_parens (parser, media_features);

  while ((is_and = sit_css_parser_has_ident (parser, "and")) ||
         sit_css_parser_has_ident (parser, "or"))
    {
      sit_css_parser_consume_token (parser);

      if (is_and)
        result &= parse_media_in_parens (parser, media_features);
      else
        result |= parse_media_in_parens (parser, media_features);
    }

  return result;
}
