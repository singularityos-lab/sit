/*
 * Copyright © 2018 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

typedef struct _SitSnapshotBaseClass        SitSnapshotBaseClass;

#define SIT_TYPE_SNAPSHOT_BASE               (sit_snapshot_base_get_type ())

#define SIT_SNAPSHOT_BASE(obj)               (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SNAPSHOT_BASE, SitSnapshotBase))
#define SIT_IS_SNAPSHOT_BASE(obj)            (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SNAPSHOT_BASE))

SIT_AVAILABLE_IN_ALL
GType           sit_snapshot_base_get_type   (void) G_GNUC_CONST;

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSnapshotBase, g_object_unref)

G_END_DECLS

