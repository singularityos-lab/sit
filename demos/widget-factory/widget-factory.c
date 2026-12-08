/* widget-factory: a collection of widgets, for easy theme testing
 *
 * Copyright (C) 2011 Canonical Ltd
 *
 * This  library is free  software; you can  redistribute it and/or
 * modify it  under  the terms  of the  GNU Lesser  General  Public
 * License  as published  by the Free  Software  Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed  in the hope that it will be useful,
 * but  WITHOUT ANY WARRANTY; without even  the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authored by Andrea Cimitan <andrea.cimitan@canonical.com>
 */

#include "config.h"

#include <math.h>
#include <stdlib.h>

#include <glib/gi18n.h>
#include <gmodule.h>
#include <sit/sit.h>

#include "profile_conf.h"

static void
change_dark_state (GSimpleAction *action,
                    GVariant      *state,
                    gpointer       user_data)
{
  SitSettings *settings = sit_settings_get_default ();
  SitInterfaceColorScheme color_scheme;

  if (g_variant_get_boolean (state))
    color_scheme = SIT_INTERFACE_COLOR_SCHEME_DARK;
  else
    color_scheme = SIT_INTERFACE_COLOR_SCHEME_LIGHT;

  g_object_set (G_OBJECT (settings),
                "sit-interface-color-scheme", color_scheme,
                NULL);

  g_simple_action_set_state (action, state);
}

static void
change_theme_state (GSimpleAction *action,
                    GVariant      *state,
                    gpointer       user_data)
{
  SitSettings *settings = sit_settings_get_default ();
  SitInterfaceColorScheme color_scheme;
  SitInterfaceContrast contrast;
  const char *s;

  s = g_variant_get_string (state, NULL);

  g_simple_action_set_state (action, state);

  if (strcmp (s, "default") == 0)
    {
      color_scheme = SIT_INTERFACE_COLOR_SCHEME_LIGHT;
      contrast = SIT_INTERFACE_CONTRAST_NO_PREFERENCE;
    }
  else if (strcmp (s, "dark") == 0)
    {
      color_scheme = SIT_INTERFACE_COLOR_SCHEME_DARK;
      contrast = SIT_INTERFACE_CONTRAST_NO_PREFERENCE;
    }
  else if (strcmp (s, "hc") == 0)
    {
      color_scheme = SIT_INTERFACE_COLOR_SCHEME_LIGHT;
      contrast = SIT_INTERFACE_CONTRAST_MORE;
    }
  else if (strcmp (s, "hc-dark") == 0)
    {
      color_scheme = SIT_INTERFACE_COLOR_SCHEME_DARK;
      contrast = SIT_INTERFACE_CONTRAST_MORE;
    }
  else
    return;

  g_object_set (settings,
                "sit-interface-color-scheme", color_scheme,
                "sit-interface-contrast", contrast,
                NULL);
}

static void
change_fullscreen (GSimpleAction *action,
                   GVariant      *state,
                   gpointer       user_data)
{
  SitWindow *window = user_data;

  if (g_variant_get_boolean (state))
    sit_window_fullscreen (window);
  else
    sit_window_unfullscreen (window);

  g_simple_action_set_state (action, state);
}

static SitWidget *page_stack;

static void
transition_speed_changed (SitRange *range,
                          gpointer  data)
{
  double value;

  value = sit_range_get_value (range);
  sit_stack_set_transition_duration (SIT_STACK (page_stack), (int)value);
}

static void
change_transition_state (GSimpleAction *action,
                         GVariant      *state,
                         gpointer       user_data)
{
  SitStackTransitionType transition;

  if (g_variant_get_boolean (state))
    transition = SIT_STACK_TRANSITION_TYPE_CROSSFADE;
  else
    transition = SIT_STACK_TRANSITION_TYPE_NONE;

  sit_stack_set_transition_type (SIT_STACK (page_stack), transition);

  g_simple_action_set_state (action, state);
}

static gboolean
get_idle (gpointer data)
{
  SitWidget *window = data;
  SitApplication *app = sit_window_get_application (SIT_WINDOW (window));

  sit_widget_set_sensitive (window, TRUE);
  sit_surface_set_cursor (sit_native_get_surface (SIT_NATIVE (window)), NULL);
  g_application_unmark_busy (G_APPLICATION (app));

  return G_SOURCE_REMOVE;
}

static void
get_busy (GSimpleAction *action,
          GVariant      *parameter,
          gpointer       user_data)
{
  SitWidget *window = user_data;
  SitCursor *cursor;
  SitApplication *app = sit_window_get_application (SIT_WINDOW (window));

  g_application_mark_busy (G_APPLICATION (app));
  cursor = sit_cursor_new_from_name ("wait", NULL);
  sit_surface_set_cursor (sit_native_get_surface (SIT_NATIVE (window)), cursor);
  g_object_unref (cursor);
  g_timeout_add (5000, get_idle, window);

  sit_widget_set_sensitive (window, FALSE);
}

static int current_page = 0;
static gboolean
on_page (int i)
{
  return current_page == i;
}

static void
activate_search (GSimpleAction *action,
                 GVariant      *parameter,
                 gpointer       user_data)
{
  SitWidget *window = user_data;
  SitWidget *searchbar;

  if (!on_page (2))
    return;

  searchbar = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "searchbar"));
  sit_search_bar_set_search_mode (SIT_SEARCH_BAR (searchbar), TRUE);
}

static void
activate_delete (GSimpleAction *action,
                 GVariant      *parameter,
                 gpointer       user_data)
{
  SitWidget *window = user_data;
  SitWidget *infobar;

  g_print ("Activate action delete\n");

  if (!on_page (2))
    return;

  infobar = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "infobar"));
  sit_widget_set_visible (infobar, TRUE);
}

static void populate_flowbox (SitWidget *flowbox);

static void
activate_background (GSimpleAction *action,
                     GVariant      *parameter,
                     gpointer       user_data)
{
  SitWidget *window = user_data;
  SitWidget *dialog;
  SitWidget *flowbox;

  if (!on_page (2))
    return;

  dialog = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "selection_dialog"));
  flowbox = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "selection_flowbox"));

  sit_widget_set_visible (dialog, TRUE);
  populate_flowbox (flowbox);
}

static void
file_chooser_response (GObject *source,
                       GAsyncResult *result,
                       void *user_data)
{
  SitFileDialog *dialog = SIT_FILE_DIALOG (source);
  GFile *file;

  file = sit_file_dialog_open_finish (dialog, result, NULL);
  if (file)
    {
      g_print ("File selected: %s", g_file_peek_path (file));
      g_object_unref (file);
    }
}

static void
activate_open_file (GSimpleAction *action,
                    GVariant      *parameter,
                    gpointer       user_data)
{
  SitFileDialog *dialog;

  dialog = sit_file_dialog_new ();
  sit_file_dialog_open (dialog, NULL, NULL, file_chooser_response, NULL);
  g_object_unref (dialog);
}

static void
activate_open (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  SitWidget *window = user_data;
  SitWidget *button;

  if (!on_page (3))
    return;

  button = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "open_menubutton"));
  g_signal_emit_by_name (button, "clicked");
}

static void
activate_record (GSimpleAction *action,
                 GVariant      *parameter,
                 gpointer       user_data)
{
  SitWidget *window = user_data;
  SitWidget *button;

  if (!on_page (3))
    return;

  button = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "record_button"));
  g_signal_emit_by_name (button, "clicked");
}

static void
activate_lock (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  SitWidget *window = user_data;
  SitWidget *button;

  if (!on_page (3))
    return;

  button = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "lockbutton"));
  g_signal_emit_by_name (button, "clicked");
}

static void
activate_about (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  SitApplication *app = user_data;
  SitWindow *window;
  SitWidget *button;
  char *version;
  char *os_name;
  char *os_version;
  GString *s;
  SitWidget *dialog;
  GFile *logo_file;
  SitIconPaintable *logo;

  s = g_string_new ("");

  window = sit_application_get_active_window (app);
  button = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "open_menubutton"));
  sit_menu_button_popdown (SIT_MENU_BUTTON (button));

  os_name = g_get_os_info (G_OS_INFO_KEY_NAME);
  os_version = g_get_os_info (G_OS_INFO_KEY_VERSION_ID);
  if (os_name && os_version)
    g_string_append_printf (s, "OS\t%s %s\n\n", os_name, os_version);
  g_string_append (s, "System libraries\n");
  g_string_append_printf (s, "\tGLib\t%d.%d.%d\n",
                          glib_major_version,
                          glib_minor_version,
                          glib_micro_version);
  g_string_append_printf (s, "\tPango\t%s\n",
                          pango_version_string ());
  g_string_append_printf (s, "\tSIT \t%d.%d.%d\n",
                          sit_get_major_version (),
                          sit_get_minor_version (),
                          sit_get_micro_version ());
  g_string_append_printf (s, "\nA link can appear here: <http://www.gtk.org>");

  version = g_strdup_printf ("%s%s%s\nRunning against SIT %d.%d.%d",
                             PACKAGE_VERSION,
                             g_strcmp0 (PROFILE, "devel") == 0 ? "-" : "",
                             g_strcmp0 (PROFILE, "devel") == 0 ? VCS_TAG : "",
                             sit_get_major_version (),
                             sit_get_minor_version (),
                             sit_get_micro_version ());

  logo_file = g_file_new_for_uri ("resource:///org/sinty/sit/WidgetFactory4/icons/scalable/apps/org.sinty.sit.WidgetFactory4.svg");
  logo = sit_icon_paintable_new_for_file (logo_file, 64, 1);
  dialog = g_object_new (SIT_TYPE_ABOUT_DIALOG,
                         "transient-for", sit_application_get_active_window (app),
                         "modal", TRUE,
                         "program-name", g_strcmp0 (PROFILE, "devel") == 0
                                         ? "SIT Widget Factory (Development)"
                                         : "SIT Widget Factory",
                         "version", version,
                         "copyright", "© 1997—2024 The SIT Team",
                         "license-type", SIT_LICENSE_LGPL_2_1,
                         "website", "http://www.gtk.org",
                         "comments", "Program to demonstrate SIT themes and widgets",
                         "authors", (const char *[]) { "Andrea Cimitan", "Cosimo Cecchi", NULL },
                         "logo", logo,
                         "title", "About SIT Widget Factory",
                         "system-information", s->str,
                         NULL);
  g_object_unref (logo);
  g_object_unref (logo_file);

  sit_about_dialog_add_credit_section (SIT_ABOUT_DIALOG (dialog),
                                       _("Maintained by"), (const char *[]) { "The SIT Team", NULL });

  sit_window_present (SIT_WINDOW (dialog));

  g_string_free (s, TRUE);
  g_free (version);
  g_free (os_name);
  g_free (os_version);
}

static void
activate_shortcuts_window (GSimpleAction *action,
                           GVariant      *parameter,
                           gpointer       user_data)
{
  SitApplication *app = user_data;
  SitWindow *window;
  SitWidget *button;

  window = sit_application_get_active_window (app);
  button = SIT_WIDGET (g_object_get_data (G_OBJECT (window), "open_menubutton"));
  sit_menu_button_popdown (SIT_MENU_BUTTON (button));
  sit_widget_activate_action (SIT_WIDGET (window), "win.show-help-overlay", NULL);
}

static void
activate_quit (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  SitApplication *app = user_data;
  SitWidget *win;
  GList *list, *next;

  list = sit_application_get_windows (app);
  while (list)
    {
      win = list->data;
      next = list->next;

      sit_window_destroy (SIT_WINDOW (win));

      list = next;
    }
}

static void
activate_inspector (GSimpleAction *action,
                    GVariant      *parameter,
                    gpointer       user_data)
{
  sit_window_set_interactive_debugging (TRUE);
}

static void
print_operation_done (SitPrintOperation       *op,
                      SitPrintOperationResult  res,
                      gpointer                 data)
{
  GError *error = NULL;

  switch (res)
    {
    case SIT_PRINT_OPERATION_RESULT_ERROR:
      sit_print_operation_get_error (op, &error);
      g_print ("Printing failed: %s\n", error->message);
      g_clear_error (&error);
      break;
    case SIT_PRINT_OPERATION_RESULT_APPLY:
      break;
    case SIT_PRINT_OPERATION_RESULT_CANCEL:
      g_print ("Printing was canceled\n");
      break;
    case SIT_PRINT_OPERATION_RESULT_IN_PROGRESS:
      return;
    default:
      g_assert_not_reached ();
      break;
    }

  g_object_unref (op);
}

static void
print_operation_begin (SitPrintOperation *op,
                       SitPrintContext   *context,
                       gpointer           data)
{
  sit_print_operation_set_n_pages (op, 1);
}

static void
print_operation_page (SitPrintOperation *op,
                      SitPrintContext   *context,
                      int                page,
                      gpointer           data)
{
  cairo_t *cr;
  double width;
  double aspect_ratio;
  SitSnapshotBase *snapshot;
  SitPaintable *paintable;
  SitRenderNode *node;

  g_print ("Save the trees!\n");

  cr = sit_print_context_get_cairo_context (context);
  width = sit_print_context_get_width (context);

  snapshot = sit_snapshot_new ();
  paintable = sit_widget_paintable_new (SIT_WIDGET (data));
  aspect_ratio = sit_paintable_get_intrinsic_aspect_ratio (paintable);
  sit_paintable_snapshot (paintable, snapshot, width, width / aspect_ratio);
  node = sit_snapshot_free_to_node (snapshot);

  sit_render_node_draw (node, cr);

  sit_render_node_unref (node);

  g_object_unref (paintable);
}

static void
activate_print (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  SitWindow *window = SIT_WINDOW (user_data);
  SitPrintOperation *op;
  SitPrintOperationResult res;

  op = sit_print_operation_new ();
  sit_print_operation_set_allow_async (op, TRUE);
  g_signal_connect (op, "begin-print", G_CALLBACK (print_operation_begin), NULL);
  g_signal_connect (op, "draw-page", G_CALLBACK (print_operation_page), window);
  g_signal_connect (op, "done", G_CALLBACK (print_operation_done), NULL);

  sit_print_operation_set_embed_page_setup (op, TRUE);

  res = sit_print_operation_run (op, SIT_PRINT_OPERATION_ACTION_PRINT_DIALOG, window, NULL);

  if (res == SIT_PRINT_OPERATION_RESULT_IN_PROGRESS)
    return;

  print_operation_done (op, res, NULL);
}

static void
spin_value_changed (SitAdjustment *adjustment, SitWidget *label)
{
  SitWidget *w;
  int v;
  char *text;

  v = (int)sit_adjustment_get_value (adjustment);

  if ((v % 3) == 0)
    {
      text = g_strdup_printf ("%d is a multiple of 3", v);
      sit_label_set_label (SIT_LABEL (label), text);
      g_free (text);
    }

  w = sit_widget_get_ancestor (label, SIT_TYPE_REVEALER);
  sit_revealer_set_reveal_child (SIT_REVEALER (w), (v % 3) == 0);
}

static void
dismiss (SitWidget *button)
{
  SitWidget *w;

  w = sit_widget_get_ancestor (button, SIT_TYPE_REVEALER);
  sit_revealer_set_reveal_child (SIT_REVEALER (w), FALSE);
}

static void
spin_value_reset (SitWidget *button, SitAdjustment *adjustment)
{
  sit_adjustment_set_value (adjustment, 50.0);
  dismiss (button);
}

static int pulse_time = 250;
static int pulse_entry_mode = 0;

static void
remove_pulse (gpointer pulse_id)
{
  g_source_remove (GPOINTER_TO_UINT (pulse_id));
}

static gboolean
pulse_it (SitWidget *widget)
{
  guint pulse_id;

  if (SIT_IS_ENTRY (widget))
    sit_entry_progress_pulse (SIT_ENTRY (widget));
  else
    sit_progress_bar_pulse (SIT_PROGRESS_BAR (widget));

  pulse_id = g_timeout_add (pulse_time, (GSourceFunc)pulse_it, widget);
  g_object_set_data_full (G_OBJECT (widget), "pulse_id", GUINT_TO_POINTER (pulse_id), remove_pulse);

  return G_SOURCE_REMOVE;
}

static void
update_pulse_time (SitAdjustment *adjustment, SitWidget *widget)
{
  double value;
  guint pulse_id;

  value = sit_adjustment_get_value (adjustment);

  pulse_id = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (widget), "pulse_id"));

  /* vary between 50 and 450 */
  pulse_time = 50 + 4 * value;

  if (value == 100)
    {
      g_object_set_data (G_OBJECT (widget), "pulse_id", NULL);
    }
  else if (value < 100)
    {
      if (pulse_id == 0 && (SIT_IS_PROGRESS_BAR (widget) || pulse_entry_mode % 3 == 2))
        {
          pulse_id = g_timeout_add (pulse_time, (GSourceFunc)pulse_it, widget);
          g_object_set_data_full (G_OBJECT (widget), "pulse_id", GUINT_TO_POINTER (pulse_id), remove_pulse);
        }
    }
}

static void
on_entry_icon_release (SitEntry            *entry,
                       SitEntryIconPosition icon_pos,
                       gpointer             user_data)
{
  SitSvg *paintable;

  if (icon_pos != SIT_ENTRY_ICON_SECONDARY)
    return;

  pulse_entry_mode++;

  if (pulse_entry_mode % 3 == 0)
    {
      g_object_set_data (G_OBJECT (entry), "pulse_id", NULL);
      sit_entry_set_progress_fraction (entry, 0);
    }
  else if (pulse_entry_mode % 3 == 1)
    {
      sit_entry_set_progress_fraction (entry, 0.25);
    }
  else if (pulse_entry_mode % 3 == 2)
    {
      if (pulse_time - 50 < 400)
        {
          sit_entry_set_progress_pulse_step (entry, 0.1);
          pulse_it (SIT_WIDGET (entry));
        }
    }

  g_object_get (entry, "secondary-icon-paintable", &paintable, NULL);
  sit_svg_set_state (paintable, pulse_entry_mode % 3);
  g_object_unref (paintable);
}

#define EPSILON (1e-10)

static void
on_scale_button_value_changed (SitScaleButton *button,
                               double          value,
                               gpointer        user_data)
{
  SitAdjustment *adjustment;
  double val;
  char *str;

  adjustment = sit_scale_button_get_adjustment (button);
  val = sit_scale_button_get_value (button);

  if (val < (sit_adjustment_get_lower (adjustment) + EPSILON))
    {
      str = g_strdup (_("Muted"));
    }
  else if (val >= (sit_adjustment_get_upper (adjustment) - EPSILON))
    {
      str = g_strdup (_("Full Volume"));
    }
  else
    {
      int percent;

      percent = (int) (100. * val / (sit_adjustment_get_upper (adjustment) - sit_adjustment_get_lower (adjustment)) + .5);

      str = g_strdup_printf (C_("volume percentage", "%d %%"), percent);
    }

  sit_widget_set_tooltip_text (SIT_WIDGET (button), str);

  g_free (str);
}

static void
on_record_button_toggled (SitToggleButton *button,
                          gpointer         user_data)
{

  if (sit_toggle_button_get_active (button))
    sit_widget_remove_css_class (SIT_WIDGET (button), "destructive-action");
  else
    sit_widget_add_css_class (SIT_WIDGET (button), "destructive-action");
}

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void
on_page_combo_changed (SitComboBox *combo,
                       gpointer     user_data)
{
  SitWidget *from;
  SitWidget *to;
  SitWidget *print;

  from = SIT_WIDGET (g_object_get_data (G_OBJECT (combo), "range_from_spin"));
  to = SIT_WIDGET (g_object_get_data (G_OBJECT (combo), "range_to_spin"));
  print = SIT_WIDGET (g_object_get_data (G_OBJECT (combo), "print_button"));

  switch (sit_combo_box_get_active (combo))
    {
    case 0: /* Range */
      sit_widget_set_sensitive (from, TRUE);
      sit_widget_set_sensitive (to, TRUE);
      sit_widget_set_sensitive (print, TRUE);
      break;
    case 1: /* All */
      sit_widget_set_sensitive (from, FALSE);
      sit_widget_set_sensitive (to, FALSE);
      sit_spin_button_set_value (SIT_SPIN_BUTTON (from), 1);
      sit_spin_button_set_value (SIT_SPIN_BUTTON (to), 99);
      sit_widget_set_sensitive (print, TRUE);
      break;
    case 2: /* Current */
      sit_widget_set_sensitive (from, FALSE);
      sit_widget_set_sensitive (to, FALSE);
      sit_spin_button_set_value (SIT_SPIN_BUTTON (from), 7);
      sit_spin_button_set_value (SIT_SPIN_BUTTON (to), 7);
      sit_widget_set_sensitive (print, TRUE);
      break;
    case 4:
      sit_widget_set_sensitive (from, FALSE);
      sit_widget_set_sensitive (to, FALSE);
      sit_widget_set_sensitive (print, FALSE);
      break;
    default:;
    }
}
G_GNUC_END_IGNORE_DEPRECATIONS

static void
on_range_from_changed (SitSpinButton *from)
{
  SitSpinButton *to;
  int v1, v2;

  to = SIT_SPIN_BUTTON (g_object_get_data (G_OBJECT (from), "range_to_spin"));

  v1 = sit_spin_button_get_value_as_int (from);
  v2 = sit_spin_button_get_value_as_int (to);

  if (v1 > v2)
    sit_spin_button_set_value (to, v1);
}

static void
on_range_to_changed (SitSpinButton *to)
{
  SitSpinButton *from;
  int v1, v2;

  from = SIT_SPIN_BUTTON (g_object_get_data (G_OBJECT (to), "range_from_spin"));

  v1 = sit_spin_button_get_value_as_int (from);
  v2 = sit_spin_button_get_value_as_int (to);

  if (v1 > v2)
    sit_spin_button_set_value (from, v2);
}

static SitContentProvider *
on_picture_drag_prepare (SitDragSource *source,
                         double         x,
                         double         y,
                         gpointer       unused)
{
  SitWidget *picture;

  picture = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));

  return sit_content_provider_new_typed (SIT_TYPE_TEXTURE, sit_picture_get_paintable (SIT_PICTURE (picture)));
}

static gboolean
on_picture_drop (SitDropTarget *dest,
                 const GValue  *value,
                 double         x,
                 double         y,
                 gpointer       unused)
{
  SitWidget *picture;
  SitPaintable *paintable;

  picture = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (dest));
  paintable = g_value_get_object (value);

  sit_picture_set_paintable (SIT_PICTURE (picture), paintable);

  return TRUE;
}

static void
info_bar_response (SitWidget *infobar, int response_id)
{
  if (response_id == SIT_RESPONSE_CLOSE)
    sit_widget_set_visible (infobar, FALSE);
}

static void
show_dialog (SitWidget *button, SitWidget *dialog)
{
  sit_widget_set_visible (dialog, TRUE);
}

static void
close_dialog (SitWidget *dialog)
{
  sit_widget_set_visible (dialog, FALSE);
}

static void
set_needs_attention (SitWidget *page, gboolean needs_attention)
{
  SitWidget *stack;

  stack = sit_widget_get_parent (page);
  g_object_set (sit_stack_get_page (SIT_STACK (stack), page),
                           "needs-attention", needs_attention,
                           NULL);
}

static gboolean
demand_attention (gpointer stack)
{
  SitWidget *page;

  page = sit_stack_get_child_by_name (SIT_STACK (stack), "page3");
  set_needs_attention (page, TRUE);

  return G_SOURCE_REMOVE;
}

static void
action_dialog_button_clicked (SitButton *button, SitWidget *page)
{
  g_timeout_add (1000, demand_attention, page);
}

static void
page_changed_cb (SitWidget *stack, GParamSpec *pspec, gpointer data)
{
  const char *name;
  SitWidget *window;
  SitWidget *page;

  if (sit_widget_in_destruction (stack))
    return;

  name = sit_stack_get_visible_child_name (SIT_STACK (stack));

  window = sit_widget_get_ancestor (stack, SIT_TYPE_APPLICATION_WINDOW);
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  g_object_set (sit_application_window_get_help_overlay (SIT_APPLICATION_WINDOW (window)),
                "view-name", name,
                NULL);
G_GNUC_END_IGNORE_DEPRECATIONS

  if (g_str_equal (name, "page1"))
    current_page = 1;
  else if (g_str_equal (name, "page2"))
    current_page = 2;
  if (g_str_equal (name, "page3"))
    {
      current_page = 3;
      page = sit_stack_get_visible_child (SIT_STACK (stack));
      set_needs_attention (SIT_WIDGET (page), FALSE);
    }
}

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void
populate_model (SitTreeStore *store)
{
  SitTreeIter iter, parent0, parent1, parent2, parent3;

  sit_tree_store_append (store, &iter, NULL);
  sit_tree_store_set (store, &iter,
                      0, "Charlemagne",
                      1, "742",
                      2, "814",
                      -1);
  parent0 = iter;
  sit_tree_store_append (store, &iter, &parent0);
  sit_tree_store_set (store, &iter,
                      0, "Pepin the Short",
                      1, "714",
                      2, "768",
                      -1);
  parent1 = iter;
  sit_tree_store_append (store, &iter, &parent1);
  sit_tree_store_set (store, &iter,
                      0, "Charles Martel",
                      1, "688",
                      2, "741",
                      -1);
  parent2 = iter;
  sit_tree_store_append (store, &iter, &parent2);
  sit_tree_store_set (store, &iter,
                      0, "Pepin of Herstal",
                      1, "635",
                      2, "714",
                      -1);
  parent3 = iter;
  sit_tree_store_append (store, &iter, &parent3);
  sit_tree_store_set (store, &iter,
                      0, "Ansegisel",
                      1, "602 or 610",
                      2, "murdered before 679",
                      -1);
  sit_tree_store_append (store, &iter, &parent3);
  sit_tree_store_set (store, &iter,
                      0, "Begga",
                      1, "615",
                      2, "693",
                      -1);
  sit_tree_store_append (store, &iter, &parent2);
  sit_tree_store_set (store, &iter,
                      0, "Alpaida",
                      -1);
  sit_tree_store_append (store, &iter, &parent1);
  sit_tree_store_set (store, &iter,
                      0, "Rotrude",
                      -1);
  parent2 = iter;
  sit_tree_store_append (store, &iter, &parent2);
  sit_tree_store_set (store, &iter,
                      0, "Liévin de Trèves",
                      -1);
  parent3 = iter;
  sit_tree_store_append (store, &iter, &parent3);
  sit_tree_store_set (store, &iter,
                      0, "Guérin",
                      -1);
  sit_tree_store_append (store, &iter, &parent3);
  sit_tree_store_set (store, &iter,
                      0, "Gunza",
                      -1);
  sit_tree_store_append (store, &iter, &parent2);
  sit_tree_store_set (store, &iter,
                      0, "Willigarde de Bavière",
                      -1);
  sit_tree_store_append (store, &iter, &parent0);
  sit_tree_store_set (store, &iter,
                      0, "Bertrada of Laon",
                      1, "710",
                      2, "783",
                      -1);
  parent1 = iter;
  sit_tree_store_append (store, &iter, &parent1);
  sit_tree_store_set (store, &iter,
                      0, "Caribert of Laon",
                      2, "before 762",
                      -1);
  parent2 = iter;
  sit_tree_store_append (store, &iter, &parent2);
  sit_tree_store_set (store, &iter,
                      0, "Unknown",
                      -1);
  sit_tree_store_append (store, &iter, &parent2);
  sit_tree_store_set (store, &iter,
                      0, "Bertrada of Prüm",
                      1, "ca. 670",
                      2, "after 721",
                      -1);
  sit_tree_store_append (store, &iter, &parent1);
  sit_tree_store_set (store, &iter,
                      0, "Gisele of Aquitaine",
                      -1);
  sit_tree_store_append (store, &iter, NULL);
  sit_tree_store_set (store, &iter, 3, TRUE, -1);
  sit_tree_store_append (store, &iter, NULL);
  sit_tree_store_set (store, &iter,
                      0, "Attila the Hun",
                      1, "ca. 390",
                      2, "453",
                      -1);
}

static gboolean
row_separator_func (SitTreeModel *model, SitTreeIter *iter, gpointer data)
{
  gboolean is_sep;

  sit_tree_model_get (model, iter, 3, &is_sep, -1);

  return is_sep;
}
G_GNUC_END_IGNORE_DEPRECATIONS

static void
update_title_header (SitListBoxRow *row,
                     SitListBoxRow *before,
                     gpointer       data)
{
  SitWidget *header;
  char *title;

  header = sit_list_box_row_get_header (row);
  title = (char *)g_object_get_data (G_OBJECT (row), "title");
  if (!header && title)
    {
      title = g_strdup_printf ("<b>%s</b>", title);

      header = sit_label_new (title);
      sit_label_set_use_markup (SIT_LABEL (header), TRUE);
      sit_widget_set_halign (header, SIT_ALIGN_START);
      sit_widget_set_margin_top (header, 12);
      sit_widget_set_margin_start (header, 6);
      sit_widget_set_margin_end (header, 6);
      sit_widget_set_margin_bottom (header, 6);
      sit_widget_set_visible (header, TRUE);

      sit_list_box_row_set_header (row, header);

      g_free (title);
    }
}

static void
overshot (SitScrolledWindow *sw, SitPositionType pos, SitWidget *widget)
{
  SitWidget *box, *row, *label, *swatch;
  SitRGBA rgba;
  const char *color;
  char *text;
  SitWidget *silver;
  SitWidget *gold;

  silver = SIT_WIDGET (g_object_get_data (G_OBJECT (widget), "Silver"));
  gold = SIT_WIDGET (g_object_get_data (G_OBJECT (widget), "Gold"));

  if (pos == SIT_POS_TOP)
    {
      if (silver)
        {
          sit_list_box_remove (SIT_LIST_BOX (widget), silver);
          g_object_set_data (G_OBJECT (widget), "Silver", NULL);
        }
      if (gold)
        {
          sit_list_box_remove (SIT_LIST_BOX (widget), gold);
          g_object_set_data (G_OBJECT (widget), "Gold", NULL);
        }

      return;
    }


  if (gold)
    return;
  else if (silver)
    color = "Gold";
  else
    color = "Silver";

  row = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 20);
  text = g_strconcat ("<b>", color, "</b>", NULL);
  label = sit_label_new (text);
  g_free (text);
  g_object_set (label,
                "use-markup", TRUE,
                "halign", SIT_ALIGN_START,
                "valign", SIT_ALIGN_CENTER,
                "hexpand", TRUE,
                "margin-start", 6,
                "margin-end", 6,
                "margin-top", 6,
                "margin-bottom", 6,
                "xalign", 0.0,
                NULL);
  sit_box_append (SIT_BOX (row), label);
  sit_rgba_parse (&rgba, color);
  swatch = g_object_new (g_type_from_name ("SitColorSwatch"),
                         "rgba", &rgba,
                         "can-focus", FALSE,
                         "selectable", FALSE,
                         "halign", SIT_ALIGN_END,
                         "valign", SIT_ALIGN_CENTER,
                         "margin-start", 6,
                         "margin-end", 6,
                         "margin-top", 6,
                         "margin-bottom", 6,
                         "height-request", 24,
                         NULL);
  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_box_append (SIT_BOX (box), swatch);
  sit_box_append (SIT_BOX (row), box);
  sit_list_box_insert (SIT_LIST_BOX (widget), row, -1);
  row = sit_widget_get_parent (row);
  sit_list_box_row_set_activatable (SIT_LIST_BOX_ROW (row), FALSE);
  g_object_set_data (G_OBJECT (widget), color, row);
  g_object_set_data (G_OBJECT (row), "color", (gpointer)color);
}

static void
rgba_changed (SitColorChooser *chooser, GParamSpec *pspec, SitListBox *box)
{
  sit_list_box_select_row (box, NULL);
}

static void
set_color (SitListBox *box, SitListBoxRow *row, SitColorChooser *chooser)
{
  const char *color;
  SitRGBA rgba;

  if (!row)
    return;

  color = (const char *)g_object_get_data (G_OBJECT (row), "color");

  if (!color)
    return;

  if (sit_rgba_parse (&rgba, color))
    {
      g_signal_handlers_block_by_func (chooser, rgba_changed, box);
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      sit_color_chooser_set_rgba (chooser, &rgba);
G_GNUC_END_IGNORE_DEPRECATIONS
      g_signal_handlers_unblock_by_func (chooser, rgba_changed, box);
    }
}

static void
populate_colors (SitWidget *widget, SitWidget *chooser)
{
  struct { const char *name; const char *color; const char *title; } colors[] = {
    { "2.5", "#C8828C", "Red" },
    { "5", "#C98286", NULL },
    { "7.5", "#C9827F", NULL },
    { "10", "#C98376", NULL },
    { "2.5", "#C8856D", "Red/Yellow" },
    { "5", "#C58764", NULL },
    { "7.5", "#C1895E", NULL },
    { "10", "#BB8C56", NULL },
    { "2.5", "#B58F4F", "Yellow" },
    { "5", "#AD924B", NULL },
    { "7.5", "#A79548", NULL },
    { "10", "#A09749", NULL },
    { "2.5", "#979A4E", "Yellow/Green" },
    { "5", "#8D9C55", NULL },
    { "7.5", "#7F9F62", NULL },
    { "10", "#73A06E", NULL },
    { "2.5", "#65A27C", "Green" },
    { "5", "#5CA386", NULL },
    { "7.5", "#57A38D", NULL },
    { "10", "#52A394", NULL },
    { "2.5", "#4EA39A", "Green/Blue" },
    { "5", "#49A3A2", NULL },
    { "7.5", "#46A2AA", NULL },
    { "10", "#46A1B1", NULL },
    { "2.5", "#49A0B8", "Blue" },
    { "5", "#529EBD", NULL },
    { "7.5", "#5D9CC1", NULL },
    { "10", "#689AC3", NULL },
    { "2.5", "#7597C5", "Blue/Purple" },
    { "5", "#8095C6", NULL },
    { "7.5", "#8D91C6", NULL },
    { "10", "#988EC4", NULL },
    { "2.5", "#A08CC1", "Purple" },
    { "5", "#A88ABD", NULL },
    { "7.5", "#B187B6", NULL },
    { "10", "#B786B0", NULL },
    { "2.5", "#BC84A9", "Purple/Red" },
    { "5", "#C183A0", NULL },
    { "7.5", "#C48299", NULL },
    { "10", "#C68292", NULL }
  };
  int i;
  SitWidget *row, *box, *label, *swatch;
  SitWidget *sw;
  SitRGBA rgba;

  sit_list_box_set_header_func (SIT_LIST_BOX (widget), update_title_header, NULL, NULL);

  for (i = 0; i < G_N_ELEMENTS (colors); i++)
    {
      row = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 20);
      label = sit_label_new (colors[i].name);
      g_object_set (label,
                    "halign", SIT_ALIGN_START,
                    "valign", SIT_ALIGN_CENTER,
                    "margin-start", 6,
                    "margin-end", 6,
                    "margin-top", 6,
                    "margin-bottom", 6,
                    "hexpand", TRUE,
                    "xalign", 0.0,
                    NULL);
      sit_box_append (SIT_BOX (row), label);
      sit_rgba_parse (&rgba, colors[i].color);
      swatch = g_object_new (g_type_from_name ("SitColorSwatch"),
                             "rgba", &rgba,
                             "selectable", FALSE,
                             "can-focus", FALSE,
                             "halign", SIT_ALIGN_END,
                             "valign", SIT_ALIGN_CENTER,
                             "margin-start", 6,
                             "margin-end", 6,
                             "margin-top", 6,
                             "margin-bottom", 6,
                             "height-request", 24,
                             NULL);
      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (box), swatch);
      sit_box_append (SIT_BOX (row), box);
      sit_list_box_insert (SIT_LIST_BOX (widget), row, -1);
      row = sit_widget_get_parent (row);
      sit_list_box_row_set_activatable (SIT_LIST_BOX_ROW (row), FALSE);
      g_object_set_data (G_OBJECT (row), "color", (gpointer)colors[i].color);
      if (colors[i].title)
        g_object_set_data (G_OBJECT (row), "title", (gpointer)colors[i].title);
    }

  g_signal_connect (widget, "row-selected", G_CALLBACK (set_color), chooser);

  sit_list_box_invalidate_headers (SIT_LIST_BOX (widget));

  sw = sit_widget_get_ancestor (widget, SIT_TYPE_SCROLLED_WINDOW);
  g_signal_connect (sw, "edge-overshot", G_CALLBACK (overshot), widget);
}

typedef struct {
  SitWidget *flowbox;
  char *filename;
} BackgroundData;

static void
add_background (SitWidget  *flowbox,
                const char *filename,
                SitTexture *texture,
                gboolean    is_resource)
{
  SitWidget *child;

  child = sit_picture_new_for_paintable (SIT_PAINTABLE (texture));
  sit_widget_set_size_request (child, 110, 70);
  sit_flow_box_insert (SIT_FLOW_BOX (flowbox), child, -1);
  child = sit_widget_get_parent (child);
  g_object_set_data_full (G_OBJECT (child), "filename", g_strdup (filename), g_free);
  if (is_resource)
    g_object_set_data (G_OBJECT (child), "is-resource", GINT_TO_POINTER (1));
}

static SitTexture *
make_thumbnail (SitTexture *texture)
{
  cairo_surface_t *source, *thumbnail;
  int width, height, thumb_width, thumb_height;
  SitTexture *result;
  GBytes *bytes;
  double factor;
  cairo_t *cr;

  width = sit_texture_get_width (texture);
  height = sit_texture_get_height (texture);
  factor = MIN (110.0 / width, 110.0 / height);
  thumb_width = MAX (1, (int) round (width * factor));
  thumb_height = MAX (1, (int) round (height * factor));

  source = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);
  sit_texture_download (texture,
                        cairo_image_surface_get_data (source),
                        cairo_image_surface_get_stride (source));
  cairo_surface_mark_dirty (source);

  thumbnail = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, thumb_width, thumb_height);
  cr = cairo_create (thumbnail);
  cairo_scale (cr, factor, factor);
  cairo_set_source_surface (cr, source, 0, 0);
  cairo_pattern_set_filter (cairo_get_source (cr), CAIRO_FILTER_GOOD);
  cairo_paint (cr);
  cairo_destroy (cr);
  cairo_surface_destroy (source);

  cairo_surface_flush (thumbnail);
  bytes = g_bytes_new (cairo_image_surface_get_data (thumbnail),
                       cairo_image_surface_get_stride (thumbnail) * thumb_height);
  result = sit_memory_texture_new (thumb_width, thumb_height,
                                   SIT_MEMORY_DEFAULT,
                                   bytes,
                                   cairo_image_surface_get_stride (thumbnail));
  g_bytes_unref (bytes);
  cairo_surface_destroy (thumbnail);

  return result;
}

static void
load_background_thread (GTask        *task,
                        gpointer      source_object,
                        gpointer      task_data,
                        GCancellable *cancellable)
{
  BackgroundData *bd = task_data;
  SitTexture *texture, *thumbnail;
  GError *error = NULL;
  GBytes *bytes;
  GFile *file;

  file = g_file_new_for_path (bd->filename);
  bytes = g_file_load_bytes (file, cancellable, NULL, &error);
  g_object_unref (file);
  if (bytes == NULL)
    {
      g_task_return_error (task, error);
      return;
    }

  texture = sit_texture_new_from_bytes (bytes, &error);
  g_bytes_unref (bytes);
  if (texture == NULL)
    {
      g_task_return_error (task, error);
      return;
    }

  thumbnail = make_thumbnail (texture);
  g_object_unref (texture);

  g_task_return_pointer (task, thumbnail, g_object_unref);
}

static void
background_loaded_cb (GObject      *source,
                      GAsyncResult *res,
                      gpointer      data)
{
  BackgroundData *bd = g_task_get_task_data (G_TASK (res));
  SitTexture *texture;
  GError *error = NULL;

  texture = g_task_propagate_pointer (G_TASK (res), &error);
  if (error)
    {
      g_warning ("Error loading '%s': %s", bd->filename, error->message);
      g_error_free (error);
      return;
    }

  add_background (bd->flowbox, bd->filename, texture, FALSE);

  g_object_unref (texture);
}

static void
background_data_free (gpointer data)
{
  BackgroundData *bd = data;

  g_free (bd->filename);
  g_free (bd);
}

static void
populate_flowbox (SitWidget *flowbox)
{
  const char *location;
  GDir *dir;
  GError *error = NULL;
  const char *name;
  char *filename;
  BackgroundData *bd;
  SitTexture *texture, *thumbnail;
  GTask *task;
  SitWidget *child;
  guchar *data;
  GBytes *bytes;
  int i;
  const char *resources[] = {
    "sunset.jpg", "portland-rose.jpg", "beach.jpg", "nyc.jpg"
  };

  if (GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (flowbox), "populated")))
    return;

  g_object_set_data (G_OBJECT (flowbox), "populated", GUINT_TO_POINTER (1));

  data = g_malloc (4 * 110  * 70);
  memset (data, 0xff, 4 * 110  * 70);
  bytes = g_bytes_new_take (data, 4 * 110 * 70);
  texture = sit_memory_texture_new (110, 70, SIT_MEMORY_DEFAULT, bytes, 4 * 110);
  child = sit_picture_new_for_paintable (SIT_PAINTABLE (texture));
  g_object_unref (texture);
  g_bytes_unref (bytes);

  sit_widget_add_css_class (child, "frame");
  sit_flow_box_insert (SIT_FLOW_BOX (flowbox), child, -1);

  for (i = 0; i < G_N_ELEMENTS (resources); i++)
    {
      filename = g_strconcat ("/org/sinty/sit/WidgetFactory4/", resources[i], NULL);
      texture = sit_texture_new_from_resource (filename);
      thumbnail = make_thumbnail (texture);
      add_background (flowbox, filename, thumbnail, TRUE);
      g_object_unref (thumbnail);
      g_object_unref (texture);
      g_free (filename);
    }

  location = "/usr/share/backgrounds/gnome";
  dir = g_dir_open (location, 0, &error);
  if (error)
    {
      g_warning ("%s", error->message);
      g_error_free (error);
      return;
    }

  while ((name = g_dir_read_name (dir)) != NULL)
    {
      if (g_str_has_suffix (name, ".xml"))
        continue;

      bd = g_new (BackgroundData, 1);
      bd->flowbox = flowbox;
      bd->filename = g_build_filename (location, name, NULL);

      task = g_task_new (NULL, NULL, background_loaded_cb, NULL);
      g_task_set_task_data (task, bd, background_data_free);
      g_task_run_in_thread (task, load_background_thread);
      g_object_unref (task);
    }

  g_dir_close (dir);

}

static void
row_activated (SitListBox *box, SitListBoxRow *row)
{
  SitImage *image;
  SitWidget *dialog;

  image = (SitImage *) g_object_get_data (G_OBJECT (row), "image");
  dialog = (SitWidget *) g_object_get_data (G_OBJECT (row), "dialog");

  if (image)
    {
      SitSvg *paintable;

      paintable = SIT_SVG (sit_image_get_paintable (image));
      if (sit_svg_get_state (paintable) == 0)
        sit_svg_set_state (paintable, 63);
      else
        sit_svg_set_state (paintable, 0);
    }
  else if (dialog)
    {
      sit_window_present (SIT_WINDOW (dialog));
    }
}

typedef struct
{
  SitTextView tv;
  SitTexture *texture;
  SitAdjustment *adjustment;
} MyTextView;

typedef SitTextViewClass MyTextViewClass;

static GType my_text_view_get_type (void);
G_DEFINE_TYPE (MyTextView, my_text_view, SIT_TYPE_TEXT_VIEW)

static void
my_text_view_init (MyTextView *tv)
{
}

static void
my_tv_snapshot_layer (SitTextView      *widget,
                      SitTextViewLayer  layer,
                      SitSnapshot      *snapshot)
{
  MyTextView *tv = (MyTextView *)widget;
  double opacity;
  double scale;

  opacity = sit_adjustment_get_value (tv->adjustment) / 100.0;

  if (layer == SIT_TEXT_VIEW_LAYER_BELOW_TEXT && tv->texture)
    {
      scale = sit_widget_get_width (SIT_WIDGET (widget)) / (double)sit_texture_get_width (tv->texture);
      sit_snapshot_push_opacity (snapshot, opacity);
      sit_snapshot_scale (snapshot, scale, scale);
      sit_snapshot_append_texture (snapshot,
                                   tv->texture,
                                   &GRAPHENE_RECT_INIT(
                                     0, 0,
                                     sit_texture_get_width (tv->texture),
                                     sit_texture_get_height (tv->texture)
                                   ));
      sit_snapshot_scale (snapshot, 1/scale, 1/scale);
      sit_snapshot_pop (snapshot);
    }
}

static void
my_tv_finalize (GObject *object)
{
  MyTextView *tv = (MyTextView *)object;

  g_clear_object (&tv->texture);

  G_OBJECT_CLASS (my_text_view_parent_class)->finalize (object);
}

static void
my_text_view_class_init (MyTextViewClass *class)
{
  SitTextViewClass *tv_class = SIT_TEXT_VIEW_CLASS (class);
  GObjectClass *o_class = G_OBJECT_CLASS (class);

  o_class->finalize = my_tv_finalize;
  tv_class->snapshot_layer = my_tv_snapshot_layer;
}

static void
my_text_view_set_background (MyTextView *tv, const char *filename, gboolean is_resource)
{
  GError *error = NULL;
  GFile *file;

  g_clear_object (&tv->texture);

  if (filename == NULL)
    return;

  if (is_resource)
    tv->texture = sit_texture_new_from_resource (filename);
  else
    {
      file = g_file_new_for_path (filename);
      tv->texture = sit_texture_new_from_file (file, &error);
      g_object_unref (file);
    }

  if (error)
    {
      g_warning ("%s", error->message);
      g_error_free (error);
      return;
    }

  sit_widget_queue_draw (SIT_WIDGET (tv));
}

static void
value_changed (SitAdjustment *adjustment, MyTextView *tv)
{
  sit_widget_queue_draw (SIT_WIDGET (tv));
}

static void
my_text_view_set_adjustment (MyTextView *tv, SitAdjustment *adjustment)
{
  g_set_object (&tv->adjustment, adjustment);
  g_signal_connect (tv->adjustment, "value-changed", G_CALLBACK (value_changed), tv);
}

static void
close_selection_dialog (SitWidget *dialog, int response, SitWidget *tv)
{
  SitWidget *box;
  SitWidget *child;
  GList *children;
  const char *filename;
  gboolean is_resource;

  sit_widget_set_visible (dialog, FALSE);

  if (response == SIT_RESPONSE_CANCEL)
    return;

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  box = sit_widget_get_first_child (sit_dialog_get_content_area (SIT_DIALOG (dialog)));
G_GNUC_END_IGNORE_DEPRECATIONS
  g_assert (SIT_IS_FLOW_BOX (box));
  children = sit_flow_box_get_selected_children (SIT_FLOW_BOX (box));

  if (!children)
    return;

  child = children->data;
  filename = (const char *)g_object_get_data (G_OBJECT (child), "filename");
  is_resource = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (child), "is-resource"));

  g_list_free (children);

  my_text_view_set_background ((MyTextView *)tv, filename, is_resource);
}

static void
toggle_selection_mode (SitSwitch  *sw,
                       GParamSpec *pspec,
                       SitListBox *listbox)
{
  if (sit_switch_get_active (sw))
    sit_list_box_set_selection_mode (listbox, SIT_SELECTION_SINGLE);
  else
    sit_list_box_set_selection_mode (listbox, SIT_SELECTION_NONE);

  sit_list_box_set_activate_on_single_click (listbox, !sit_switch_get_active (sw));
}

static void
handle_insert (SitWidget *button, SitWidget *textview)
{
  SitTextBuffer *buffer;
  const char *id;
  const char *text;

  id = sit_buildable_get_buildable_id (SIT_BUILDABLE (button));

  if (strcmp (id, "toolbutton1") == 0)
    text = "⌘";
  else if (strcmp (id, "toolbutton2") == 0)
    text = "⚽";
  else if (strcmp (id, "toolbutton3") == 0)
    text = "⤢";
  else if (strcmp (id, "toolbutton4") == 0)
    text = "☆";
  else
    text = "";

  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (textview));
  sit_text_buffer_insert_at_cursor (buffer, text, -1);
}

static void
handle_cutcopypaste (SitWidget *button, SitWidget *textview)
{
  SitTextBuffer *buffer;
  SitClipboard *clipboard;
  const char *id;

  clipboard = sit_widget_get_clipboard (textview);
  buffer = sit_text_view_get_buffer (SIT_TEXT_VIEW (textview));
  id = sit_buildable_get_buildable_id (SIT_BUILDABLE (button));

  if (strcmp (id, "cutbutton") == 0)
    sit_text_buffer_cut_clipboard (buffer, clipboard, TRUE);
  else if (strcmp (id, "copybutton") == 0)
    sit_text_buffer_copy_clipboard (buffer, clipboard);
  else if (strcmp (id, "pastebutton") == 0)
    sit_text_buffer_paste_clipboard (buffer, clipboard, NULL, TRUE);
  else if (strcmp (id, "deletebutton") == 0)
    sit_text_buffer_delete_selection (buffer, TRUE, TRUE);
}

static void
clipboard_formats_notify (SitClipboard *clipboard, SitEvent *event, SitWidget *button)
{
  const char *id;
  gboolean has_text;

  id = sit_buildable_get_buildable_id (SIT_BUILDABLE (button));
  has_text = sit_content_formats_contain_gtype (sit_clipboard_get_formats (clipboard), SIT_TYPE_TEXT_BUFFER);

  if (strcmp (id, "pastebutton") == 0)
    sit_widget_set_sensitive (button, has_text);
}

static void
textbuffer_notify_selection (GObject *object, GParamSpec *pspec, SitWidget *button)
{
  const char *id;
  gboolean has_selection;

  id = sit_buildable_get_buildable_id (SIT_BUILDABLE (button));
  has_selection = sit_text_buffer_get_has_selection (SIT_TEXT_BUFFER (object));

  if (strcmp (id, "cutbutton") == 0 ||
      strcmp (id, "copybutton") == 0 ||
      strcmp (id, "deletebutton") == 0)
    sit_widget_set_sensitive (button, has_selection);
}

static gboolean
osd_frame_pressed (SitGestureClick *gesture,
                   int              press,
                   double           x,
                   double           y,
                   gpointer         data)
{
  SitWidget *frame = data;
  SitWidget *osd;
  gboolean visible;

  osd = g_object_get_data (G_OBJECT (frame), "osd");
  visible = sit_widget_get_visible (osd);
  sit_widget_set_visible (osd, !visible);

  return SIT_EVENT_STOP;
}

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static gboolean
page_combo_separator_func (SitTreeModel *model,
                           SitTreeIter  *iter,
                           gpointer      data)
{
  char *text;
  gboolean res;

  sit_tree_model_get (model, iter, 0, &text, -1);
  res = g_strcmp0 (text, "-") == 0;
  g_free (text);

  return res;
}
G_GNUC_END_IGNORE_DEPRECATIONS

static void
toggle_format (GSimpleAction *action,
               GVariant      *value,
               gpointer       user_data)
{
  SitTextView *text_view = user_data;
  SitTextIter start, end;
  const char *name;

  name = g_action_get_name (G_ACTION (action));

  g_simple_action_set_state (action, value);

  sit_text_buffer_get_selection_bounds (sit_text_view_get_buffer (text_view), &start, &end);
  if (g_variant_get_boolean (value))
    sit_text_buffer_apply_tag_by_name (sit_text_view_get_buffer (text_view), name, &start, &end);
  else
    sit_text_buffer_remove_tag_by_name (sit_text_view_get_buffer (text_view), name, &start, &end);
}

static GActionGroup *actions;

static void
text_changed (SitTextBuffer *buffer)
{
  GAction *bold;
  GAction *italic;
  GAction *underline;
  SitTextIter iter;
  SitTextTagTable *tags;
  SitTextTag *bold_tag, *italic_tag, *underline_tag;
  gboolean all_bold, all_italic, all_underline;
  SitTextIter start, end;
  gboolean has_selection;

  bold = g_action_map_lookup_action (G_ACTION_MAP (actions), "bold");
  italic = g_action_map_lookup_action (G_ACTION_MAP (actions), "italic");
  underline = g_action_map_lookup_action (G_ACTION_MAP (actions), "underline");

  has_selection = sit_text_buffer_get_selection_bounds (buffer, &start, &end);
  g_simple_action_set_enabled (G_SIMPLE_ACTION (bold), has_selection);
  g_simple_action_set_enabled (G_SIMPLE_ACTION (italic), has_selection);
  g_simple_action_set_enabled (G_SIMPLE_ACTION (underline), has_selection);
  if (!has_selection)
    return;

  tags = sit_text_buffer_get_tag_table (buffer);
  bold_tag = sit_text_tag_table_lookup (tags, "bold");
  italic_tag = sit_text_tag_table_lookup (tags, "italic");
  underline_tag = sit_text_tag_table_lookup (tags, "underline");
  all_bold = TRUE;
  all_italic = TRUE;
  all_underline = TRUE;
  sit_text_iter_assign (&iter, &start);
  while (!sit_text_iter_equal (&iter, &end))
    {
      all_bold &= sit_text_iter_has_tag (&iter, bold_tag);
      all_italic &= sit_text_iter_has_tag (&iter, italic_tag);
      all_underline &= sit_text_iter_has_tag (&iter, underline_tag);
      sit_text_iter_forward_char (&iter);
    }

  g_simple_action_set_state (G_SIMPLE_ACTION (bold), g_variant_new_boolean (all_bold));
  g_simple_action_set_state (G_SIMPLE_ACTION (italic), g_variant_new_boolean (all_italic));
  g_simple_action_set_state (G_SIMPLE_ACTION (underline), g_variant_new_boolean (all_underline));
}

static void
text_view_add_to_context_menu (SitTextView *text_view)
{
  GMenu *menu;
  GActionEntry entries[] = {
    { "bold", NULL, NULL, "false", toggle_format },
    { "italic", NULL, NULL, "false", toggle_format },
    { "underline", NULL, NULL, "false", toggle_format },
  };
  GMenuItem *item;
  GAction *action;

  actions = G_ACTION_GROUP (g_simple_action_group_new ());
  g_action_map_add_action_entries (G_ACTION_MAP (actions), entries, G_N_ELEMENTS (entries), text_view);

  action = g_action_map_lookup_action (G_ACTION_MAP (actions), "bold");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), FALSE);
  action = g_action_map_lookup_action (G_ACTION_MAP (actions), "italic");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), FALSE);
  action = g_action_map_lookup_action (G_ACTION_MAP (actions), "underline");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), FALSE);

  sit_widget_insert_action_group (SIT_WIDGET (text_view), "format", G_ACTION_GROUP (actions));

  menu = g_menu_new ();
  item = g_menu_item_new (_("Bold"), "format.bold");
  g_menu_item_set_attribute (item, "touch-icon", "s", "format-text-bold-symbolic");
  g_menu_append_item (G_MENU (menu), item);
  g_object_unref (item);
  item = g_menu_item_new (_("Italics"), "format.italic");
  g_menu_item_set_attribute (item, "touch-icon", "s", "format-text-italic-symbolic");
  g_menu_append_item (G_MENU (menu), item);
  g_object_unref (item);
  item = g_menu_item_new (_("Underline"), "format.underline");
  g_menu_item_set_attribute (item, "touch-icon", "s", "format-text-underline-symbolic");
  g_menu_append_item (G_MENU (menu), item);
  g_object_unref (item);

  sit_text_view_set_extra_menu (text_view, G_MENU_MODEL (menu));
  g_object_unref (menu);

  g_signal_connect (sit_text_view_get_buffer (text_view), "changed", G_CALLBACK (text_changed), NULL);
  g_signal_connect (sit_text_view_get_buffer (text_view), "mark-set", G_CALLBACK (text_changed), NULL);
}

static void
open_popover_text_changed (SitEntry *entry, GParamSpec *pspec, SitWidget *button)
{
  const char *text;

  text = sit_editable_get_text (SIT_EDITABLE (entry));
  sit_widget_set_sensitive (button, strlen (text) > 0);
}

static gboolean
show_page_again (gpointer data)
{
  sit_widget_set_visible (SIT_WIDGET (data), TRUE);
  return G_SOURCE_REMOVE;
}

static void
tab_close_cb (SitWidget *page)
{
  sit_widget_set_visible (page, FALSE);
  g_timeout_add (2500, show_page_again, page);
}

typedef struct _GTestPermission GTestPermission;
typedef struct _GTestPermissionClass GTestPermissionClass;

struct _GTestPermission
{
  GPermission parent;
};

struct _GTestPermissionClass
{
  GPermissionClass parent_class;
};

static GType g_test_permission_get_type (void);
G_DEFINE_TYPE (GTestPermission, g_test_permission, G_TYPE_PERMISSION)

static void
g_test_permission_init (GTestPermission *test)
{
  g_permission_impl_update (G_PERMISSION (test), TRUE, TRUE, TRUE);
}

static gboolean
update_allowed (GPermission *permission,
                gboolean     allowed)
{
  g_permission_impl_update (permission, allowed, TRUE, TRUE);

  return TRUE;
}

static gboolean
acquire (GPermission   *permission,
         GCancellable  *cancellable,
         GError       **error)
{
  return update_allowed (permission, TRUE);
}

static void
acquire_async (GPermission         *permission,
               GCancellable        *cancellable,
               GAsyncReadyCallback  callback,
               gpointer             user_data)
{
  GTask *task;

  task = g_task_new ((GObject*)permission, NULL, callback, user_data);
  g_task_return_boolean (task, update_allowed (permission, TRUE));
  g_object_unref (task);
}

static gboolean
acquire_finish (GPermission   *permission,
                GAsyncResult  *res,
                GError       **error)
{
  return g_task_propagate_boolean (G_TASK (res), error);
}

static gboolean
release (GPermission   *permission,
         GCancellable  *cancellable,
         GError       **error)
{
  return update_allowed (permission, FALSE);
}

static void
release_async (GPermission         *permission,
               GCancellable        *cancellable,
               GAsyncReadyCallback  callback,
               gpointer             user_data)
{
  GTask *task;

  task = g_task_new ((GObject*)permission, NULL, callback, user_data);
  g_task_return_boolean (task, update_allowed (permission, FALSE));
  g_object_unref (task);
}

static gboolean
release_finish (GPermission   *permission,
                GAsyncResult  *result,
                GError       **error)
{
  return g_task_propagate_boolean (G_TASK (result), error);
}

static void
g_test_permission_class_init (GTestPermissionClass *class)
{
  GPermissionClass *permission_class = G_PERMISSION_CLASS (class);

  permission_class->acquire = acquire;
  permission_class->acquire_async = acquire_async;
  permission_class->acquire_finish = acquire_finish;

  permission_class->release = release;
  permission_class->release_async = release_async;
  permission_class->release_finish = release_finish;
}

static void
update_buttons (SitWidget *iv, SitIconSize size)
{
  SitWidget *button;

  button = SIT_WIDGET (g_object_get_data (G_OBJECT (iv), "increase_button"));
  sit_widget_set_sensitive (button, size != SIT_ICON_SIZE_LARGE);
  button = SIT_WIDGET (g_object_get_data (G_OBJECT (iv), "decrease_button"));
  sit_widget_set_sensitive (button, size != SIT_ICON_SIZE_NORMAL);
  button = SIT_WIDGET (g_object_get_data (G_OBJECT (iv), "reset_button"));
  sit_widget_set_sensitive (button, size != SIT_ICON_SIZE_INHERIT);
}

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
static void
increase_icon_size (SitWidget *iv)
{
  GList *cells;
  SitCellRendererImage *cell;

  cells = sit_cell_layout_get_cells (SIT_CELL_LAYOUT (iv));
  cell = cells->data;
  g_list_free (cells);

  g_object_set (cell, "icon-size", SIT_ICON_SIZE_LARGE, NULL);

  update_buttons (iv, SIT_ICON_SIZE_LARGE);

  sit_widget_queue_resize (iv);
}

static void
decrease_icon_size (SitWidget *iv)
{
  GList *cells;
  SitCellRendererImage *cell;

  cells = sit_cell_layout_get_cells (SIT_CELL_LAYOUT (iv));
  cell = cells->data;
  g_list_free (cells);

  g_object_set (cell, "icon-size", SIT_ICON_SIZE_NORMAL, NULL);

  update_buttons (iv, SIT_ICON_SIZE_NORMAL);

  sit_widget_queue_resize (iv);
}

static void
reset_icon_size (SitWidget *iv)
{
  GList *cells;
  SitCellRendererImage *cell;

  cells = sit_cell_layout_get_cells (SIT_CELL_LAYOUT (iv));
  cell = cells->data;
  g_list_free (cells);

  g_object_set (cell, "icon-size", SIT_ICON_SIZE_INHERIT, NULL);

  update_buttons (iv, SIT_ICON_SIZE_INHERIT);

  sit_widget_queue_resize (iv);
}
G_GNUC_END_IGNORE_DEPRECATIONS

static char *
scale_format_value_blank (SitScale *scale, double value, gpointer user_data)
{
  return g_strdup (" ");
}

static char *
scale_format_value (SitScale *scale, double value, gpointer user_data)
{
  return g_strdup_printf ("%0.*f", 1, value);
}

static void
adjustment3_value_changed (SitAdjustment *adj, SitProgressBar *pbar)
{
  double fraction;

  fraction = sit_adjustment_get_value (adj) / (sit_adjustment_get_upper (adj) - sit_adjustment_get_lower (adj));

  sit_progress_bar_set_fraction (pbar, fraction);
}

static void
clicked_cb (SitGesture *gesture,
            int         n_press,
            double      x,
            double      y,
            SitPopover *popover)
{
  SitRectangle rect;

  rect.x = x;
  rect.y = y;
  rect.width = 1;
  rect.height = 1;
  sit_popover_set_pointing_to (popover, &rect);
  sit_popover_popup (popover);
}

static void
set_up_context_popover (SitWidget *widget,
                        GMenuModel *model)
{
  SitWidget *popover = sit_popover_menu_new_from_model (model);
  SitGesture *gesture;

  sit_widget_set_parent (popover, widget);
  sit_popover_set_has_arrow (SIT_POPOVER (popover), FALSE);
  gesture = sit_gesture_click_new ();
  sit_event_controller_set_name (SIT_EVENT_CONTROLLER (gesture), "widget-factory-context-click");
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), SIT_BUTTON_SECONDARY);
  g_signal_connect (gesture, "pressed", G_CALLBACK (clicked_cb), popover);
  sit_widget_add_controller (widget, SIT_EVENT_CONTROLLER (gesture));
}

static void
age_entry_changed (SitEntry   *entry,
                   GParamSpec *pspec,
                   gpointer    data)
{
  const char *text;
  guint64 age;
  GError *error = NULL;

  text = sit_editable_get_text (SIT_EDITABLE (entry));

  if (strlen (text) > 0 &&
      !g_ascii_string_to_unsigned (text, 10, 16, 666, &age, &error))
    {
      sit_widget_set_tooltip_text (SIT_WIDGET (entry), error->message);
      sit_widget_add_css_class (SIT_WIDGET (entry), "error");
      g_error_free (error);
    }
  else
    {
      sit_widget_set_tooltip_text (SIT_WIDGET (entry), "");
      sit_widget_remove_css_class (SIT_WIDGET (entry), "error");
    }
}

static void
validate_more_details (SitEntry   *entry,
                       GParamSpec *pspec,
                       SitEntry   *details)
{
  if (strlen (sit_editable_get_text (SIT_EDITABLE (entry))) > 0 &&
      strlen (sit_editable_get_text (SIT_EDITABLE (details))) == 0)
    {
      sit_widget_set_tooltip_text (SIT_WIDGET (entry), "Must have details first");
      sit_widget_add_css_class (SIT_WIDGET (entry), "error");
      sit_accessible_update_state (SIT_ACCESSIBLE (entry),
                                   SIT_ACCESSIBLE_STATE_INVALID, SIT_ACCESSIBLE_INVALID_TRUE,
                                   -1);
    }
  else
    {
      sit_widget_set_tooltip_text (SIT_WIDGET (entry), "");
      sit_widget_remove_css_class (SIT_WIDGET (entry), "error");
      sit_accessible_reset_state (SIT_ACCESSIBLE (entry),
                                  SIT_ACCESSIBLE_STATE_INVALID);
    }
}

static gboolean
mode_switch_state_set (SitSwitch *sw, gboolean state)
{
  SitWidget *dialog = sit_widget_get_ancestor (SIT_WIDGET (sw), SIT_TYPE_DIALOG);
  SitWidget *scale = SIT_WIDGET (g_object_get_data (G_OBJECT (dialog), "level_scale"));
  SitWidget *label = SIT_WIDGET (g_object_get_data (G_OBJECT (dialog), "error_label"));

  if (!state ||
      (sit_range_get_value (SIT_RANGE (scale)) > 50))
    {
      sit_widget_set_visible (label, FALSE);
      sit_switch_set_state (sw, state);
      sit_accessible_reset_state (SIT_ACCESSIBLE (sw),
                                  SIT_ACCESSIBLE_STATE_INVALID);
      sit_accessible_reset_relation (SIT_ACCESSIBLE (sw),
                                     SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE);
    }
  else
    {
      sit_widget_set_visible (label, TRUE);
      sit_accessible_update_state (SIT_ACCESSIBLE (sw),
                                   SIT_ACCESSIBLE_STATE_INVALID, SIT_ACCESSIBLE_INVALID_TRUE,
                                   -1);
      sit_accessible_update_relation (SIT_ACCESSIBLE (sw),
                                      SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE, label, NULL,
                                      -1);
    }

  return TRUE;
}

static void
level_scale_value_changed (SitRange *range)
{
  SitWidget *dialog = sit_widget_get_ancestor (SIT_WIDGET (range), SIT_TYPE_DIALOG);
  SitWidget *sw = SIT_WIDGET (g_object_get_data (G_OBJECT (dialog), "mode_switch"));
  SitWidget *label = SIT_WIDGET (g_object_get_data (G_OBJECT (dialog), "error_label"));

  if (sit_switch_get_active (SIT_SWITCH (sw)) &&
      !sit_switch_get_state (SIT_SWITCH (sw)) &&
      (sit_range_get_value (range) > 50))
    {
      sit_widget_set_visible (label, FALSE);
      sit_switch_set_state (SIT_SWITCH (sw), TRUE);
      sit_accessible_reset_state (SIT_ACCESSIBLE (sw),
                                  SIT_ACCESSIBLE_STATE_INVALID);
      sit_accessible_reset_relation (SIT_ACCESSIBLE (sw),
                                     SIT_ACCESSIBLE_RELATION_ERROR_MESSAGE);
    }
  else if (sit_switch_get_state (SIT_SWITCH (sw)) &&
          (sit_range_get_value (range) <= 50))
    {
      sit_switch_set_state (SIT_SWITCH (sw), FALSE);
    }
}

static void
hide_widget (SitWidget *widget)
{
  sit_widget_set_visible (widget, FALSE);
}

static void
load_texture_thread (GTask *task,
                     gpointer source_object,
                     gpointer task_data,
                     GCancellable *cancellable)
{
  const char *resource_path = (const char *) task_data;
  GBytes *bytes;
  SitTexture *texture;
  GError *error = NULL;

  bytes = g_resources_lookup_data (resource_path, 0, &error);
  if (!bytes)
    {
      g_task_return_error (task, error);
      return;
    }

  texture = sit_texture_new_from_bytes (bytes, &error);
  g_bytes_unref (bytes);

  if (!texture)
    {
      g_task_return_error (task, error);
      return;
    }

  g_task_return_pointer (task, texture, g_object_unref);
}

static void
load_texture_done (GObject *source,
                   GAsyncResult *result,
                   gpointer data)
{
  SitWidget *picture = SIT_WIDGET (source);
  SitTexture *texture;
  GError *error = NULL;

  texture = g_task_propagate_pointer (G_TASK (result), &error);
  if (!texture)
    {
      g_warning ("%s", error->message);
      g_error_free (error);
      return;
    }

  sit_picture_set_paintable (SIT_PICTURE (picture), SIT_PAINTABLE (texture));
  g_object_unref (texture);
}

static void
load_texture_in_thread (SitWidget  *picture,
                        const char *resource_path)
{
  GTask *task = g_task_new (picture, NULL, load_texture_done, NULL);
  g_task_set_task_data (task, (gpointer)resource_path, NULL);
  g_task_run_in_thread (task, load_texture_thread);
  g_object_unref (task);
}

static GFile *
resource_file_new (const char *resource_path)
{
  char *uri;
  GFile *file;

  uri = g_strconcat ("resource://", resource_path, NULL);
  file = g_file_new_for_uri (uri);
  g_free (uri);

  return file;
}

static void
builder_add_symbolic (SitBuilder *builder,
                      const char *icon_name,
                      const char *resource_path)
{
  GFile *file;
  SitIconPaintable *paintable;

  file = resource_file_new (resource_path);
  paintable = sit_icon_paintable_new_for_file (file, 16, 1);

  sit_builder_expose_object (builder, icon_name, G_OBJECT (paintable));

  g_object_unref (paintable);
  g_object_unref (file);
}

static void
activate (GApplication *app)
{
  GList *list;
  SitBuilder *builder;
  SitBuilderScope *scope;
  SitWindow *window;
  SitWidget *widget;
  SitWidget *widget2;
  SitWidget *widget3;
  SitWidget *widget4;
  SitWidget *stack;
  SitWidget *dialog;
  SitAdjustment *adj;
  SitCssProvider *provider;
  GMenuModel *model;
  static GActionEntry win_entries[] = {
    { "dark", NULL, NULL, "false", change_dark_state },
    { "theme", NULL, "s", "'current'", change_theme_state },
    { "transition", NULL, NULL, "true", change_transition_state },
    { "search", activate_search, NULL, NULL, NULL },
    { "delete", activate_delete, NULL, NULL, NULL },
    { "busy", get_busy, NULL, NULL, NULL },
    { "fullscreen", NULL, NULL, "false", change_fullscreen },
    { "background", activate_background, NULL, NULL, NULL },
    { "open", activate_open, NULL, NULL, NULL },
    { "record", activate_record, NULL, NULL, NULL },
    { "lock", activate_lock, NULL, NULL, NULL },
    { "print", activate_print, NULL, NULL, NULL },
  };
  struct {
    const char *action_and_target;
    const char *accelerators[2];
  } accels[] = {
    { "app.about", { "F1", NULL } },
    { "app.shortcuts", { "<Control>question", NULL } },
    { "app.quit", { "<Control>q", NULL } },
    { "app.open-in", { "<Control>n", NULL } },
    { "win.dark", { "<Control>d", NULL } },
    { "win.search", { "<Control>s", NULL } },
    { "win.background", { "<Control>b", NULL } },
    { "win.open", { "<Control>o", NULL } },
    { "win.record", { "<Control>r", NULL } },
    { "win.lock", { "<Control>l", NULL } },
    { "win.fullscreen", { "F11", NULL } },
  };
  struct {
    const char *action_and_target;
    const char *accelerators[2];
  } late_accels[] = {
    { "app.cut", { "<Control>x", NULL } },
    { "app.copy", { "<Control>c", NULL } },
    { "app.paste", { "<Control>v", NULL } },
    { "win.delete", { "Delete", NULL } },
  };
  int i;
  GPermission *permission;
  GAction *action;
  GError *error = NULL;
  SitEventController *controller;

  g_type_ensure (my_text_view_get_type ());

  if ((list = sit_application_get_windows (SIT_APPLICATION (app))) != NULL)
    {
      sit_window_present (SIT_WINDOW (list->data));
      return;
    }

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_resource (provider, "/org/sinty/sit/WidgetFactory4/widget-factory.css");
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref (provider);

  builder = sit_builder_new ();
  scope = sit_builder_cscope_new ();
  sit_builder_cscope_add_callback (scope, on_entry_icon_release);
  sit_builder_cscope_add_callback (scope, on_scale_button_value_changed);
  sit_builder_cscope_add_callback (scope, on_record_button_toggled);
  sit_builder_cscope_add_callback (scope, on_page_combo_changed);
  sit_builder_cscope_add_callback (scope, on_range_from_changed);
  sit_builder_cscope_add_callback (scope, on_range_to_changed);
  sit_builder_cscope_add_callback (scope, on_picture_drag_prepare);
  sit_builder_cscope_add_callback (scope, on_picture_drop);
  sit_builder_cscope_add_callback (scope, tab_close_cb);
  sit_builder_cscope_add_callback (scope, increase_icon_size);
  sit_builder_cscope_add_callback (scope, decrease_icon_size);
  sit_builder_cscope_add_callback (scope, osd_frame_pressed);
  sit_builder_cscope_add_callback (scope, age_entry_changed);
  sit_builder_cscope_add_callback (scope, validate_more_details);
  sit_builder_cscope_add_callback (scope, mode_switch_state_set);
  sit_builder_cscope_add_callback (scope, level_scale_value_changed);
  sit_builder_cscope_add_callback (scope, transition_speed_changed);
  sit_builder_cscope_add_callback (scope, reset_icon_size);
  sit_builder_set_scope (builder, scope);

  builder_add_symbolic (builder, "open-menu-symbolic", "/org/sinty/sit/icons/open-menu-symbolic.svg");
  builder_add_symbolic (builder, "view-refresh-symbolic", "/org/sinty/sit/icons/view-refresh-symbolic.svg");
  builder_add_symbolic (builder, "window-close-symbolic", "/org/sinty/sit/icons/window-close-symbolic.svg");
  builder_add_symbolic (builder, "emblem-system-symbolic", "/org/sinty/sit/icons/emblem-system-symbolic.svg");
  builder_add_symbolic (builder, "object-select-symbolic", "/org/sinty/sit/icons/object-select-symbolic.svg");
  builder_add_symbolic (builder, "appointment-soon-symbolic", "/org/sinty/sit/WidgetFactory4/icons/scalable/status/appointment-soon-symbolic.svg");
  builder_add_symbolic (builder, "document-new-symbolic", "/org/sinty/sit/WidgetFactory4/icons/scalable/actions/document-new-symbolic.svg");
  builder_add_symbolic (builder, "document-save-symbolic", "/org/sinty/sit/icons/document-save-symbolic.svg");
  builder_add_symbolic (builder, "edit-find-symbolic", "/org/sinty/sit/icons/edit-find-symbolic.svg");
  builder_add_symbolic (builder, "insert-image-symbolic", "/org/sinty/sit/icons/insert-image-symbolic.svg");
  builder_add_symbolic (builder, "zoom-out-symbolic", "/org/sinty/sit/WidgetFactory4/icons/scalable/actions/zoom-out-symbolic.svg");
  builder_add_symbolic (builder, "zoom-in-symbolic", "/org/sinty/sit/WidgetFactory4/icons/scalable/actions/zoom-in-symbolic.svg");
  builder_add_symbolic (builder, "zoom-original-symbolic", "/org/sinty/sit/WidgetFactory4/icons/scalable/actions/zoom-original-symbolic.svg");
  builder_add_symbolic (builder, "media-record-symbolic", "/org/sinty/sit/icons/media-record-symbolic.svg");
  builder_add_symbolic (builder, "view-grid-symbolic", "/org/sinty/sit/icons/view-grid-symbolic.svg");
  builder_add_symbolic (builder, "view-list-symbolic", "/org/sinty/sit/icons/view-list-symbolic.svg");
  builder_add_symbolic (builder, "view-more-symbolic", "/org/sinty/sit/icons/view-more-symbolic.svg");
  builder_add_symbolic (builder, "document-open-symbolic", "/org/sinty/sit/icons/document-open-symbolic.svg");
  builder_add_symbolic (builder, "send-to-symbolic", "/org/sinty/sit/WidgetFactory4/icons/scalable/actions/send-to-symbolic.svg");
  builder_add_symbolic (builder, "view-fullscreen-symbolic", "/org/sinty/sit/WidgetFactory4/icons/scalable/actions/view-fullscreen-symbolic.svg");
  builder_add_symbolic (builder, "start-new-symbolic", "/org/sinty/sit/WidgetFactory4/icons/scalable/actions/star-new-symbolic.svg");
  builder_add_symbolic (builder, "edit-cut-symbolic", "/org/sinty/sit/icons/edit-cut-symbolic.svg");
  builder_add_symbolic (builder, "edit-copy-symbolic", "/org/sinty/sit/icons/edit-copy-symbolic.svg");
  builder_add_symbolic (builder, "edit-paste-symbolic", "/org/sinty/sit/icons/edit-paste-symbolic.svg");
  builder_add_symbolic (builder, "edit-delete-symbolic", "/org/sinty/sit/icons/edit-delete-symbolic.svg");
  builder_add_symbolic (builder, "go-previous-symbolic", "/org/sinty/sit/icons/go-previous-symbolic.svg");
  builder_add_symbolic (builder, "go-next-symbolic", "/org/sinty/sit/icons/go-next-symbolic.svg");
  builder_add_symbolic (builder, "emblem-important-symbolic", "/org/sinty/sit/icons/emblem-important-symbolic.svg");

  g_object_unref (scope);
  if (!sit_builder_add_from_resource (builder, "/org/sinty/sit/WidgetFactory4/widget-factory.ui", &error))
    {
      g_critical ("%s", error->message);
      g_clear_error (&error);
    }

  window = (SitWindow *)sit_builder_get_object (builder, "window");

  load_texture_in_thread ((SitWidget *)sit_builder_get_object (builder, "notebook_sunset"),
                          "/org/sinty/sit/WidgetFactory4/sunset.jpg");
  load_texture_in_thread ((SitWidget *)sit_builder_get_object (builder, "notebook_nyc"),
                          "/org/sinty/sit/WidgetFactory4/nyc.jpg");
  load_texture_in_thread ((SitWidget *)sit_builder_get_object (builder, "notebook_beach"),
                          "/org/sinty/sit/WidgetFactory4/beach.jpg");

  if (g_strcmp0 (PROFILE, "devel") == 0)
    sit_widget_add_css_class (SIT_WIDGET (window), "devel");

  sit_application_add_window (SIT_APPLICATION (app), window);
  g_action_map_add_action_entries (G_ACTION_MAP (window),
                                   win_entries, G_N_ELEMENTS (win_entries),
                                   window);

  controller = sit_shortcut_controller_new ();
  sit_event_controller_set_static_name (controller, "widget-factory-late-accels");
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_BUBBLE);

  for (i = 0; i < G_N_ELEMENTS (late_accels); i++)
    {
      guint key;
      SitModifierType mods;
      SitShortcutTrigger *trigger;
      SitShortcutAction *ac;

      sit_accelerator_parse (late_accels[i].accelerators[0], &key, &mods);
      trigger = sit_keyval_trigger_new (key, mods);
      ac = sit_named_action_new (late_accels[i].action_and_target);
      sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller),
                                            sit_shortcut_new (trigger, ac));
    }
  sit_widget_add_controller (SIT_WIDGET (window), controller);

  for (i = 0; i < G_N_ELEMENTS (accels); i++)
    sit_application_set_accels_for_action (SIT_APPLICATION (app), accels[i].action_and_target, accels[i].accelerators);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  widget = (SitWidget *)sit_builder_get_object (builder, "statusbar");
  sit_statusbar_push (SIT_STATUSBAR (widget), 0, "All systems are operating normally.");
  action = G_ACTION (g_property_action_new ("statusbar", widget, "visible"));
  g_action_map_add_action (G_ACTION_MAP (window), action);
  g_object_unref (G_OBJECT (action));
G_GNUC_END_IGNORE_DEPRECATIONS

  widget = (SitWidget *)sit_builder_get_object (builder, "toolbar");
  action = G_ACTION (g_property_action_new ("toolbar", widget, "visible"));
  g_action_map_add_action (G_ACTION_MAP (window), action);
  g_object_unref (G_OBJECT (action));

  adj = (SitAdjustment *)sit_builder_get_object (builder, "adjustment1");

  widget = (SitWidget *)sit_builder_get_object (builder, "progressbar3");
  g_signal_connect (adj, "value-changed", G_CALLBACK (update_pulse_time), widget);
  update_pulse_time (adj, widget);

  widget = (SitWidget *)sit_builder_get_object (builder, "entry1");
  g_signal_connect (adj, "value-changed", G_CALLBACK (update_pulse_time), widget);
  update_pulse_time (adj, widget);

  widget = (SitWidget *)sit_builder_get_object (builder, "page2reset");
  adj = (SitAdjustment *) sit_builder_get_object (builder, "adjustment2");
  g_signal_connect (widget, "clicked", G_CALLBACK (spin_value_reset), adj);

  widget = (SitWidget *)sit_builder_get_object (builder, "page2dismiss");
  g_signal_connect (widget, "clicked", G_CALLBACK (dismiss), NULL);

  widget = (SitWidget *)sit_builder_get_object (builder, "page2note");
  adj = (SitAdjustment *) sit_builder_get_object (builder, "adjustment2");
  g_signal_connect (adj, "value-changed", G_CALLBACK (spin_value_changed), widget);

  widget = (SitWidget *)sit_builder_get_object (builder, "listbox");
  g_signal_connect (widget, "row-activated", G_CALLBACK (row_activated), NULL);

  widget2 = (SitWidget *)sit_builder_get_object (builder, "listboxrow1switch");
  g_signal_connect (widget2, "notify::active", G_CALLBACK (toggle_selection_mode), widget);

  widget = (SitWidget *)sit_builder_get_object (builder, "listboxrow3");
  widget2 = (SitWidget *)sit_builder_get_object (builder, "listboxrow3image");
  g_object_set_data (G_OBJECT (widget), "image", widget2);

  widget2 = (SitWidget *)sit_builder_get_object (builder, "info_dialog");
  widget = (SitWidget *)sit_builder_get_object (builder, "listboxrow7");
  g_object_set_data (G_OBJECT (widget), "dialog", widget2);
  widget = (SitWidget *)sit_builder_get_object (builder, "listboxrow8");
  g_object_set_data (G_OBJECT (widget), "dialog", widget2);

  widget = (SitWidget *)sit_builder_get_object (builder, "listboxrow5button");
  widget2 = (SitWidget *)sit_builder_get_object (builder, "action_dialog");
  g_signal_connect_swapped (widget, "clicked", G_CALLBACK (sit_window_present), widget2);

  widget = (SitWidget *)sit_builder_get_object (builder, "toolbar");
  g_object_set_data (G_OBJECT (window), "toolbar", widget);

  widget = (SitWidget *)sit_builder_get_object (builder, "searchbar");
  g_object_set_data (G_OBJECT (window), "searchbar", widget);

  widget = (SitWidget *)sit_builder_get_object (builder, "infobar");
  g_signal_connect (widget, "response", G_CALLBACK (info_bar_response), NULL);
  g_object_set_data (G_OBJECT (window), "infobar", widget);

  dialog = (SitWidget *)sit_builder_get_object (builder, "info_dialog");
  g_signal_connect (dialog, "response", G_CALLBACK (close_dialog), NULL);
  widget = (SitWidget *)sit_builder_get_object (builder, "info_dialog_button");
  g_signal_connect (widget, "clicked", G_CALLBACK (show_dialog), dialog);

  dialog = (SitWidget *)sit_builder_get_object (builder, "action_dialog");
  g_signal_connect (dialog, "response", G_CALLBACK (close_dialog), NULL);
  widget = (SitWidget *)sit_builder_get_object (builder, "action_dialog_button");
  g_signal_connect (widget, "clicked", G_CALLBACK (show_dialog), dialog);

  widget = (SitWidget *)sit_builder_get_object (builder, "act_action_dialog");
  stack = (SitWidget *)sit_builder_get_object (builder, "toplevel_stack");
  g_signal_connect (widget, "clicked", G_CALLBACK (action_dialog_button_clicked), stack);
  g_signal_connect (stack, "notify::visible-child-name", G_CALLBACK (page_changed_cb), NULL);
  page_changed_cb (stack, NULL, NULL);

  page_stack = stack;

  dialog = (SitWidget *)sit_builder_get_object (builder, "preference_dialog");
  g_signal_connect (dialog, "response", G_CALLBACK (close_dialog), NULL);
  widget = (SitWidget *)sit_builder_get_object (builder, "preference_dialog_button");
  g_signal_connect (widget, "clicked", G_CALLBACK (show_dialog), dialog);
  widget = (SitWidget *)sit_builder_get_object (builder, "circular_button");
  g_signal_connect (widget, "clicked", G_CALLBACK (show_dialog), dialog);

  widget = (SitWidget *)sit_builder_get_object (builder, "level_scale");
  g_object_set_data (G_OBJECT (dialog), "level_scale", widget);
  widget = (SitWidget *)sit_builder_get_object (builder, "mode_switch");
  g_object_set_data (G_OBJECT (dialog), "mode_switch", widget);
  widget = (SitWidget *)sit_builder_get_object (builder, "error_label");
  g_object_set_data (G_OBJECT (dialog), "error_label", widget);

  dialog = (SitWidget *)sit_builder_get_object (builder, "selection_dialog");
  g_object_set_data (G_OBJECT (window), "selection_dialog", dialog);
  widget = (SitWidget *)sit_builder_get_object (builder, "text3");
  g_signal_connect (dialog, "response", G_CALLBACK (close_selection_dialog), widget);
  widget2 = (SitWidget *)sit_builder_get_object (builder, "opacity");
  my_text_view_set_adjustment ((MyTextView *)widget, sit_range_get_adjustment (SIT_RANGE (widget2)));
  widget = (SitWidget *)sit_builder_get_object (builder, "selection_dialog_button");
  g_signal_connect (widget, "clicked", G_CALLBACK (show_dialog), dialog);

  widget2 = (SitWidget *)sit_builder_get_object (builder, "selection_flowbox");
  g_object_set_data (G_OBJECT (window), "selection_flowbox", widget2);
  g_signal_connect_swapped (widget, "clicked", G_CALLBACK (populate_flowbox), widget2);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  widget = (SitWidget *)sit_builder_get_object (builder, "charletree");
  populate_model ((SitTreeStore *)sit_tree_view_get_model (SIT_TREE_VIEW (widget)));
  sit_tree_view_set_row_separator_func (SIT_TREE_VIEW (widget), row_separator_func, NULL, NULL);
  sit_tree_view_expand_all (SIT_TREE_VIEW (widget));
G_GNUC_END_IGNORE_DEPRECATIONS

  widget = SIT_WIDGET (sit_builder_get_object (builder, "munsell"));
  widget2 = SIT_WIDGET (sit_builder_get_object (builder, "cchooser"));

  populate_colors (widget, widget2);
  g_signal_connect (widget2, "notify::rgba", G_CALLBACK (rgba_changed), widget);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  widget = (SitWidget *)sit_builder_get_object (builder, "page_combo");
  sit_combo_box_set_row_separator_func (SIT_COMBO_BOX (widget), page_combo_separator_func, NULL, NULL);
  widget2 = (SitWidget *)sit_builder_get_object (builder, "range_from_spin");
  widget3 = (SitWidget *)sit_builder_get_object (builder, "range_to_spin");
  widget4 = (SitWidget *)sit_builder_get_object (builder, "print_button");
  g_object_set_data (G_OBJECT (widget), "range_from_spin", widget2);
  g_object_set_data (G_OBJECT (widget3), "range_from_spin", widget2);
  g_object_set_data (G_OBJECT (widget), "range_to_spin", widget3);
  g_object_set_data (G_OBJECT (widget2), "range_to_spin", widget3);
  g_object_set_data (G_OBJECT (widget), "print_button", widget4);
G_GNUC_END_IGNORE_DEPRECATIONS

  widget2 = (SitWidget *)sit_builder_get_object (builder, "tooltextview");

  widget = (SitWidget *)sit_builder_get_object (builder, "toolbutton1");
  g_signal_connect (widget, "clicked", G_CALLBACK (handle_insert), widget2);
  widget = (SitWidget *)sit_builder_get_object (builder, "toolbutton2");
  g_signal_connect (widget, "clicked", G_CALLBACK (handle_insert), widget2);
  widget = (SitWidget *)sit_builder_get_object (builder, "toolbutton3");
  g_signal_connect (widget, "clicked", G_CALLBACK (handle_insert), widget2);
  widget = (SitWidget *)sit_builder_get_object (builder, "toolbutton4");
  g_signal_connect (widget, "clicked", G_CALLBACK (handle_insert), widget2);
  widget = (SitWidget *)sit_builder_get_object (builder, "cutbutton");
  g_signal_connect (widget, "clicked", G_CALLBACK (handle_cutcopypaste), widget2);
  g_signal_connect (sit_text_view_get_buffer (SIT_TEXT_VIEW (widget2)), "notify::has-selection",
                    G_CALLBACK (textbuffer_notify_selection), widget);
  widget = (SitWidget *)sit_builder_get_object (builder, "copybutton");
  g_signal_connect (widget, "clicked", G_CALLBACK (handle_cutcopypaste), widget2);
  g_signal_connect (sit_text_view_get_buffer (SIT_TEXT_VIEW (widget2)), "notify::has-selection",
                    G_CALLBACK (textbuffer_notify_selection), widget);
  widget = (SitWidget *)sit_builder_get_object (builder, "deletebutton");
  g_signal_connect (widget, "clicked", G_CALLBACK (handle_cutcopypaste), widget2);
  g_signal_connect (sit_text_view_get_buffer (SIT_TEXT_VIEW (widget2)), "notify::has-selection",
                    G_CALLBACK (textbuffer_notify_selection), widget);
  widget = (SitWidget *)sit_builder_get_object (builder, "pastebutton");
  g_signal_connect (widget, "clicked", G_CALLBACK (handle_cutcopypaste), widget2);
  g_signal_connect_object (sit_widget_get_clipboard (widget2), "notify::formats",
                           G_CALLBACK (clipboard_formats_notify), widget, 0);

  widget = (SitWidget *)sit_builder_get_object (builder, "osd_frame");
  widget2 = (SitWidget *)sit_builder_get_object (builder, "totem_like_osd");
  g_object_set_data (G_OBJECT (widget), "osd", widget2);

  widget = (SitWidget *)sit_builder_get_object (builder, "textview1");
  text_view_add_to_context_menu (SIT_TEXT_VIEW (widget));

  widget = (SitWidget *)sit_builder_get_object (builder, "open_popover");
  widget2 = (SitWidget *)sit_builder_get_object (builder, "open_popover_entry");
  widget3 = (SitWidget *)sit_builder_get_object (builder, "open_popover_button");
  sit_popover_set_default_widget (SIT_POPOVER (widget), widget3);
  g_signal_connect (widget2, "notify::text", G_CALLBACK (open_popover_text_changed), widget3);
  g_signal_connect_swapped (widget3, "clicked", G_CALLBACK (hide_widget), widget);
  widget = (SitWidget *)sit_builder_get_object (builder, "open_menubutton");
  g_object_set_data (G_OBJECT (window), "open_menubutton", widget);
  widget = (SitWidget *)sit_builder_get_object (builder, "record_button");
  g_object_set_data (G_OBJECT (window), "record_button", widget);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  widget = (SitWidget *)sit_builder_get_object (builder, "lockbox");
  widget2 = (SitWidget *)sit_builder_get_object (builder, "lockbutton");
  g_object_set_data (G_OBJECT (window), "lockbutton", widget2);
  permission = g_object_new (g_test_permission_get_type (), NULL);
  g_object_bind_property (permission, "allowed",
                          widget, "sensitive",
                          G_BINDING_SYNC_CREATE);
  action = g_action_map_lookup_action (G_ACTION_MAP (window), "open");
  g_object_bind_property (permission, "allowed",
                          action, "enabled",
                          G_BINDING_SYNC_CREATE);
  action = g_action_map_lookup_action (G_ACTION_MAP (window), "record");
  g_object_bind_property (permission, "allowed",
                          action, "enabled",
                          G_BINDING_SYNC_CREATE);
  sit_lock_button_set_permission (SIT_LOCK_BUTTON (widget2), permission);
  g_object_unref (permission);
G_GNUC_END_IGNORE_DEPRECATIONS

  widget = (SitWidget *)sit_builder_get_object (builder, "iconview1");
  widget2 = (SitWidget *)sit_builder_get_object (builder, "increase_button");
  g_object_set_data (G_OBJECT (widget), "increase_button", widget2);
  widget2 = (SitWidget *)sit_builder_get_object (builder, "decrease_button");
  g_object_set_data (G_OBJECT (widget), "decrease_button", widget2);
  widget2 = (SitWidget *)sit_builder_get_object (builder, "reset_button");
  g_object_set_data (G_OBJECT (widget), "reset_button", widget2);
  reset_icon_size (widget);

  adj = (SitAdjustment *)sit_builder_get_object (builder, "adjustment3");
  widget = (SitWidget *)sit_builder_get_object (builder, "progressbar1");
  widget2 = (SitWidget *)sit_builder_get_object (builder, "progressbar2");
  g_signal_connect (adj, "value-changed", G_CALLBACK (adjustment3_value_changed), widget);
  g_signal_connect (adj, "value-changed", G_CALLBACK (adjustment3_value_changed), widget2);

  widget = (SitWidget *)sit_builder_get_object (builder, "extra_info_entry");
  g_timeout_add (100, (GSourceFunc)pulse_it, widget);

  widget = (SitWidget *)sit_builder_get_object (builder, "scale3");
  sit_scale_set_format_value_func (SIT_SCALE (widget), scale_format_value, NULL, NULL);

  widget = (SitWidget *)sit_builder_get_object (builder, "scale4");
  sit_scale_set_format_value_func (SIT_SCALE (widget), scale_format_value_blank, NULL, NULL);

  widget = (SitWidget *)sit_builder_get_object (builder, "box_for_context");
  model = (GMenuModel *)sit_builder_get_object (builder, "new_style_context_menu_model");
  set_up_context_popover (widget, model);

  widget = (SitWidget *)sit_builder_get_object (builder, "video");

  GFile *file;
  GInputStream *input_stream;
  SitMediaStream *media_stream;

  file = g_file_new_for_uri ("resource:///org/sinty/sit/WidgetFactory4/sit-logo.webm");
  input_stream = G_INPUT_STREAM (g_file_read (file, NULL, NULL));
  media_stream = sit_media_file_new_for_input_stream (input_stream);
  sit_video_set_media_stream (SIT_VIDEO (widget), media_stream);
  g_object_unref (media_stream);
  g_object_unref (input_stream);
  g_object_unref (file);

  sit_window_present (window);

  g_object_unref (builder);
}

static void
activate_action (GSimpleAction *action,
                 GVariant      *parameter,
                 gpointer       user_data)
{
  g_print ("Activate action %s\n", g_action_get_name (G_ACTION (action)));
}

static void
select_action (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  g_print ("Select action %s value %s\n",
           g_action_get_name (G_ACTION (action)),
           g_variant_get_string (parameter, NULL));

  g_simple_action_set_state (action, parameter);
}

static void
toggle_action (GSimpleAction *action,
               GVariant      *parameter,
               gpointer       user_data)
{
  GVariant *state = g_action_get_state (G_ACTION (action));

  g_print ("Toggle action %s to %s\n",
           g_action_get_name (G_ACTION (action)),
           g_variant_get_boolean (state) ? "false" : "true");

  g_simple_action_set_state (action,
                             g_variant_new_boolean (!g_variant_get_boolean (state)));
}

static gboolean
quit_timeout (gpointer data)
{
  exit (0);
  return G_SOURCE_REMOVE;
}

G_MODULE_EXPORT
int
main (int argc, char *argv[])
{
  SitApplication *app;
  GAction *action;
  static GActionEntry app_entries[] = {
    { "about", activate_about, NULL, NULL, NULL },
    { "shortcuts", activate_shortcuts_window, NULL, NULL, NULL },
    { "quit", activate_quit, NULL, NULL, NULL },
    { "inspector", activate_inspector, NULL, NULL, NULL },
    { "main", NULL, "s", "'steak'", NULL },
    { "wine", NULL, NULL, "false", NULL },
    { "beer", NULL, NULL, "false", NULL },
    { "water", NULL, NULL, "true", NULL },
    { "dessert", NULL, "s", "'bars'", NULL },
    { "pay", NULL, "s", NULL, NULL },
    { "share", activate_action, NULL, NULL, NULL },
    { "labels", activate_action, NULL, NULL, NULL },
    { "new", activate_action, NULL, NULL, NULL },
    { "open", activate_open_file, NULL, NULL, NULL },
    { "open-in", activate_action, NULL, NULL, NULL },
    { "open-tab", activate_action, NULL, NULL, NULL },
    { "open-window", activate_action, NULL, NULL, NULL },
    { "save", activate_action, NULL, NULL, NULL },
    { "save-as", activate_action, NULL, NULL, NULL },
    { "cut", activate_action, NULL, NULL, NULL },
    { "copy", activate_action, NULL, NULL, NULL },
    { "paste", activate_action, NULL, NULL, NULL },
    { "pin", toggle_action, NULL, "true", NULL },
    { "size", select_action, "s", "'medium'", NULL },
    { "berk", toggle_action, NULL, "true", NULL },
    { "broni", toggle_action, NULL, "true", NULL },
    { "drutt", toggle_action, NULL, "true", NULL },
    { "upstairs", toggle_action, NULL, "true", NULL },
    { "option-a", activate_action, NULL, NULL, NULL },
    { "option-b", activate_action, NULL, NULL, NULL },
    { "option-c", activate_action, NULL, NULL, NULL },
    { "option-d", activate_action, NULL, NULL, NULL },
    { "check-on", NULL, NULL, "true", NULL },
    { "check-off", NULL, NULL, "false", NULL },
    { "radio-x", NULL, "s", "'x'", NULL },
    { "check-on-disabled", NULL, NULL, "true", NULL },
    { "check-off-disabled", NULL, NULL, "false", NULL },
    { "radio-x-disabled", NULL, "s", "'x'", NULL },
  };
  int status;
  char version[80];

  app = sit_application_new ("org.sinty.sit.WidgetFactory4", G_APPLICATION_NON_UNIQUE);

  g_snprintf (version, sizeof (version), "%s%s%s\n",
              PACKAGE_VERSION,
              g_strcmp0 (PROFILE, "devel") == 0 ? "-" : "",
              g_strcmp0 (PROFILE, "devel") == 0 ? VCS_TAG : "");
  g_application_set_version (G_APPLICATION (app), version);

  g_action_map_add_action_entries (G_ACTION_MAP (app),
                                   app_entries, G_N_ELEMENTS (app_entries),
                                   app);
  action = g_action_map_lookup_action (G_ACTION_MAP (app), "wine");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), FALSE);
  action = g_action_map_lookup_action (G_ACTION_MAP (app), "check-on-disabled");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), FALSE);
  action = g_action_map_lookup_action (G_ACTION_MAP (app), "check-off-disabled");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), FALSE);
  action = g_action_map_lookup_action (G_ACTION_MAP (app), "radio-x-disabled");
  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), FALSE);

  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);

  if (g_getenv ("SIT_DEBUG_AUTO_QUIT"))
    g_timeout_add (500, quit_timeout, NULL);

  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);

  return status;
}
