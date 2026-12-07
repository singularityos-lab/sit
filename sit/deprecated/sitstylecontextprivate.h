/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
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

#include "sitstylecontext.h"

#include "sitcssnodeprivate.h"
#include "sitstyleproviderprivate.h"
#include "sitcssvalueprivate.h"

G_BEGIN_DECLS

SitStyleContext *sit_style_context_new_for_node              (SitCssNode      *node);

SitCssNode     *sit_style_context_get_node                   (SitStyleContext *context);
SitStyleProvider *
                sit_style_context_get_style_provider         (SitStyleContext *context);

void            sit_style_context_save_to_node               (SitStyleContext *context,
                                                              SitCssNode      *node);

SitCssStyle *   sit_style_context_lookup_style               (SitStyleContext *context);
SitCssValue   * _sit_style_context_peek_property             (SitStyleContext *context,
                                                              guint            property_id);
void           _sit_style_context_get_cursor_color           (SitStyleContext    *context,
                                                              GdkRGBA            *primary_color,
                                                              GdkRGBA            *secondary_color);

G_END_DECLS

