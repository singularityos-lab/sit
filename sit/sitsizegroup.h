/* GTK - The GIMP Toolkit
 * sitsizegroup.h:
 * Copyright (C) 2000 Red Hat Software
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

#define SIT_TYPE_SIZE_GROUP            (sit_size_group_get_type ())
#define SIT_SIZE_GROUP(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SIZE_GROUP, SitSizeGroup))
#define SIT_IS_SIZE_GROUP(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SIZE_GROUP))

typedef struct _SitSizeGroup              SitSizeGroup;

struct _SitSizeGroup
{
  GObject parent_instance;
};

SIT_AVAILABLE_IN_ALL
GType            sit_size_group_get_type      (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitSizeGroup *   sit_size_group_new           (SitSizeGroupMode  mode);
SIT_AVAILABLE_IN_ALL
void             sit_size_group_set_mode      (SitSizeGroup     *size_group,
					       SitSizeGroupMode  mode);
SIT_AVAILABLE_IN_ALL
SitSizeGroupMode sit_size_group_get_mode      (SitSizeGroup     *size_group);
SIT_AVAILABLE_IN_ALL
void             sit_size_group_add_widget    (SitSizeGroup     *size_group,
					       SitWidget        *widget);
SIT_AVAILABLE_IN_ALL
void             sit_size_group_remove_widget (SitSizeGroup     *size_group,
					       SitWidget        *widget);
SIT_AVAILABLE_IN_ALL
GSList *         sit_size_group_get_widgets   (SitSizeGroup     *size_group);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitSizeGroup, g_object_unref)

G_END_DECLS

