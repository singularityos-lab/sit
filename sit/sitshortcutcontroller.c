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


/**
 * SitShortcutController:
 *
 * Manages keyboard shortcuts and their activation.
 *
 * Most common shortcuts are using this controller implicitly, e.g. by
 * adding a mnemonic underline to a [class@Sit.Label], or by installing a key
 * binding using [method@Sit.WidgetClass.add_binding], or by adding accelerators
 * to global actions using [method@Sit.Application.set_accels_for_action].
 *
 * But it is possible to create your own shortcut controller, and add
 * shortcuts to it.
 *
 * `SitShortcutController` implements [iface@Gio.ListModel] for querying the
 * shortcuts that have been added to it.
 *
 * # SitShortcutController as SitBuildable
 *
 * `SitShortcutController`s can be created in [class@Sit.Builder] ui files, to set up
 * shortcuts in the same place as the widgets.
 *
 * An example of a UI definition fragment with `SitShortcutController`:
 * ```xml
 *   <object class='SitButton'>
 *     <child>
 *       <object class='SitShortcutController'>
 *         <property name='scope'>managed</property>
 *         <child>
 *           <object class='SitShortcut'>
 *             <property name='trigger'>&lt;Control&gt;k</property>
 *             <property name='action'>activate</property>
 *           </object>
 *         </child>
 *       </object>
 *     </child>
 *   </object>
 * ```
 *
 * This example creates a [class@Sit.ActivateAction] for triggering the
 * `activate` signal of the [class@Sit.Button]. See [ctor@Sit.ShortcutAction.parse_string]
 * for the syntax for other kinds of [class@Sit.ShortcutAction]. See
 * [ctor@Sit.ShortcutTrigger.parse_string] to learn more about the syntax
 * for triggers.
 */

#include "config.h"

#include "sitshortcutcontrollerprivate.h"

#include "sitflattenlistmodel.h"
#include "sitbuildable.h"
#include "siteventcontrollerprivate.h"
#include "sitshortcut.h"
#include "sitshortcutmanager.h"
#include "sitshortcuttrigger.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitnative.h"
#include "sitdebug.h"
#include "sitmodelbuttonprivate.h"

#include <sit/display.h>

struct _SitShortcutController
{
  SitEventController parent_instance;

  GListModel *shortcuts;
  SitShortcutScope scope;
  SitModifierType mnemonics_modifiers;

  gulong shortcuts_changed_id;
  guint custom_shortcuts : 1;

  guint last_activated;
};

struct _SitShortcutControllerClass
{
  SitEventControllerClass parent_class;
};

enum {
  PROP_0,
  PROP_ITEM_TYPE,
  PROP_MNEMONICS_MODIFIERS,
  PROP_MODEL,
  PROP_N_ITEMS,
  PROP_SCOPE,

  N_PROPS
};

static GParamSpec *properties[N_PROPS] = { NULL, };

static GType
sit_shortcut_controller_list_model_get_item_type (GListModel *list)
{
  return G_TYPE_OBJECT;
}

static guint
sit_shortcut_controller_list_model_get_n_items (GListModel *list)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (list);

  return g_list_model_get_n_items (self->shortcuts);
}

static gpointer
sit_shortcut_controller_list_model_get_item (GListModel *list,
                                             guint       position)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (list);

  return g_list_model_get_item (self->shortcuts, position);
}

static void
sit_shortcut_controller_list_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_shortcut_controller_list_model_get_item_type;
  iface->get_n_items = sit_shortcut_controller_list_model_get_n_items;
  iface->get_item = sit_shortcut_controller_list_model_get_item;
}

static void
sit_shortcut_controller_buildable_add_child (SitBuildable  *buildable,
                                             SitBuilder    *builder,
                                             GObject       *child,
                                             const char    *type)
{
  if (type != NULL)
    {
      SIT_BUILDER_WARN_INVALID_CHILD_TYPE (buildable, type);
    }
  if (SIT_IS_SHORTCUT (child))
    {
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (buildable), g_object_ref (SIT_SHORTCUT (child)));
    }
  else
    {
      g_warning ("Cannot add an object of type %s to a controller of type %s",
                 g_type_name (G_OBJECT_TYPE (child)), g_type_name (G_OBJECT_TYPE (buildable)));
    }
}

static void
sit_shortcut_controller_buildable_init (SitBuildableIface *iface)
{
  iface->add_child = sit_shortcut_controller_buildable_add_child;
}

G_DEFINE_TYPE_WITH_CODE (SitShortcutController, sit_shortcut_controller,
                         SIT_TYPE_EVENT_CONTROLLER,
                         G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_shortcut_controller_list_model_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE, sit_shortcut_controller_buildable_init))

static gboolean
sit_shortcut_controller_is_rooted (SitShortcutController *self)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self));

  if (widget == NULL)
    return FALSE;

  return sit_widget_get_root (widget) != NULL;
}

static void
sit_shortcut_controller_items_changed_cb (GListModel            *model,
                                          guint                  position,
                                          guint                  removed,
                                          guint                  added,
                                          SitShortcutController *self)
{
  g_list_model_items_changed (G_LIST_MODEL (self), position, removed, added);
  if (removed != added)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
}

static void
sit_shortcut_controller_set_property (GObject      *object,
                                      guint         prop_id,
                                      const GValue *value,
                                      GParamSpec   *pspec)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (object);

  switch (prop_id)
    {
    case PROP_MNEMONICS_MODIFIERS:
      sit_shortcut_controller_set_mnemonics_modifiers (self, g_value_get_flags (value));
      break;

    case PROP_MODEL:
      {
        GListModel *model = g_value_get_object (value);
        if (model == NULL)
          {
            self->shortcuts = G_LIST_MODEL (g_list_store_new (SIT_TYPE_SHORTCUT));
            self->custom_shortcuts = TRUE;
          }
        else
          {
            self->shortcuts = g_object_ref (model);
            self->custom_shortcuts = FALSE;
          }

        self->shortcuts_changed_id =  g_signal_connect (self->shortcuts,
                                                        "items-changed",
                                                        G_CALLBACK (sit_shortcut_controller_items_changed_cb),
                                                        self);
      }
      break;

    case PROP_SCOPE:
      sit_shortcut_controller_set_scope (self, g_value_get_enum (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcut_controller_get_property (GObject    *object,
                                      guint       prop_id,
                                      GValue     *value,
                                      GParamSpec *pspec)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (object);

  switch (prop_id)
    {
    case PROP_ITEM_TYPE:
      g_value_set_gtype (value, G_TYPE_OBJECT);
      break;

    case PROP_MNEMONICS_MODIFIERS:
      g_value_set_flags (value, self->mnemonics_modifiers);
      break;

    case PROP_N_ITEMS:
      g_value_set_uint (value, g_list_model_get_n_items (self->shortcuts));
      break;

    case PROP_SCOPE:
      g_value_set_enum (value, self->scope);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcut_controller_dispose (GObject *object)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (object);

  if (self->custom_shortcuts)
    g_list_store_remove_all (G_LIST_STORE (self->shortcuts));

  G_OBJECT_CLASS (sit_shortcut_controller_parent_class)->dispose (object);
}

static void
sit_shortcut_controller_finalize (GObject *object)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (object);

  g_clear_signal_handler (&self->shortcuts_changed_id, self->shortcuts);
  g_clear_object (&self->shortcuts);

  G_OBJECT_CLASS (sit_shortcut_controller_parent_class)->finalize (object);
}

typedef struct {
  SitShortcut *shortcut;
  SitWidget *widget;
  guint index;
} ShortcutData;

static void
shortcut_data_free (gpointer data)
{
  ShortcutData *sdata = data;

  g_object_unref (sdata->shortcut);
}

static gboolean
sit_shortcut_controller_run_controllers (SitEventController *controller,
                                         SitEvent           *event,
                                         double              x,
                                         double              y,
                                         gboolean            enable_mnemonics)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (controller);
  int i, p;
  GArray *shortcuts = NULL;
  gboolean has_exact = FALSE;
  gboolean retval = FALSE;

  for (i = 0, p = g_list_model_get_n_items (self->shortcuts); i < p; i++)
    {
      SitShortcut *shortcut;
      ShortcutData *data;
      guint index;
      SitWidget *widget;
      SitNative *native;

      /* This is not entirely right, but we only want to do round-robin cycling
       * for mnemonics.
       */
      if (enable_mnemonics)
        index = (self->last_activated + 1 + i) % g_list_model_get_n_items (self->shortcuts);
      else
        index = i;

      shortcut = g_list_model_get_item (self->shortcuts, index);
      if (!SIT_IS_SHORTCUT (shortcut))
        {
          g_object_unref (shortcut);
          continue;
        }

      switch (sit_shortcut_trigger_trigger (sit_shortcut_get_trigger (shortcut), event, enable_mnemonics))
        {
        case SIT_KEY_MATCH_PARTIAL:
          if (!has_exact)
            break;
          G_GNUC_FALLTHROUGH;

        case SIT_KEY_MATCH_NONE:
          g_object_unref (shortcut);
          continue;

        case SIT_KEY_MATCH_EXACT:
          if (!has_exact)
            {
              if (shortcuts)
                g_array_set_size (shortcuts, 0);
            }
          has_exact = TRUE;
          break;

        default:
          g_assert_not_reached ();
        }

      widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self));
      if (!self->custom_shortcuts &&
          SIT_IS_FLATTEN_LIST_MODEL (self->shortcuts))
        {
          GListModel *model = sit_flatten_list_model_get_model_for_item (SIT_FLATTEN_LIST_MODEL (self->shortcuts), index);
          if (SIT_IS_SHORTCUT_CONTROLLER (model))
            widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (model));
        }

      if (!_sit_widget_is_sensitive (widget) ||
          !_sit_widget_get_mapped (widget))
        {
          g_object_unref (shortcut);
          continue;
        }

      native = sit_widget_get_native (widget);
      if (!native ||
          !sit_surface_get_mapped (sit_native_get_surface (native)))
        {
          g_object_unref (shortcut);
          continue;
        }

      if (G_UNLIKELY (!shortcuts))
        {
          shortcuts = g_array_sized_new (FALSE, TRUE, sizeof (ShortcutData), 8);
          g_array_set_clear_func (shortcuts, shortcut_data_free);
        }

      g_array_set_size (shortcuts, shortcuts->len + 1);
      data = &g_array_index (shortcuts, ShortcutData, shortcuts->len - 1);
      data->shortcut = shortcut;
      data->index = index;
      data->widget = widget;
    }

  if (SIT_DEBUG_CHECK (KEYBINDINGS))
    {
      g_message ("Found %u shortcuts triggered %s by %s %u %u",
                 shortcuts ? shortcuts->len : 0,
                 has_exact ? "exactly" : "approximately",
                 sit_event_get_event_type (event) == SIT_KEY_PRESS ? "key press" : "key release",
                 sit_key_event_get_keyval (event),
                 sit_event_get_modifier_state (event));
    }

  if (!shortcuts)
    return retval;

  p = shortcuts->len;
  for (i = 0; i < shortcuts->len; i++)
    {
      const ShortcutData *data = &g_array_index (shortcuts, ShortcutData, i);

      if (sit_shortcut_action_activate (sit_shortcut_get_action (data->shortcut),
                                        i == p - 1 ? SIT_SHORTCUT_ACTION_EXCLUSIVE : 0,
                                        data->widget,
                                        sit_shortcut_get_arguments (data->shortcut)))
        {
          self->last_activated = data->index;
          retval = TRUE;
          break;
        }
    }

  g_array_free (shortcuts, TRUE);

  return retval;
}

static gboolean
sit_shortcut_controller_handle_event (SitEventController *controller,
                                      SitEvent           *event,
                                      double              x,
                                      double              y)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (controller);
  SitEventType event_type = sit_event_get_event_type (event);
  gboolean enable_mnemonics;

  if (self->scope != SIT_SHORTCUT_SCOPE_LOCAL)
    return FALSE;

  if (event_type != SIT_KEY_PRESS && event_type != SIT_KEY_RELEASE)
    return FALSE;

  if (event_type == SIT_KEY_PRESS)
    {
      SitModifierType modifiers, consumed_modifiers;

      modifiers = sit_event_get_modifier_state (event);
      consumed_modifiers = sit_key_event_get_consumed_modifiers (event);
      enable_mnemonics = (modifiers & ~consumed_modifiers & sit_accelerator_get_default_mod_mask ()) == self->mnemonics_modifiers;
    }
  else
    {
      enable_mnemonics = FALSE;
    }

  return sit_shortcut_controller_run_controllers (controller, event, x, y, enable_mnemonics);
}

static void
update_accel (SitShortcut    *shortcut,
              SitActionMuxer *muxer,
              gboolean        set)
{
  SitShortcutTrigger *trigger;
  SitShortcutAction *action;
  GVariant *target;
  const char *action_name;
  char *action_and_target;
  char *accel = NULL;

  if (!muxer)
    return;

  action = sit_shortcut_get_action (shortcut);
  if (!SIT_IS_NAMED_ACTION (action))
    return;

  trigger = sit_shortcut_get_trigger (shortcut);
  if (!SIT_IS_KEYVAL_TRIGGER (trigger))
    return;

  target = sit_shortcut_get_arguments (shortcut);
  action_name = sit_named_action_get_action_name (SIT_NAMED_ACTION (action));
  action_and_target = sit_print_action_and_target (NULL, action_name, target);
  if (set)
    accel = sit_shortcut_trigger_to_string (trigger);
  sit_action_muxer_set_primary_accel (muxer, action_and_target, accel);

  g_free (action_and_target);
  g_free (accel);
}

void
sit_shortcut_controller_update_accels (SitShortcutController *self)
{
  GListModel *shortcuts = self->shortcuts;
  SitWidget *widget;
  SitActionMuxer *muxer;
  guint i, p;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self));
  if (!widget || SIT_IS_MODEL_BUTTON (widget))
    return;

  muxer = _sit_widget_get_action_muxer (widget, TRUE);
  for (i = 0, p = g_list_model_get_n_items (shortcuts); i < p; i++)
    {
      SitShortcut *shortcut = g_list_model_get_item (shortcuts, i);
      if (SIT_IS_SHORTCUT (shortcut))
        update_accel (shortcut, muxer, TRUE);
      g_object_unref (shortcut);
    }
}

static void
sit_shortcut_controller_set_widget (SitEventController *controller,
                                    SitWidget          *widget)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (controller);

  SIT_EVENT_CONTROLLER_CLASS (sit_shortcut_controller_parent_class)->set_widget (controller, widget);

  sit_shortcut_controller_update_accels (self);

  if (_sit_widget_get_root (widget))
    sit_shortcut_controller_root (self);
}

static void
sit_shortcut_controller_unset_widget (SitEventController *controller)
{
  SitShortcutController *self = SIT_SHORTCUT_CONTROLLER (controller);
  SitWidget *widget = sit_event_controller_get_widget (controller);

  if (_sit_widget_get_root (widget))
    sit_shortcut_controller_unroot (self);

#if 0
  int i;
  for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (controller)); i++)
    {
      SitShortcut *shortcut = g_list_model_get_item (G_LIST_MODEL (controller), i);
      if (SIT_IS_SHORTCUT (shortcut))
        update_accel (shortcut, widget, FALSE);
      g_object_unref (shortcut);
    }
#endif

  SIT_EVENT_CONTROLLER_CLASS (sit_shortcut_controller_parent_class)->unset_widget (controller);
}

static void
sit_shortcut_controller_class_init (SitShortcutControllerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitEventControllerClass *controller_class = SIT_EVENT_CONTROLLER_CLASS (klass);

  object_class->dispose = sit_shortcut_controller_dispose;
  object_class->finalize = sit_shortcut_controller_finalize;
  object_class->set_property = sit_shortcut_controller_set_property;
  object_class->get_property = sit_shortcut_controller_get_property;

  controller_class->handle_event = sit_shortcut_controller_handle_event;
  controller_class->set_widget = sit_shortcut_controller_set_widget;
  controller_class->unset_widget = sit_shortcut_controller_unset_widget;

  /**
   * SitShortcutController:item-type:
   *
   * The type of items. See [method@Gio.ListModel.get_item_type].
   *
   * Since: 4.8
   **/
  properties[PROP_ITEM_TYPE] =
    g_param_spec_gtype ("item-type", NULL, NULL,
                        G_TYPE_OBJECT,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitShortcutController:mnemonic-modifiers: (getter get_mnemonics_modifiers) (setter set_mnemonics_modifiers)
   *
   * The modifiers that need to be pressed to allow mnemonics activation.
   */
  properties[PROP_MNEMONICS_MODIFIERS] =
      g_param_spec_flags ("mnemonic-modifiers", NULL, NULL,
                          SIT_TYPE_MODIFIER_TYPE,
                          SIT_ALT_MASK,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitShortcutController:model:
   *
   * A list model to take shortcuts from.
   */
  properties[PROP_MODEL] =
      g_param_spec_object ("model", NULL, NULL,
                           G_TYPE_LIST_MODEL,
                           G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitShortcutController:n-items:
   *
   * The number of items. See [method@Gio.ListModel.get_n_items].
   *
   * Since: 4.8
   **/
  properties[PROP_N_ITEMS] =
    g_param_spec_uint ("n-items", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitShortcutController:scope:
   *
   * What scope the shortcuts will be handled in.
   */
  properties[PROP_SCOPE] =
      g_param_spec_enum ("scope", NULL, NULL,
                         SIT_TYPE_SHORTCUT_SCOPE,
                         SIT_SHORTCUT_SCOPE_LOCAL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, properties);
}

static void
sit_shortcut_controller_init (SitShortcutController *self)
{
  self->mnemonics_modifiers = SIT_ALT_MASK;
}

void
sit_shortcut_controller_root (SitShortcutController *self)
{
  SitShortcutManager *manager;

  switch (self->scope)
    {
    case SIT_SHORTCUT_SCOPE_LOCAL:
      return;

    case SIT_SHORTCUT_SCOPE_MANAGED:
      {
        SitWidget *widget;

        for (widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self));
             !SIT_IS_SHORTCUT_MANAGER (widget);
             widget = _sit_widget_get_parent (widget))
          ;

        if (!SIT_IS_SHORTCUT_MANAGER (widget))
          return;

        manager = SIT_SHORTCUT_MANAGER (widget);
      }
      break;

    case SIT_SHORTCUT_SCOPE_GLOBAL:
      {
        SitRoot *root = sit_widget_get_root (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self)));

        if (!SIT_IS_SHORTCUT_MANAGER (root))
          return;

        manager = SIT_SHORTCUT_MANAGER (root);
      }
      break;

    default:
      g_assert_not_reached ();
      return;
    }

  SIT_SHORTCUT_MANAGER_GET_IFACE (manager)->add_controller (manager, self);
}

void
sit_shortcut_controller_unroot (SitShortcutController *self)
{
  SitShortcutManager *manager;

  switch (self->scope)
    {
    case SIT_SHORTCUT_SCOPE_LOCAL:
      return;

    case SIT_SHORTCUT_SCOPE_MANAGED:
      {
        SitWidget *widget;

        for (widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self));
             !SIT_IS_SHORTCUT_MANAGER (widget);
             widget = _sit_widget_get_parent (widget))
          ;

        if (!SIT_IS_SHORTCUT_MANAGER (widget))
          return;

        manager = SIT_SHORTCUT_MANAGER (widget);
      }
      break;

    case SIT_SHORTCUT_SCOPE_GLOBAL:
      {
        SitRoot *root = sit_widget_get_root (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self)));

        if (!SIT_IS_SHORTCUT_MANAGER (root))
          return;

        manager = SIT_SHORTCUT_MANAGER (root);
      }
      break;

    default:
      g_assert_not_reached ();
      return;
    }

  SIT_SHORTCUT_MANAGER_GET_IFACE (manager)->remove_controller (manager, self);
}

/**
 * sit_shortcut_controller_new:
 *
 * Creates a new shortcut controller.
 *
 * Returns: a newly created shortcut controller
 */
SitEventController *
sit_shortcut_controller_new (void)
{
  return g_object_new (SIT_TYPE_SHORTCUT_CONTROLLER,
                       NULL);
}

/**
 * sit_shortcut_controller_new_for_model:
 * @model: a `GListModel` containing shortcuts
 *
 * Creates a new shortcut controller that takes its shortcuts from
 * the given list model.
 *
 * A controller created by this function does not let you add or
 * remove individual shortcuts using the shortcut controller api,
 * but you can change the contents of the model.
 *
 * Returns: a newly created shortcut controller
 */
SitEventController *
sit_shortcut_controller_new_for_model (GListModel *model)
{
  g_return_val_if_fail (G_IS_LIST_MODEL (model), NULL);

  return g_object_new (SIT_TYPE_SHORTCUT_CONTROLLER,
                       "model", model,
                       NULL);
}

/**
 * sit_shortcut_controller_add_shortcut:
 * @self: the controller
 * @shortcut: (transfer full): a `SitShortcut`
 *
 * Adds @shortcut to the list of shortcuts handled by @self.
 *
 * If this controller uses an external shortcut list, this
 * function does nothing.
 */
void
sit_shortcut_controller_add_shortcut (SitShortcutController *self,
                                      SitShortcut           *shortcut)
{
  SitWidget *widget;

  g_return_if_fail (SIT_IS_SHORTCUT_CONTROLLER (self));
  g_return_if_fail (SIT_IS_SHORTCUT (shortcut));

  if (!self->custom_shortcuts)
    {
      g_object_unref (shortcut);
      return;
    }

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self));
  if (widget)
    {
      SitActionMuxer *muxer = _sit_widget_get_action_muxer (widget, TRUE);

      update_accel (shortcut, muxer, TRUE);
    }

  g_list_store_append (G_LIST_STORE (self->shortcuts), shortcut);
  g_object_unref (shortcut);
}

/**
 * sit_shortcut_controller_remove_shortcut:
 * @self: the controller
 * @shortcut: a `SitShortcut`
 *
 * Removes @shortcut from the list of shortcuts handled by @self.
 *
 * If @shortcut had not been added to @controller or this controller
 * uses an external shortcut list, this function does nothing.
 **/
void
sit_shortcut_controller_remove_shortcut (SitShortcutController  *self,
                                         SitShortcut            *shortcut)
{
  SitWidget *widget;
  guint i;

  g_return_if_fail (SIT_IS_SHORTCUT_CONTROLLER (self));
  g_return_if_fail (SIT_IS_SHORTCUT (shortcut));

  if (!self->custom_shortcuts)
    return;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (self));
  if (widget)
    {
      SitActionMuxer *muxer = _sit_widget_get_action_muxer (widget, FALSE);

      update_accel (shortcut, muxer, FALSE);
    }

  for (i = 0; i < g_list_model_get_n_items (self->shortcuts); i++)
    {
      SitShortcut *item = g_list_model_get_item (self->shortcuts, i);

      if (item == shortcut)
        {
          g_object_unref (item);
          g_list_store_remove (G_LIST_STORE (self->shortcuts), i);
          return;
        }

      g_object_unref (item);
    }
}

/**
 * sit_shortcut_controller_set_scope:
 * @self: a `SitShortcutController`
 * @scope: the new scope to use
 *
 * Sets the controller to have the given @scope.
 *
 * The scope allows shortcuts to be activated outside of the normal
 * event propagation. In particular, it allows installing global
 * keyboard shortcuts that can be activated even when a widget does
 * not have focus.
 *
 * With %SIT_SHORTCUT_SCOPE_LOCAL, shortcuts will only be activated
 * when the widget has focus.
 */
void
sit_shortcut_controller_set_scope (SitShortcutController *self,
                                   SitShortcutScope       scope)
{
  gboolean rooted;

  g_return_if_fail (SIT_IS_SHORTCUT_CONTROLLER (self));

  if (self->scope == scope)
    return;

  rooted = sit_shortcut_controller_is_rooted (self);

  if (rooted)
    sit_shortcut_controller_unroot (self);

  self->scope = scope;

  if (rooted)
    sit_shortcut_controller_root (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SCOPE]);
}

/**
 * sit_shortcut_controller_get_scope:
 * @self: a `SitShortcutController`
 *
 * Gets the scope for when this controller activates its shortcuts.
 *
 * See [method@Sit.ShortcutController.set_scope] for details.
 *
 * Returns: the controller's scope
 */
SitShortcutScope
sit_shortcut_controller_get_scope (SitShortcutController *self)
{
  g_return_val_if_fail (SIT_IS_SHORTCUT_CONTROLLER (self), SIT_SHORTCUT_SCOPE_LOCAL);

  return self->scope;
}

/**
 * sit_shortcut_controller_set_mnemonics_modifiers: (set-property mnemonic-modifiers)
 * @self: a `SitShortcutController`
 * @modifiers: the new mnemonics_modifiers to use
 *
 * Sets the controller to use the given modifier for mnemonics.
 *
 * The mnemonics modifiers determines which modifiers need to be pressed to allow
 * activation of shortcuts with mnemonics triggers.
 *
 * SIT normally uses the Alt modifier for mnemonics, except in `SitPopoverMenu`s,
 * where mnemonics can be triggered without any modifiers. It should be very
 * rarely necessary to change this, and doing so is likely to interfere with
 * other shortcuts.
 *
 * This value is only relevant for local shortcut controllers. Global and managed
 * shortcut controllers will have their shortcuts activated from other places which
 * have their own modifiers for activating mnemonics.
 */
void
sit_shortcut_controller_set_mnemonics_modifiers (SitShortcutController *self,
                                                 SitModifierType        modifiers)
{
  g_return_if_fail (SIT_IS_SHORTCUT_CONTROLLER (self));

  if (self->mnemonics_modifiers == modifiers)
    return;

  self->mnemonics_modifiers = modifiers;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MNEMONICS_MODIFIERS]);
}

/**
 * sit_shortcut_controller_get_mnemonics_modifiers: (get-property mnemonic-modifiers)
 * @self: a `SitShortcutController`
 *
 * Gets the mnemonics modifiers for when this controller activates its shortcuts.
 *
 * Returns: the controller's mnemonics modifiers
 */
SitModifierType
sit_shortcut_controller_get_mnemonics_modifiers (SitShortcutController *self)
{
  g_return_val_if_fail (SIT_IS_SHORTCUT_CONTROLLER (self), 0);

  return self->mnemonics_modifiers;
}
