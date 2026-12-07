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

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_PROGRESS_BAR            (sit_progress_bar_get_type ())
#define SIT_PROGRESS_BAR(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PROGRESS_BAR, SitProgressBar))
#define SIT_IS_PROGRESS_BAR(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PROGRESS_BAR))


typedef struct _SitProgressBar              SitProgressBar;


GDK_AVAILABLE_IN_ALL
GType      sit_progress_bar_get_type             (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget* sit_progress_bar_new                  (void);

GDK_AVAILABLE_IN_ALL
void       sit_progress_bar_pulse                (SitProgressBar *pbar);
GDK_AVAILABLE_IN_ALL
void       sit_progress_bar_set_text             (SitProgressBar *pbar,
                                                  const char     *text);
GDK_AVAILABLE_IN_ALL
void       sit_progress_bar_set_fraction         (SitProgressBar *pbar,
                                                  double          fraction);

GDK_AVAILABLE_IN_ALL
void       sit_progress_bar_set_pulse_step       (SitProgressBar *pbar,
                                                  double          fraction);
GDK_AVAILABLE_IN_ALL
void       sit_progress_bar_set_inverted         (SitProgressBar *pbar,
                                                  gboolean        inverted);

GDK_AVAILABLE_IN_ALL
const char *      sit_progress_bar_get_text       (SitProgressBar *pbar);
GDK_AVAILABLE_IN_ALL
double             sit_progress_bar_get_fraction   (SitProgressBar *pbar);
GDK_AVAILABLE_IN_ALL
double             sit_progress_bar_get_pulse_step (SitProgressBar *pbar);

GDK_AVAILABLE_IN_ALL
gboolean           sit_progress_bar_get_inverted    (SitProgressBar *pbar);
GDK_AVAILABLE_IN_ALL
void               sit_progress_bar_set_ellipsize (SitProgressBar     *pbar,
                                                   PangoEllipsizeMode  mode);
GDK_AVAILABLE_IN_ALL
PangoEllipsizeMode sit_progress_bar_get_ellipsize (SitProgressBar     *pbar);

GDK_AVAILABLE_IN_ALL
void               sit_progress_bar_set_show_text (SitProgressBar     *pbar,
                                                   gboolean            show_text);
GDK_AVAILABLE_IN_ALL
gboolean           sit_progress_bar_get_show_text (SitProgressBar     *pbar);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitProgressBar, g_object_unref)

G_END_DECLS

