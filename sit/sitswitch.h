/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2010  Intel Corporation
 * Copyright (C) 2010  RedHat, Inc.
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
 * Author:
 *      Emmanuele Bassi <ebassi@linux.intel.com>
 *      Matthias Clasen <mclasen@redhat.com>
 *
 * Based on similar code from Mx.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_SWITCH                 (sit_switch_get_type ())
#define SIT_SWITCH(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SWITCH, SitSwitch))
#define SIT_IS_SWITCH(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SWITCH))

typedef struct _SitSwitch               SitSwitch;


SIT_AVAILABLE_IN_ALL
GType sit_switch_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_switch_new          (void);

SIT_AVAILABLE_IN_ALL
void            sit_switch_set_active   (SitSwitch *self,
                                         gboolean   is_active);
SIT_AVAILABLE_IN_ALL
gboolean        sit_switch_get_active   (SitSwitch *self);

SIT_AVAILABLE_IN_ALL
void            sit_switch_set_state   (SitSwitch *self,
                                        gboolean   state);
SIT_AVAILABLE_IN_ALL
gboolean        sit_switch_get_state   (SitSwitch *self);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSwitch, g_object_unref)

G_END_DECLS

