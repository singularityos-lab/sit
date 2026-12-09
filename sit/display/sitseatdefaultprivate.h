/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2015 Red Hat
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
 *
 * Author: Carlos Garnacho <carlosg@gnome.org>
 */

#pragma once

#include "sitseat.h"
#include "sitseatprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_SEAT_DEFAULT         (sit_seat_default_get_type ())
#define SIT_SEAT_DEFAULT(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_SEAT_DEFAULT, SitSeatDefault))
#define SIT_IS_SEAT_DEFAULT(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_SEAT_DEFAULT))
#define SIT_SEAT_DEFAULT_CLASS(c)     (G_TYPE_CHECK_CLASS_CAST ((c), SIT_TYPE_SEAT_DEFAULT, SitSeatDefaultClass))
#define SIT_IS_SEAT_DEFAULT_CLASS(c)  (G_TYPE_CHECK_CLASS_TYPE ((c), SIT_TYPE_SEAT_DEFAULT))
#define SIT_SEAT_DEFAULT_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_SEAT_DEFAULT, SitSeatDefaultClass))

typedef struct _SitSeatDefault SitSeatDefault;
typedef struct _SitSeatDefaultClass SitSeatDefaultClass;

struct _SitSeatDefault
{
  SitSeat parent_instance;
};

struct _SitSeatDefaultClass
{
  SitSeatClass parent_class;
};

GType     sit_seat_default_get_type     (void) G_GNUC_CONST;

SitSeat * sit_seat_default_new_for_logical_pair         (SitDevice      *pointer,
                                                         SitDevice      *keyboard);

void      sit_seat_default_add_physical_device          (SitSeatDefault *seat,
                                                         SitDevice      *device);
void      sit_seat_default_remove_physical_device       (SitSeatDefault *seat,
                                                         SitDevice      *device);
void      sit_seat_default_add_tool                     (SitSeatDefault *seat,
                                                         SitDeviceTool  *tool);
void      sit_seat_default_remove_tool                  (SitSeatDefault *seat,
                                                         SitDeviceTool  *tool);

G_END_DECLS

