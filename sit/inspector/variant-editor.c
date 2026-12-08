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

#include "variant-editor.h"

#include "sitsizegroup.h"
#include "sitcheckbutton.h"
#include "sitentry.h"
#include "sitlabel.h"
#include "sitbox.h"
#include "sitbinlayout.h"


struct _SitInspectorVariantEditor
{
  SitWidget parent;

  const GVariantType *type;

  SitWidget *editor;
  SitInspectorVariantEditorChanged callback;
  gpointer   data;
};

typedef struct
{
  SitWidgetClass parent;
} SitInspectorVariantEditorClass;

static void
variant_editor_changed_cb (GObject                   *obj,
                           GParamSpec                *pspec,
                           SitInspectorVariantEditor *self)
{
  self->callback (SIT_WIDGET (self), self->data);
}

G_DEFINE_TYPE (SitInspectorVariantEditor, sit_inspector_variant_editor, SIT_TYPE_WIDGET)

static void
sit_inspector_variant_editor_init (SitInspectorVariantEditor *editor)
{
}


static void
dispose (GObject *object)
{
  SitInspectorVariantEditor *self = SIT_INSPECTOR_VARIANT_EDITOR (object);

  if (self->editor)
   {
      g_signal_handlers_disconnect_by_func (self->editor, variant_editor_changed_cb, self->data);

      sit_widget_unparent (self->editor);
      self->editor = NULL;
    }

  G_OBJECT_CLASS (sit_inspector_variant_editor_parent_class)->dispose (object);
}

static void
sit_inspector_variant_editor_class_init (SitInspectorVariantEditorClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

static void
ensure_editor (SitInspectorVariantEditor *self,
               const GVariantType        *type)
{
  if (self->type &&
      g_variant_type_equal (self->type, type))
    return;

  self->type = type;

  if (g_variant_type_equal (type, G_VARIANT_TYPE_BOOLEAN))
    {
      if (self->editor)
        sit_widget_unparent (self->editor);

      self->editor = sit_check_button_new ();
      g_signal_connect (self->editor, "notify::active",
                        G_CALLBACK (variant_editor_changed_cb), self);

      sit_widget_set_parent (self->editor, SIT_WIDGET (self));
    }
  else if (g_variant_type_equal (type, G_VARIANT_TYPE_STRING))
    {
      if (self->editor)
        sit_widget_unparent (self->editor);

      self->editor = sit_entry_new ();
      sit_editable_set_width_chars (SIT_EDITABLE (self->editor), 10);
      g_signal_connect (self->editor, "notify::text",
                        G_CALLBACK (variant_editor_changed_cb), self);

      sit_widget_set_parent (self->editor, SIT_WIDGET (self));
    }
  else if (!SIT_IS_BOX (self->editor))
    {
      SitWidget *entry, *label;

      if (self->editor)
        sit_widget_unparent (self->editor);

      self->editor = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      entry = sit_entry_new ();
      sit_editable_set_width_chars (SIT_EDITABLE (entry), 10);
      sit_box_append (SIT_BOX (self->editor), entry);
      label = sit_label_new (g_variant_type_peek_string (type));
      sit_box_append (SIT_BOX (self->editor), label);
      g_signal_connect (entry, "notify::text",
                        G_CALLBACK (variant_editor_changed_cb), self);

      sit_widget_set_parent (self->editor, SIT_WIDGET (self));
    }
}

SitWidget *
sit_inspector_variant_editor_new (const GVariantType               *type,
                                  SitInspectorVariantEditorChanged  callback,
                                  gpointer                          data)
{
  SitInspectorVariantEditor *self;

  self = g_object_new (SIT_TYPE_INSPECTOR_VARIANT_EDITOR, NULL);

  self->callback = callback;
  self->data = data;

  if (type)
    ensure_editor (self, type);

  return SIT_WIDGET (self);
}

void
sit_inspector_variant_editor_set_type (SitWidget          *editor,
                                       const GVariantType *type)
{
  SitInspectorVariantEditor *self = SIT_INSPECTOR_VARIANT_EDITOR (editor);

  ensure_editor (self, type);
}

void
sit_inspector_variant_editor_set_value (SitWidget *editor,
                                        GVariant  *value)
{
  SitInspectorVariantEditor *self = SIT_INSPECTOR_VARIANT_EDITOR (editor);

  ensure_editor (self, g_variant_get_type (value));

  g_signal_handlers_block_by_func (self->editor, variant_editor_changed_cb, self);

  if (g_variant_type_equal (self->type, G_VARIANT_TYPE_BOOLEAN))
    {
      SitCheckButton *b = SIT_CHECK_BUTTON (self->editor);

      if (sit_check_button_get_active (b) != g_variant_get_boolean (value))
        sit_check_button_set_active (b, g_variant_get_boolean (value));
    }
  else if (g_variant_type_equal (self->type, G_VARIANT_TYPE_STRING))
    {
      SitEntry *entry = SIT_ENTRY (self->editor);

      sit_editable_set_text (SIT_EDITABLE (entry),
                             g_variant_get_string (value, NULL));
    }
  else
    {
      SitWidget *entry;
      char *text;

      entry = sit_widget_get_first_child (self->editor);

      text = g_variant_print (value, FALSE);
      sit_editable_set_text (SIT_EDITABLE (entry), text);
      g_free (text);
    }

  g_signal_handlers_unblock_by_func (self->editor, variant_editor_changed_cb, self);
}

GVariant *
sit_inspector_variant_editor_get_value (SitWidget *editor)
{
  SitInspectorVariantEditor *self = SIT_INSPECTOR_VARIANT_EDITOR (editor);
  GVariant *value;

  if (self->type == NULL)
    return NULL;

  if (g_variant_type_equal (self->type, G_VARIANT_TYPE_BOOLEAN))
    {
      SitCheckButton *b = SIT_CHECK_BUTTON (self->editor);
      value = g_variant_new_boolean (sit_check_button_get_active (b));
    }
  else if (g_variant_type_equal (self->type, G_VARIANT_TYPE_STRING))
    {
      SitEntry *entry = SIT_ENTRY (self->editor);
      value = g_variant_new_string (sit_editable_get_text (SIT_EDITABLE (entry)));
    }
  else
    {
      SitWidget *entry;
      const char *text;

      entry = sit_widget_get_first_child (self->editor);
      text = sit_editable_get_text (SIT_EDITABLE (entry));

      value = g_variant_parse (self->type, text, NULL, NULL, NULL);
    }

  return value;
}
