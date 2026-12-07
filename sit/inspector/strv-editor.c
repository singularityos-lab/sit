/*
 * Copyright (c) 2015 Red Hat, Inc.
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

#include "strv-editor.h"
#include "sitaccessible.h"
#include "sitbutton.h"
#include "sitentry.h"
#include "sitbox.h"
#include "sitorientable.h"
#include "sitmarshalers.h"

enum
{
  CHANGED,
  N_SIGNALS
};

static guint signals[N_SIGNALS] = { 0 };

G_DEFINE_TYPE (SitInspectorStrvEditor, sit_inspector_strv_editor, SIT_TYPE_BOX);

static void
emit_changed (SitInspectorStrvEditor *editor)
{
  if (editor->blocked)
    return;

  g_signal_emit (editor, signals[CHANGED], 0);
}

static void
remove_string (SitButton              *button,
               SitInspectorStrvEditor *editor)
{
  SitWidget *row;

  row = sit_widget_get_parent (SIT_WIDGET (button));
  sit_box_remove (SIT_BOX (sit_widget_get_parent (row)), row);
  emit_changed (editor);
}

static void
add_string (SitInspectorStrvEditor *editor,
            const char             *str)
{
  SitWidget *box;
  SitWidget *entry;
  SitWidget *button;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (box, "linked");

  entry = sit_entry_new ();
  sit_editable_set_text (SIT_EDITABLE (entry), str);
  sit_accessible_update_property (SIT_ACCESSIBLE (entry),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, _("Value"),
                                  -1);
  sit_box_append (SIT_BOX (box), entry);
  g_object_set_data (G_OBJECT (box), "entry", entry);
  g_signal_connect_swapped (entry, "notify::text", G_CALLBACK (emit_changed), editor);

  button = sit_button_new_from_icon_name ("user-trash-symbolic");
  sit_widget_add_css_class (button, "image-button");
  sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL,
                                  g_strdup_printf (_("Remove %s"), str),
                                  -1);
  sit_box_append (SIT_BOX (box), button);
  g_signal_connect (button, "clicked", G_CALLBACK (remove_string), editor);

  sit_box_append (SIT_BOX (editor->box), box);

  sit_widget_grab_focus (entry);

  emit_changed (editor);
}

static void
add_cb (SitButton              *button,
        SitInspectorStrvEditor *editor)
{
  add_string (editor, "");
}

static void
sit_inspector_strv_editor_init (SitInspectorStrvEditor *editor)
{
  sit_box_set_spacing (SIT_BOX (editor), 6);
  sit_orientable_set_orientation (SIT_ORIENTABLE (editor), SIT_ORIENTATION_HORIZONTAL);
  editor->box = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);

  editor->button = sit_button_new_from_icon_name ("list-add-symbolic");
  sit_widget_add_css_class (editor->button, "image-button");
  sit_widget_set_focus_on_click (editor->button, FALSE);
  sit_widget_set_valign (editor->button, SIT_ALIGN_START);
  sit_accessible_update_property (SIT_ACCESSIBLE (editor->button),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, _("Add"),
                                  -1);
  g_signal_connect (editor->button, "clicked", G_CALLBACK (add_cb), editor);

  sit_box_append (SIT_BOX (editor), editor->box);
  sit_box_append (SIT_BOX (editor), editor->button);
}

static void
sit_inspector_strv_editor_class_init (SitInspectorStrvEditorClass *class)
{
  signals[CHANGED] =
    g_signal_new ("changed",
                  G_TYPE_FROM_CLASS (class),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitInspectorStrvEditorClass, changed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);
}

void
sit_inspector_strv_editor_set_strv (SitInspectorStrvEditor  *editor,
                                    char                   **strv)
{
  SitWidget *child;
  int i;

  editor->blocked = TRUE;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (editor->box))))
    sit_box_remove (SIT_BOX (editor->box), child);

  if (strv)
    {
      for (i = 0; strv[i]; i++)
        add_string (editor, strv[i]);
    }

  editor->blocked = FALSE;

  emit_changed (editor);
}

char **
sit_inspector_strv_editor_get_strv (SitInspectorStrvEditor *editor)
{
  SitWidget *child;
  GPtrArray *p;

  p = g_ptr_array_new ();

  for (child = sit_widget_get_first_child (editor->box);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      SitEntry *entry;

      entry = SIT_ENTRY (g_object_get_data (G_OBJECT (child), "entry"));
      g_ptr_array_add (p, g_strdup (sit_editable_get_text (SIT_EDITABLE (entry))));
    }

  g_ptr_array_add (p, NULL);

  return (char **)g_ptr_array_free (p, FALSE);
}
