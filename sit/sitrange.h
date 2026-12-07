/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitborder.h>
#include <sit/sitwidget.h>


G_BEGIN_DECLS


#define SIT_TYPE_RANGE            (sit_range_get_type ())
#define SIT_RANGE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_RANGE, SitRange))
#define SIT_RANGE_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_RANGE, SitRangeClass))
#define SIT_IS_RANGE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_RANGE))
#define SIT_IS_RANGE_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_RANGE))
#define SIT_RANGE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_RANGE, SitRangeClass))

typedef struct _SitRange              SitRange;
typedef struct _SitRangeClass         SitRangeClass;

struct _SitRange
{
  SitWidget parent_instance;
};

struct _SitRangeClass
{
  SitWidgetClass parent_class;

  void (* value_changed)    (SitRange     *range);
  void (* adjust_bounds)    (SitRange     *range,
                             double	   new_value);

  /* action signals for keybindings */
  void (* move_slider)      (SitRange     *range,
                             SitScrollType scroll);

  /* Virtual functions */
  void (* get_range_border) (SitRange     *range,
                             SitBorder    *border_);

  gboolean (* change_value) (SitRange     *range,
                             SitScrollType scroll,
                             double        new_value);

  /*< private > */

  gpointer padding[8];
};


GDK_AVAILABLE_IN_ALL
GType              sit_range_get_type                      (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
void               sit_range_set_adjustment                (SitRange      *range,
                                                            SitAdjustment *adjustment);
GDK_AVAILABLE_IN_ALL
SitAdjustment*     sit_range_get_adjustment                (SitRange      *range);

GDK_AVAILABLE_IN_ALL
void               sit_range_set_inverted                  (SitRange      *range,
                                                            gboolean       setting);
GDK_AVAILABLE_IN_ALL
gboolean           sit_range_get_inverted                  (SitRange      *range);

GDK_AVAILABLE_IN_ALL
void               sit_range_set_flippable                 (SitRange      *range,
                                                            gboolean       flippable);
GDK_AVAILABLE_IN_ALL
gboolean           sit_range_get_flippable                 (SitRange      *range);

GDK_AVAILABLE_IN_ALL
void               sit_range_set_slider_size_fixed         (SitRange      *range,
                                                            gboolean       size_fixed);
GDK_AVAILABLE_IN_ALL
gboolean           sit_range_get_slider_size_fixed         (SitRange      *range);

GDK_AVAILABLE_IN_ALL
void               sit_range_get_range_rect                (SitRange      *range,
                                                            GdkRectangle  *range_rect);
GDK_AVAILABLE_IN_ALL
void               sit_range_get_slider_range              (SitRange      *range,
                                                            int           *slider_start,
                                                            int           *slider_end);

GDK_AVAILABLE_IN_ALL
void               sit_range_set_increments                (SitRange      *range,
                                                            double         step,
                                                            double         page);
GDK_AVAILABLE_IN_ALL
void               sit_range_set_range                     (SitRange      *range,
                                                            double         min,
                                                            double         max);
GDK_AVAILABLE_IN_ALL
void               sit_range_set_value                     (SitRange      *range,
                                                            double         value);
GDK_AVAILABLE_IN_ALL
double             sit_range_get_value                     (SitRange      *range);

GDK_AVAILABLE_IN_ALL
void               sit_range_set_show_fill_level           (SitRange      *range,
                                                            gboolean       show_fill_level);
GDK_AVAILABLE_IN_ALL
gboolean           sit_range_get_show_fill_level           (SitRange      *range);
GDK_AVAILABLE_IN_ALL
void               sit_range_set_restrict_to_fill_level    (SitRange      *range,
                                                            gboolean       restrict_to_fill_level);
GDK_AVAILABLE_IN_ALL
gboolean           sit_range_get_restrict_to_fill_level    (SitRange      *range);
GDK_AVAILABLE_IN_ALL
void               sit_range_set_fill_level                (SitRange      *range,
                                                            double         fill_level);
GDK_AVAILABLE_IN_ALL
double             sit_range_get_fill_level                (SitRange      *range);
GDK_AVAILABLE_IN_ALL
void               sit_range_set_round_digits              (SitRange      *range,
                                                            int            round_digits);
GDK_AVAILABLE_IN_ALL
int                 sit_range_get_round_digits              (SitRange      *range);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRange, g_object_unref)

G_END_DECLS


