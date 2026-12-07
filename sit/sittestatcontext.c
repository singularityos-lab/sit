/* sittestatcontext.c: Test AT context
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

#include "config.h"

#include "sittestatcontextprivate.h"

#include "sitatcontextprivate.h"
#include "sitaccessibleprivate.h"
#include "sitaccessibletextprivate.h"
#include "sitdebug.h"
#include "sitenums.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"

struct _SitTestATContext
{
  SitATContext parent_instance;
};

struct _SitTestATContextClass
{
  SitATContextClass parent_class;
};

enum {
  UPDATE_CARET_POSITION,
  UPDATE_SELECTION_BOUND,
  UPDATE_TEXT_CONTENTS,
  LAST_SIGNAL,
};

static guint signals[LAST_SIGNAL] = { 0, };

G_DEFINE_TYPE (SitTestATContext, sit_test_at_context, SIT_TYPE_AT_CONTEXT)

static void
sit_test_at_context_state_change (SitATContext                *self,
                                  SitAccessibleStateChange     changed_states,
                                  SitAccessiblePropertyChange  changed_properties,
                                  SitAccessibleRelationChange  changed_relations,
                                  SitAccessibleAttributeSet   *states,
                                  SitAccessibleAttributeSet   *properties,
                                  SitAccessibleAttributeSet   *relations)
{
  if (SIT_DEBUG_CHECK (A11Y))
    {
      char *states_str = sit_accessible_attribute_set_to_string (states);
      char *properties_str = sit_accessible_attribute_set_to_string (properties);
      char *relations_str = sit_accessible_attribute_set_to_string (relations);
      SitAccessibleRole role = sit_at_context_get_accessible_role (self);
      SitAccessible *accessible = sit_at_context_get_accessible (self);
      GEnumClass *class = g_type_class_ref (SIT_TYPE_ACCESSIBLE_ROLE);
      GEnumValue *value = g_enum_get_value (class, role);

      g_print ("*** Accessible state changed for accessible “%s”, with role “%s” (%d):\n"
           "***     states = %s\n"
           "*** properties = %s\n"
           "***  relations = %s\n",
            G_OBJECT_TYPE_NAME (accessible),
           value->value_nick,
           role,
           states_str,
           properties_str,
           relations_str);
      g_type_class_unref (class);

      g_free (states_str);
      g_free (properties_str);
      g_free (relations_str);
    }
}

static void
sit_test_at_context_platform_change (SitATContext                *self,
                                     SitAccessiblePlatformChange  changed_platform)
{
  if (SIT_DEBUG_CHECK (A11Y))
    {
      SitAccessible *accessible;

      accessible = sit_at_context_get_accessible (self);

      g_print ("*** Accessible platform state changed for accessible “%s”:\n",
               G_OBJECT_TYPE_NAME (accessible));
      if (changed_platform & SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSABLE)
        g_print ("***  focusable = %d\n",
                 sit_accessible_get_platform_state (accessible, SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSABLE));
      if (changed_platform & SIT_ACCESSIBLE_PLATFORM_CHANGE_FOCUSED)
        g_print ("***    focused = %d\n",
                 sit_accessible_get_platform_state (accessible, SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSED));
      if (changed_platform & SIT_ACCESSIBLE_PLATFORM_CHANGE_ACTIVE)
        g_print ("***    active = %d\n",
                 sit_accessible_get_platform_state (accessible, SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE));
    }
}

static void
sit_test_at_context_update_caret_position (SitATContext *self)
{
  SitAccessible *accessible = sit_at_context_get_accessible (self);
  SitAccessibleText *accessible_text = SIT_ACCESSIBLE_TEXT (accessible);
  unsigned int position;

  position = sit_accessible_text_get_caret_position (accessible_text);
  g_signal_emit (self, signals[UPDATE_CARET_POSITION], 0, position);
}

static void
sit_test_at_context_update_selection_bound (SitATContext *self)
{
  g_signal_emit (self, signals[UPDATE_SELECTION_BOUND], 0);
}

static void
sit_test_at_context_update_text_contents (SitATContext                   *self,
                                          SitAccessibleTextContentChange  change,
                                          unsigned int                    start,
                                          unsigned int                    end)
{
  SitAccessible *accessible = sit_at_context_get_accessible (self);
  SitAccessibleText *accessible_text = SIT_ACCESSIBLE_TEXT (accessible);
  GBytes *contents;

  contents = sit_accessible_text_get_contents (accessible_text, start, end);
  g_signal_emit (self, signals[UPDATE_TEXT_CONTENTS], 0, change, start, end, contents);
  g_bytes_unref (contents);
}

static void
sit_test_at_context_class_init (SitTestATContextClass *klass)
{
  SitATContextClass *context_class = SIT_AT_CONTEXT_CLASS (klass);

  context_class->state_change = sit_test_at_context_state_change;
  context_class->platform_change = sit_test_at_context_platform_change;

  context_class->update_caret_position = sit_test_at_context_update_caret_position;
  context_class->update_selection_bound = sit_test_at_context_update_selection_bound;
  context_class->update_text_contents = sit_test_at_context_update_text_contents;

  signals[UPDATE_CARET_POSITION] =
    g_signal_new ("update-caret-position",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1, G_TYPE_UINT);

  signals[UPDATE_SELECTION_BOUND] =
    g_signal_new ("update-selection-bound",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  signals[UPDATE_TEXT_CONTENTS] =
    g_signal_new ("update-text-contents",
                  G_TYPE_FROM_CLASS (klass),
                  G_SIGNAL_RUN_FIRST,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 4,
                  SIT_TYPE_ACCESSIBLE_TEXT_CONTENT_CHANGE,
                  G_TYPE_UINT,
                  G_TYPE_UINT,
                  G_TYPE_BYTES);
}

static void
sit_test_at_context_init (SitTestATContext *self)
{
}

/*< private >
 * sit_test_at_context_new:
 * @accessible_role: the `SitAccessibleRole` for the AT context
 * @accessible: the `SitAccessible` instance which owns the AT context
 * @display: a `GdkDisplay`
 *
 * Creates a new `SitTestATContext` instance for @accessible, using the
 * given @accessible_role.
 *
 * Returns: (transfer full): the newly created `SitTestATContext` instance
 */
SitATContext *
sit_test_at_context_new (SitAccessibleRole  accessible_role,
                         SitAccessible     *accessible,
                         GdkDisplay        *display)
{
  return g_object_new (SIT_TYPE_TEST_AT_CONTEXT,
                       "accessible-role", accessible_role,
                       "accessible", accessible,
                       "display", display,
                       NULL);
}

/**
 * sit_test_accessible_has_role:
 * @accessible: a `SitAccessible`
 * @role: a `SitAccessibleRole`
 *
 * Checks whether the `SitAccessible:accessible-role` of the accessible
 * is @role.
 *
 * Returns: %TRUE if the role matches
 */
gboolean
sit_test_accessible_has_role (SitAccessible     *accessible,
                              SitAccessibleRole  role)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE (accessible), FALSE);

  return sit_accessible_get_accessible_role (accessible) == role;
}

/**
 * sit_test_accessible_has_property:
 * @accessible: a `SitAccessible`
 * @property: a `SitAccessibleProperty`
 *
 * Checks whether the `SitAccessible` has @property set.
 *
 * Returns: %TRUE if the @property is set in the @accessible
 */
gboolean
sit_test_accessible_has_property (SitAccessible         *accessible,
                                  SitAccessibleProperty  property)
{
  SitATContext *context;
  gboolean res;

  g_return_val_if_fail (SIT_IS_ACCESSIBLE (accessible), FALSE);

  context = sit_accessible_get_at_context (accessible);
  if (context == NULL)
    return FALSE;

  res = sit_at_context_has_accessible_property (context, property);

  g_object_unref (context);

  return res;
}

/**
 * sit_test_accessible_check_property:
 * @accessible: a `SitAccessible`
 * @property: a `SitAccessibleProperty`
 * @...: the expected value of @property
 *
 * Checks whether the accessible @property of @accessible is set to
 * a specific value.
 *
 * Returns: (transfer full): the value of the accessible property
 */
char *
sit_test_accessible_check_property (SitAccessible         *accessible,
                                    SitAccessibleProperty  property,
                                    ...)
{
  char *res = NULL;
  va_list args;

  va_start (args, property);

  GError *error = NULL;
  SitAccessibleValue *check_value =
    sit_accessible_value_collect_for_property (property, &error, &args);

  va_end (args);

  if (error != NULL)
    {
      res = g_strdup (error->message);
      g_error_free (error);
      return res;
    }

  if (check_value == NULL)
    check_value = sit_accessible_value_get_default_for_property (property);

  SitATContext *context = sit_accessible_get_at_context (accessible);
  SitAccessibleValue *real_value =
    sit_at_context_get_accessible_property (context, property);

  if (sit_accessible_value_equal (check_value, real_value))
    goto out;

  res = sit_accessible_value_to_string (real_value);

out:
  sit_accessible_value_unref (check_value);
  g_object_unref (context);

  return res;
}

/**
 * sit_test_accessible_has_state:
 * @accessible: a `SitAccessible`
 * @state: a `SitAccessibleState`
 *
 * Checks whether the `SitAccessible` has @state set.
 *
 * Returns: %TRUE if the @state is set in the @accessible
 */
gboolean
sit_test_accessible_has_state (SitAccessible      *accessible,
                               SitAccessibleState  state)
{
  SitATContext *context;
  gboolean res;

  g_return_val_if_fail (SIT_IS_ACCESSIBLE (accessible), FALSE);

  context = sit_accessible_get_at_context (accessible);
  if (context == NULL)
    return FALSE;

  res = sit_at_context_has_accessible_state (context, state);

  g_object_unref (context);

  return res;
}

/**
 * sit_test_accessible_check_state:
 * @accessible: a `SitAccessible`
 * @state: a `SitAccessibleState`
 * @...: the expected value of @state
 *
 * Checks whether the accessible @state of @accessible is set to
 * a specific value.
 *
 * Returns: (transfer full): the value of the accessible state
 */
char *
sit_test_accessible_check_state (SitAccessible      *accessible,
                                 SitAccessibleState  state,
                                 ...)
{
  char *res = NULL;
  va_list args;

  va_start (args, state);

  GError *error = NULL;
  SitAccessibleValue *check_value =
    sit_accessible_value_collect_for_state (state, &error, &args);

  va_end (args);

  if (error != NULL)
    {
      res = g_strdup (error->message);
      g_error_free (error);
      return res;
    }

  if (check_value == NULL)
    check_value = sit_accessible_value_get_default_for_state (state);

  SitATContext *context = sit_accessible_get_at_context (accessible);
  SitAccessibleValue *real_value =
    sit_at_context_get_accessible_state (context, state);

  if (sit_accessible_value_equal (check_value, real_value))
    goto out;

  res = sit_accessible_value_to_string (real_value);

out:
  sit_accessible_value_unref (check_value);
  g_object_unref (context);

  return res;
}

/**
 * sit_test_accessible_has_relation:
 * @accessible: a `SitAccessible`
 * @relation: a `SitAccessibleRelation`
 *
 * Checks whether the `SitAccessible` has @relation set.
 *
 * Returns: %TRUE if the @relation is set in the @accessible
 */
gboolean
sit_test_accessible_has_relation (SitAccessible         *accessible,
                                  SitAccessibleRelation  relation)
{
  SitATContext *context;
  gboolean res;

  g_return_val_if_fail (SIT_IS_ACCESSIBLE (accessible), FALSE);

  context = sit_accessible_get_at_context (accessible);
  if (context == NULL)
    return FALSE;

  res = sit_at_context_has_accessible_relation (context, relation);

  g_object_unref (context);

  return res;
}

/**
 * sit_test_accessible_check_relation:
 * @accessible: a `SitAccessible`
 * @relation: a `SitAccessibleRelation`
 * @...: the expected value of @relation
 *
 * Checks whether the accessible @relation of @accessible is set to
 * a specific value.
 *
 * Returns: (transfer full): the value of the accessible relation
 */
char *
sit_test_accessible_check_relation (SitAccessible         *accessible,
                                    SitAccessibleRelation  relation,
                                    ...)
{
  char *res = NULL;
  va_list args;

  va_start (args, relation);

  GError *error = NULL;
  SitAccessibleValue *check_value =
    sit_accessible_value_collect_for_relation (relation, &error, &args);

  va_end (args);

  if (error != NULL)
    {
      res = g_strdup (error->message);
      g_error_free (error);
      return res;
    }

  if (check_value == NULL)
    check_value = sit_accessible_value_get_default_for_relation (relation);

  SitATContext *context = sit_accessible_get_at_context (accessible);
  SitAccessibleValue *real_value =
    sit_at_context_get_accessible_relation (context, relation);

  if (sit_accessible_value_equal (check_value, real_value))
    goto out;

  res = sit_accessible_value_to_string (real_value);

out:
  sit_accessible_value_unref (check_value);
  g_object_unref (context);

  return res;
}

/**
 * sit_test_accessible_assertion_message_role:
 * @domain: a domain
 * @file: a file name
 * @line: the line in @file
 * @func: a function name in @file
 * @expr: the expression being tested
 * @accessible: a `SitAccessible`
 * @expected_role: the expected `SitAccessibleRole`
 * @actual_role: the actual `SitAccessibleRole`
 *
 * Prints an assertion message for sit_test_accessible_assert_role().
 */
void
sit_test_accessible_assertion_message_role (const char        *domain,
                                            const char        *file,
                                            int                line,
                                            const char        *func,
                                            const char        *expr,
                                            SitAccessible     *accessible,
                                            SitAccessibleRole  expected_role,
                                            SitAccessibleRole  actual_role)
{
  char *role_name = g_enum_to_string (SIT_TYPE_ACCESSIBLE_ROLE, actual_role);
  char *s = g_strdup_printf ("assertion failed: (%s): %s.accessible-role = %s (%d)",
                             expr,
                             G_OBJECT_TYPE_NAME (accessible),
                             role_name,
                             actual_role);

  g_assertion_message (domain, file, line, func, s);

  g_free (role_name);
  g_free (s);
}
