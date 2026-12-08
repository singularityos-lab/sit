/* GTK - The GIMP Toolkit
 * Copyright (C) 2016 Benjamin Otte <otte@gnome.org>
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

#include "sitcssnodedeclarationprivate.h"
#include "sitcssstyleprivate.h"

G_BEGIN_DECLS

typedef struct _SitCssNodeStyleCache SitCssNodeStyleCache;

SitCssNodeStyleCache *  sit_css_node_style_cache_new            (SitCssStyle            *style);
SitCssNodeStyleCache *  sit_css_node_style_cache_ref            (SitCssNodeStyleCache   *cache);
void                    sit_css_node_style_cache_unref          (SitCssNodeStyleCache   *cache);

SitCssStyle *           sit_css_node_style_cache_get_style      (SitCssNodeStyleCache   *cache);

SitCssNodeStyleCache *  sit_css_node_style_cache_insert         (SitCssNodeStyleCache   *parent,
                                                                 SitCssNodeDeclaration  *decl,
                                                                 gboolean                is_first,
                                                                 gboolean                is_last,
                                                                 SitCssStyle            *style);
SitCssNodeStyleCache *  sit_css_node_style_cache_lookup         (SitCssNodeStyleCache        *parent,
                                                                 const SitCssNodeDeclaration *decl,
                                                                 gboolean                     is_first,
                                                                 gboolean                     is_last);

G_END_DECLS

