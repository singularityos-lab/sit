/* GTK - The GIMP Toolkit
 * gtktrashmonitor.h: Monitor the trash:/// folder to see if there is trash or not
 * Copyright (C) 2011 Suse
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2.1 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Federico Mena Quintero <federico@gnome.org>
 */

#pragma once

#include <gio/gio.h>

G_BEGIN_DECLS

#define SIT_TYPE_TRASH_MONITOR			(_sit_trash_monitor_get_type ())
#define SIT_TRASH_MONITOR(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TRASH_MONITOR, SitTrashMonitor))
#define SIT_TRASH_MONITOR_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TRASH_MONITOR, SitTrashMonitorClass))
#define SIT_IS_TRASH_MONITOR(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TRASH_MONITOR))
#define SIT_IS_TRASH_MONITOR_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TRASH_MONITOR))
#define SIT_TRASH_MONITOR_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TRASH_MONITOR, SitTrashMonitorClass))

typedef struct _SitTrashMonitor SitTrashMonitor;
typedef struct _SitTrashMonitorClass SitTrashMonitorClass;

GType _sit_trash_monitor_get_type (void);
SitTrashMonitor *_sit_trash_monitor_get (void);

GIcon *_sit_trash_monitor_get_icon (SitTrashMonitor *monitor);

gboolean _sit_trash_monitor_get_has_trash (SitTrashMonitor *monitor);

G_END_DECLS

