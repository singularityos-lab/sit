/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * sitorientable.h
 * Copyright (C) 2008 Imendio AB
 * Contact: Michael Natterer <mitch@imendio.com>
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

#define SIT_TYPE_ORIENTABLE             (sit_orientable_get_type ())
#define SIT_ORIENTABLE(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ORIENTABLE, SitOrientable))
#define SIT_IS_ORIENTABLE(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ORIENTABLE))
#define SIT_ORIENTABLE_GET_IFACE(inst)  (G_TYPE_INSTANCE_GET_INTERFACE ((inst), SIT_TYPE_ORIENTABLE, SitOrientableIface))

typedef struct _SitOrientable       SitOrientable;         /* Dummy typedef */
typedef struct _SitOrientableIface  SitOrientableIface;

struct _SitOrientableIface
{
  GTypeInterface base_iface;
};


GDK_AVAILABLE_IN_ALL
GType          sit_orientable_get_type        (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
void           sit_orientable_set_orientation (SitOrientable  *orientable,
                                               SitOrientation  orientation);
GDK_AVAILABLE_IN_ALL
SitOrientation sit_orientable_get_orientation (SitOrientable  *orientable);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitOrientable, g_object_unref)

G_END_DECLS

