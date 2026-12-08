/* GTK - The GIMP Toolkit
 * Copyright (C) 2012 Red Hat, Inc.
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

#include <sit/sit.h>

G_BEGIN_DECLS

#define SIT_TYPE_FONT_PLANE            (sit_font_plane_get_type ())
#define SIT_FONT_PLANE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FONT_PLANE, SitFontPlane))
#define SIT_FONT_PLANE_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_FONT_PLANE, SitFontPlaneClass))
#define SIT_IS_FONT_PLANE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_COLOR_PLANE))
#define SIT_IS_FONT_PLANE_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_COLOR_PLANE))
#define SIT_FONT_PLANE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_FONT_PLANE, SitFontPlaneClass))


typedef struct _SitFontPlane         SitFontPlane;
typedef struct _SitFontPlaneClass    SitFontPlaneClass;

struct _SitFontPlane
{
  SitWidget parent_instance;

  SitAdjustment *weight_adj;
  SitAdjustment *width_adj;

  SitGesture *drag_gesture;
};

struct _SitFontPlaneClass
{
  SitWidgetClass parent_class;

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};


GType       sit_font_plane_get_type (void) G_GNUC_CONST;
SitWidget * sit_font_plane_new      (SitAdjustment *weight_adj,
                                     SitAdjustment *width_adj);

G_END_DECLS
