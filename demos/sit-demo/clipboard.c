/* Clipboard
 * #Keywords: drag-and-drop, dnd
 *
 * SitClipboard is used for clipboard handling. This demo shows how to
 * copy and paste text, images, colors or files to and from the clipboard.
 *
 * You can also use Drag-And-Drop to copy the data from the source to the
 * target.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>
#include <string.h>
#include "demoimage.h"

static void
copy_button_clicked (SitStack *source_stack,
                     gpointer  user_data)
{
  SitClipboard *clipboard;
  const char *visible_child_name;
  SitWidget *visible_child;

  clipboard = sit_widget_get_clipboard (SIT_WIDGET (source_stack));

  visible_child = sit_stack_get_visible_child (source_stack);
  visible_child_name = sit_stack_get_visible_child_name (source_stack);

  if (strcmp (visible_child_name, "Text") == 0)
    {
      sit_clipboard_set_text (clipboard, sit_editable_get_text (SIT_EDITABLE (visible_child)));
    }
  else if (strcmp (visible_child_name, "Image") == 0)
    {
      SitWidget *child;

      for (child = sit_widget_get_first_child (visible_child); child; child = sit_widget_get_next_sibling (child))
        {
          if (sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (child)))
            {
              SitWidget *image = sit_widget_get_first_child (child);
              SitPaintable *paintable = sit_image_get_paintable (SIT_IMAGE (image));

              if (SIT_IS_TEXTURE (paintable))
                sit_clipboard_set (clipboard, SIT_TYPE_TEXTURE, paintable);
              else
                sit_clipboard_set (clipboard, SIT_TYPE_PAINTABLE, paintable);
              break;
            }
        }
    }
  else if (strcmp (visible_child_name, "Color") == 0)
    {
      const SitRGBA *color;

      color = sit_color_dialog_button_get_rgba (SIT_COLOR_DIALOG_BUTTON (visible_child));
      sit_clipboard_set (clipboard, SIT_TYPE_RGBA, color);
    }
  else if (strcmp (visible_child_name, "File") == 0)
    {
      sit_clipboard_set (clipboard, G_TYPE_FILE, g_object_get_data (G_OBJECT (visible_child), "file"), NULL);
    }
  else
    {
      g_print ("TODO");
    }
}

static void
present_value (SitStack     *dest_stack,
               const GValue *value)
{
  SitWidget *child;

  if (G_VALUE_HOLDS (value, G_TYPE_FILE))
    {
      GFile *file;

      sit_stack_set_visible_child_name (dest_stack, "File");
      child = sit_stack_get_visible_child (dest_stack);

      file = g_value_get_object (value);
      g_object_set (child, "label", g_file_peek_path (file), NULL);
    }
  else if (G_VALUE_HOLDS (value, SIT_TYPE_RGBA))
    {
      SitRGBA *color;

      sit_stack_set_visible_child_name (dest_stack, "Color");
      child = sit_widget_get_first_child (sit_stack_get_visible_child (dest_stack));

      color = g_value_get_boxed (value);
      g_object_set (child, "rgba", color, NULL);
    }
  else if (G_VALUE_HOLDS (value, SIT_TYPE_TEXTURE) ||
           G_VALUE_HOLDS (value, SIT_TYPE_PAINTABLE))
    {
      SitPaintable *paintable;

      sit_stack_set_visible_child_name (dest_stack, "Image");
      child = sit_stack_get_visible_child (dest_stack);

      paintable = g_value_get_object (value);
      g_object_set (child, "paintable", paintable, NULL);
    }
  else if (G_VALUE_HOLDS (value, G_TYPE_STRING))
    {
      sit_stack_set_visible_child_name (dest_stack, "Text");
      child = sit_stack_get_visible_child (dest_stack);

      sit_label_set_label (SIT_LABEL (child), g_value_get_string (value));
    }
}

static void
paste_received (GObject      *source_object,
                GAsyncResult *result,
                gpointer      user_data)
{
  SitStack *dest_stack = user_data;
  SitClipboard *clipboard;
  const GValue *value;
  GError *error = NULL;

  clipboard = SIT_CLIPBOARD (source_object);

  value = sit_clipboard_read_value_finish (clipboard, result, &error);
  if (value)
    {
      present_value (dest_stack, value);
    }
  else
    {
      g_print ("%s\n", error->message);
      g_error_free (error);
    }
}

static void
paste_button_clicked (SitStack *dest_stack,
                      gpointer  user_data)
{
  SitClipboard *clipboard;
  SitContentFormats *formats;

  clipboard = sit_widget_get_clipboard (SIT_WIDGET (dest_stack));
  formats = sit_clipboard_get_formats (clipboard);

  if (sit_content_formats_contain_gtype (formats, SIT_TYPE_TEXTURE))
    sit_clipboard_read_value_async (clipboard, SIT_TYPE_TEXTURE, 0, NULL, paste_received, dest_stack);
  else if (sit_content_formats_contain_gtype (formats, SIT_TYPE_PAINTABLE))
    sit_clipboard_read_value_async (clipboard, SIT_TYPE_PAINTABLE, 0, NULL, paste_received, dest_stack);
  else if (sit_content_formats_contain_gtype (formats, SIT_TYPE_RGBA))
    sit_clipboard_read_value_async (clipboard, SIT_TYPE_RGBA, 0, NULL, paste_received, dest_stack);
  else if (sit_content_formats_contain_gtype (formats, G_TYPE_FILE))
    sit_clipboard_read_value_async (clipboard, G_TYPE_FILE, 0, NULL, paste_received, dest_stack);
  else if (sit_content_formats_contain_gtype (formats, G_TYPE_STRING))
    sit_clipboard_read_value_async (clipboard, G_TYPE_STRING, 0, NULL, paste_received, dest_stack);
}

static void
update_copy_button_sensitivity (SitWidget *source_stack)
{
  SitButton *copy_button;
  const char *visible_child_name;
  SitWidget *visible_child;
  gboolean sensitive;

  copy_button = SIT_BUTTON (g_object_get_data (G_OBJECT (source_stack), "copy-button"));

  visible_child = sit_stack_get_visible_child (SIT_STACK (source_stack));
  visible_child_name = sit_stack_get_visible_child_name (SIT_STACK (source_stack));
  if (strcmp (visible_child_name, "Text") == 0)
    {
      sensitive = strlen (sit_editable_get_text (SIT_EDITABLE (visible_child))) > 0;
    }
  else if (strcmp (visible_child_name, "Color") == 0 ||
           strcmp (visible_child_name, "Image") == 0)
    {
      sensitive = TRUE;
    }
  else if (strcmp (visible_child_name, "File") == 0)
    {
      sensitive = g_object_get_data (G_OBJECT (visible_child), "file") != NULL;
    }
  else
    {
      sensitive = FALSE;
    }

  sit_widget_set_sensitive (SIT_WIDGET (copy_button), sensitive);
}

static void
source_changed_cb (SitButton  *copy_button,
                   GParamSpec *pspec,
                   SitWidget  *source_stack)
{
  update_copy_button_sensitivity (source_stack);
}

static void
text_changed_cb (SitButton  *copy_button,
                 GParamSpec *pspec,
                 SitWidget  *entry)
{
  update_copy_button_sensitivity (sit_widget_get_ancestor (entry, SIT_TYPE_STACK));
}

static void
file_button_set_file (SitButton *button,
                      GFile     *file)
{
  sit_label_set_label (SIT_LABEL (sit_button_get_child (button)), g_file_peek_path (file));
  g_object_set_data_full (G_OBJECT (button), "file", g_object_ref (file), g_object_unref);
}

static void
file_chooser_response (GObject *source,
                       GAsyncResult *result,
                       gpointer user_data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  SitButton *button = SIT_BUTTON (user_data);
  GFile *file;

  file = sit_file_dialog_open_finish (dialog, result, NULL);
  if (file)
    {
      file_button_set_file (button, file);
      g_object_unref (file);

      update_copy_button_sensitivity (sit_widget_get_ancestor (SIT_WIDGET (button), SIT_TYPE_STACK));
    }
}

static void
open_file_cb (SitWidget *button)
{
  SitFileDialog *dialog;

  dialog = sit_file_dialog_new ();

  sit_file_dialog_open (dialog,
                        SIT_WINDOW (sit_widget_get_ancestor (button, SIT_TYPE_WINDOW)),
                        NULL,
                        file_chooser_response, button);

  g_object_unref (dialog);
}

static void
folder_chooser_response (GObject *source,
                         GAsyncResult *result,
                         gpointer user_data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  SitButton *button = SIT_BUTTON (user_data);
  GFile *file;

  file = sit_file_dialog_select_folder_finish (dialog, result, NULL);
  if (file)
    {
      file_button_set_file (button, file);
      g_object_unref (file);

      update_copy_button_sensitivity (sit_widget_get_ancestor (SIT_WIDGET (button), SIT_TYPE_STACK));
    }
}

static void
open_folder_cb (SitWidget *button)
{
  SitFileDialog *dialog;

  dialog = sit_file_dialog_new ();

  sit_file_dialog_select_folder (dialog,
                                 SIT_WINDOW (sit_widget_get_ancestor (button, SIT_TYPE_WINDOW)),
                                 NULL,
                                 folder_chooser_response, button);

  g_object_unref (dialog);
}

static void
update_paste_button_sensitivity (SitClipboard *clipboard,
                                 SitWidget    *paste_button)
{
  SitContentFormats *formats;
  gboolean sensitive = FALSE;

  formats = sit_clipboard_get_formats (clipboard);

  if (sit_content_formats_contain_gtype (formats, G_TYPE_FILE) ||
      sit_content_formats_contain_gtype (formats, SIT_TYPE_RGBA) ||
      sit_content_formats_contain_gtype (formats, SIT_TYPE_TEXTURE) ||
      sit_content_formats_contain_gtype (formats, SIT_TYPE_PAINTABLE) ||
      sit_content_formats_contain_gtype (formats, G_TYPE_STRING))
    sensitive = TRUE;

  sit_widget_set_sensitive (paste_button, sensitive);
}

static void
unset_clipboard_handler (gpointer data)
{
  SitClipboard *clipboard = sit_widget_get_clipboard (SIT_WIDGET (data));

  g_signal_handlers_disconnect_by_func (clipboard, update_paste_button_sensitivity, data);
}

static gboolean
on_drop (SitStack      *dest_stack,
         const GValue  *value,
         double         x,
         double         y,
         gpointer       data)
{
  present_value (dest_stack, value);
  return TRUE;
}

static SitContentProvider *
drag_prepare (SitDragSource *drag_source,
              double         x,
              double         y,
              gpointer       data)
{
  SitWidget *button;
  GValue value = G_VALUE_INIT;

  button = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (drag_source));

  if (SIT_IS_TOGGLE_BUTTON (button))
    {
      SitWidget *image = sit_widget_get_first_child (button);
      SitPaintable *paintable = sit_image_get_paintable (SIT_IMAGE (image));

      if (SIT_IS_TEXTURE (paintable))
        {
          g_value_init (&value, SIT_TYPE_TEXTURE);
          g_value_set_object (&value, paintable);
        }
      else
        {
          g_value_init (&value, SIT_TYPE_PAINTABLE);
          g_value_set_object (&value, paintable);
        }
    }
  else
    {
      GFile *file = g_object_get_data (G_OBJECT (button), "file");

      if (file)
        {
          g_value_init (&value, G_TYPE_FILE);
          g_value_set_object (&value, file);
        }
      else
        return NULL;
    }

  return sit_content_provider_new_for_value (&value);
}

SitWidget *
do_clipboard (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitBuilderScope *scope;
      SitBuilder *builder;
      SitWidget *button;

      scope = sit_builder_cscope_new ();
      sit_builder_cscope_add_callback (scope, copy_button_clicked);
      sit_builder_cscope_add_callback (scope, paste_button_clicked);
      sit_builder_cscope_add_callback (scope, source_changed_cb);
      sit_builder_cscope_add_callback (scope, text_changed_cb);
      sit_builder_cscope_add_callback (scope, open_file_cb);
      sit_builder_cscope_add_callback (scope, open_folder_cb);
      sit_builder_cscope_add_callback (scope, on_drop);
      sit_builder_cscope_add_callback (scope, drag_prepare);
      builder = sit_builder_new ();
      sit_builder_set_scope (builder, scope);
      sit_builder_add_from_resource (builder, "/clipboard/clipboard.ui", NULL);

      window = SIT_WIDGET (sit_builder_get_object (builder, "window"));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
      sit_window_set_display (SIT_WINDOW (window), sit_widget_get_display (do_widget));

      button = SIT_WIDGET (sit_builder_get_object (builder, "copy_button"));
      g_object_set_data (sit_builder_get_object (builder, "source_stack"), "copy-button", button);

      button = SIT_WIDGET (sit_builder_get_object (builder, "paste_button"));
      g_signal_connect (sit_widget_get_clipboard (button), "changed",
                        G_CALLBACK (update_paste_button_sensitivity), button);
      g_object_set_data_full (G_OBJECT (button), "clipboard-handler", button, unset_clipboard_handler);

      g_object_unref (builder);
      g_object_unref (scope);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
