/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * SIT Calendar Widget
 * Copyright (C) 1998 Cesar Miquel and Shawn T. Amundson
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_CALENDAR                  (sit_calendar_get_type ())
#define SIT_CALENDAR(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CALENDAR, SitCalendar))
#define SIT_IS_CALENDAR(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CALENDAR))


typedef struct _SitCalendar	       SitCalendar;

SIT_AVAILABLE_IN_ALL
GType	   sit_calendar_get_type	(void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget* sit_calendar_new		(void);

SIT_DEPRECATED_IN_4_20_FOR (sit_calendar_set_date)
void          sit_calendar_select_day                  (SitCalendar *self,
                                                        GDateTime   *date);

SIT_AVAILABLE_IN_ALL
void       sit_calendar_mark_day	(SitCalendar *calendar,
					 guint	      day);
SIT_AVAILABLE_IN_ALL
void       sit_calendar_unmark_day	(SitCalendar *calendar,
					 guint	      day);
SIT_AVAILABLE_IN_ALL
void	   sit_calendar_clear_marks	(SitCalendar *calendar);

SIT_AVAILABLE_IN_ALL
void          sit_calendar_set_show_week_numbers       (SitCalendar *self,
                                                        gboolean     value);
SIT_AVAILABLE_IN_ALL
gboolean      sit_calendar_get_show_week_numbers       (SitCalendar *self);
SIT_AVAILABLE_IN_ALL
void          sit_calendar_set_show_heading            (SitCalendar *self,
                                                        gboolean     value);
SIT_AVAILABLE_IN_ALL
gboolean      sit_calendar_get_show_heading            (SitCalendar *self);
SIT_AVAILABLE_IN_ALL
void          sit_calendar_set_show_day_names          (SitCalendar *self,
                                                        gboolean     value);
SIT_AVAILABLE_IN_ALL
gboolean      sit_calendar_get_show_day_names          (SitCalendar *self);

SIT_AVAILABLE_IN_4_14
void          sit_calendar_set_day                     (SitCalendar *self,
                                                        int          day);

SIT_AVAILABLE_IN_4_14
int           sit_calendar_get_day                     (SitCalendar *self);

SIT_AVAILABLE_IN_4_14
void          sit_calendar_set_month                   (SitCalendar *self,
                                                        int          month);

SIT_AVAILABLE_IN_4_14
int           sit_calendar_get_month                   (SitCalendar *self);

SIT_AVAILABLE_IN_4_14
void          sit_calendar_set_year                    (SitCalendar *self,
                                                        int          year);

SIT_AVAILABLE_IN_4_14
int           sit_calendar_get_year                    (SitCalendar *self);

SIT_AVAILABLE_IN_4_20
void          sit_calendar_set_date                    (SitCalendar *self,
                                                        GDateTime   *date);
SIT_AVAILABLE_IN_ALL
GDateTime *   sit_calendar_get_date                    (SitCalendar *self);

SIT_AVAILABLE_IN_ALL
gboolean   sit_calendar_get_day_is_marked      (SitCalendar    *calendar,
                                                guint           day);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCalendar, g_object_unref)

G_END_DECLS

