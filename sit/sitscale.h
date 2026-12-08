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

#include <sit/sitrange.h>


G_BEGIN_DECLS

#define SIT_TYPE_SCALE            (sit_scale_get_type ())
#define SIT_SCALE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SCALE, SitScale))
#define SIT_SCALE_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_SCALE, SitScaleClass))
#define SIT_IS_SCALE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SCALE))
#define SIT_IS_SCALE_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_SCALE))
#define SIT_SCALE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_SCALE, SitScaleClass))


typedef struct _SitScale              SitScale;
typedef struct _SitScaleClass         SitScaleClass;

struct _SitScale
{
  SitRange parent_instance;
};

struct _SitScaleClass
{
  SitRangeClass parent_class;

  void (* get_layout_offsets) (SitScale *scale,
                               int      *x,
                               int      *y);

  /*< private >*/

  gpointer padding[8];
};


/**
 * SitScaleFormatValueFunc:
 * @scale: The `SitScale`
 * @value: The numeric value to format
 * @user_data: (closure): user data
 *
 * Function that formats the value of a scale.
 *
 * See [method@Sit.Scale.set_format_value_func].
 *
 * Returns: (not nullable): A newly allocated string describing a textual representation
 *   of the given numerical value.
 */
typedef char * (*SitScaleFormatValueFunc) (SitScale *scale,
                                           double    value,
                                           gpointer  user_data);


GDK_AVAILABLE_IN_ALL
GType             sit_scale_get_type           (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget       * sit_scale_new                (SitOrientation   orientation,
                                                SitAdjustment   *adjustment);
GDK_AVAILABLE_IN_ALL
SitWidget       * sit_scale_new_with_range     (SitOrientation   orientation,
                                                double           min,
                                                double           max,
                                                double           step);
GDK_AVAILABLE_IN_ALL
void              sit_scale_set_digits         (SitScale        *scale,
                                                int              digits);
GDK_AVAILABLE_IN_ALL
int               sit_scale_get_digits         (SitScale        *scale);
GDK_AVAILABLE_IN_ALL
void              sit_scale_set_draw_value     (SitScale        *scale,
                                                gboolean         draw_value);
GDK_AVAILABLE_IN_ALL
gboolean          sit_scale_get_draw_value     (SitScale        *scale);
GDK_AVAILABLE_IN_ALL
void              sit_scale_set_has_origin     (SitScale        *scale,
                                                gboolean         has_origin);
GDK_AVAILABLE_IN_ALL
gboolean          sit_scale_get_has_origin     (SitScale        *scale);
GDK_AVAILABLE_IN_ALL
void              sit_scale_set_value_pos      (SitScale        *scale,
                                                SitPositionType  pos);
GDK_AVAILABLE_IN_ALL
SitPositionType   sit_scale_get_value_pos      (SitScale        *scale);

GDK_AVAILABLE_IN_ALL
PangoLayout     * sit_scale_get_layout         (SitScale        *scale);
GDK_AVAILABLE_IN_ALL
void              sit_scale_get_layout_offsets (SitScale        *scale,
                                                int             *x,
                                                int             *y);

GDK_AVAILABLE_IN_ALL
void              sit_scale_add_mark           (SitScale        *scale,
                                                double           value,
                                                SitPositionType  position,
                                                const char      *markup);
GDK_AVAILABLE_IN_ALL
void              sit_scale_clear_marks        (SitScale        *scale);

GDK_AVAILABLE_IN_ALL
void              sit_scale_set_format_value_func (SitScale                *scale,
                                                   SitScaleFormatValueFunc  func,
                                                   gpointer                 user_data,
                                                   GDestroyNotify           destroy_notify);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitScale, g_object_unref)

G_END_DECLS

