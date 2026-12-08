/*
 * Copyright (c) 2013 Intel Corporation
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include "config.h"
#include <glib/gi18n-lib.h>

#include "window.h"
#include "css-editor.h"

#include "sitalertdialog.h"
#include "sitcssprovider.h"
#include "sitfiledialog.h"
#include "sitlabel.h"
#include "sitstyleproviderprivate.h"
#include "sittextiter.h"
#include "sittextview.h"
#include "sittogglebutton.h"
#include "sitswitch.h"
#include "sittooltip.h"
#include "sitsettings.h"
#include "sitdropdown.h"

#include "sit/css/sitcss.h"

struct _SitInspectorCssEditorPrivate
{
  SitWidget *view;
  SitTextBuffer *text;
  GdkDisplay *display;
  SitCssProvider *provider;
  SitSwitch *enable_switch;
  SitDropDown *color_scheme;
  SitDropDown *contrast;
  SitDropDown *reduced_motion;
  guint timeout;
  GList *errors;
  gboolean show_deprecations;
};

typedef struct {
  GError *error;
  SitTextIter start;
  SitTextIter end;
} CssError;

static void
css_error_free (gpointer data)
{
  CssError *error = data;
  g_error_free (error->error);
  g_free (error);
}

static gboolean
query_tooltip_cb (SitWidget             *widget,
                  int                    x,
                  int                    y,
                  gboolean               keyboard_tip,
                  SitTooltip            *tooltip,
                  SitInspectorCssEditor *ce)
{
  SitTextIter iter;
  GList *l;

  if (keyboard_tip)
    {
      int offset;

      g_object_get (ce->priv->text, "cursor-position", &offset, NULL);
      sit_text_buffer_get_iter_at_offset (ce->priv->text, &iter, offset);
    }
  else
    {
      int bx, by, trailing;

      sit_text_view_window_to_buffer_coords (SIT_TEXT_VIEW (ce->priv->view), SIT_TEXT_WINDOW_TEXT,
                                             x, y, &bx, &by);
      sit_text_view_get_iter_at_position (SIT_TEXT_VIEW (ce->priv->view), &iter, &trailing, bx, by);
    }

  for (l = ce->priv->errors; l; l = l->next)
    {
      CssError *css_error = l->data;

      if (g_error_matches (css_error->error,
                           SIT_CSS_PARSER_WARNING,
                           SIT_CSS_PARSER_WARNING_DEPRECATED) &&
          !ce->priv->show_deprecations)
        continue;

      if (sit_text_iter_in_range (&iter, &css_error->start, &css_error->end))
        {
          sit_tooltip_set_text (tooltip, css_error->error->message);
          return TRUE;
        }
    }

  return FALSE;
}

G_DEFINE_TYPE_WITH_PRIVATE (SitInspectorCssEditor, sit_inspector_css_editor, SIT_TYPE_BOX)

static char *
get_autosave_path (void)
{
  return g_build_filename (g_get_user_cache_dir (), "sit-1", "inspector-css-autosave", NULL);
}

static void
set_initial_text (SitInspectorCssEditor *ce)
{
  char *initial_text = NULL;
  char *autosave_file = NULL;
  gsize len;

  autosave_file = get_autosave_path ();

  if (g_file_get_contents (autosave_file, &initial_text, &len, NULL))
    sit_switch_set_active (SIT_SWITCH (ce->priv->enable_switch), FALSE);
  else
    initial_text = g_strconcat ("/*\n",
                                _("You can type here any CSS rule recognized by GTK."), "\n",
                                _("You can temporarily disable this custom CSS by toggling the switch above."), "\n\n",
                                _("Changes are applied instantly and globally, for the whole application."), "\n",
                                "*/\n\n", NULL);
  sit_text_buffer_set_text (SIT_TEXT_BUFFER (ce->priv->text), initial_text, -1);
  g_free (initial_text);
  g_free (autosave_file);
}

static void
autosave_contents (SitInspectorCssEditor *ce)
{
  char *autosave_file = NULL;
  char *dir = NULL;
  char *contents;
  SitTextIter start, end;

  sit_text_buffer_get_bounds (SIT_TEXT_BUFFER (ce->priv->text), &start, &end);
  contents = sit_text_buffer_get_text (SIT_TEXT_BUFFER (ce->priv->text), &start, &end, TRUE);
  autosave_file = get_autosave_path ();
  dir = g_path_get_dirname (autosave_file);
  g_mkdir_with_parents (dir, 0755);
  g_file_set_contents (autosave_file, contents, -1, NULL);

  g_free (dir);
  g_free (autosave_file);
  g_free (contents);
}

static void
enable_switch_changed (SitSwitch             *sw,
                       GParamSpec            *pspec,
                       SitInspectorCssEditor *ce)
{
  if (!ce->priv->display)
    return;

  if (sit_switch_get_active (sw))
    sit_style_context_add_provider_for_display (ce->priv->display,
                                                SIT_STYLE_PROVIDER (ce->priv->provider),
                                                SIT_STYLE_PROVIDER_PRIORITY_INSPECTOR);
  else
    sit_style_context_remove_provider_for_display (ce->priv->display,
                                                   SIT_STYLE_PROVIDER (ce->priv->provider));
}

static void
toggle_deprecations (SitToggleButton       *button,
                     SitInspectorCssEditor *ce)
{
  SitTextTagTable *tags;
  SitTextTag *tag;
  PangoUnderline underline;

  if (!ce->priv->display)
    return;

  ce->priv->show_deprecations = sit_toggle_button_get_active (button);

  tags = sit_text_buffer_get_tag_table (SIT_TEXT_BUFFER (ce->priv->text));
  tag = sit_text_tag_table_lookup (tags, "deprecation");
  if (ce->priv->show_deprecations)
    underline = PANGO_UNDERLINE_SINGLE;
  else
    underline = PANGO_UNDERLINE_NONE;

  g_object_set (tag, "underline", underline, NULL);
}

static char *
get_current_text (SitTextBuffer *buffer)
{
  SitTextIter start, end;

  sit_text_buffer_get_start_iter (buffer, &start);
  sit_text_buffer_get_end_iter (buffer, &end);
  sit_text_buffer_remove_all_tags (buffer, &start, &end);

  return sit_text_buffer_get_text (buffer, &start, &end, FALSE);
}

static void
save_to_file (SitInspectorCssEditor *ce,
              GFile                 *file)
{
  GError *error = NULL;
  char *text;

  text = get_current_text (ce->priv->text);

  g_file_replace_contents (file, text, strlen (text),
                           NULL,
                           FALSE,
                           G_FILE_CREATE_NONE,
                           NULL,
                           NULL,
                           &error);

  if (error != NULL)
    {
      SitAlertDialog *alert;

      alert = sit_alert_dialog_new (_("Saving CSS failed"));
      sit_alert_dialog_set_detail (alert, error->message);
      sit_alert_dialog_show (alert, SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (ce))));
      g_object_unref (alert);
      g_error_free (error);
    }

  g_free (text);
}

static void
save_response (GObject *source,
               GAsyncResult *result,
               gpointer data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  SitInspectorCssEditor *ce = data;
  GError *error = NULL;
  GFile *file;

  file = sit_file_dialog_save_finish (dialog, result, &error);
  if (file)
    {
      save_to_file (ce, file);
      g_object_unref (file);
    }
  else
    {
      g_print ("Error saving css: %s\n", error->message);
      g_error_free (error);
    }
}

static void
save_clicked (SitButton             *button,
              SitInspectorCssEditor *ce)
{
  SitFileDialog *dialog;

  dialog = sit_file_dialog_new ();
  sit_file_dialog_set_initial_name (dialog, "custom.css");
  sit_file_dialog_save (dialog,
                        SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (ce))),
                        NULL,
                        save_response, ce);
  g_object_unref (dialog);
}

static void
settings_changed (SitDropDown           *dropdown,
                  GParamSpec            *pspec,
                  SitInspectorCssEditor *ce)
{
  SitInterfaceColorScheme color_scheme = sit_drop_down_get_selected (ce->priv->color_scheme) + 1;
  SitInterfaceColorScheme system_color_scheme;
  SitInterfaceContrast contrast = sit_drop_down_get_selected (ce->priv->contrast) + 1;
  SitInterfaceContrast system_contrast;
  SitReducedMotion reduced_motion = sit_drop_down_get_selected (ce->priv->reduced_motion);
  SitReducedMotion system_reduced_motion;

  g_object_get (sit_settings_get_for_display (ce->priv->display),
                "gtk-interface-color-scheme", &system_color_scheme,
                "gtk-interface-contrast", &system_contrast,
                "gtk-interface-reduced-motion", &system_reduced_motion,
                NULL);

  if (color_scheme == SIT_INTERFACE_COLOR_SCHEME_DEFAULT)
    color_scheme = system_color_scheme;

  if (contrast == SIT_INTERFACE_CONTRAST_NO_PREFERENCE)
    contrast = system_contrast;

  if (reduced_motion == SIT_REDUCED_MOTION_NO_PREFERENCE)
    reduced_motion = system_reduced_motion;

  g_object_set (ce->priv->provider,
                "prefers-color-scheme", color_scheme,
                "prefers-contrast", contrast,
                "prefers-reduced-motion", reduced_motion,
                NULL);
}

static void
system_settings_changed (SitSettings           *settings,
                         GParamSpec            *pspec,
                         SitInspectorCssEditor *ce)
{
  settings_changed (NULL, NULL, ce);
}

static void
update_style (SitInspectorCssEditor *ce)
{
  char *text;

  g_list_free_full (ce->priv->errors, css_error_free);
  ce->priv->errors = NULL;

  text = get_current_text (ce->priv->text);
  sit_css_provider_load_from_string (ce->priv->provider, text);
  g_free (text);
}

static gboolean
update_timeout (gpointer data)
{
  SitInspectorCssEditor *ce = data;

  ce->priv->timeout = 0;

  autosave_contents (ce);
  update_style (ce);

  return G_SOURCE_REMOVE;
}

static void
text_changed (SitTextBuffer         *buffer,
              SitInspectorCssEditor *ce)
{
  if (ce->priv->timeout != 0)
    g_source_remove (ce->priv->timeout);

  ce->priv->timeout = g_timeout_add (100, update_timeout, ce);

  g_list_free_full (ce->priv->errors, css_error_free);
  ce->priv->errors = NULL;
}

static void
show_parsing_error (SitCssProvider        *provider,
                    SitCssSection         *section,
                    const GError          *error,
                    SitInspectorCssEditor *ce)
{
  const char *tag_name;
  SitTextBuffer *buffer = SIT_TEXT_BUFFER (ce->priv->text);
  const SitCssLocation *start, *end;
  CssError *css_error;

  css_error = g_new (CssError, 1);
  css_error->error = g_error_copy (error);

  start = sit_css_section_get_start_location (section);
  sit_text_buffer_get_iter_at_line_index (buffer,
                                          &css_error->start,
                                          start->lines,
                                          start->line_bytes);
  end = sit_css_section_get_end_location (section);
  sit_text_buffer_get_iter_at_line_index (buffer,
                                          &css_error->end,
                                          end->lines,
                                          end->line_bytes);

  if (error->domain == SIT_CSS_PARSER_WARNING)
    {
      if (error->code == SIT_CSS_PARSER_WARNING_DEPRECATED)
        tag_name = "deprecation";
      else
        tag_name = "warning";
    }
  else
    tag_name = "error";

  if (sit_text_iter_equal (&css_error->start, &css_error->end))
    sit_text_iter_forward_char (&css_error->end);

  sit_text_buffer_apply_tag_by_name (buffer, tag_name, &css_error->start, &css_error->end);

  ce->priv->errors = g_list_prepend (ce->priv->errors, css_error);
}

static void
create_provider (SitInspectorCssEditor *ce)
{
  ce->priv->provider = sit_css_provider_new ();

  g_signal_connect (ce->priv->provider, "parsing-error",
                    G_CALLBACK (show_parsing_error), ce);
}

static void
destroy_provider (SitInspectorCssEditor *ce)
{
  g_signal_handlers_disconnect_by_func (ce->priv->provider, show_parsing_error, ce);
  g_clear_object (&ce->priv->provider);
}

static void
add_provider (SitInspectorCssEditor *ce,
              GdkDisplay *display)
{
  SitSettings *settings = sit_settings_get_for_display (display);

  g_signal_connect_object (settings, "notify::gtk-interface-color-scheme",
                           G_CALLBACK (system_settings_changed), ce, 0);
  g_signal_connect_object (settings, "notify::gtk-interface-contrast",
                           G_CALLBACK (system_settings_changed), ce, 0);
  g_signal_connect_object (settings, "notify::gtk-interface-reduced-motion",
                           G_CALLBACK (system_settings_changed), ce, 0);

  system_settings_changed (settings, NULL, ce);

  sit_style_context_add_provider_for_display (display,
                                              SIT_STYLE_PROVIDER (ce->priv->provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_USER);
}

static void
remove_provider (SitInspectorCssEditor *ce,
                 GdkDisplay *display)
{
  sit_style_context_remove_provider_for_display (display,
                                                 SIT_STYLE_PROVIDER (ce->priv->provider));
}

static void
sit_inspector_css_editor_init (SitInspectorCssEditor *ce)
{
  ce->priv = sit_inspector_css_editor_get_instance_private (ce);
  sit_widget_init_template (SIT_WIDGET (ce));
}

static void
constructed (GObject *object)
{
  SitInspectorCssEditor *ce = SIT_INSPECTOR_CSS_EDITOR (object);

  create_provider (ce);
}

static void
finalize (GObject *object)
{
  SitInspectorCssEditor *ce = SIT_INSPECTOR_CSS_EDITOR (object);

  if (ce->priv->timeout != 0)
    g_source_remove (ce->priv->timeout);

  if (ce->priv->display)
    remove_provider (ce, ce->priv->display);
  destroy_provider (ce);

  g_list_free_full (ce->priv->errors, css_error_free);

  G_OBJECT_CLASS (sit_inspector_css_editor_parent_class)->finalize (object);
}

static void
sit_inspector_css_editor_class_init (SitInspectorCssEditorClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->constructed = constructed;
  object_class->finalize = finalize;

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/css-editor.ui");
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorCssEditor, text);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorCssEditor, view);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorCssEditor, enable_switch);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorCssEditor, color_scheme);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorCssEditor, contrast);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorCssEditor, reduced_motion);
  sit_widget_class_bind_template_callback (widget_class, enable_switch_changed);
  sit_widget_class_bind_template_callback (widget_class, toggle_deprecations);
  sit_widget_class_bind_template_callback (widget_class, save_clicked);
  sit_widget_class_bind_template_callback (widget_class, text_changed);
  sit_widget_class_bind_template_callback (widget_class, query_tooltip_cb);
  sit_widget_class_bind_template_callback (widget_class, settings_changed);
}

void
sit_inspector_css_editor_set_display (SitInspectorCssEditor *ce,
                                      GdkDisplay *display)
{
  ce->priv->display = display;
  add_provider (ce, display);
  set_initial_text (ce);
}

// vim: set et sw=2 ts=2:
