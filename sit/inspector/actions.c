/*
 * Copyright (c) 2014 Red Hat, Inc.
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

#include "config.h"
#include <glib/gi18n-lib.h>

#include "actions.h"
#include "action-editor.h"
#include "action-holder.h"

#include "sitapplication.h"
#include "sitapplicationwindow.h"
#include "sitwidgetprivate.h"
#include "sitactionmuxerprivate.h"
#include "sitactionobserverprivate.h"
#include "sitactionobservableprivate.h"
#include "sitpopover.h"
#include "sitlabel.h"
#include "sitstack.h"
#include "sitlistbox.h"
#include "sitsizegroup.h"
#include "sitboxlayout.h"


struct _SitInspectorActions
{
  SitWidget parent;

  SitWidget *swin;
  SitWidget *list;
  SitWidget *button;

  GObject *object;

  GListStore *actions;
  SitSortListModel *sorted;
  SitColumnViewColumn *name;
};

typedef struct _SitInspectorActionsClass
{
  SitWidgetClass parent;
} SitInspectorActionsClass;

enum {
  PROP_0,
  PROP_BUTTON
};

static void sit_inspector_actions_observer_iface_init (SitActionObserverInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitInspectorActions, sit_inspector_actions, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACTION_OBSERVER, sit_inspector_actions_observer_iface_init))

static void
sit_inspector_actions_init (SitInspectorActions *sl)
{
 SitBoxLayout *layout;

  sit_widget_init_template (SIT_WIDGET (sl));

  layout = SIT_BOX_LAYOUT (sit_widget_get_layout_manager (SIT_WIDGET (sl)));
  sit_orientable_set_orientation (SIT_ORIENTABLE (layout), SIT_ORIENTATION_VERTICAL);
}

static void
action_added (GObject             *owner,
              const char          *action_name,
              SitInspectorActions *sl)
{
  ActionHolder *holder = action_holder_new (owner, action_name);
  g_list_store_append (sl->actions, holder);
  g_object_unref (holder);
}

static void
setup_name_cb (SitSignalListItemFactory *factory,
               SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_widget_add_css_class (label, "cell");
  sit_list_item_set_child (list_item, label);
}

static void
bind_name_cb (SitSignalListItemFactory *factory,
              SitListItem              *list_item)
{
  gpointer item;
  SitWidget *label;

  item = sit_list_item_get_item (list_item);
  label = sit_list_item_get_child (list_item);

  sit_label_set_label (SIT_LABEL (label), action_holder_get_name (ACTION_HOLDER (item)));
}

static void
setup_enabled_cb (SitSignalListItemFactory *factory,
                  SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.5);
  sit_widget_add_css_class (label, "cell");
  sit_list_item_set_child (list_item, label);
}

static void
update_enabled (ActionHolder *holder,
                SitLabel     *label)
{
  GObject *owner = action_holder_get_owner (holder);
  const char *name = action_holder_get_name (holder);
  gboolean enabled = FALSE;

  if (G_IS_ACTION_GROUP (owner))
    enabled = g_action_group_get_action_enabled (G_ACTION_GROUP (owner), name);
  else if (!SIT_IS_ACTION_MUXER (owner) ||
           !sit_action_muxer_query_action (SIT_ACTION_MUXER (owner), name,
                                           &enabled, NULL, NULL, NULL, NULL))
    enabled = FALSE;

  sit_label_set_label (label, enabled ? "+" : "-");
}

static void
bind_enabled_cb (SitSignalListItemFactory *factory,
                 SitListItem              *list_item)
{
  gpointer item = sit_list_item_get_item (list_item);
  SitWidget *label = sit_list_item_get_child (list_item);

  g_signal_connect (item, "changed", G_CALLBACK (update_enabled), label);

  update_enabled (ACTION_HOLDER (item), SIT_LABEL (label));
}

static void
unbind_enabled_cb (SitSignalListItemFactory *factory,
                   SitListItem              *list_item)
{
  gpointer item = sit_list_item_get_item (list_item);
  SitWidget *label = sit_list_item_get_child (list_item);

  g_signal_handlers_disconnect_by_func (item, update_enabled, label);
}

static void
setup_parameter_cb (SitSignalListItemFactory *factory,
                    SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.5);
  sit_widget_add_css_class (label, "cell");
  sit_list_item_set_child (list_item, label);
}

static void
bind_parameter_cb (SitSignalListItemFactory *factory,
                   SitListItem              *list_item)
{
  gpointer item;
  SitWidget *label;
  GObject *owner;
  const char *name;
  const char *parameter;

  item = sit_list_item_get_item (list_item);
  label = sit_list_item_get_child (list_item);

  owner = action_holder_get_owner (ACTION_HOLDER (item));
  name = action_holder_get_name (ACTION_HOLDER (item));
  if (G_IS_ACTION_GROUP (owner))
    parameter = (const char *)g_action_group_get_action_parameter_type (G_ACTION_GROUP (owner), name);
  else if (!SIT_IS_ACTION_MUXER (owner) ||
           !sit_action_muxer_query_action (SIT_ACTION_MUXER (owner), name,
                                           NULL, (const GVariantType **)&parameter, NULL, NULL, NULL))
    parameter = "(Unknown)";

  sit_label_set_label (SIT_LABEL (label), parameter);
}

static void
setup_state_cb (SitSignalListItemFactory *factory,
                SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_widget_set_margin_start (label, 5);
  sit_widget_set_margin_end (label, 5);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_widget_add_css_class (label, "cell");
  sit_list_item_set_child (list_item, label);
}

static void
update_state (ActionHolder *h,
              SitLabel     *label)
{
  GObject *owner = action_holder_get_owner (h);
  const char *name = action_holder_get_name (h);
  GVariant *state;

  if (G_IS_ACTION_GROUP (owner))
    state = g_action_group_get_action_state (G_ACTION_GROUP (owner), name);
  else if (!SIT_IS_ACTION_MUXER (owner) ||
           !sit_action_muxer_query_action (SIT_ACTION_MUXER (owner), name,
                                           NULL, NULL, NULL, NULL, &state))
    state = NULL;

  if (state)
    {
      char *state_string;

      state_string = g_variant_print (state, FALSE);
      sit_label_set_label (label, state_string);
      g_free (state_string);
      g_variant_unref (state);
    }
  else
    sit_label_set_label (label, "");
}

static void
bind_state_cb (SitSignalListItemFactory *factory,
               SitListItem              *list_item)
{
  gpointer item = sit_list_item_get_item (list_item);
  SitWidget *label = sit_list_item_get_child (list_item);

  g_signal_connect (item, "changed", G_CALLBACK (update_state), label);

  update_state (ACTION_HOLDER (item), SIT_LABEL (label));
}

static void
unbind_state_cb (SitSignalListItemFactory *factory,
                 SitListItem              *list_item)
{
  gpointer item = sit_list_item_get_item (list_item);
  SitWidget *label = sit_list_item_get_child (list_item);

  g_signal_handlers_disconnect_by_func (item, update_state, label);
}

static void
setup_changes_cb (SitSignalListItemFactory *factory,
                  SitListItem              *list_item)
{
  SitWidget *editor;

  editor = sit_inspector_action_editor_new ();
  sit_widget_add_css_class (editor, "cell");
  sit_list_item_set_child (list_item, editor);
}

static void
update_changes (ActionHolder             *h,
                SitInspectorActionEditor *editor)
{
  sit_inspector_action_editor_update (editor);
}

static void
bind_changes_cb (SitSignalListItemFactory *factory,
                 SitListItem              *list_item)
{
  gpointer item = sit_list_item_get_item (list_item);
  SitWidget *editor = sit_list_item_get_child (list_item);
  GObject *owner = action_holder_get_owner (ACTION_HOLDER (item));
  const char *name = action_holder_get_name (ACTION_HOLDER (item));

  sit_inspector_action_editor_set (SIT_INSPECTOR_ACTION_EDITOR (editor), owner, name);

  g_signal_connect (item, "changed", G_CALLBACK (update_changes), editor);
}

static void
unbind_changes_cb (SitSignalListItemFactory *factory,
                   SitListItem              *list_item)
{
  gpointer item = sit_list_item_get_item (list_item);
  SitWidget *editor = sit_list_item_get_child (list_item);

  g_signal_handlers_disconnect_by_func (item, update_changes, editor);
}

static void
add_group (SitInspectorActions *sl,
           GActionGroup        *group)
{
  int i;
  char **names;

  names = g_action_group_list_actions (group);
  for (i = 0; names[i]; i++)
    action_added (G_OBJECT (group), names[i], sl);
  g_strfreev (names);
}

static void
add_muxer (SitInspectorActions *sl,
           SitActionMuxer      *muxer)
{
  int i;
  char **names;

  names = sit_action_muxer_list_actions (muxer, FALSE);
  for (i = 0; names[i]; i++)
    action_added (G_OBJECT (muxer), names[i], sl);
  g_strfreev (names);
}

static gboolean
reload (SitInspectorActions *sl)
{
  gboolean loaded = FALSE;

  g_object_unref (sl->actions);
  sl->actions = g_list_store_new (ACTION_TYPE_HOLDER);

  if (SIT_IS_APPLICATION (sl->object))
    {
      add_group (sl, G_ACTION_GROUP (sl->object));
      loaded = TRUE;
    }
  else if (SIT_IS_WIDGET (sl->object))
    {
      SitActionMuxer *muxer;

      muxer = _sit_widget_get_action_muxer (SIT_WIDGET (sl->object), FALSE);
      if (muxer)
        {
          add_muxer (sl, muxer);
          loaded = TRUE;
        }
    }

  sit_sort_list_model_set_model (sl->sorted, G_LIST_MODEL (sl->actions));

  return loaded;
}

static void
refresh_all (SitInspectorActions *sl)
{
  reload (sl);
}

static void
action_changed (SitInspectorActions *sl,
                const char          *name)
{
  unsigned int n_actions;

  n_actions = g_list_model_get_n_items (G_LIST_MODEL (sl->actions));
  for (unsigned int i = 0; i < n_actions; i++)
    {
      ActionHolder *h = ACTION_HOLDER (g_list_model_get_item (G_LIST_MODEL (sl->actions), i));

      if (g_str_equal (action_holder_get_name (h), name))
        {
          action_holder_changed (h);
          g_object_unref (h);
          break;
        }

      g_object_unref (h);
    }
}

static void
action_enabled_changed (GActionGroup        *group,
                        const char          *action_name,
                        gboolean             enabled,
                        SitInspectorActions *sl)
{
  action_changed (sl, action_name);
}

static void
action_state_changed (GActionGroup        *group,
                      const char          *action_name,
                      GVariant            *state,
                      SitInspectorActions *sl)
{
  action_changed (sl, action_name);
}

static void
observer_action_added (SitActionObserver    *observer,
                       SitActionObservable  *observable,
                       const char           *action_name,
                       const GVariantType   *parameter_type,
                       gboolean              enabled,
                       GVariant             *state)
{
}

static void
observer_action_removed (SitActionObserver   *observer,
                         SitActionObservable *observable,
                         const char          *action_name)
{
}

static void
observer_action_enabled_changed (SitActionObserver   *observer,
                                 SitActionObservable *observable,
                                 const char          *action_name,
                                 gboolean             enabled)
{
  action_changed (SIT_INSPECTOR_ACTIONS (observer), action_name);
}

static void
observer_action_state_changed (SitActionObserver   *observer,
                               SitActionObservable *observable,
                               const char          *action_name,
                               GVariant            *state)
{
  action_changed (SIT_INSPECTOR_ACTIONS (observer), action_name);
}

static void
observer_primary_accel_changed (SitActionObserver   *observer,
                                SitActionObservable *observable,
                                const char          *action_name,
                                const char          *action_and_target)
{
}

static void
sit_inspector_actions_observer_iface_init (SitActionObserverInterface *iface)
{
  iface->action_added = observer_action_added;
  iface->action_removed = observer_action_removed;
  iface->action_enabled_changed = observer_action_enabled_changed;
  iface->action_state_changed = observer_action_state_changed;
  iface->primary_accel_changed = observer_primary_accel_changed;
}

static void
sit_inspector_actions_connect (SitInspectorActions *sl)
{
  if (G_IS_ACTION_GROUP (sl->object))
    {
      g_signal_connect (sl->object, "action-enabled-changed",
                        G_CALLBACK (action_enabled_changed), sl);
      g_signal_connect (sl->object, "action-state-changed",
                        G_CALLBACK (action_state_changed), sl);
    }
  else if (SIT_IS_WIDGET (sl->object))
    {
      SitActionMuxer *muxer;

      muxer = _sit_widget_get_action_muxer (SIT_WIDGET (sl->object), FALSE);

      if (muxer)
        {
          int i;
          char **names;
  
          names = sit_action_muxer_list_actions (muxer, FALSE);
          for (i = 0; names[i]; i++)
            {
              sit_action_observable_register_observer (SIT_ACTION_OBSERVABLE (muxer), names[i], SIT_ACTION_OBSERVER (sl));
            }
          g_strfreev (names);
        }
    }
}

static void
sit_inspector_actions_disconnect (SitInspectorActions *sl)
{
  if (G_IS_ACTION_GROUP (sl->object))
    {
      g_signal_handlers_disconnect_by_func (sl->object, action_enabled_changed, sl);
      g_signal_handlers_disconnect_by_func (sl->object, action_state_changed, sl);
    }
  else if (SIT_IS_WIDGET (sl->object))
    {
      SitActionMuxer *muxer;

      muxer = _sit_widget_get_action_muxer (SIT_WIDGET (sl->object), FALSE);

      if (muxer)
        {
          int i;
          char **names;

          names = sit_action_muxer_list_actions (muxer, FALSE);
          for (i = 0; names[i]; i++)
            sit_action_observable_unregister_observer (SIT_ACTION_OBSERVABLE (muxer), names[i], SIT_ACTION_OBSERVER (sl));
          g_strfreev (names);
        }
    }
}

void
sit_inspector_actions_set_object (SitInspectorActions *sl,
                                  GObject             *object)
{
  SitWidget *stack;
  SitStackPage *page;
  gboolean loaded;

  stack = sit_widget_get_parent (SIT_WIDGET (sl));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (sl));
  sit_stack_page_set_visible (page, FALSE);

  if (sl->object)
    sit_inspector_actions_disconnect (sl);

  g_set_object (&sl->object, object);

  sit_column_view_sort_by_column (SIT_COLUMN_VIEW (sl->list), sl->name, SIT_SORT_ASCENDING);
  loaded = reload (sl);
  sit_stack_page_set_visible (page, loaded);

  if (sl->object)
    sit_inspector_actions_connect (sl);
}

static void
get_property (GObject    *object,
              guint       param_id,
              GValue     *value,
              GParamSpec *pspec)
{
  SitInspectorActions *sl = SIT_INSPECTOR_ACTIONS (object);

  switch (param_id)
    {
    case PROP_BUTTON:
      g_value_set_object (value, sl->button);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
set_property (GObject      *object,
              guint         param_id,
              const GValue *value,
              GParamSpec   *pspec)
{
  SitInspectorActions *sl = SIT_INSPECTOR_ACTIONS (object);

  switch (param_id)
    {
    case PROP_BUTTON:
      sl->button = g_value_get_object (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static char *
holder_name (gpointer item)
{
  return g_strdup (action_holder_get_name (ACTION_HOLDER (item)));
}

static void
constructed (GObject *object)
{
  SitInspectorActions *sl = SIT_INSPECTOR_ACTIONS (object);
  SitSorter *sorter;
  GListModel *model;

  g_signal_connect_swapped (sl->button, "clicked",
                            G_CALLBACK (refresh_all), sl);

  sorter = SIT_SORTER (sit_string_sorter_new (sit_cclosure_expression_new (G_TYPE_STRING,
                                                               NULL,
                                                               0, NULL,
                                                               (GCallback)holder_name,
                                                               NULL, NULL)));
  sit_column_view_column_set_sorter (sl->name, sorter);
  g_object_unref (sorter);

  sl->actions = g_list_store_new (ACTION_TYPE_HOLDER);
  sl->sorted = sit_sort_list_model_new (g_object_ref (G_LIST_MODEL (sl->actions)),
                                        g_object_ref (sit_column_view_get_sorter (SIT_COLUMN_VIEW (sl->list))));
  model = G_LIST_MODEL (sit_no_selection_new (g_object_ref (G_LIST_MODEL (sl->sorted))));
  sit_column_view_set_model (SIT_COLUMN_VIEW (sl->list), SIT_SELECTION_MODEL (model));
  g_object_unref (model);
}

static void
dispose (GObject *object)
{
  SitInspectorActions *sl = SIT_INSPECTOR_ACTIONS (object);

  if (sl->object)
    sit_inspector_actions_disconnect (sl);

  g_clear_object (&sl->sorted);
  g_clear_object (&sl->actions);
  g_clear_object (&sl->object);

  sit_widget_dispose_template (SIT_WIDGET (sl), SIT_TYPE_INSPECTOR_ACTIONS);

  G_OBJECT_CLASS (sit_inspector_actions_parent_class)->dispose (object);
}

static void
sit_inspector_actions_class_init (SitInspectorActionsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;
  object_class->get_property = get_property;
  object_class->set_property = set_property;
  object_class->constructed = constructed;

  g_object_class_install_property (object_class, PROP_BUTTON,
      g_param_spec_object ("button", NULL, NULL,
                           SIT_TYPE_WIDGET, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/actions.ui");
  sit_widget_class_bind_template_child (widget_class, SitInspectorActions, swin);
  sit_widget_class_bind_template_child (widget_class, SitInspectorActions, list);
  sit_widget_class_bind_template_child (widget_class, SitInspectorActions, name);
  sit_widget_class_bind_template_callback (widget_class, setup_name_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_name_cb);
  sit_widget_class_bind_template_callback (widget_class, setup_enabled_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_enabled_cb);
  sit_widget_class_bind_template_callback (widget_class, unbind_enabled_cb);
  sit_widget_class_bind_template_callback (widget_class, setup_parameter_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_parameter_cb);
  sit_widget_class_bind_template_callback (widget_class, setup_state_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_state_cb);
  sit_widget_class_bind_template_callback (widget_class, unbind_state_cb);
  sit_widget_class_bind_template_callback (widget_class, setup_changes_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_changes_cb);
  sit_widget_class_bind_template_callback (widget_class, unbind_changes_cb);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
}

// vim: set et sw=2 ts=2:
