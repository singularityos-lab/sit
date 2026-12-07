/* sitaccessible.c: Accessible interface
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

/**
 * SitAccessible:
 *
 * An interface for describing UI elements for Assistive Technologies.
 *
 * Every accessible implementation has:
 *
 *  - a “role”, represented by a value of the [enum@Sit.AccessibleRole] enumeration
 *  - “attributes”, represented by a set of [enum@Sit.AccessibleState],
 *    [enum@Sit.AccessibleProperty] and [enum@Sit.AccessibleRelation] values
 *
 * The role cannot be changed after instantiating a `SitAccessible`
 * implementation.
 *
 * The attributes are updated every time a UI element's state changes in
 * a way that should be reflected by assistive technologies. For instance,
 * if a `SitWidget` visibility changes, the %SIT_ACCESSIBLE_STATE_HIDDEN
 * state will also change to reflect the [property@Sit.Widget:visible] property.
 *
 * Every accessible implementation is part of a tree of accessible objects.
 * Normally, this tree corresponds to the widget tree, but can be customized
 * by reimplementing the [vfunc@Sit.Accessible.get_accessible_parent],
 * [vfunc@Sit.Accessible.get_first_accessible_child] and
 * [vfunc@Sit.Accessible.get_next_accessible_sibling] virtual functions.
 *
 * Note that you can not create a top-level accessible object as of now,
 * which means that you must always have a parent accessible object.
 *
 * Also note that when an accessible object does not correspond to a widget,
 * and it has children, whose implementation you don't control,
 * it is necessary to ensure the correct shape of the a11y tree
 * by calling [method@Sit.Accessible.set_accessible_parent] and
 * updating the sibling by [method@Sit.Accessible.update_next_accessible_sibling].
 */

#include "config.h"

#include "sitaccessibleprivate.h"

#include "sitatcontextprivate.h"
#include "siteditable.h"
#include "sitenums.h"
#include "sittext.h"
#include "sittypebuiltins.h"
#include "sitwidget.h"

#include <glib/gi18n-lib.h>

#include <stdarg.h>

G_DEFINE_INTERFACE (SitAccessible, sit_accessible, G_TYPE_OBJECT)

static char *
sit_accessible_default_get_accessible_id (SitAccessible *self)
{
  return NULL;
}

static void
sit_accessible_default_init (SitAccessibleInterface *iface)
{
  /**
   * SitAccessible:accessible-role:
   *
   * The accessible role of the given `SitAccessible` implementation.
   *
   * The accessible role cannot be changed once set.
   */
  GParamSpec *pspec =
    g_param_spec_enum ("accessible-role", NULL, NULL,
                       SIT_TYPE_ACCESSIBLE_ROLE,
                       SIT_ACCESSIBLE_ROLE_NONE,
                       G_PARAM_READWRITE |
                       G_PARAM_STATIC_STRINGS);

  g_object_interface_install_property (iface, pspec);

  iface->get_accessible_id = sit_accessible_default_get_accessible_id;
}

/**
 * sit_accessible_get_at_context:
 * @self: an accessible object
 *
 * Retrieves the implementation for the given accessible object.
 *
 * Returns: (transfer full): the accessible implementation object
 *
 * Since: 4.10
 */
SitATContext *
sit_accessible_get_at_context (SitAccessible *self)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (self), NULL);

  return SIT_ACCESSIBLE_GET_IFACE (self)->get_at_context (self);
}

/**
 * sit_accessible_get_accessible_parent:
 * @self: an accessible object
 *
 * Retrieves the accessible parent for an accessible object.
 *
 * This function returns `NULL` for top level widgets.
 *
 * Returns: (transfer full) (nullable): the accessible parent
 *
 * Since: 4.10
 */
SitAccessible *
sit_accessible_get_accessible_parent (SitAccessible *self)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (self), NULL);

  SitATContext *context;
  SitAccessible *parent = NULL;

  context = sit_accessible_get_at_context (self);
  if (context != NULL)
    {
      parent = sit_at_context_get_accessible_parent (context);
      g_object_unref (context);
    }

  if (parent != NULL)
    return g_object_ref (parent);
  else
    return SIT_ACCESSIBLE_GET_IFACE (self)->get_accessible_parent (self);
}

/**
 * sit_accessible_set_accessible_parent:
 * @self: an accessible object
 * @parent: (nullable): the parent accessible object
 * @next_sibling: (nullable): the sibling accessible object
 *
 * Sets the parent and sibling of an accessible object.
 *
 * This function is meant to be used by accessible implementations that are
 * not part of the widget hierarchy, and but act as a logical bridge between
 * widgets. For instance, if a widget creates an object that holds metadata
 * for each child, and you want that object to implement the `SitAccessible`
 * interface, you will use this function to ensure that the parent of each
 * child widget is the metadata object, and the parent of each metadata
 * object is the container widget.
 *
 * Since: 4.10
 */
void
sit_accessible_set_accessible_parent (SitAccessible *self,
                                      SitAccessible *parent,
                                      SitAccessible *next_sibling)
{
  g_return_if_fail (SIT_IS_ACCESSIBLE (self));
  g_return_if_fail (parent == NULL || SIT_IS_ACCESSIBLE (parent));
  g_return_if_fail (next_sibling == NULL || SIT_IS_ACCESSIBLE (next_sibling));

  SitATContext *context;

  context = sit_accessible_get_at_context (self);
  if (context != NULL)
    {
      sit_at_context_set_accessible_parent (context, parent);
      sit_at_context_set_next_accessible_sibling (context, next_sibling);
      g_object_unref (context);
    }
}

/**
 * sit_accessible_update_next_accessible_sibling:
 * @self: an accessible object
 * @new_sibling: (nullable): the new next accessible sibling to set
 *
 * Updates the next accessible sibling.
 *
 * That might be useful when a new child of a custom accessible
 * is created, and it needs to be linked to a previous child.
 *
 * Since: 4.10
 */
void
sit_accessible_update_next_accessible_sibling (SitAccessible *self,
                                               SitAccessible *new_sibling)
{
  SitATContext *context;
  SitAccessible *parent;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  parent = sit_at_context_get_accessible_parent (context);
  if (parent == NULL)
    {
      g_object_unref (context);
      g_critical ("Failed to update next accessible sibling: no parent accessible set for this accessible");
      return;
    }

  sit_at_context_set_next_accessible_sibling (context, new_sibling);

  g_object_unref (parent);
  g_object_unref (context);
}

/**
 * sit_accessible_get_first_accessible_child:
 * @self: an accessible object
 *
 * Retrieves the first accessible child of an accessible object.
 *
 * Returns: (transfer full) (nullable): the first accessible child
 *
 * since: 4.10
 */
SitAccessible *
sit_accessible_get_first_accessible_child (SitAccessible *self)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (self), NULL);

  return SIT_ACCESSIBLE_GET_IFACE (self)->get_first_accessible_child (self);
}

/**
 * sit_accessible_get_next_accessible_sibling:
 * @self: an accessible object
 *
 * Retrieves the next accessible sibling of an accessible object
 *
 * Returns: (transfer full) (nullable): the next accessible sibling
 *
 * since: 4.10
 */
SitAccessible *
sit_accessible_get_next_accessible_sibling (SitAccessible *self)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (self), NULL);

  SitATContext *context;
  SitAccessible *sibling = NULL;

  context = sit_accessible_get_at_context (self);
  if (context != NULL && sit_at_context_get_accessible_parent (context) != NULL)
    {
      sibling = sit_at_context_get_next_accessible_sibling (context);
      if (sibling != NULL)
        sibling = g_object_ref (sibling);
    }
  else
    sibling = SIT_ACCESSIBLE_GET_IFACE (self)->get_next_accessible_sibling (self);

  g_clear_object (&context);

  return sibling;
}

/**
 * sit_accessible_get_accessible_role:
 * @self: an accessible object
 *
 * Retrieves the accessible role of an accessible object.
 *
 * Returns: the accessible role
 */
SitAccessibleRole
sit_accessible_get_accessible_role (SitAccessible *self)
{
  SitAccessibleRole role = SIT_ACCESSIBLE_ROLE_NONE;

  g_return_val_if_fail (SIT_IS_ACCESSIBLE (self), SIT_ACCESSIBLE_ROLE_NONE);

  SitATContext *context = sit_accessible_get_at_context (self);
  if (context != NULL)
    {
      if (sit_at_context_is_realized (context))
        role = sit_at_context_get_accessible_role (context);

      g_object_unref (context);

      if (role != SIT_ACCESSIBLE_ROLE_NONE)
        return role;
    }

  g_object_get (G_OBJECT (self), "accessible-role", &role, NULL);

  return role;
}

/**
 * sit_accessible_update_state:
 * @self: an accessible object
 * @first_state: the first accessible state
 * @...: a list of state and value pairs, terminated by -1
 *
 * Updates a list of accessible states.
 *
 * See the [enum@Sit.AccessibleState] documentation for the
 * value types of accessible states.
 *
 * This function should be called by `SitWidget` types whenever
 * an accessible state change must be communicated to assistive
 * technologies.
 *
 * Example:
 *
 * ```c
 * value = SIT_ACCESSIBLE_TRISTATE_MIXED;
 * sit_accessible_update_state (SIT_ACCESSIBLE (check_button),
 *                              SIT_ACCESSIBLE_STATE_CHECKED, value,
 *                              -1);
 * ```
 */
void
sit_accessible_update_state (SitAccessible      *self,
                             SitAccessibleState  first_state,
                             ...)
{
  int state;
  SitATContext *context;
  va_list args;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  va_start (args, first_state);

  state = first_state;

  while (state != -1)
    {
      GError *error = NULL;
      SitAccessibleValue *value =
        sit_accessible_value_collect_for_state ((SitAccessibleState) state, &error, &args);

      if (error != NULL)
        {
          g_critical ("Unable to collect value for state “%s”: %s",
                      sit_accessible_state_get_attribute_name (state),
                      error->message);
          g_error_free (error);
          goto out;
        }

      sit_at_context_set_accessible_state (context, (SitAccessibleState) state, value);

      if (value != NULL)
        sit_accessible_value_unref (value);

      state = va_arg (args, int);
    }

  sit_at_context_update (context);

out:
  va_end (args);

  g_object_unref (context);
}

/**
 * sit_accessible_update_state_value: (rename-to sit_accessible_update_state)
 * @self: an accessible objedct
 * @n_states: the number of accessible states to set
 * @states: (array length=n_states): an array of accessible states
 * @values: (array length=n_states): an array of `GValues`, one for each state
 *
 * Updates an array of accessible states.
 *
 * This function should be called by `SitWidget` types whenever an accessible
 * state change must be communicated to assistive technologies.
 *
 * This function is meant to be used by language bindings.
 */
void
sit_accessible_update_state_value (SitAccessible      *self,
                                   int                 n_states,
                                   SitAccessibleState  states[],
                                   const GValue        values[])
{
  g_return_if_fail (SIT_IS_ACCESSIBLE (self));
  g_return_if_fail (n_states > 0);

  SitATContext *context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  for (int i = 0; i < n_states; i++)
    {
      SitAccessibleState state = states[i];
      const GValue *value = &(values[i]);
      GError *error = NULL;
      SitAccessibleValue *real_value =
        sit_accessible_value_collect_for_state_value (state, value, &error);

      if (error != NULL)
        {
          g_critical ("Unable to collect the value for state “%s”: %s",
                      sit_accessible_state_get_attribute_name (state),
                      error->message);
          g_error_free (error);
          break;
        }

      sit_at_context_set_accessible_state (context, state, real_value);

      if (real_value != NULL)
        sit_accessible_value_unref (real_value);
    }

  sit_at_context_update (context);
  g_object_unref (context);
}

/**
 * sit_accessible_reset_state:
 * @self: an accessible object
 * @state: the accessible state
 *
 * Resets the accessible state to its default value.
 */
void
sit_accessible_reset_state (SitAccessible      *self,
                            SitAccessibleState  state)
{
  SitATContext *context;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  sit_at_context_set_accessible_state (context, state, NULL);
  sit_at_context_update (context);
  g_object_unref (context);
}

/**
 * sit_accessible_update_property:
 * @self: an accessible object
 * @first_property: the first accessible property
 * @...: a list of property and value pairs, terminated by -1
 *
 * Updates a list of accessible properties.
 *
 * See the [enum@Sit.AccessibleProperty] documentation for the
 * value types of accessible properties.
 *
 * This function should be called by `SitWidget` types whenever
 * an accessible property change must be communicated to assistive
 * technologies.
 *
 * Example:
 * ```c
 * value = sit_adjustment_get_value (adjustment);
 * sit_accessible_update_property (SIT_ACCESSIBLE (spin_button),
                                   SIT_ACCESSIBLE_PROPERTY_VALUE_NOW, value,
                                   -1);
 * ```
 */
void
sit_accessible_update_property (SitAccessible         *self,
                                SitAccessibleProperty  first_property,
                                ...)
{
  int property;
  SitATContext *context;
  va_list args;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  va_start (args, first_property);

  property = first_property;

  while (property != -1)
    {
      GError *error = NULL;
      SitAccessibleValue *value =
        sit_accessible_value_collect_for_property ((SitAccessibleProperty) property, &error, &args);

      if (error != NULL)
        {
          g_critical ("Unable to collect the value for property “%s”: %s",
                      sit_accessible_property_get_attribute_name (property),
                      error->message);
          g_error_free (error);
          goto out;
        }

      sit_at_context_set_accessible_property (context, (SitAccessibleProperty) property, value);

      if (value != NULL)
        sit_accessible_value_unref (value);

      property = va_arg (args, int);
    }

  sit_at_context_update (context);

out:
  va_end (args);

  g_object_unref (context);
}

/**
 * sit_accessible_update_property_value: (rename-to sit_accessible_update_property)
 * @self: an accessible object
 * @n_properties: the number of accessible properties to set
 * @properties: (array length=n_properties): an array of accessible properties
 * @values: (array length=n_properties): an array of `GValues`, one for each property
 *
 * Updates an array of accessible properties.
 *
 * This function should be called by `SitWidget` types whenever an accessible
 * property change must be communicated to assistive technologies.
 *
 * This function is meant to be used by language bindings.
 */
void
sit_accessible_update_property_value (SitAccessible         *self,
                                      int                    n_properties,
                                      SitAccessibleProperty  properties[],
                                      const GValue           values[])
{
  g_return_if_fail (SIT_IS_ACCESSIBLE (self));
  g_return_if_fail (n_properties > 0);

  SitATContext *context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  for (int i = 0; i < n_properties; i++)
    {
      SitAccessibleProperty property = properties[i];
      const GValue *value = &(values[i]);
      GError *error = NULL;
      SitAccessibleValue *real_value =
        sit_accessible_value_collect_for_property_value (property, value, &error);

      if (error != NULL)
        {
          g_critical ("Unable to collect the value for property “%s”: %s",
                      sit_accessible_property_get_attribute_name (property),
                      error->message);
          g_error_free (error);
          break;
        }

      sit_at_context_set_accessible_property (context, property, real_value);

      if (real_value != NULL)
        sit_accessible_value_unref (real_value);
    }

  sit_at_context_update (context);
  g_object_unref (context);
}

/**
 * sit_accessible_reset_property:
 * @self: an accessible object
 * @property: the accessible property
 *
 * Resets the accessible property to its default value.
 */
void
sit_accessible_reset_property (SitAccessible         *self,
                               SitAccessibleProperty  property)
{
  SitATContext *context;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  sit_at_context_set_accessible_property (context, property, NULL);
  sit_at_context_update (context);
  g_object_unref (context);
}

static inline bool
relation_is_managed (const SitAccessibleRelation relation)
{
  static const SitAccessibleRelation managed_relations[] = {
    SIT_ACCESSIBLE_RELATION_LABEL_FOR,
    SIT_ACCESSIBLE_RELATION_CONTROLLED_BY,
    SIT_ACCESSIBLE_RELATION_DESCRIPTION_FOR,
    SIT_ACCESSIBLE_RELATION_DETAILS_FOR,
    SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE_FOR,
    SIT_ACCESSIBLE_RELATION_FLOW_FROM,
  };

  for (unsigned i = 0; i < G_N_ELEMENTS (managed_relations); i++)
    {
      if (relation == managed_relations[i])
        return true;
    }

  return false;
}

/**
 * sit_accessible_update_relation:
 * @self: an accessible object
 * @first_relation: the first accessible relation
 * @...: a list of relation and value pairs, terminated by -1
 *
 * Updates a list of accessible relations.
 *
 * This function should be called by `SitWidget` types whenever an accessible
 * relation change must be communicated to assistive technologies.
 *
 * If the [enum@Sit.AccessibleRelation] requires a list of references,
 * you should pass each reference individually, followed by `NULL`, e.g.
 *
 * ```c
 * sit_accessible_update_relation (accessible,
 *                                 SIT_ACCESSIBLE_RELATION_CONTROLS,
 *                                   ref1, NULL,
 *                                 SIT_ACCESSIBLE_RELATION_LABELLED_BY,
 *                                   ref1, ref2, ref3, NULL,
 *                                 -1);
 * ```
 */
void
sit_accessible_update_relation (SitAccessible         *self,
                                SitAccessibleRelation  first_relation,
                                ...)
{
  int relation;
  SitATContext *context;
  va_list args;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  va_start (args, first_relation);

  relation = first_relation;

  while (relation != -1)
    {
      if (relation_is_managed (relation))
        {
          g_warning ("The relation “%s” is managed by GTK and must not be set directly",
                      sit_accessible_relation_get_attribute_name (relation));
          continue;
        }
      GError *error = NULL;
      SitAccessibleValue *value =
        sit_accessible_value_collect_for_relation ((SitAccessibleRelation) relation, &error, &args);

      if (error != NULL)
        {
          g_critical ("Unable to collect the value for relation “%s”: %s",
                      sit_accessible_relation_get_attribute_name (relation),
                      error->message);
          g_error_free (error);
          goto out;
        }

      sit_at_context_set_accessible_relation (context, (SitAccessibleRelation) relation, value);

      if (value != NULL)
        sit_accessible_value_unref (value);

      relation = va_arg (args, int);
    }

  sit_at_context_update (context);

out:
  va_end (args);

  g_object_unref (context);
}

/**
 * sit_accessible_update_relation_value: (rename-to sit_accessible_update_relation)
 * @self: an accessible object
 * @n_relations: the number of accessible relations to set
 * @relations: (array length=n_relations): an array of accessible relations
 * @values: (array length=n_relations): an array of `GValues`, one for each relation
 *
 * Updates an array of accessible relations.
 *
 * This function should be called by `SitWidget` types whenever an accessible
 * relation change must be communicated to assistive technologies.
 *
 * This function is meant to be used by language bindings.
 */
void
sit_accessible_update_relation_value (SitAccessible         *self,
                                      int                    n_relations,
                                      SitAccessibleRelation  relations[],
                                      const GValue           values[])
{
  SitATContext *context;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));
  g_return_if_fail (n_relations > 0);

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  for (int i = 0; i < n_relations; i++)
    {
      SitAccessibleRelation relation = relations[i];
      const GValue *value = &(values[i]);
      GError *error = NULL;
      if (relation_is_managed (relation))
        {
          g_warning ("The relation “%s” is managed by GTK and must not be set directly",
                      sit_accessible_relation_get_attribute_name (relation));
          continue;
        }
      SitAccessibleValue *real_value =
        sit_accessible_value_collect_for_relation_value (relation, value, &error);

      if (error != NULL)
        {
          g_critical ("Unable to collect the value for relation “%s”: %s",
                      sit_accessible_relation_get_attribute_name (relation),
                      error->message);
          g_error_free (error);
          break;
        }

      sit_at_context_set_accessible_relation (context, relation, real_value);

      if (real_value != NULL)
        sit_accessible_value_unref (real_value);
    }

  sit_at_context_update (context);
  g_object_unref (context);
}

/**
 * sit_accessible_reset_relation:
 * @self: an accessible object
 * @relation: the accessible relation
 *
 * Resets the accessible relation to its default value.
 */
void
sit_accessible_reset_relation (SitAccessible         *self,
                               SitAccessibleRelation  relation)
{
  SitATContext *context;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  sit_at_context_set_accessible_relation (context, relation, NULL);
  sit_at_context_update (context);
  g_object_unref (context);
}

/**
 * sit_accessible_announce:
 * @self: an accessible object
 * @message: the string to announce
 * @priority: the priority of the announcement
 *
 * Requests the user's screen reader to announce the given message.
 *
 * This kind of notification is useful for messages that
 * either have only a visual representation or that are not
 * exposed visually at all, e.g. a notification about a
 * successful operation.
 *
 * Also, by using this API, you can ensure that the message
 * does not interrupts the user's current screen reader output.
 *
 * Since: 4.14
 */
void
sit_accessible_announce (SitAccessible                     *self,
                         const char                        *message,
                         SitAccessibleAnnouncementPriority  priority)
{
  SitATContext *context;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  sit_at_context_announce (context, message, priority);
  g_object_unref (context);
}

static const char *role_names[] = {
  [SIT_ACCESSIBLE_ROLE_ALERT] = NC_("accessibility", "alert"),
  [SIT_ACCESSIBLE_ROLE_ALERT_DIALOG] = NC_("accessibility", "alert dialog"),
  [SIT_ACCESSIBLE_ROLE_BANNER] = NC_("accessibility", "banner"),
  [SIT_ACCESSIBLE_ROLE_BUTTON] = NC_("accessibility", "button"),
  [SIT_ACCESSIBLE_ROLE_CAPTION] = NC_("accessibility", "caption"),
  [SIT_ACCESSIBLE_ROLE_CELL] = NC_("accessibility", "cell"),
  [SIT_ACCESSIBLE_ROLE_CHECKBOX] = NC_("accessibility", "checkbox"),
  [SIT_ACCESSIBLE_ROLE_COLUMN_HEADER] = NC_("accessibility", "column header"),
  [SIT_ACCESSIBLE_ROLE_COMBO_BOX] = NC_("accessibility", "combo box"),
  [SIT_ACCESSIBLE_ROLE_COMMAND] = NC_("accessibility", "command"),
  [SIT_ACCESSIBLE_ROLE_COMPOSITE] = NC_("accessibility", "composite"),
  [SIT_ACCESSIBLE_ROLE_DIALOG] = NC_("accessibility", "dialog"),
  [SIT_ACCESSIBLE_ROLE_DOCUMENT] = NC_("accessibility", "document"),
  [SIT_ACCESSIBLE_ROLE_FEED] = NC_("accessibility", "feed"),
  [SIT_ACCESSIBLE_ROLE_FORM] = NC_("accessibility", "form"),
  [SIT_ACCESSIBLE_ROLE_GENERIC] = NC_("accessibility", "generic"),
  [SIT_ACCESSIBLE_ROLE_GRID] = NC_("accessibility", "grid"),
  [SIT_ACCESSIBLE_ROLE_GRID_CELL] = NC_("accessibility", "grid cell"),
  [SIT_ACCESSIBLE_ROLE_GROUP] = NC_("accessibility", "group"),
  [SIT_ACCESSIBLE_ROLE_HEADING] = NC_("accessibility", "heading"),
  [SIT_ACCESSIBLE_ROLE_IMG] = NC_("accessibility", "image"),
  [SIT_ACCESSIBLE_ROLE_INPUT] = NC_("accessibility", "input"),
  [SIT_ACCESSIBLE_ROLE_LABEL] = NC_("accessibility", "label"),
  [SIT_ACCESSIBLE_ROLE_LANDMARK] = NC_("accessibility", "landmark"),
  [SIT_ACCESSIBLE_ROLE_LEGEND] = NC_("accessibility", "legend"),
  [SIT_ACCESSIBLE_ROLE_LINK] = NC_("accessibility", "link"),
  [SIT_ACCESSIBLE_ROLE_LIST] = NC_("accessibility", "list"),
  [SIT_ACCESSIBLE_ROLE_LIST_BOX] = NC_("accessibility", "list box"),
  [SIT_ACCESSIBLE_ROLE_LIST_ITEM] = NC_("accessibility", "list item"),
  [SIT_ACCESSIBLE_ROLE_LOG] = NC_("accessibility", "log"),
  [SIT_ACCESSIBLE_ROLE_MAIN] = NC_("accessibility", "main"),
  [SIT_ACCESSIBLE_ROLE_MARQUEE] = NC_("accessibility", "marquee"),
  [SIT_ACCESSIBLE_ROLE_MATH] = NC_("accessibility", "math"),
  [SIT_ACCESSIBLE_ROLE_METER] = NC_("accessibility", "meter"),
  [SIT_ACCESSIBLE_ROLE_MENU] = NC_("accessibility", "menu"),
  [SIT_ACCESSIBLE_ROLE_MENU_BAR] = NC_("accessibility", "menu bar"),
  [SIT_ACCESSIBLE_ROLE_MENU_ITEM] = NC_("accessibility", "menu item"),
  [SIT_ACCESSIBLE_ROLE_MENU_ITEM_CHECKBOX] = NC_("accessibility", "menu item checkbox"),
  [SIT_ACCESSIBLE_ROLE_MENU_ITEM_RADIO] = NC_("accessibility", "menu item radio"),
  [SIT_ACCESSIBLE_ROLE_NAVIGATION] = NC_("accessibility", "navigation"),
  [SIT_ACCESSIBLE_ROLE_NONE] = NC_("accessibility", "none"),
  [SIT_ACCESSIBLE_ROLE_NOTE] = NC_("accessibility", "note"),
  [SIT_ACCESSIBLE_ROLE_OPTION] = NC_("accessibility", "option"),
  [SIT_ACCESSIBLE_ROLE_PRESENTATION] = NC_("accessibility", "presentation"),
  [SIT_ACCESSIBLE_ROLE_PROGRESS_BAR] = NC_("accessibility", "progress bar"),
  [SIT_ACCESSIBLE_ROLE_RADIO] = NC_("accessibility", "radio"),
  [SIT_ACCESSIBLE_ROLE_RADIO_GROUP] = NC_("accessibility", "radio group"),
  [SIT_ACCESSIBLE_ROLE_RANGE] = NC_("accessibility", "range"),
  [SIT_ACCESSIBLE_ROLE_REGION] = NC_("accessibility", "region"),
  [SIT_ACCESSIBLE_ROLE_ROW] = NC_("accessibility", "row"),
  [SIT_ACCESSIBLE_ROLE_ROW_GROUP] = NC_("accessibility", "row group"),
  [SIT_ACCESSIBLE_ROLE_ROW_HEADER] = NC_("accessibility", "row header"),
  [SIT_ACCESSIBLE_ROLE_SCROLLBAR] = NC_("accessibility", "scroll bar"),
  [SIT_ACCESSIBLE_ROLE_SEARCH] = NC_("accessibility", "search"),
  [SIT_ACCESSIBLE_ROLE_SEARCH_BOX] = NC_("accessibility", "search box"),
  [SIT_ACCESSIBLE_ROLE_SECTION] = NC_("accessibility", "section"),
  [SIT_ACCESSIBLE_ROLE_SECTION_HEAD] = NC_("accessibility", "section head"),
  [SIT_ACCESSIBLE_ROLE_SELECT] = NC_("accessibility", "select"),
  [SIT_ACCESSIBLE_ROLE_SEPARATOR] = NC_("accessibility", "separator"),
  [SIT_ACCESSIBLE_ROLE_SLIDER] = NC_("accessibility", "slider"),
  [SIT_ACCESSIBLE_ROLE_SPIN_BUTTON] = NC_("accessibility", "spin button"),
  [SIT_ACCESSIBLE_ROLE_STATUS] = NC_("accessibility", "status"),
  [SIT_ACCESSIBLE_ROLE_STRUCTURE] = NC_("accessibility", "structure"),
  [SIT_ACCESSIBLE_ROLE_SWITCH] = NC_("accessibility", "switch"),
  [SIT_ACCESSIBLE_ROLE_TAB] = NC_("accessibility", "tab"),
  [SIT_ACCESSIBLE_ROLE_TABLE] = NC_("accessibility", "table"),
  [SIT_ACCESSIBLE_ROLE_TAB_LIST] = NC_("accessibility", "tab list"),
  [SIT_ACCESSIBLE_ROLE_TAB_PANEL] = NC_("accessibility", "tab panel"),
  [SIT_ACCESSIBLE_ROLE_TEXT_BOX] = NC_("accessibility", "text box"),
  [SIT_ACCESSIBLE_ROLE_TIME] = NC_("accessibility", "time"),
  [SIT_ACCESSIBLE_ROLE_TIMER] = NC_("accessibility", "timer"),
  [SIT_ACCESSIBLE_ROLE_TOOLBAR] = NC_("accessibility", "tool bar"),
  [SIT_ACCESSIBLE_ROLE_TOOLTIP] = NC_("accessibility", "tool tip"),
  [SIT_ACCESSIBLE_ROLE_TREE] = NC_("accessibility", "tree"),
  [SIT_ACCESSIBLE_ROLE_TREE_GRID] = NC_("accessibility", "tree grid"),
  [SIT_ACCESSIBLE_ROLE_TREE_ITEM] = NC_("accessibility", "tree item"),
  [SIT_ACCESSIBLE_ROLE_WIDGET] = NC_("accessibility", "widget"),
  [SIT_ACCESSIBLE_ROLE_WINDOW] = NC_("accessibility", "window"),
  [SIT_ACCESSIBLE_ROLE_TOGGLE_BUTTON] = NC_("accessibility", "toggle button"),
  [SIT_ACCESSIBLE_ROLE_APPLICATION] = NC_("accessibility", "application"),
  [SIT_ACCESSIBLE_ROLE_PARAGRAPH] = NC_("accessibility", "paragraph"),
  [SIT_ACCESSIBLE_ROLE_BLOCK_QUOTE] = NC_("accessibility", "block quote"),
  [SIT_ACCESSIBLE_ROLE_ARTICLE] = NC_("accessibility", "article"),
  [SIT_ACCESSIBLE_ROLE_COMMENT] = NC_("accessibility", "comment"),
  [SIT_ACCESSIBLE_ROLE_TERMINAL] = NC_("accessibility", "terminal"),
};

/*< private >
 * sit_accessible_role_to_name:
 * @role: an accessible role
 * @domain: (nullable): the translation domain
 *
 * Converts an accessible role to the equivalent role name.
 *
 * If @domain is not `NULL`, the returned string will be localized.
 *
 * Returns: (transfer none): the name of the role
 */
const char *
sit_accessible_role_to_name (SitAccessibleRole  role,
                             const char        *domain)
{
  if (domain != NULL)
    return g_dpgettext2 (domain, "accessibility", role_names[role]);

  return role_names[role];
}

static struct {
  SitAccessibleRole superclass;
  SitAccessibleRole role;
} superclasses[] = {
  { SIT_ACCESSIBLE_ROLE_COMMAND, SIT_ACCESSIBLE_ROLE_BUTTON },
  { SIT_ACCESSIBLE_ROLE_COMMAND, SIT_ACCESSIBLE_ROLE_LINK },
  { SIT_ACCESSIBLE_ROLE_COMMAND, SIT_ACCESSIBLE_ROLE_MENU_ITEM },
  { SIT_ACCESSIBLE_ROLE_COMPOSITE, SIT_ACCESSIBLE_ROLE_GRID },
  { SIT_ACCESSIBLE_ROLE_COMPOSITE, SIT_ACCESSIBLE_ROLE_SELECT },
  { SIT_ACCESSIBLE_ROLE_COMPOSITE, SIT_ACCESSIBLE_ROLE_SPIN_BUTTON },
  { SIT_ACCESSIBLE_ROLE_COMPOSITE, SIT_ACCESSIBLE_ROLE_TAB_LIST },
  { SIT_ACCESSIBLE_ROLE_INPUT, SIT_ACCESSIBLE_ROLE_CHECKBOX },
  { SIT_ACCESSIBLE_ROLE_INPUT, SIT_ACCESSIBLE_ROLE_COMBO_BOX },
  { SIT_ACCESSIBLE_ROLE_INPUT, SIT_ACCESSIBLE_ROLE_OPTION },
  { SIT_ACCESSIBLE_ROLE_INPUT, SIT_ACCESSIBLE_ROLE_RADIO },
  { SIT_ACCESSIBLE_ROLE_INPUT, SIT_ACCESSIBLE_ROLE_SLIDER },
  { SIT_ACCESSIBLE_ROLE_INPUT, SIT_ACCESSIBLE_ROLE_SPIN_BUTTON },
  { SIT_ACCESSIBLE_ROLE_INPUT, SIT_ACCESSIBLE_ROLE_TEXT_BOX },
  { SIT_ACCESSIBLE_ROLE_LANDMARK, SIT_ACCESSIBLE_ROLE_BANNER },
  { SIT_ACCESSIBLE_ROLE_LANDMARK, SIT_ACCESSIBLE_ROLE_FORM },
  { SIT_ACCESSIBLE_ROLE_LANDMARK, SIT_ACCESSIBLE_ROLE_MAIN },
  { SIT_ACCESSIBLE_ROLE_LANDMARK, SIT_ACCESSIBLE_ROLE_NAVIGATION },
  { SIT_ACCESSIBLE_ROLE_LANDMARK, SIT_ACCESSIBLE_ROLE_REGION },
  { SIT_ACCESSIBLE_ROLE_LANDMARK, SIT_ACCESSIBLE_ROLE_SEARCH },
  { SIT_ACCESSIBLE_ROLE_RANGE, SIT_ACCESSIBLE_ROLE_METER },
  { SIT_ACCESSIBLE_ROLE_RANGE, SIT_ACCESSIBLE_ROLE_PROGRESS_BAR },
  { SIT_ACCESSIBLE_ROLE_RANGE, SIT_ACCESSIBLE_ROLE_SCROLLBAR },
  { SIT_ACCESSIBLE_ROLE_RANGE, SIT_ACCESSIBLE_ROLE_SLIDER },
  { SIT_ACCESSIBLE_ROLE_RANGE, SIT_ACCESSIBLE_ROLE_SPIN_BUTTON },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_ALERT },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_BLOCK_QUOTE },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_CAPTION },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_CELL },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_GROUP },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_IMG },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_LANDMARK },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_LIST },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_LIST_ITEM },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_LOG },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_MARQUEE },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_MATH },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_NOTE },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_PARAGRAPH },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_STATUS },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_TABLE },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_TAB_PANEL },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_TIME },
  { SIT_ACCESSIBLE_ROLE_SECTION, SIT_ACCESSIBLE_ROLE_TOOLTIP },
  { SIT_ACCESSIBLE_ROLE_SECTION_HEAD, SIT_ACCESSIBLE_ROLE_COLUMN_HEADER },
  { SIT_ACCESSIBLE_ROLE_SECTION_HEAD, SIT_ACCESSIBLE_ROLE_HEADING },
  { SIT_ACCESSIBLE_ROLE_SECTION_HEAD, SIT_ACCESSIBLE_ROLE_ROW_HEADER },
  { SIT_ACCESSIBLE_ROLE_SECTION_HEAD, SIT_ACCESSIBLE_ROLE_TAB },
  { SIT_ACCESSIBLE_ROLE_SELECT, SIT_ACCESSIBLE_ROLE_LIST_BOX },
  { SIT_ACCESSIBLE_ROLE_SELECT, SIT_ACCESSIBLE_ROLE_MENU },
  { SIT_ACCESSIBLE_ROLE_SELECT, SIT_ACCESSIBLE_ROLE_RADIO_GROUP },
  { SIT_ACCESSIBLE_ROLE_SELECT, SIT_ACCESSIBLE_ROLE_TREE },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_APPLICATION },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_DOCUMENT },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_GENERIC },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_PRESENTATION },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_RANGE },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_ROW_GROUP },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_SECTION },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_SECTION_HEAD },
  { SIT_ACCESSIBLE_ROLE_STRUCTURE, SIT_ACCESSIBLE_ROLE_SEPARATOR },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_COMMAND },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_COMPOSITE },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_GRID_CELL },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_INPUT },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_PROGRESS_BAR },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_ROW },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_SCROLLBAR },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_SEPARATOR },
  { SIT_ACCESSIBLE_ROLE_WIDGET, SIT_ACCESSIBLE_ROLE_TAB },
  { SIT_ACCESSIBLE_ROLE_WINDOW, SIT_ACCESSIBLE_ROLE_DIALOG },
  { SIT_ACCESSIBLE_ROLE_CHECKBOX, SIT_ACCESSIBLE_ROLE_SWITCH },
  { SIT_ACCESSIBLE_ROLE_GRID_CELL, SIT_ACCESSIBLE_ROLE_COLUMN_HEADER },
  { SIT_ACCESSIBLE_ROLE_GRID_CELL, SIT_ACCESSIBLE_ROLE_ROW_HEADER },
  { SIT_ACCESSIBLE_ROLE_MENU_ITEM, SIT_ACCESSIBLE_ROLE_MENU_ITEM_CHECKBOX },
  { SIT_ACCESSIBLE_ROLE_MENU_ITEM_CHECKBOX, SIT_ACCESSIBLE_ROLE_MENU_ITEM_RADIO },
  { SIT_ACCESSIBLE_ROLE_TREE, SIT_ACCESSIBLE_ROLE_TREE_GRID },
  { SIT_ACCESSIBLE_ROLE_CELL, SIT_ACCESSIBLE_ROLE_COLUMN_HEADER },
  { SIT_ACCESSIBLE_ROLE_CELL, SIT_ACCESSIBLE_ROLE_GRID_CELL },
  { SIT_ACCESSIBLE_ROLE_CELL, SIT_ACCESSIBLE_ROLE_ROW_HEADER },
  { SIT_ACCESSIBLE_ROLE_GROUP, SIT_ACCESSIBLE_ROLE_ROW },
  { SIT_ACCESSIBLE_ROLE_GROUP, SIT_ACCESSIBLE_ROLE_SELECT },
  { SIT_ACCESSIBLE_ROLE_GROUP, SIT_ACCESSIBLE_ROLE_TOOLBAR },
  { SIT_ACCESSIBLE_ROLE_LIST, SIT_ACCESSIBLE_ROLE_FEED },
  { SIT_ACCESSIBLE_ROLE_LIST_ITEM, SIT_ACCESSIBLE_ROLE_TREE_ITEM },
  { SIT_ACCESSIBLE_ROLE_TABLE, SIT_ACCESSIBLE_ROLE_GRID },
  { SIT_ACCESSIBLE_ROLE_ALERT, SIT_ACCESSIBLE_ROLE_ALERT_DIALOG },
  { SIT_ACCESSIBLE_ROLE_STATUS, SIT_ACCESSIBLE_ROLE_TIMER },
  { SIT_ACCESSIBLE_ROLE_DIALOG, SIT_ACCESSIBLE_ROLE_ALERT_DIALOG },
  { SIT_ACCESSIBLE_ROLE_DOCUMENT, SIT_ACCESSIBLE_ROLE_ARTICLE },
  { SIT_ACCESSIBLE_ROLE_ARTICLE, SIT_ACCESSIBLE_ROLE_COMMENT },
  { SIT_ACCESSIBLE_ROLE_TERMINAL, SIT_ACCESSIBLE_ROLE_WIDGET },
};

gboolean
sit_accessible_role_is_subclass (SitAccessibleRole role,
                                 SitAccessibleRole superclass)
{
  for (unsigned int i = 0; i < G_N_ELEMENTS (superclasses); i++)
    {
      if (superclasses[i].role == role &&
          superclasses[i].superclass == superclass)
        return TRUE;
    }

  return FALSE;
}

/*< private >
 * sit_accessible_role_is_range_subclass:
 * @role: an accessible role
 *
 * Checks if the role is considered to be a subclass of
 * [enum@Sit.AccessibleRole.range] according to the WAI-ARIA
 * specification.
 *
 * Returns: whether the role is range-like
 */
gboolean
sit_accessible_role_is_range_subclass (SitAccessibleRole role)
{
  return sit_accessible_role_is_subclass (role, SIT_ACCESSIBLE_ROLE_RANGE);
}

/* < private >
 * sit_accessible_role_is_abstract:
 * @role: an accessible role
 *
 * Checks if the role is considered abstract and should not be used
 * for concrete widgets.
 *
 * Returns: whether the role is abstract
 */
gboolean
sit_accessible_role_is_abstract (SitAccessibleRole role)
{
  switch ((int) role)
    {
    case SIT_ACCESSIBLE_ROLE_COMMAND:
    case SIT_ACCESSIBLE_ROLE_COMPOSITE:
    case SIT_ACCESSIBLE_ROLE_INPUT:
    case SIT_ACCESSIBLE_ROLE_LANDMARK:
    case SIT_ACCESSIBLE_ROLE_RANGE:
    case SIT_ACCESSIBLE_ROLE_SECTION:
    case SIT_ACCESSIBLE_ROLE_SECTION_HEAD:
    case SIT_ACCESSIBLE_ROLE_SELECT:
    case SIT_ACCESSIBLE_ROLE_STRUCTURE:
    case SIT_ACCESSIBLE_ROLE_WIDGET:
      return TRUE;
    default:
      return FALSE;
    }
}

/*< private >
 * sit_accessible_platform_changed:
 * @self: an accessible object
 * @change: the platform state change to report
 *
 * Notifies accessible technologies that a platform value has changed.
 *
 * ARIA discriminates between author-controlled states and 'platform'
 * states, which are not. This function can be used by widgets to
 * inform ATs that a platform state, such as focus, has changed.
 *
 * Note that the state itself is not included in this API.
 * AT backends should use [method@Sit.Accessible.get_platform_state]
 * to obtain the actual state.
 */
static void
sit_accessible_platform_changed (SitAccessible               *self,
                                 SitAccessiblePlatformChange  change)
{
  SitATContext *context;

  if (change == 0)
    return;

  if (SIT_IS_WIDGET (self) &&
      !sit_widget_get_realized (SIT_WIDGET (self)))
    return;

  context = sit_accessible_get_at_context (self);

  /* propagate changes up from ignored widgets */
  if (sit_accessible_get_accessible_role (self) == SIT_ACCESSIBLE_ROLE_NONE)
    {
      SitAccessible *parent = sit_accessible_get_accessible_parent (self);

      if (parent != NULL)
        {
          g_clear_object (&context);
          context = sit_accessible_get_at_context (parent);
          g_object_unref (parent);
        }
    }

  if (context == NULL)
    return;

  sit_at_context_platform_changed (context, change);
  sit_at_context_update (context);
  g_object_unref (context);
}

/**
 * sit_accessible_get_platform_state:
 * @self: an accessible object
 * @state: platform state to query
 *
 * Queries a platform state, such as focus.
 *
 * This functionality can be overridden by `SitAccessible`
 * implementations, e.g. to get platform state from an ignored
 * child widget, as is the case for `SitText` wrappers.
 *
 * Returns: the value of state for the accessible
 *
 * Since: 4.10
 */
gboolean
sit_accessible_get_platform_state (SitAccessible              *self,
                                   SitAccessiblePlatformState  state)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (self), FALSE);

  return SIT_ACCESSIBLE_GET_IFACE (self)->get_platform_state (self, state);
}

/**
 * sit_accessible_update_platform_state:
 * @self: an accessible object
 * @state: the platform state to update
 *
 * Informs ATs that the platform state has changed.
 *
 * This function should be used by `SitAccessible` implementations that
 * have a platform state but are not widgets. Widgets handle platform
 * states automatically.
 *
 * Since: 4.18
 */
void
sit_accessible_update_platform_state (SitAccessible              *self,
                                      SitAccessiblePlatformState  state)
{
  SitAccessiblePlatformChange change = 0;

  g_return_if_fail (SIT_IS_ACCESSIBLE (self));

  switch (state)
    {
    case SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSABLE:
      change |= SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSABLE;
      break;

    case SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSED:
      change |= SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSED;
      break;

    case SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE:
      change |= SIT_ACCESSIBLE_PLATFORM_CHANGE_ACTIVE;
      break;

    default:
      g_assert_not_reached ();
    }

  sit_accessible_platform_changed (self, change);
}

/*< private >
 * sit_accessible_bounds_changed:
 * @self: an accessible object
 *
 * This function can be used to inform ATs that an
 * accessibles bounds (ie its screen extents) have
 * changed.
 *
 * Note that the bounds are not included in this API.
 * AT backends should use [method@Sit.Accessible.get_bounds]
 * to get them.
 */
void
sit_accessible_bounds_changed (SitAccessible *self)
{
  SitATContext *context;

  if (SIT_IS_WIDGET (self) &&
      sit_widget_get_root (SIT_WIDGET (self)) == NULL)
    return;

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return;

  sit_at_context_bounds_changed (context);
  g_object_unref (context);
}

/**
 * sit_accessible_get_bounds:
 * @self: an accessible object
 * @x: (out): the x coordinate of the top left corner of the accessible
 * @y: (out): the y coordinate of the top left corner of the widget
 * @width: (out): the width of the accessible object
 * @height: (out): the height of the accessible object
 *
 * Queries the coordinates and dimensions of this accessible
 *
 * This functionality can be overridden by `SitAccessible`
 * implementations, e.g. to get the bounds from an ignored
 * child widget.
 *
 * Returns: true if the bounds are valid, and false otherwise
 *
 * Since: 4.10
 */
gboolean
sit_accessible_get_bounds (SitAccessible *self,
                           int           *x,
                           int           *y,
                           int           *width,
                           int           *height)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (self), FALSE);
  g_return_val_if_fail (x != NULL && y != NULL, FALSE);
  g_return_val_if_fail (width != NULL && height != NULL, FALSE);

  return SIT_ACCESSIBLE_GET_IFACE (self)->get_bounds (self, x, y, width, height);
}

/**
 * sit_accessible_get_accessible_id:
 * @self: an accessible object
 *
 * Retrieves the accessible identifier for the accessible object.
 *
 * This functionality can be overridden by `SitAccessible`
 * implementations.
 *
 * It is left to the accessible implementation to define the scope
 * and uniqueness of the identifier.
 *
 * Returns: (transfer full) (nullable): the accessible identifier
 *
 * Since: 4.22
 */
char *
sit_accessible_get_accessible_id (SitAccessible *self)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (self), NULL);

  return SIT_ACCESSIBLE_GET_IFACE (self)->get_accessible_id (self);
}

struct _SitAccessibleList
{
  GList *objects;
};

/**
 * sit_accessible_list_new_from_list:
 * @list: (element-type SitAccessible): a list
 *   of accessible objects
 *
 * Allocates a new `SitAccessibleList`, doing a shallow copy
 * of the passed list of accessible objects
 *
 * Returns: (transfer full): the list of accessible objects
 *
 * Since: 4.14
 */
SitAccessibleList *
sit_accessible_list_new_from_list (GList *list)
{
  SitAccessibleList *accessible_list = g_new (SitAccessibleList, 1);

  accessible_list->objects = g_list_copy (list);

  return accessible_list;
}

/**
 * sit_accessible_list_new_from_array:
 * @accessibles: (array length=n_accessibles): array of accessible objects
 * @n_accessibles: length of the @accessibles array
 *
 * Allocates a new list of accessible objects.
 *
 * Returns: (transfer full): the newly created list of accessible objects
 *
 * Since: 4.14
 */
SitAccessibleList *
sit_accessible_list_new_from_array (SitAccessible **accessibles,
                                    gsize           n_accessibles)
{
  SitAccessibleList *accessible_list;
  GList *list = NULL;

  g_return_val_if_fail (accessibles == NULL || n_accessibles == 0, NULL);

  accessible_list = g_new (SitAccessibleList, 1);

  for (gsize i = 0; i < n_accessibles; i++)
    {
      list = g_list_prepend (list, accessibles[i]);
    }

  accessible_list->objects = g_list_reverse (list);

  return accessible_list;
}

static void
sit_accessible_list_free (SitAccessibleList *accessible_list)
{
  g_free (accessible_list->objects);
  g_free (accessible_list);
}

static SitAccessibleList *
sit_accessible_list_copy (SitAccessibleList *accessible_list)
{
  return sit_accessible_list_new_from_list (accessible_list->objects);
}

/**
 * sit_accessible_list_get_objects:
 *
 * Gets the list of objects this boxed type holds.
 *
 * Returns: (transfer container) (element-type SitAccessible): a shallow copy
 *   of the objects
 *
 * Since: 4.14
 */
GList *
sit_accessible_list_get_objects (SitAccessibleList *accessible_list)
{
  return g_list_copy (accessible_list->objects);
}

G_DEFINE_BOXED_TYPE (SitAccessibleList, sit_accessible_list,
                     sit_accessible_list_copy,
                     sit_accessible_list_free)

/*< private >
 * sit_accessible_should_present:
 * @self: an accessible object
 *
 * Returns whether this accessible object should be represented to ATs.
 *
 * By default, hidden widgets are are among these, but there can
 * be other reasons to return false, e.g. for widgets that are
 * purely presentations, or for widgets whose functionality is
 * represented elsewhere, as is the case for `SitText` widgets.
 *
 * Returns: true if the widget should be represented
 */
gboolean
sit_accessible_should_present (SitAccessible *self)
{
  SitAccessibleRole role;
  SitATContext *context;
  gboolean res = TRUE;

  if (SIT_IS_WIDGET (self) &&
      !sit_widget_get_visible (SIT_WIDGET (self)))
    return FALSE;

  role = sit_accessible_get_accessible_role (self);
  if (role == SIT_ACCESSIBLE_ROLE_NONE ||
      role == SIT_ACCESSIBLE_ROLE_PRESENTATION)
    return FALSE;

  context = sit_accessible_get_at_context (self);
  if (context == NULL)
    return FALSE;

  if (sit_at_context_has_accessible_state (context, SIT_ACCESSIBLE_STATE_HIDDEN))
    {
      SitAccessibleValue *value;

      value = sit_at_context_get_accessible_state (context, SIT_ACCESSIBLE_STATE_HIDDEN);
      if (sit_boolean_accessible_value_get (value))
        res = FALSE;
    }

  g_object_unref (context);

  return res;
}

void
sit_accessible_update_children (SitAccessible           *self,
                                SitAccessible           *child,
                                SitAccessibleChildState  state)
{
  SitATContext *context;

  if (SIT_IS_WIDGET (self) &&
      sit_widget_get_root (SIT_WIDGET (self)) == NULL)
    return;

  /* propagate changes up from ignored widgets */
  if (sit_accessible_get_accessible_role (self) == SIT_ACCESSIBLE_ROLE_NONE)
    {
      SitAccessible *parent = sit_accessible_get_accessible_parent (self);

      context = sit_accessible_get_at_context (parent);

      g_object_unref (parent);
    }
  else
    {
      context = sit_accessible_get_at_context (self);
    }

  if (context == NULL)
    return;

  sit_at_context_child_changed (context, 1 << state, child);
  sit_at_context_update (context);
  g_object_unref (context);
}

/*< private >
 * sit_accessible_is_password_text:
 * @accessible: an accessible object
 *
 * Returns whether this accessible represents a password text field.
 *
 * Returns: true if the accessible is a password text field
 */
gboolean
sit_accessible_is_password_text (SitAccessible *accessible)
{
  SitInputPurpose purpose = SIT_INPUT_PURPOSE_FREE_FORM;
  gboolean found_purpose = FALSE;

  if (SIT_IS_TEXT (accessible))
    {
      purpose = sit_text_get_input_purpose (SIT_TEXT (accessible));
      found_purpose = TRUE;
    }
  else if (SIT_IS_EDITABLE (accessible))
    {
      SitEditable *delegate = sit_editable_get_delegate (SIT_EDITABLE (accessible));
      if (delegate && SIT_IS_TEXT (delegate))
        {
          purpose = sit_text_get_input_purpose (SIT_TEXT (delegate));
          found_purpose = TRUE;
        }
    }

  if (found_purpose && 
      (purpose == SIT_INPUT_PURPOSE_PASSWORD || purpose == SIT_INPUT_PURPOSE_PIN))
    return TRUE;
  return FALSE;
}
