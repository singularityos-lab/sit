/*
 * sitoverlay.h
 * This file is part of gtk
 *
 * Copyright (C) 2011 - Ignacio Casal Quinteiro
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_OVERLAY             (sit_overlay_get_type ())
#define SIT_OVERLAY(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_OVERLAY, SitOverlay))
#define SIT_IS_OVERLAY(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_OVERLAY))

typedef struct _SitOverlay         SitOverlay;

GDK_AVAILABLE_IN_ALL
GType      sit_overlay_get_type    (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget *sit_overlay_new         (void);
GDK_AVAILABLE_IN_ALL
void       sit_overlay_add_overlay (SitOverlay *overlay,
                                    SitWidget  *widget);
GDK_AVAILABLE_IN_ALL
void       sit_overlay_remove_overlay (SitOverlay *overlay,
                                       SitWidget  *widget);

GDK_AVAILABLE_IN_ALL
void                  sit_overlay_set_child (SitOverlay *overlay,
                                             SitWidget  *child);
GDK_AVAILABLE_IN_ALL
SitWidget *           sit_overlay_get_child (SitOverlay *overlay);

GDK_AVAILABLE_IN_ALL
gboolean   sit_overlay_get_measure_overlay (SitOverlay *overlay,
                                            SitWidget  *widget);
GDK_AVAILABLE_IN_ALL
void       sit_overlay_set_measure_overlay (SitOverlay *overlay,
                                            SitWidget  *widget,
                                            gboolean    measure);
GDK_AVAILABLE_IN_ALL
gboolean   sit_overlay_get_clip_overlay    (SitOverlay *overlay,
                                            SitWidget  *widget);
GDK_AVAILABLE_IN_ALL
void       sit_overlay_set_clip_overlay    (SitOverlay *overlay,
                                            SitWidget  *widget,
                                            gboolean    clip_overlay);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitOverlay, g_object_unref)

G_END_DECLS

