/*
 * Copyright (c) 2021 Benjamin Otte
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

#include "clipboard.h"
#include "sitdataviewer.h"
#include "window.h"

#include "sitbinlayout.h"
#include "sitbox.h"
#include "sitdebug.h"
#include "sitdropcontrollermotion.h"
#include "sitlabel.h"
#include "sitlistbox.h"
#include "sittogglebutton.h"

struct _SitInspectorClipboard
{
  SitWidget parent;

  SitDisplay *display;

  SitWidget *swin;

  SitWidget *dnd_formats;
  SitWidget *dnd_info;

  SitWidget *clipboard_formats;
  SitWidget *clipboard_info;

  SitWidget *primary_formats;
  SitWidget *primary_info;
};

typedef struct _SitInspectorClipboardClass
{
  SitWidgetClass parent_class;
} SitInspectorClipboardClass;

G_DEFINE_TYPE (SitInspectorClipboard, sit_inspector_clipboard, SIT_TYPE_WIDGET)

static void
load_gtype_value (GObject      *source,
                  GAsyncResult *res,
                  gpointer      data)
{
  SitDataViewer *viewer = data;
  const GValue *value;
  GError *error = NULL;

  if (SIT_IS_CLIPBOARD (source))
    value = sit_clipboard_read_value_finish (SIT_CLIPBOARD (source), res, &error);
  else if (SIT_IS_DROP_OPERATION (source))
    value = sit_drop_operation_read_value_finish (SIT_DROP_OPERATION (source), res, &error);
  else
    g_assert_not_reached ();

  if (value == NULL)
    sit_data_viewer_load_error (viewer, error);
  else
    sit_data_viewer_load_value (viewer, value);

  g_object_unref (viewer);
}

static gboolean
load_gtype (SitDataViewer *viewer,
            GCancellable  *cancellable,
            gpointer       gtype)
{
  GObject *data_source = g_object_get_data (G_OBJECT (viewer), "data-source");

  if (SIT_IS_CLIPBOARD (data_source))
    {
      sit_clipboard_read_value_async (SIT_CLIPBOARD (data_source),
                                      GPOINTER_TO_SIZE (gtype),
                                      G_PRIORITY_DEFAULT,
                                      cancellable,
                                      load_gtype_value,
                                      g_object_ref (viewer));
    }
  else if (SIT_IS_DROP_OPERATION (data_source))
    {
      sit_drop_operation_read_value_async (SIT_DROP_OPERATION (data_source),
                                 GPOINTER_TO_SIZE (gtype),
                                 G_PRIORITY_DEFAULT,
                                 cancellable,
                                 load_gtype_value,
                                 g_object_ref (viewer));
    }
  else
    {
      g_assert_not_reached ();
    }

  return TRUE;
}

static void
load_mime_type_stream (GObject      *source,
                       GAsyncResult *res,
                       gpointer      data)
{
  SitDataViewer *viewer = data;
  GInputStream *stream;
  GError *error = NULL;
  const char *mime_type;

  if (SIT_IS_CLIPBOARD (source))
    stream = sit_clipboard_read_finish (SIT_CLIPBOARD (source), res, &mime_type, &error);
  else if (SIT_IS_DROP_OPERATION (source))
    stream = sit_drop_operation_read_finish (SIT_DROP_OPERATION (source), res, &mime_type, &error);
  else
    g_assert_not_reached ();

  if (stream == NULL)
    sit_data_viewer_load_error (viewer, error);
  else
    sit_data_viewer_load_stream (viewer, stream, mime_type);

  g_object_unref (viewer);
}

static gboolean
load_mime_type (SitDataViewer *viewer,
                GCancellable  *cancellable,
                gpointer       mime_type)
{
  GObject *data_source = g_object_get_data (G_OBJECT (viewer), "data-source");

  if (SIT_IS_CLIPBOARD (data_source))
    {
      sit_clipboard_read_async (SIT_CLIPBOARD (data_source),
                                (const char *[2]) { mime_type, NULL },
                                G_PRIORITY_DEFAULT,
                                cancellable,
                                load_mime_type_stream,
                                g_object_ref (viewer));
    }
  else if (SIT_IS_DROP_OPERATION (data_source))
    {
      sit_drop_operation_read_async (SIT_DROP_OPERATION (data_source),
                           (const char *[2]) { mime_type, NULL },
                           G_PRIORITY_DEFAULT,
                           cancellable,
                           load_mime_type_stream,
                           g_object_ref (viewer));
    }
  else
    {
      g_assert_not_reached ();
    }

  return TRUE;
}

static void
on_drop_row_enter (SitDropControllerMotion *motion,
                   double                   x,
                   double                   y,
                   SitWidget               *viewer)
{
  sit_widget_set_visible (viewer, TRUE);
}

static void
add_content_type_row (SitInspectorClipboard *self,
                      SitListBox            *list,
                      const char            *type_name,
                      GObject               *data_source,
                      GCallback              load_func,
                      gpointer               load_func_data)
{
  SitWidget *row, *vbox, *hbox, *label, *viewer, *button;

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 40);
  sit_box_append (SIT_BOX (vbox), hbox);

  label = sit_label_new (type_name);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_label_set_max_width_chars (SIT_LABEL (label), 60);
  sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
  sit_widget_set_hexpand (label, TRUE);
  sit_box_append (SIT_BOX (hbox), label);

  viewer = sit_data_viewer_new ();
  g_signal_connect (viewer, "load", load_func, load_func_data);
  g_object_set_data (G_OBJECT (viewer), "data-source", data_source);
  sit_box_append (SIT_BOX (vbox), viewer);

  if (SIT_IS_CLIPBOARD (data_source))
    {
      button = sit_toggle_button_new_with_label (_("Show"));
      sit_widget_set_halign (button, SIT_ALIGN_END);
      sit_widget_set_valign (button, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (hbox), button);

      g_object_bind_property (G_OBJECT (button), "active",
                              G_OBJECT (viewer), "visible",
                              G_BINDING_SYNC_CREATE);
    }
  else
    {
      SitEventController *controller = sit_drop_controller_motion_new ();
      g_signal_connect (controller, "enter", G_CALLBACK (on_drop_row_enter), viewer);
      sit_widget_add_controller (vbox, controller);

      sit_widget_set_visible (viewer, FALSE);

      label = sit_label_new (_("Hover to load"));
      g_object_bind_property (G_OBJECT (viewer), "visible",
                              G_OBJECT (label), "visible",
                              G_BINDING_SYNC_CREATE | G_BINDING_INVERT_BOOLEAN);
      sit_widget_set_halign (label, SIT_ALIGN_END);
      sit_widget_set_valign (label, SIT_ALIGN_BASELINE_FILL);
      sit_box_append (SIT_BOX (hbox), label);
    }

  row = sit_list_box_row_new ();
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), vbox);
  sit_list_box_row_set_activatable (SIT_LIST_BOX_ROW (row), FALSE);

  sit_list_box_insert (list, row, -1);
}

static void
clear_formats (SitInspectorClipboard *self,
               SitListBox            *list)
{
  SitListBoxRow *row;

  while ((row = sit_list_box_get_row_at_index (list, 1)))
    sit_list_box_remove (list, SIT_WIDGET (row));
}

static void
init_formats (SitInspectorClipboard *self,
              SitListBox            *list,
              SitContentFormats     *formats,
              GObject               *data_source)
{
  const char * const *mime_types;
  const GType *gtypes;
  gsize i, n;

  clear_formats (self, list);

  gtypes = sit_content_formats_get_gtypes (formats, &n);
  for (i = 0; i < n; i++)
    add_content_type_row (self, list, g_type_name (gtypes[i]), data_source, G_CALLBACK (load_gtype), GSIZE_TO_POINTER (gtypes[i]));

  mime_types = sit_content_formats_get_mime_types (formats, &n);
  for (i = 0; i < n; i++)
    add_content_type_row (self, list, mime_types[i], data_source, G_CALLBACK (load_mime_type), (gpointer) mime_types[i]);
}

static void
init_info (SitInspectorClipboard *self,
           SitLabel              *label,
           SitClipboard          *clipboard)
{
  SitContentFormats *formats;

  formats = sit_clipboard_get_formats (clipboard);
  if (sit_content_formats_get_gtypes (formats, NULL) == NULL &&
      sit_content_formats_get_mime_types (formats, NULL) == NULL)
    {
      sit_label_set_text (label, C_("clipboard", "empty"));
      return;
    }

  if (sit_clipboard_is_local (clipboard))
    sit_label_set_text (label, C_("clipboard", "local"));
  else
    sit_label_set_text (label, C_("clipboard", "remote"));
}

static void
clipboard_notify (SitClipboard          *clipboard,
                  GParamSpec            *pspec,
                  SitInspectorClipboard *self)
{
  if (g_str_equal (pspec->name, "formats"))
    {
      init_formats (self, SIT_LIST_BOX (self->clipboard_formats), sit_clipboard_get_formats (clipboard), G_OBJECT (clipboard));
    }

  init_info (self, SIT_LABEL (self->clipboard_info), clipboard);
}

static void
primary_notify (SitClipboard          *clipboard,
                GParamSpec            *pspec,
                SitInspectorClipboard *self)
{
  if (g_str_equal (pspec->name, "formats"))
    {
      init_formats (self, SIT_LIST_BOX (self->primary_formats), sit_clipboard_get_formats (clipboard), G_OBJECT (clipboard));
    }

  init_info (self, SIT_LABEL (self->primary_info), clipboard);
}

static void
drop_done (gpointer data,
           GObject *object)
{
  SitInspectorClipboard *self = data;

  clear_formats (self, SIT_LIST_BOX (self->dnd_formats));
}

static void
on_drop_enter (SitDropControllerMotion *motion,
               double                   x,
               double                   y,
               SitInspectorClipboard   *self)
{
  SitDropOperation *drop = sit_drop_controller_motion_get_drop (motion);

  g_object_weak_ref (G_OBJECT (drop), drop_done, self);

  init_formats (self, SIT_LIST_BOX (self->dnd_formats), sit_drop_operation_get_formats (drop), G_OBJECT (drop));

  if (sit_drop_operation_get_drag (drop))
    sit_label_set_text (SIT_LABEL (self->dnd_info), C_("clipboard", "local"));
  else
    sit_label_set_text (SIT_LABEL (self->dnd_info), C_("clipboard", "remote"));
}

static void
sit_inspector_clipboard_unset_display (SitInspectorClipboard *self)
{
  SitClipboard *clipboard;

  if (self->display == NULL)
    return;

  clipboard = sit_display_get_clipboard (self->display);
  g_signal_handlers_disconnect_by_func (clipboard, clipboard_notify, self);

  clipboard = sit_display_get_primary_clipboard (self->display);
  g_signal_handlers_disconnect_by_func (clipboard, primary_notify, self);
}

static void
sit_inspector_clipboard_init (SitInspectorClipboard *self)
{
  sit_widget_init_template (SIT_WIDGET (self));
}

static void
sit_inspector_clipboard_dispose (GObject *object)
{
  SitInspectorClipboard *self = SIT_INSPECTOR_CLIPBOARD (object);

  sit_inspector_clipboard_unset_display (self);

  sit_widget_dispose_template (SIT_WIDGET (self), SIT_TYPE_INSPECTOR_CLIPBOARD);

  G_OBJECT_CLASS (sit_inspector_clipboard_parent_class)->dispose (object);
}

static void
sit_inspector_clipboard_class_init (SitInspectorClipboardClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_inspector_clipboard_dispose;

  sit_widget_class_set_template_from_resource (widget_class, "/org/sinty/sit/inspector/clipboard.ui");
  sit_widget_class_bind_template_child (widget_class, SitInspectorClipboard, swin);
  sit_widget_class_bind_template_child (widget_class, SitInspectorClipboard, dnd_formats);
  sit_widget_class_bind_template_child (widget_class, SitInspectorClipboard, dnd_info);
  sit_widget_class_bind_template_child (widget_class, SitInspectorClipboard, clipboard_formats);
  sit_widget_class_bind_template_child (widget_class, SitInspectorClipboard, clipboard_info);
  sit_widget_class_bind_template_child (widget_class, SitInspectorClipboard, primary_formats);
  sit_widget_class_bind_template_child (widget_class, SitInspectorClipboard, primary_info);

  sit_widget_class_bind_template_callback (widget_class, on_drop_enter);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

void
sit_inspector_clipboard_set_display (SitInspectorClipboard *self,
                                     SitDisplay            *display)
{
  SitClipboard *clipboard;

  sit_inspector_clipboard_unset_display (self);

  self->display = display;

  if (display == NULL)
    return;

  clipboard = sit_display_get_clipboard (display);
  g_signal_connect (clipboard, "notify", G_CALLBACK (clipboard_notify), self);
  init_formats (self, SIT_LIST_BOX (self->clipboard_formats), sit_clipboard_get_formats (clipboard), G_OBJECT (clipboard));
  init_info (self, SIT_LABEL (self->clipboard_info), clipboard);

  clipboard = sit_display_get_primary_clipboard (display);
  g_signal_connect (clipboard, "notify", G_CALLBACK (primary_notify), self);
  init_formats (self, SIT_LIST_BOX (self->primary_formats), sit_clipboard_get_formats (clipboard), G_OBJECT (clipboard));
  init_info (self, SIT_LABEL (self->primary_info), clipboard);
}

