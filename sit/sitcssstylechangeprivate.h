/* GTK - The GIMP Toolkit
 * Copyright (C) 2015 Benjamin Otte <otte@gnome.org>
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

#include "sitcssstyleprivate.h"

G_BEGIN_DECLS

struct _SitCssStyleChange {
  SitCssStyle   *old_style;
  SitCssStyle   *new_style;

  SitCssAffects  affects;
  SitBitmask    *changes;
};

void            sit_css_style_change_init               (SitCssStyleChange      *change,
                                                         SitCssStyle            *old_style,
                                                         SitCssStyle            *new_style);
void            sit_css_style_change_finish             (SitCssStyleChange      *change);

SitCssStyle *   sit_css_style_change_get_old_style      (SitCssStyleChange      *change);
SitCssStyle *   sit_css_style_change_get_new_style      (SitCssStyleChange      *change);

gboolean        sit_css_style_change_has_change         (SitCssStyleChange      *change);
gboolean        sit_css_style_change_affects            (SitCssStyleChange      *change,
                                                         SitCssAffects           affects);
gboolean        sit_css_style_change_changes_property   (SitCssStyleChange      *change,
                                                         guint                   id);
void            sit_css_style_change_print              (SitCssStyleChange      *change, GString *string);

char *          sit_css_style_change_to_string          (SitCssStyleChange      *change);
G_END_DECLS

