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

#include "sitshortcutmanager.h"
#include "sitshortcutmanagerprivate.h"
#include "sitflattenlistmodel.h"

/**
 * SitShortcutManager:
 *
 * An interface that is used to implement shortcut scopes.
 *
 * This is important for [iface@Sit.Native] widgets that have their
 * own surface, since the event controllers that are used to implement
 * managed and global scopes are limited to the same native.
 *
 * Examples for widgets implementing `SitShortcutManager` are
 * [class@Sit.Window] and [class@Sit.Popover].
 *
 * Every widget that implements `SitShortcutManager` will be used as a
 * `SIT_SHORTCUT_SCOPE_MANAGED`.
 */

G_DEFINE_INTERFACE (SitShortcutManager, sit_shortcut_manager, G_TYPE_OBJECT)

void
sit_shortcut_manager_create_controllers (SitWidget *widget)
{
  SitFlattenListModel *model;
  SitEventController *controller;

  model = sit_flatten_list_model_new (G_LIST_MODEL (g_list_store_new (SIT_TYPE_SHORTCUT_CONTROLLER)));
  g_object_set_data_full (G_OBJECT (widget), "sit-shortcut-manager-bubble", model, g_object_unref);
  controller = sit_shortcut_controller_new_for_model (G_LIST_MODEL (model));
  sit_event_controller_set_static_name (controller, "sit-shortcut-manager-bubble");
  sit_widget_add_controller (widget, controller);

  model = sit_flatten_list_model_new (G_LIST_MODEL (g_list_store_new (SIT_TYPE_SHORTCUT_CONTROLLER)));
  g_object_set_data_full (G_OBJECT (widget), "sit-shortcut-manager-capture", model, g_object_unref);
  controller = sit_shortcut_controller_new_for_model (G_LIST_MODEL (model));
  sit_event_controller_set_static_name (controller, "sit-shortcut-manager-capture");
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);
  sit_widget_add_controller (widget, controller);
}

static SitFlattenListModel *
sit_shortcut_manager_get_model (SitShortcutManager  *self,
                                SitPropagationPhase  phase)
{
  switch (phase)
    {
    case SIT_PHASE_CAPTURE:
      return g_object_get_data (G_OBJECT (self), "sit-shortcut-manager-capture");
    case SIT_PHASE_BUBBLE:
      return g_object_get_data (G_OBJECT (self), "sit-shortcut-manager-bubble");
    case SIT_PHASE_NONE:
    case SIT_PHASE_TARGET:
      return NULL;
    default:
      g_assert_not_reached ();
      return NULL;
    }
}

static void
sit_shortcut_manager_add_controller (SitShortcutManager    *self,
                                     SitShortcutController *controller)
{
  SitFlattenListModel *model;
  SitPropagationPhase phase;

  phase = sit_event_controller_get_propagation_phase (SIT_EVENT_CONTROLLER (controller));
  model = sit_shortcut_manager_get_model (self, phase);
  if (model)
    {
      GListModel *store = sit_flatten_list_model_get_model (model); 
      g_list_store_append (G_LIST_STORE (store), controller);
    }
}

static void
sit_shortcut_manager_remove_controller_for_phase (SitShortcutManager    *self,
                                                  SitShortcutController *controller,
                                                  SitPropagationPhase    phase)
{
  SitFlattenListModel *model;

  model = sit_shortcut_manager_get_model (self, phase);
  if (model)
    {
      GListModel *store;
      guint position;

      store = sit_flatten_list_model_get_model (model);
      if (g_list_store_find (G_LIST_STORE (store), controller, &position))
        g_list_store_remove (G_LIST_STORE (store), position);
    }
}

static void
propagation_phase_changed (SitShortcutController *controller,
                           GParamSpec            *pspec,
                           SitShortcutManager    *self)
{
  /* Remove from all models and readd */
  sit_shortcut_manager_remove_controller_for_phase (self, controller, SIT_PHASE_CAPTURE);
  sit_shortcut_manager_remove_controller_for_phase (self, controller, SIT_PHASE_BUBBLE);

  sit_shortcut_manager_add_controller (self, controller);
}

static void
sit_shortcut_manager_default_add_controller (SitShortcutManager    *self,
                                             SitShortcutController *controller)
{
  sit_shortcut_manager_add_controller (self, controller);

  g_signal_connect_object (controller, "notify::propagation-phase",
                           G_CALLBACK (propagation_phase_changed), self, G_CONNECT_DEFAULT);

}

static void
sit_shortcut_manager_default_remove_controller (SitShortcutManager    *self,
                                                SitShortcutController *controller)
{
  SitPropagationPhase phase;

  phase = sit_event_controller_get_propagation_phase (SIT_EVENT_CONTROLLER (controller));
  sit_shortcut_manager_remove_controller_for_phase (self, controller, phase);

  g_signal_handlers_disconnect_by_func (controller, propagation_phase_changed, self);
}

static void
sit_shortcut_manager_default_init (SitShortcutManagerInterface *iface)
{
  iface->add_controller = sit_shortcut_manager_default_add_controller;
  iface->remove_controller = sit_shortcut_manager_default_remove_controller;
}

