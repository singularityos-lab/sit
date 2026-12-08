/* SIT - The GIMP Drawing Kit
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2010.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

/* Uninstalled header, internal to SIT */

#pragma once

#include "sitframeclockprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_FRAME_CLOCK_IDLE            (sit_frame_clock_idle_get_type ())
#define SIT_FRAME_CLOCK_IDLE(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FRAME_CLOCK_IDLE, SitFrameClockIdle))
#define SIT_FRAME_CLOCK_IDLE_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_FRAME_CLOCK_IDLE, SitFrameClockIdleClass))
#define SIT_IS_FRAME_CLOCK_IDLE(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FRAME_CLOCK_IDLE))
#define SIT_IS_FRAME_CLOCK_IDLE_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_FRAME_CLOCK_IDLE))
#define SIT_FRAME_CLOCK_IDLE_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_FRAME_CLOCK_IDLE, SitFrameClockIdleClass))


typedef struct _SitFrameClockIdle              SitFrameClockIdle;
typedef struct _SitFrameClockIdlePrivate       SitFrameClockIdlePrivate;
typedef struct _SitFrameClockIdleClass         SitFrameClockIdleClass;

struct _SitFrameClockIdle
{
  SitFrameClock parent_instance;

  /*< private >*/
  SitFrameClockIdlePrivate *priv;
};

struct _SitFrameClockIdleClass
{
  SitFrameClockClass parent_class;
};

GType           sit_frame_clock_idle_get_type       (void) G_GNUC_CONST;

SitFrameClock *_sit_frame_clock_idle_new            (void);

G_END_DECLS

