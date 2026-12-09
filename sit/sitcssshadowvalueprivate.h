/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
 *
 * Author: Cosimo Cecchi <cosimoc@gnome.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <cairo.h>
#include <pango/pango.h>

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sitborder.h"
#include "sittypes.h"
#include "sitcssvalueprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sit/display/sitcolorprivate.h"

G_BEGIN_DECLS

SitCssValue *   sit_css_shadow_value_new_none         (void);
SitCssValue *   sit_css_shadow_value_new_filter       (const SitCssValue        *other);

SitCssValue *   sit_css_shadow_value_parse            (SitCssParser             *parser,
                                                       gboolean                  box_shadow_mode);
SitCssValue *   sit_css_shadow_value_parse_filter     (SitCssParser             *parser);

void            sit_css_shadow_value_get_extents      (const SitCssValue        *shadow,
                                                       SitBorder                *border);
void            sit_css_shadow_value_snapshot_outset  (const SitCssValue        *shadow,
                                                       SitSnapshot              *snapshot,
                                                       const SitRoundedRect     *border_box);
void            sit_css_shadow_value_snapshot_inset   (const SitCssValue        *shadow,
                                                       SitSnapshot              *snapshot,
                                                       const SitRoundedRect     *padding_box);

gboolean        sit_css_shadow_value_is_clear         (const SitCssValue        *shadow) G_GNUC_PURE;
gboolean        sit_css_shadow_value_is_none          (const SitCssValue        *shadow) G_GNUC_PURE;

gboolean        sit_css_shadow_value_push_snapshot    (const SitCssValue        *value,
                                                       SitSnapshot              *snapshot);
void            sit_css_shadow_value_pop_snapshot     (const SitCssValue        *value,
                                                       SitSnapshot              *snapshot);

guint           sit_css_shadow_value_get_n_shadows    (const SitCssValue        *value);

void            sit_css_shadow_value_get_offset       (const SitCssValue        *value,
                                                       guint                     n,
                                                       graphene_point_t         *offset);

void            sit_css_shadow_value_get_color        (const SitCssValue        *value,
                                                       guint                     n,
                                                       SitColor                 *color);

double          sit_css_shadow_value_get_radius       (const SitCssValue        *value,
                                                       guint                     n);

G_END_DECLS

