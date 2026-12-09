/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
 *
 * Authors: Cosimo Cecchi <cosimoc@gnome.org>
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

#include "sit/sitimage.h"
#include "sit/sittypes.h"

#include "sitcssnodeprivate.h"
#include "sitimagedefinitionprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_ICON_HELPER (sit_icon_helper_get_type())

G_DECLARE_FINAL_TYPE(SitIconHelper, sit_icon_helper, SIT, ICON_HELPER, GObject)

SitIconHelper *sit_icon_helper_new (SitCssNode    *css_node,
                                    SitWidget     *owner);

void _sit_icon_helper_clear (SitIconHelper *self);

gboolean _sit_icon_helper_get_is_empty (SitIconHelper *self);

void _sit_icon_helper_set_definition (SitIconHelper *self,
                                      SitImageDefinition *def);
void _sit_icon_helper_set_gicon (SitIconHelper *self,
                                 GIcon *gicon);

void _sit_icon_helper_set_icon_name (SitIconHelper *self,
                                     const char *icon_name);
void _sit_icon_helper_set_paintable (SitIconHelper *self,
				     SitPaintable  *paintable);

gboolean _sit_icon_helper_set_pixel_size   (SitIconHelper *self,
                                            int            pixel_size);
gboolean _sit_icon_helper_set_use_fallback (SitIconHelper *self,
                                            gboolean       use_fallback);

SitImageType _sit_icon_helper_get_storage_type (SitIconHelper *self);
int _sit_icon_helper_get_pixel_size (SitIconHelper *self);
gboolean _sit_icon_helper_get_use_fallback (SitIconHelper *self);

GIcon *_sit_icon_helper_peek_gicon (SitIconHelper *self);
SitPaintable *_sit_icon_helper_peek_paintable (SitIconHelper *self);

SitImageDefinition *sit_icon_helper_get_definition (SitIconHelper *self);
const char *_sit_icon_helper_get_icon_name (SitIconHelper *self);

int sit_icon_helper_get_size (SitIconHelper *self);

void      sit_icon_helper_invalidate (SitIconHelper *self);
void      sit_icon_helper_invalidate_for_change (SitIconHelper     *self,
                                                 SitCssStyleChange *change);

void      sit_icon_size_set_style_classes (SitCssNode  *cssnode,
                                           SitIconSize  icon_size);

G_END_DECLS

