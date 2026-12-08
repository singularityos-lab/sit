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

#include "action-editor.h"
#include "variant-editor.h"

#include "sittogglebutton.h"
#include "sitentry.h"
#include "sitlabel.h"
#include "sitbox.h"
#include "sitboxlayout.h"
#include "sitorientable.h"
#include "sitactionmuxerprivate.h"

struct _SitInspectorActionEditor
{
  SitWidget parent;

  GObject *owner;
  char *name;
  gboolean enabled;
  const GVariantType *parameter_type;
  GVariantType *state_type;
  GVariant *state;
  SitWidget *activate_button;
  SitWidget *parameter_entry;
  SitWidget *state_entry;
  SitWidget *state_editor;
};

typedef struct
{
  SitWidgetClass parent;
} SitInspectorActionEditorClass;

enum
{
  PROP_0,
  PROP_OWNER,
  PROP_NAME
};

G_DEFINE_TYPE (SitInspectorActionEditor, sit_inspector_action_editor, SIT_TYPE_WIDGET)

static void update_widgets (SitInspectorActionEditor *r);

static void
activate_action (SitWidget                *button,
                 SitInspectorActionEditor *r)
{
  GVariant *parameter = NULL;

  if (r->parameter_entry)
    parameter = sit_inspector_variant_editor_get_value (r->parameter_entry);
  if (G_IS_ACTION_GROUP (r->owner))
    g_action_group_activate_action (G_ACTION_GROUP (r->owner), r->name, parameter);
  else if (SIT_IS_ACTION_MUXER (r->owner))
    sit_action_muxer_activate_action (SIT_ACTION_MUXER (r->owner), r->name, parameter);

  update_widgets (r);
}

static void
parameter_changed (SitWidget *editor,
                   gpointer   data)
{
  SitInspectorActionEditor *r = data;
  GVariant *value;

  value = sit_inspector_variant_editor_get_value (editor);
  sit_widget_set_sensitive (r->activate_button, r->enabled && value != NULL);
  if (value)
    g_variant_unref (value);
}

static void
state_changed (SitWidget *editor,
               gpointer   data)
{
  SitInspectorActionEditor *r = data;
  GVariant *value;

  value = sit_inspector_variant_editor_get_value (editor);
  if (!value)
    return;

  g_variant_ref_sink (value);
  if (g_variant_equal (value, r->state))
    {
      g_variant_unref (value);
      return;
    }

  if (G_IS_ACTION_GROUP (r->owner))
    g_action_group_change_action_state (G_ACTION_GROUP (r->owner), r->name, value);
  else if (SIT_IS_ACTION_MUXER (r->owner))
    sit_action_muxer_change_action_state (SIT_ACTION_MUXER (r->owner), r->name, value);

  g_variant_unref (value);
}

static void
sit_inspector_action_editor_init (SitInspectorActionEditor *r)
{
  SitBoxLayout *layout;
  SitWidget *row, *activate, *label;

  layout = SIT_BOX_LAYOUT (sit_widget_get_layout_manager (SIT_WIDGET (r)));
  sit_orientable_set_orientation (SIT_ORIENTABLE (layout), SIT_ORIENTATION_HORIZONTAL);
  sit_box_layout_set_spacing (layout, 10);

  row = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  activate = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (row), activate);

  r->activate_button = sit_button_new_with_label (_("Activate"));
  g_signal_connect (r->activate_button, "clicked", G_CALLBACK (activate_action), r);

  sit_box_append (SIT_BOX (activate), r->activate_button);

  r->parameter_entry = sit_inspector_variant_editor_new (NULL, parameter_changed, r);
  sit_widget_set_visible (r->parameter_entry, FALSE);
  sit_box_append (SIT_BOX (activate), r->parameter_entry);

  sit_widget_set_parent (row, SIT_WIDGET (r));

  r->state_editor = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  label = sit_label_new (_("Set State"));
  sit_box_append (SIT_BOX (r->state_editor), label);
  r->state_entry = sit_inspector_variant_editor_new (NULL, state_changed, r);
  sit_box_append (SIT_BOX (r->state_editor), r->state_entry);
  sit_widget_set_parent (r->state_editor, SIT_WIDGET (r));
  sit_widget_set_visible (r->state_editor, FALSE);
}

static void
update_widgets (SitInspectorActionEditor *r)
{
  g_clear_pointer (&r->state, g_variant_unref);

  if (G_IS_ACTION_GROUP (r->owner))
    {
      if (!g_action_group_query_action (G_ACTION_GROUP (r->owner), r->name,
                                        &r->enabled, &r->parameter_type, NULL, NULL,
                                        &r->state))
        {
          r->enabled = FALSE;
          r->parameter_type = NULL;
          r->state = NULL;
        }
    }
  else if (SIT_IS_ACTION_MUXER (r->owner))
    {
      if (!sit_action_muxer_query_action (SIT_ACTION_MUXER (r->owner), r->name,
                                          &r->enabled, &r->parameter_type, NULL, NULL,
                                          &r->state))
        {
          r->enabled = FALSE;
          r->parameter_type = NULL;
          r->state = NULL;
        }
    }
  else
    {
      r->enabled = FALSE;
      r->parameter_type = NULL;
      r->state = NULL;
    }

  sit_widget_set_sensitive (r->activate_button, r->enabled);
  sit_widget_set_sensitive (r->parameter_entry, r->enabled);
  sit_widget_set_visible (r->parameter_entry, r->parameter_type != NULL);
  if (r->parameter_type)
    sit_inspector_variant_editor_set_type (r->parameter_entry, r->parameter_type);

  sit_widget_set_visible (r->state_editor, r->state != NULL);
  if (r->state)
    {
      if (r->state_type)
        g_variant_type_free (r->state_type);
      r->state_type = g_variant_type_copy (g_variant_get_type (r->state));
      sit_inspector_variant_editor_set_value (r->state_entry, r->state);
    }
}

static void
dispose (GObject *object)
{
  SitInspectorActionEditor *r = SIT_INSPECTOR_ACTION_EDITOR (object);
  SitWidget *child;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (r))))
    sit_widget_unparent (child);

  g_clear_pointer (&r->name, g_free);
  g_clear_pointer (&r->state_type, g_variant_type_free);
  g_clear_pointer (&r->state, g_variant_unref);

  G_OBJECT_CLASS (sit_inspector_action_editor_parent_class)->dispose (object);
}

static void
get_property (GObject    *object,
              guint       param_id,
              GValue     *value,
              GParamSpec *pspec)
{
  SitInspectorActionEditor *r = SIT_INSPECTOR_ACTION_EDITOR (object);

  switch (param_id)
    {
    case PROP_OWNER:
      g_value_set_object (value, r->owner);
      break;

    case PROP_NAME:
      g_value_set_string (value, r->name);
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
  SitInspectorActionEditor *r = SIT_INSPECTOR_ACTION_EDITOR (object);

  switch (param_id)
    {
    case PROP_OWNER:
      r->owner = g_value_get_object (value);
      g_assert (r->owner == NULL ||
                G_IS_ACTION_GROUP (r->owner) ||
                SIT_IS_ACTION_MUXER (r->owner));
      break;

    case PROP_NAME:
      g_free (r->name);
      r->name = g_value_dup_string (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID(object, param_id, pspec);
      break;
    }
}

static void
sit_inspector_action_editor_class_init (SitInspectorActionEditorClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;
  object_class->get_property = get_property;
  object_class->set_property = set_property;

  g_object_class_install_property (object_class, PROP_OWNER,
      g_param_spec_object ("owner", NULL, NULL,
                           G_TYPE_OBJECT, G_PARAM_READWRITE));

  g_object_class_install_property (object_class, PROP_NAME,
      g_param_spec_string ("name", NULL, NULL,
                           NULL, G_PARAM_READWRITE));

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
}

SitWidget *
sit_inspector_action_editor_new (void)
{
  return g_object_new (SIT_TYPE_INSPECTOR_ACTION_EDITOR, NULL);
}

void
sit_inspector_action_editor_set (SitInspectorActionEditor *self,
                                 GObject                  *owner,
                                 const char               *name)
{
  g_object_set (self, "owner", owner, "name", name, NULL);
  update_widgets (self);
}

void
sit_inspector_action_editor_update (SitInspectorActionEditor *self)
{
  update_widgets (self);
}
