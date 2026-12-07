/* sitaccessible.h: Accessible interface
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

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <glib-object.h>
#include <sit/sittypes.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

#define SIT_TYPE_ACCESSIBLE (sit_accessible_get_type())

GDK_AVAILABLE_IN_4_10
G_DECLARE_INTERFACE (SitAccessible, sit_accessible, SIT, ACCESSIBLE, GObject)

/**
 * SitAccessiblePlatformState:
 * @SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSABLE: whether the accessible can be focused
 * @SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSED: whether the accessible has focus
 * @SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE: whether the accessible is active
 *
 * The various platform states which can be queried
 * using [method@Sit.Accessible.get_platform_state].
 *
 * Since: 4.10
 */
typedef enum {
  SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSABLE,
  SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSED,
  SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE
} SitAccessiblePlatformState;

/**
 * SitAccessibleInterface:
 * @get_at_context: retrieve the platform-specific accessibility context
 *   for the accessible implementation
 * @get_platform_state: retrieve the accessible state
 *
 * The common interface for accessible objects.
 *
 * Since: 4.10
 */
struct _SitAccessibleInterface
{
  GTypeInterface g_iface;

  /**
   * SitAccessibleInterface::get_at_context:
   * @self: an accessible object
   *
   * Retrieves the platform-specific accessibility context for the
   * accessible implementation.
   *
   * Returns: (transfer full) (nullable): the accessibility context
   *
   * Since: 4.10
   */
  SitATContext * (* get_at_context) (SitAccessible *self);

  /**
   * SitAccessibleInterface::get_platform_state:
   * @self: an accessible object
   * @state: the state to query
   *
   * Checks if the given @state applies to the accessible object.
   *
   * Returns: true if the @state is set, and false otherwise
   *
   * Since: 4.10
   */
  gboolean (* get_platform_state) (SitAccessible              *self,
                                   SitAccessiblePlatformState  state);

  /**
   * SitAccessibleInterface::get_accessible_parent:
   * @self: an accessible object
   *
   * Retrieves the accessible parent of an accessible object.
   *
   * This virtual function should return `NULL` for top level objects.
   *
   * Returns: (nullable) (transfer full): the accessible parent
   *
   * Since: 4.10
   */
  SitAccessible * (* get_accessible_parent) (SitAccessible *self);

  /**
   * SitaccessibleInterface::get_first_accessible_child:
   * @self: an accessible object
   *
   * Retrieves the first accessible child of an accessible object.
   *
   * Returns: (transfer full) (nullable): an accessible object
   *
   * Since: 4.10
   */
  SitAccessible * (* get_first_accessible_child) (SitAccessible *self);

  /**
   * SitaccessibleInterface::get_next_accessible_sibling:
   * @self: an accessible object
   *
   * Retrieves the next accessible sibling of an accessible object.
   *
   * Returns: (transfer full) (nullable): an accessible object
   *
   * Since: 4.10
   */
  SitAccessible * (* get_next_accessible_sibling) (SitAccessible *self);

  /**
   * SitAccessibleInterface::get_bounds:
   * @self: an accessible object
   * @x: (out): the horizontal coordinate of a rectangle
   * @y: (out): the vertical coordinate of a rectangle
   * @width: (out): the width of a rectangle
   * @height: (out): the height of a rectangle
   *
   * Retrieves the dimensions and position of an accessible object in its
   * parent's coordinate space, if those values can be determined.
   *
   * For top level accessible objects, the X and Y coordinates are always
   * going to be set to zero.
   *
   * Returns: true if the values are value, and false otherwise
   */
  gboolean (* get_bounds) (SitAccessible *self,
                           int           *x,
                           int           *y,
                           int           *width,
                           int           *height);

  /**
   * SitAccessibleIface::get_accessible_id:
   * @self: an accessible object
   *
   * Retrieves the accessible identifier for the accessible object.
   *
   * Returns: (transfer full) (nullable): the accessible identifier
   *
   * Since: 4.22
   */
  char * (* get_accessible_id) (SitAccessible *self);
};

/**
 * SitAccessibleList:
 *
 * Wraps a list of references to [iface@Sit.Accessible] objects.
 *
 * Since: 4.14
 */
typedef struct _SitAccessibleList SitAccessibleList;

GDK_AVAILABLE_IN_ALL
SitATContext *  sit_accessible_get_at_context   (SitAccessible *self);

GDK_AVAILABLE_IN_4_10
gboolean sit_accessible_get_platform_state (SitAccessible              *self,
                                            SitAccessiblePlatformState  state);

GDK_AVAILABLE_IN_4_10
SitAccessible * sit_accessible_get_accessible_parent (SitAccessible *self);

GDK_AVAILABLE_IN_4_10
void sit_accessible_set_accessible_parent (SitAccessible *self,
                                           SitAccessible *parent,
                                           SitAccessible *next_sibling);

GDK_AVAILABLE_IN_4_10
SitAccessible * sit_accessible_get_first_accessible_child (SitAccessible *self);

GDK_AVAILABLE_IN_4_10
SitAccessible * sit_accessible_get_next_accessible_sibling (SitAccessible *self);
GDK_AVAILABLE_IN_4_10
void sit_accessible_update_next_accessible_sibling (SitAccessible *self,
                                                    SitAccessible *new_sibling);


GDK_AVAILABLE_IN_4_10
gboolean sit_accessible_get_bounds (SitAccessible *self,
                                    int           *x,
                                    int           *y,
                                    int           *width,
                                    int           *height);

GDK_AVAILABLE_IN_4_22
char * sit_accessible_get_accessible_id (SitAccessible *self);

GDK_AVAILABLE_IN_ALL
SitAccessibleRole sit_accessible_get_accessible_role (SitAccessible *self);

GDK_AVAILABLE_IN_ALL
void sit_accessible_update_state (SitAccessible      *self,
                                  SitAccessibleState  first_state,
                                  ...);
GDK_AVAILABLE_IN_ALL
void sit_accessible_update_property (SitAccessible         *self,
                                     SitAccessibleProperty  first_property,
                                     ...);
GDK_AVAILABLE_IN_ALL
void sit_accessible_update_relation (SitAccessible         *self,
                                     SitAccessibleRelation  first_relation,
                                     ...);
GDK_AVAILABLE_IN_ALL
void sit_accessible_update_state_value (SitAccessible      *self,
                                        int                 n_states,
                                        SitAccessibleState  states[],
                                        const GValue        values[]);
GDK_AVAILABLE_IN_ALL
void sit_accessible_update_property_value (SitAccessible         *self,
                                           int                    n_properties,
                                           SitAccessibleProperty  properties[],
                                           const GValue           values[]);
GDK_AVAILABLE_IN_ALL
void sit_accessible_update_relation_value (SitAccessible         *self,
                                           int                    n_relations,
                                           SitAccessibleRelation  relations[],
                                           const GValue           values[]);
GDK_AVAILABLE_IN_ALL
void sit_accessible_reset_state (SitAccessible      *self,
                                 SitAccessibleState  state);
GDK_AVAILABLE_IN_ALL
void sit_accessible_reset_property (SitAccessible         *self,
                                    SitAccessibleProperty  property);
GDK_AVAILABLE_IN_ALL
void sit_accessible_reset_relation (SitAccessible         *self,
                                    SitAccessibleRelation  relation);

GDK_AVAILABLE_IN_ALL
void sit_accessible_state_init_value (SitAccessibleState  state,
                                      GValue             *value);
GDK_AVAILABLE_IN_ALL
void sit_accessible_property_init_value (SitAccessibleProperty  property,
                                         GValue                *value);
GDK_AVAILABLE_IN_ALL
void sit_accessible_relation_init_value (SitAccessibleRelation  relation,
                                         GValue                *value);

#define SIT_ACCESSIBLE_LIST (sit_accessible_list_get_type())

GDK_AVAILABLE_IN_4_14
GType sit_accessible_list_get_type (void);

GDK_AVAILABLE_IN_4_14
GList * sit_accessible_list_get_objects (SitAccessibleList *accessible_list);

GDK_AVAILABLE_IN_4_14
SitAccessibleList * sit_accessible_list_new_from_list (GList *list);

GDK_AVAILABLE_IN_4_14
SitAccessibleList * sit_accessible_list_new_from_array (SitAccessible **accessibles,
                                                        gsize           n_accessibles);

GDK_AVAILABLE_IN_4_14
void sit_accessible_announce (SitAccessible                     *self,
                              const char                        *message,
                              SitAccessibleAnnouncementPriority  priority);

GDK_AVAILABLE_IN_4_18
void sit_accessible_update_platform_state (SitAccessible              *self,
                                           SitAccessiblePlatformState  state);

G_END_DECLS
