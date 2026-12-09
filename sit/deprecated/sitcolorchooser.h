/* GTK - The GIMP Toolkit
 *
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_COLOR_CHOOSER                  (sit_color_chooser_get_type ())
#define SIT_COLOR_CHOOSER(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_COLOR_CHOOSER, SitColorChooser))
#define SIT_IS_COLOR_CHOOSER(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_COLOR_CHOOSER))
#define SIT_COLOR_CHOOSER_GET_IFACE(inst)       (G_TYPE_INSTANCE_GET_INTERFACE ((inst), SIT_TYPE_COLOR_CHOOSER, SitColorChooserInterface))

typedef struct _SitColorChooser          SitColorChooser;
typedef struct _SitColorChooserInterface SitColorChooserInterface;

struct _SitColorChooserInterface
{
  GTypeInterface base_interface;

  /* Methods */
  void (* get_rgba)    (SitColorChooser *chooser,
                        SitRGBA         *color);
  void (* set_rgba)    (SitColorChooser *chooser,
                        const SitRGBA   *color);

  void (* add_palette) (SitColorChooser *chooser,
                        SitOrientation   orientation,
                        int              colors_per_line,
                        int              n_colors,
                        SitRGBA         *colors);

  /* Signals */
  void (* color_activated) (SitColorChooser *chooser,
                            const SitRGBA   *color);

  /*< private >*/
  /* Padding; remove in SIT-next */
  gpointer padding[12];
};

SIT_AVAILABLE_IN_ALL
GType    sit_color_chooser_get_type        (void) G_GNUC_CONST;

SIT_DEPRECATED_IN_4_10
void     sit_color_chooser_get_rgba       (SitColorChooser *chooser,
                                           SitRGBA         *color);
SIT_DEPRECATED_IN_4_10
void     sit_color_chooser_set_rgba       (SitColorChooser *chooser,
                                           const SitRGBA   *color);
SIT_DEPRECATED_IN_4_10
gboolean sit_color_chooser_get_use_alpha  (SitColorChooser *chooser);

SIT_DEPRECATED_IN_4_10
void     sit_color_chooser_set_use_alpha  (SitColorChooser *chooser,
                                           gboolean         use_alpha);

SIT_DEPRECATED_IN_4_10
void     sit_color_chooser_add_palette    (SitColorChooser *chooser,
                                           SitOrientation   orientation,
                                           int              colors_per_line,
                                           int              n_colors,
                                           SitRGBA         *colors);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitColorChooser, g_object_unref)

G_END_DECLS

