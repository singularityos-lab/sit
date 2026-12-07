/* sitaccessibleattributesetprivate.h: Accessible attribute container
 *
 * Copyright 2020  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitaccessible.h"
#include "sitaccessiblevalueprivate.h"

G_BEGIN_DECLS

typedef struct _SitAccessibleAttributeSet       SitAccessibleAttributeSet;

typedef const char *(* SitAccessibleAttributeNameFunc) (int attribute);
typedef SitAccessibleValue *(* SitAccessibleAttributeDefaultFunc) (int attribute);

SitAccessibleAttributeSet *     sit_accessible_attribute_set_new                (gsize                             n_attributes,
                                                                                 SitAccessibleAttributeNameFunc    name_func,
                                                                                 SitAccessibleAttributeDefaultFunc default_func);
SitAccessibleAttributeSet *     sit_accessible_attribute_set_ref                (SitAccessibleAttributeSet  *self);
void                            sit_accessible_attribute_set_unref              (SitAccessibleAttributeSet  *self);

gsize                           sit_accessible_attribute_set_get_length         (SitAccessibleAttributeSet  *self);

gboolean                        sit_accessible_attribute_set_add                (SitAccessibleAttributeSet  *self,
                                                                                 int                         attribute,
                                                                                 SitAccessibleValue         *value);
gboolean                        sit_accessible_attribute_set_remove             (SitAccessibleAttributeSet  *self,
                                                                                 int                         state);
gboolean                        sit_accessible_attribute_set_contains           (SitAccessibleAttributeSet  *self,
                                                                                 int                         state);
SitAccessibleValue *            sit_accessible_attribute_set_get_value          (SitAccessibleAttributeSet  *self,
                                                                                 int                         state);

guint                           sit_accessible_attribute_set_get_changed        (SitAccessibleAttributeSet   *self);

void                            sit_accessible_attribute_set_print              (SitAccessibleAttributeSet  *self,
                                                                                 gboolean                    only_set,
                                                                                 GString                    *string);
char *                          sit_accessible_attribute_set_to_string          (SitAccessibleAttributeSet  *self);

G_END_DECLS
