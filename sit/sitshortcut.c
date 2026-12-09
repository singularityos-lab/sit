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

#include "config.h"

#include "sitshortcut.h"

#include "sitshortcutaction.h"
#include "sitshortcuttrigger.h"
#include "sitwidget.h"

/**
 * SitShortcut:
 *
 * Describes a keyboard shortcut.
 *
 * It contains a description of how to trigger the shortcut via a
 * [class@Sit.ShortcutTrigger] and a way to activate the shortcut
 * on a widget via a [class@Sit.ShortcutAction].
 *
 * The actual work is usually done via [class@Sit.ShortcutController],
 * which decides if and when to activate a shortcut. Using that controller
 * directly however is rarely necessary as various higher level
 * convenience APIs exist on `SitWidget`s that make it easier to use
 * shortcuts in SIT.
 *
 * `SitShortcut` does provide functionality to make it easy for users
 * to work with shortcuts, either by providing informational strings
 * for display purposes or by allowing shortcuts to be configured.
 */

struct _SitShortcut
{
  GObject parent_instance;

  SitShortcutAction *action;
  SitShortcutTrigger *trigger;
  GVariant *args;
};

enum
{
  PROP_0,
  PROP_ACTION,
  PROP_ARGUMENTS,
  PROP_TRIGGER,

  N_PROPS
};

G_DEFINE_TYPE (SitShortcut, sit_shortcut, G_TYPE_OBJECT)

static GParamSpec *properties[N_PROPS] = { NULL, };

static void
sit_shortcut_dispose (GObject *object)
{
  SitShortcut *self = SIT_SHORTCUT (object);

  g_clear_object (&self->action);
  g_clear_object (&self->trigger);
  g_clear_pointer (&self->args, g_variant_unref);

  G_OBJECT_CLASS (sit_shortcut_parent_class)->dispose (object);
}

static void
sit_shortcut_get_property (GObject    *object,
                           guint       property_id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  SitShortcut *self = SIT_SHORTCUT (object);

  switch (property_id)
    {
    case PROP_ACTION:
      g_value_set_object (value, self->action);
      break;

    case PROP_ARGUMENTS:
      g_value_set_variant (value, self->args);
      break;

    case PROP_TRIGGER:
      g_value_set_object (value, self->trigger);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_shortcut_set_property (GObject      *object,
                           guint         property_id,
                           const GValue *value,
                           GParamSpec   *pspec)
{
  SitShortcut *self = SIT_SHORTCUT (object);

  switch (property_id)
    {
    case PROP_ACTION:
      sit_shortcut_set_action (self, g_value_dup_object (value));
      break;

    case PROP_ARGUMENTS:
      sit_shortcut_set_arguments (self, g_value_get_variant (value));
      break;

    case PROP_TRIGGER:
      sit_shortcut_set_trigger (self, g_value_dup_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_shortcut_class_init (SitShortcutClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->dispose = sit_shortcut_dispose;
  gobject_class->get_property = sit_shortcut_get_property;
  gobject_class->set_property = sit_shortcut_set_property;

  /**
   * SitShortcut:action:
   *
   * The action that gets activated by this shortcut.
   */
  properties[PROP_ACTION] =
    g_param_spec_object ("action", NULL, NULL,
                         SIT_TYPE_SHORTCUT_ACTION,
                         G_PARAM_READWRITE |
                         G_PARAM_EXPLICIT_NOTIFY |
                         G_PARAM_STATIC_STRINGS);

  /**
   * SitShortcut:arguments:
   *
   * Arguments passed to activation.
   */
  properties[PROP_ARGUMENTS] =
    g_param_spec_variant ("arguments", NULL, NULL,
                          G_VARIANT_TYPE_ANY,
                          NULL,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitShortcut:trigger:
   *
   * The trigger that triggers this shortcut.
   */
  properties[PROP_TRIGGER] =
    g_param_spec_object ("trigger", NULL, NULL,
                         SIT_TYPE_SHORTCUT_TRIGGER,
                         G_PARAM_READWRITE |
                         G_PARAM_EXPLICIT_NOTIFY |
                         G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);
}

static void
sit_shortcut_init (SitShortcut *self)
{
  self->action = g_object_ref (sit_nothing_action_get ());
  self->trigger = g_object_ref (sit_never_trigger_get ());
}

/**
 * sit_shortcut_new:
 * @trigger: (transfer full) (nullable): The trigger that will trigger the shortcut
 * @action: (transfer full) (nullable): The action that will be activated upon
 *    triggering
 *
 * Creates a new `SitShortcut` that is triggered by
 * @trigger and then activates @action.
 *
 * Returns: a new `SitShortcut`
 */
SitShortcut *
sit_shortcut_new (SitShortcutTrigger *trigger,
                  SitShortcutAction  *action)
{
  SitShortcut *shortcut;

  shortcut = g_object_new (SIT_TYPE_SHORTCUT,
                           "action", action,
                           "trigger", trigger,
                           NULL);

  if (trigger)
    g_object_unref (trigger);
  if (action)
    g_object_unref (action);

  return shortcut;
}

/**
 * sit_shortcut_new_with_arguments: (skip)
 * @trigger: (transfer full) (nullable): The trigger that will trigger the shortcut
 * @action: (transfer full) (nullable): The action that will be activated upon
 *   triggering
 * @format_string: (nullable): GVariant format string for arguments or %NULL for
 *   no arguments
 * @...: arguments, as given by format string.
 *
 * Creates a new `SitShortcut` that is triggered by @trigger and then activates
 * @action with arguments given by @format_string.
 *
 * Returns: a new `SitShortcut`
 */
SitShortcut *
sit_shortcut_new_with_arguments (SitShortcutTrigger *trigger,
                                 SitShortcutAction  *action,
                                 const char         *format_string,
                                 ...)
{
  SitShortcut *shortcut;
  GVariant *args;

  if (format_string)
    {
      va_list valist;
      va_start (valist, format_string);
      args = g_variant_new_va (format_string, NULL, &valist);
      va_end (valist);
    }
  else
    {
      args = NULL;
    }

  shortcut = g_object_new (SIT_TYPE_SHORTCUT,
                           "action", action,
                           "arguments", args,
                           "trigger", trigger,
                           NULL);

  if (trigger)
    g_object_unref (trigger);
  if (action)
    g_object_unref (action);

  return shortcut;
}

/**
 * sit_shortcut_get_action:
 * @self: a `SitShortcut`
 *
 * Gets the action that is activated by this shortcut.
 *
 * Returns: (transfer none) (nullable): the action
 */
SitShortcutAction *
sit_shortcut_get_action (SitShortcut *self)
{
  g_return_val_if_fail (SIT_IS_SHORTCUT (self), NULL);

  return self->action;
}

/**
 * sit_shortcut_set_action:
 * @self: a `SitShortcut`
 * @action: (transfer full) (nullable): The new action.
 *   If the @action is %NULL, the nothing action will be used.
 *
 * Sets the new action for @self to be @action.
 */
void
sit_shortcut_set_action (SitShortcut *self,
                         SitShortcutAction *action)
{
  g_return_if_fail (SIT_IS_SHORTCUT (self));

  if (action == NULL)
    action = g_object_ref (sit_nothing_action_get ());

  if (g_set_object (&self->action, action))
    {
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ACTION]);
      g_object_unref (action);
    }
}

/**
 * sit_shortcut_get_trigger:
 * @self: a `SitShortcut`
 *
 * Gets the trigger used to trigger @self.
 *
 * Returns: (transfer none) (nullable): the trigger used
 */
SitShortcutTrigger *
sit_shortcut_get_trigger (SitShortcut *self)
{
  g_return_val_if_fail (SIT_IS_SHORTCUT (self), NULL);

  return self->trigger;
}

/**
 * sit_shortcut_set_trigger:
 * @self: a `SitShortcut`
 * @trigger: (transfer full) (nullable): The new trigger.
 *   If the @trigger is %NULL, the never trigger will be used.
 *
 * Sets the new trigger for @self to be @trigger.
 */
void
sit_shortcut_set_trigger (SitShortcut *self,
                          SitShortcutTrigger *trigger)
{
  g_return_if_fail (SIT_IS_SHORTCUT (self));

  if (trigger == NULL)
    trigger = g_object_ref (sit_never_trigger_get ());

  if (g_set_object (&self->trigger, trigger))
    {
      g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TRIGGER]);
      g_object_unref (trigger);
    }
}

/**
 * sit_shortcut_get_arguments:
 * @self: a `SitShortcut`
 *
 * Gets the arguments that are passed when activating the shortcut.
 *
 * Returns: (transfer none) (nullable): the arguments
 */
GVariant *
sit_shortcut_get_arguments (SitShortcut *self)
{
  g_return_val_if_fail (SIT_IS_SHORTCUT (self), NULL);

  return self->args;
}

/**
 * sit_shortcut_set_arguments:
 * @self: a `SitShortcut`
 * @args: (nullable): arguments to pass when activating @self
 *
 * Sets the arguments to pass when activating the shortcut.
 */
void
sit_shortcut_set_arguments (SitShortcut *self,
                            GVariant    *args)
{
  g_return_if_fail (SIT_IS_SHORTCUT (self));

  if (self->args == args)
    return;
  
  g_clear_pointer (&self->args, g_variant_unref);
  if (args)
    self->args = g_variant_ref_sink (args);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ARGUMENTS]);
}
