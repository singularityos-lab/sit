/* GTK - The GIMP Toolkit
 * Copyright (C) 2005 Ronald S. Bultje
 * Copyright (C) 2006, 2007 Christian Persch
 * Copyright (C) 2006 Jan Arne Petersen
 * Copyright (C) 2007 Red Hat, Inc.
 *
 * Authors:
 * - Ronald S. Bultje <rbultje@ronald.bitfreak.net>
 * - Bastien Nocera <bnocera@redhat.com>
 * - Jan Arne Petersen <jpetersen@jpetersen.org>
 * - Christian Persch <chpe@svn.gnome.org>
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
 * Modified by the GTK+ Team and others 2007.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_SCALE_BUTTON                 (sit_scale_button_get_type ())
#define SIT_SCALE_BUTTON(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SCALE_BUTTON, SitScaleButton))
#define SIT_SCALE_BUTTON_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_SCALE_BUTTON, SitScaleButtonClass))
#define SIT_IS_SCALE_BUTTON(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SCALE_BUTTON))
#define SIT_IS_SCALE_BUTTON_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_SCALE_BUTTON))
#define SIT_SCALE_BUTTON_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_SCALE_BUTTON, SitScaleButtonClass))

typedef struct _SitScaleButton        SitScaleButton;
typedef struct _SitScaleButtonClass   SitScaleButtonClass;

struct _SitScaleButton
{
  SitWidget parent_instance;
};

struct _SitScaleButtonClass
{
  SitWidgetClass parent_class;

  /* signals */
  void	(* value_changed) (SitScaleButton *button,
                           double          value);

  /*< private >*/

  gpointer padding[8];
};

GDK_AVAILABLE_IN_ALL
GType            sit_scale_button_get_type         (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget *      sit_scale_button_new              (double           min,
                                                    double           max,
                                                    double           step,
                                                    const char     **icons);
GDK_AVAILABLE_IN_ALL
void             sit_scale_button_set_icons        (SitScaleButton  *button,
                                                    const char     **icons);
GDK_AVAILABLE_IN_ALL
double           sit_scale_button_get_value        (SitScaleButton  *button);
GDK_AVAILABLE_IN_ALL
void             sit_scale_button_set_value        (SitScaleButton  *button,
                                                    double           value);
GDK_AVAILABLE_IN_ALL
SitAdjustment *  sit_scale_button_get_adjustment   (SitScaleButton  *button);
GDK_AVAILABLE_IN_ALL
void             sit_scale_button_set_adjustment   (SitScaleButton  *button,
                                                    SitAdjustment   *adjustment);
GDK_AVAILABLE_IN_ALL
SitWidget *      sit_scale_button_get_plus_button  (SitScaleButton  *button);
GDK_AVAILABLE_IN_ALL
SitWidget *      sit_scale_button_get_minus_button (SitScaleButton  *button);
GDK_AVAILABLE_IN_ALL
SitWidget *      sit_scale_button_get_popup        (SitScaleButton  *button);
GDK_AVAILABLE_IN_4_10
gboolean         sit_scale_button_get_active       (SitScaleButton  *button);
GDK_AVAILABLE_IN_4_14
gboolean         sit_scale_button_get_has_frame    (SitScaleButton  *button);
GDK_AVAILABLE_IN_4_14
void             sit_scale_button_set_has_frame    (SitScaleButton  *button,
                                                    gboolean         has_frame);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitScaleButton, g_object_unref)

G_END_DECLS

