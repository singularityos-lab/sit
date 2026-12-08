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


#pragma once

#include "sitcssenums.h"
#include "sitcsstokenizerprivate.h"
#include "sitcssvariablevalueprivate.h"

#include <gio/gio.h>

G_BEGIN_DECLS

typedef struct _SitCssParser SitCssParser;

typedef struct _SitCssParseOption SitCssParseOption;

struct _SitCssParseOption
{
  gboolean (* can_parse)  (SitCssParser *parser,
                           gpointer      option_data,
                           gpointer      user_data);
  gboolean (* parse)      (SitCssParser *parser,
                           gpointer      option_data,
                           gpointer      user_data);
  gpointer data;
};

typedef void            (* SitCssParserErrorFunc)               (SitCssParser                   *parser,
                                                                 const SitCssLocation           *start,
                                                                 const SitCssLocation           *end,
                                                                 const GError                   *error,
                                                                 gpointer                        user_data);

SitCssParser *          sit_css_parser_new_for_file             (GFile                          *file,
                                                                 SitCssParserErrorFunc           error_func,
                                                                 gpointer                        user_data,
                                                                 GDestroyNotify                  user_destroy,
                                                                 GError                        **error);
SitCssParser *          sit_css_parser_new_for_bytes            (GBytes                         *bytes,
                                                                 GFile                          *file,
                                                                 SitCssParserErrorFunc           error_func,
                                                                 gpointer                        user_data,
                                                                 GDestroyNotify                  user_destroy);
SitCssParser *          sit_css_parser_new_for_token_stream     (SitCssVariableValue            *value,
                                                                 GFile                          *file,
                                                                 SitCssVariableValue           **refs,
                                                                 gsize                           n_refs,
                                                                 SitCssParserErrorFunc           error_func,
                                                                 gpointer                        user_data,
                                                                 GDestroyNotify                  user_destroy);
SitCssParser *          sit_css_parser_ref                      (SitCssParser                   *self);
void                    sit_css_parser_unref                    (SitCssParser                   *self);

GFile *                 sit_css_parser_get_file                 (SitCssParser                   *self) G_GNUC_PURE;
GBytes *                sit_css_parser_get_bytes                (SitCssParser                   *self) G_GNUC_PURE;
GFile *                 sit_css_parser_resolve_url              (SitCssParser                   *self,
                                                                 const char                     *url);

const SitCssLocation *  sit_css_parser_get_start_location       (SitCssParser                   *self) G_GNUC_PURE;
const SitCssLocation *  sit_css_parser_get_end_location         (SitCssParser                   *self) G_GNUC_PURE;
const SitCssLocation *  sit_css_parser_get_block_location       (SitCssParser                   *self) G_GNUC_PURE;

const SitCssToken *     sit_css_parser_peek_token               (SitCssParser                   *self);
const SitCssToken *     sit_css_parser_get_token                (SitCssParser                   *self);
void                    sit_css_parser_consume_token            (SitCssParser                   *self);

void                    sit_css_parser_start_block              (SitCssParser                   *self); 
void                    sit_css_parser_start_semicolon_block    (SitCssParser                   *self,
                                                                 SitCssTokenType                 alternative_token);
void                    sit_css_parser_end_block_prelude        (SitCssParser                   *self);
void                    sit_css_parser_end_block                (SitCssParser                   *self); 
void                    sit_css_parser_skip                     (SitCssParser                   *self);
void                    sit_css_parser_skip_until               (SitCssParser                   *self,
                                                                 SitCssTokenType                 token_type);
void                    sit_css_parser_skip_whitespace          (SitCssParser                   *self);

void                    sit_css_parser_emit_error               (SitCssParser                   *self,
                                                                 const SitCssLocation           *start,
                                                                 const SitCssLocation           *end,
                                                                 const GError                   *error);
void                    sit_css_parser_error                    (SitCssParser                   *self,
                                                                 SitCssParserError               code,
                                                                 const SitCssLocation           *start,
                                                                 const SitCssLocation           *end,
                                                                 const char                     *format,
                                                                 ...) G_GNUC_PRINTF(5, 6);
void                    sit_css_parser_error_syntax             (SitCssParser                   *self,
                                                                 const char                     *format,
                                                                 ...) G_GNUC_PRINTF(2, 3);
void                    sit_css_parser_error_value              (SitCssParser                   *self,
                                                                 const char                     *format,
                                                                 ...) G_GNUC_PRINTF(2, 3);
void                    sit_css_parser_error_import             (SitCssParser                   *self,
                                                                 const char                     *format,
                                                                 ...) G_GNUC_PRINTF(2, 3);
void                    sit_css_parser_warn                     (SitCssParser                   *self,
                                                                 SitCssParserWarning             code,
                                                                 const SitCssLocation           *start,
                                                                 const SitCssLocation           *end,
                                                                 const char                     *format,
                                                                 ...) G_GNUC_PRINTF(5, 6);
void                    sit_css_parser_warn_syntax              (SitCssParser                   *self,
                                                                 const char                     *format,
                                                                 ...) G_GNUC_PRINTF(2, 3);
void                    sit_css_parser_warn_deprecated          (SitCssParser                   *self,
                                                                 const char                     *format,
                                                                 ...) G_GNUC_PRINTF(2, 3);


gboolean                sit_css_parser_has_token                (SitCssParser                   *self,
                                                                 SitCssTokenType                 token_type);
gboolean                sit_css_parser_has_ident                (SitCssParser                   *self,
                                                                 const char                     *ident);
gboolean                sit_css_parser_has_url                  (SitCssParser                   *self);
gboolean                sit_css_parser_has_number               (SitCssParser                   *self);
gboolean                sit_css_parser_has_integer              (SitCssParser                   *self);
gboolean                sit_css_parser_has_percentage           (SitCssParser                   *self);
gboolean                sit_css_parser_has_function             (SitCssParser                   *self,
                                                                 const char                     *name);

gboolean                sit_css_parser_try_delim                (SitCssParser                   *self,
                                                                 gunichar                        codepoint);
gboolean                sit_css_parser_try_ident                (SitCssParser                   *self,
                                                                 const char                     *ident);
gboolean                sit_css_parser_try_at_keyword           (SitCssParser                   *self,
                                                                 const char                     *keyword);
gboolean                sit_css_parser_try_token                (SitCssParser                   *self,
                                                                 SitCssTokenType                 token_type);

char *                  sit_css_parser_consume_ident            (SitCssParser                   *self) G_GNUC_WARN_UNUSED_RESULT G_GNUC_MALLOC;
char *                  sit_css_parser_consume_string           (SitCssParser                   *self) G_GNUC_WARN_UNUSED_RESULT G_GNUC_MALLOC;
char *                  sit_css_parser_consume_url              (SitCssParser                   *self) G_GNUC_WARN_UNUSED_RESULT G_GNUC_MALLOC;
gboolean                sit_css_parser_consume_number           (SitCssParser                   *self,
                                                                 double                         *number);
gboolean                sit_css_parser_consume_integer          (SitCssParser                   *self,
                                                                 int                            *number);
gboolean                sit_css_parser_consume_percentage       (SitCssParser                   *self,
                                                                 double                         *number);
gboolean                sit_css_parser_consume_number_or_percentage
                                                                (SitCssParser                   *parser,
                                                                 double                          min,
                                                                 double                          max,
                                                                 double                         *value);
gboolean                sit_css_parser_consume_function         (SitCssParser                   *self,
                                                                 guint                           min_args,
                                                                 guint                           max_args,
                                                                 guint (* parse_func) (SitCssParser *, guint, gpointer),
                                                                 gpointer                        data);
gsize                   sit_css_parser_consume_any              (SitCssParser                   *parser,
                                                                 const SitCssParseOption        *options,
                                                                 gsize                           n_options,
                                                                 gpointer                        user_data);

gboolean                sit_css_parser_has_references           (SitCssParser                   *parser);

SitCssVariableValue *   sit_css_parser_parse_value_into_token_stream (SitCssParser              *parser);

void                    sit_css_parser_get_expanding_variables (SitCssParser              *parser,
                                                                SitCssVariableValue     ***variables,
                                                                char                    ***names,
                                                                gsize                     *n_variables);


/* We cannot include sitdebug.h, so we must keep this in sync */
#define SIT_CSS_PARSER_DEBUG_CSS (1 << 20)

G_END_DECLS

