/* GTK - The GIMP Toolkit
 * sitfontfilterprivate.h:
 * Copyright (C) 2024 Niels De Graef <nielsdegraef@gmail.com>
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

#include <sit/sitfilter.h>

G_BEGIN_DECLS

#define SIT_TYPE_FONT_FILTER (sit_font_filter_get_type ())
G_DECLARE_FINAL_TYPE (SitFontFilter, sit_font_filter,
                      SIT, FONT_FILTER,
                      SitFilter)

SitFilter *        _sit_font_filter_new                    (void);

void               _sit_font_filter_set_pango_context      (SitFontFilter *self,
                                                            PangoContext  *context);

gboolean           _sit_font_filter_get_monospace          (SitFontFilter *self);

void               _sit_font_filter_set_monospace          (SitFontFilter *self,
                                                            gboolean       monospace);

PangoLanguage *    _sit_font_filter_get_language           (SitFontFilter *self);

void               _sit_font_filter_set_language           (SitFontFilter *self,
                                                            PangoLanguage *language);

G_END_DECLS

