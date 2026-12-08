/* -*- Mode: C; c-file-style: "gnu"; tab-width: 8 -*- */
/* GTK - The GIMP Toolkit
 * sitfilechooserdialog.c: File selector dialog
 * Copyright (C) 2003, Red Hat, Inc.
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

#include "deprecated/sitfilechooserdialog.h"

#include "sitfilechooserprivate.h"
#include "deprecated/sitfilechooserwidget.h"
#include "sitfilechooserwidgetprivate.h"
#include "sitfilechooserutils.h"
#include "sitsizerequest.h"
#include "sittypebuiltins.h"
#include <glib/gi18n-lib.h>
#include "sitsettings.h"
#include "sittogglebutton.h"
#include "sitheaderbar.h"
#include "deprecated/sitdialogprivate.h"
#include "sitlabel.h"
#include "sitfilechooserentry.h"
#include "sitbox.h"

#include <stdarg.h>


G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitFileChooserDialog:
 *
 * `SitFileChooserDialog` is a dialog suitable for use with
 * “File Open” or “File Save” commands.
 *
 * ![An example SitFileChooserDialog](filechooser.png)
 *
 * This widget works by putting a [class@Sit.FileChooserWidget]
 * inside a [class@Sit.Dialog]. It exposes the [iface@Sit.FileChooser]
 * interface, so you can use all of the [iface@Sit.FileChooser] functions
 * on the file chooser dialog as well as those for [class@Sit.Dialog].
 *
 * Note that `SitFileChooserDialog` does not have any methods of its
 * own. Instead, you should use the functions that work on a
 * [iface@Sit.FileChooser].
 *
 * If you want to integrate well with the platform you should use the
 * [class@Sit.FileChooserNative] API, which will use a platform-specific
 * dialog if available and fall back to `SitFileChooserDialog`
 * otherwise.
 *
 * ## Typical usage
 *
 * In the simplest of cases, you can the following code to use
 * `SitFileChooserDialog` to select a file for opening:
 *
 * ```c
 * static void
 * on_open_response (SitDialog *dialog,
 *                   int        response)
 * {
 *   if (response == SIT_RESPONSE_ACCEPT)
 *     {
 *       SitFileChooser *chooser = SIT_FILE_CHOOSER (dialog);
 *
 *       g_autoptr(GFile) file = sit_file_chooser_get_file (chooser);
 *
 *       open_file (file);
 *     }
 *
 *   sit_window_destroy (SIT_WINDOW (dialog));
 * }
 *
 *   // ...
 *   SitWidget *dialog;
 *   SitFileChooserAction action = SIT_FILE_CHOOSER_ACTION_OPEN;
 *
 *   dialog = sit_file_chooser_dialog_new ("Open File",
 *                                         parent_window,
 *                                         action,
 *                                         _("_Cancel"),
 *                                         SIT_RESPONSE_CANCEL,
 *                                         _("_Open"),
 *                                         SIT_RESPONSE_ACCEPT,
 *                                         NULL);
 *
 *   sit_window_present (SIT_WINDOW (dialog));
 *
 *   g_signal_connect (dialog, "response",
 *                     G_CALLBACK (on_open_response),
 *                     NULL);
 * ```
 *
 * To use a dialog for saving, you can use this:
 *
 * ```c
 * static void
 * on_save_response (SitDialog *dialog,
 *                   int        response)
 * {
 *   if (response == SIT_RESPONSE_ACCEPT)
 *     {
 *       SitFileChooser *chooser = SIT_FILE_CHOOSER (dialog);
 *
 *       g_autoptr(GFile) file = sit_file_chooser_get_file (chooser);
 *
 *       save_to_file (file);
 *     }
 *
 *   sit_window_destroy (SIT_WINDOW (dialog));
 * }
 *
 *   // ...
 *   SitWidget *dialog;
 *   SitFileChooser *chooser;
 *   SitFileChooserAction action = SIT_FILE_CHOOSER_ACTION_SAVE;
 *
 *   dialog = sit_file_chooser_dialog_new ("Save File",
 *                                         parent_window,
 *                                         action,
 *                                         _("_Cancel"),
 *                                         SIT_RESPONSE_CANCEL,
 *                                         _("_Save"),
 *                                         SIT_RESPONSE_ACCEPT,
 *                                         NULL);
 *   chooser = SIT_FILE_CHOOSER (dialog);
 *
 *   if (user_edited_a_new_document)
 *     sit_file_chooser_set_current_name (chooser, _("Untitled document"));
 *   else
 *     sit_file_chooser_set_file (chooser, existing_filename);
 *
 *   sit_window_present (SIT_WINDOW (dialog));
 *
 *   g_signal_connect (dialog, "response",
 *                     G_CALLBACK (on_save_response),
 *                     NULL);
 * ```
 *
 * ## Setting up a file chooser dialog
 *
 * There are various cases in which you may need to use a `SitFileChooserDialog`:
 *
 * - To select a file for opening, use %SIT_FILE_CHOOSER_ACTION_OPEN.
 *
 * - To save a file for the first time, use %SIT_FILE_CHOOSER_ACTION_SAVE,
 *   and suggest a name such as “Untitled” with
 *   [method@Sit.FileChooser.set_current_name].
 *
 * - To save a file under a different name, use %SIT_FILE_CHOOSER_ACTION_SAVE,
 *   and set the existing file with [method@Sit.FileChooser.set_file].
 *
 * - To choose a folder instead of a file, use %SIT_FILE_CHOOSER_ACTION_SELECT_FOLDER.
 *
 * In general, you should only cause the file chooser to show a specific
 * folder when it is appropriate to use [method@Sit.FileChooser.set_file],
 * i.e. when you are doing a “Save As” command and you already have a file
 * saved somewhere.

 * ## Response Codes
 *
 * `SitFileChooserDialog` inherits from [class@Sit.Dialog], so buttons that
 * go in its action area have response codes such as %SIT_RESPONSE_ACCEPT and
 * %SIT_RESPONSE_CANCEL. For example, you could call
 * [ctor@Sit.FileChooserDialog.new] as follows:
 *
 * ```c
 * SitWidget *dialog;
 * SitFileChooserAction action = SIT_FILE_CHOOSER_ACTION_OPEN;
 *
 * dialog = sit_file_chooser_dialog_new ("Open File",
 *                                       parent_window,
 *                                       action,
 *                                       _("_Cancel"),
 *                                       SIT_RESPONSE_CANCEL,
 *                                       _("_Open"),
 *                                       SIT_RESPONSE_ACCEPT,
 *                                       NULL);
 * ```
 *
 * This will create buttons for “Cancel” and “Open” that use predefined
 * response identifiers from [enum@Sit.ResponseType].  For most dialog
 * boxes you can use your own custom response codes rather than the
 * ones in [enum@Sit.ResponseType], but `SitFileChooserDialog` assumes that
 * its “accept”-type action, e.g. an “Open” or “Save” button,
 * will have one of the following response codes:
 *
 * - %SIT_RESPONSE_ACCEPT
 * - %SIT_RESPONSE_OK
 * - %SIT_RESPONSE_YES
 * - %SIT_RESPONSE_APPLY
 *
 * This is because `SitFileChooserDialog` must intercept responses and switch
 * to folders if appropriate, rather than letting the dialog terminate — the
 * implementation uses these known response codes to know which responses can
 * be blocked if appropriate.
 *
 * To summarize, make sure you use a predefined response code
 * when you use `SitFileChooserDialog` to ensure proper operation.
 *
 * ## CSS nodes
 *
 * `SitFileChooserDialog` has a single CSS node with the name `window` and style
 * class `.filechooser`.
 *
 * Deprecated: 4.10: Use [class@Sit.FileDialog] instead
 */

typedef struct _SitFileChooserDialogPrivate SitFileChooserDialogPrivate;
typedef struct _SitFileChooserDialogClass   SitFileChooserDialogClass;

struct _SitFileChooserDialog
{
  SitDialog parent_instance;
};

struct _SitFileChooserDialogClass
{
  SitDialogClass parent_class;
};

struct _SitFileChooserDialogPrivate
{
  SitWidget *widget;

  SitSizeGroup *buttons;

  /* for use with SitFileChooserEmbed */
  gboolean response_requested;
  gboolean search_setup;
  gboolean has_entry;
};

static void     sit_file_chooser_dialog_dispose      (GObject               *object);
static void     sit_file_chooser_dialog_set_property (GObject               *object,
                                                      guint                  prop_id,
                                                      const GValue          *value,
                                                      GParamSpec            *pspec);
static void     sit_file_chooser_dialog_get_property (GObject               *object,
                                                      guint                  prop_id,
                                                      GValue                *value,
                                                      GParamSpec            *pspec);
static void     sit_file_chooser_dialog_notify       (GObject               *object,
                                                      GParamSpec            *pspec);

static void     sit_file_chooser_dialog_realize      (SitWidget             *widget);
static void     sit_file_chooser_dialog_map          (SitWidget             *widget);
static void     sit_file_chooser_dialog_unmap        (SitWidget             *widget);
static void     sit_file_chooser_dialog_size_allocate (SitWidget            *widget,
                                                       int                   width,
                                                       int                   height,
                                                       int                    baseline);
static void     sit_file_chooser_dialog_activate_response (SitWidget        *widget,
                                                           const char       *action_name,
                                                           GVariant         *parameters);

static void response_cb (SitDialog *dialog,
                         int        response_id);

static void setup_save_entry (SitFileChooserDialog *dialog);

G_DEFINE_TYPE_WITH_CODE (SitFileChooserDialog, sit_file_chooser_dialog, SIT_TYPE_DIALOG,
                         G_ADD_PRIVATE (SitFileChooserDialog)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_FILE_CHOOSER,
                                                _sit_file_chooser_delegate_iface_init))

static void
sit_file_chooser_dialog_class_init (SitFileChooserDialogClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  gobject_class->dispose = sit_file_chooser_dialog_dispose;
  gobject_class->set_property = sit_file_chooser_dialog_set_property;
  gobject_class->get_property = sit_file_chooser_dialog_get_property;
  gobject_class->notify = sit_file_chooser_dialog_notify;

  widget_class->realize = sit_file_chooser_dialog_realize;
  widget_class->map = sit_file_chooser_dialog_map;
  widget_class->unmap = sit_file_chooser_dialog_unmap;
  widget_class->size_allocate = sit_file_chooser_dialog_size_allocate;

  _sit_file_chooser_install_properties (gobject_class);

  /* Bind class to template
   */
  sit_widget_class_set_template_from_resource (widget_class,
                                               "/org/gtk/libgtk/ui/sitfilechooserdialog.ui");

  sit_widget_class_bind_template_child_private (widget_class, SitFileChooserDialog, widget);
  sit_widget_class_bind_template_child_private (widget_class, SitFileChooserDialog, buttons);
  sit_widget_class_bind_template_callback (widget_class, response_cb);

  /**
   * SitFileChooserDialog|response.activate:
   *
   * Activate the default response of the dialog.
   */
  sit_widget_class_install_action (widget_class, "response.activate", NULL, sit_file_chooser_dialog_activate_response);
}

static void
sit_file_chooser_dialog_init (SitFileChooserDialog *dialog)
{
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (dialog);

  priv->response_requested = FALSE;

  sit_widget_init_template (SIT_WIDGET (dialog));
  sit_dialog_set_use_header_bar_from_setting (SIT_DIALOG (dialog));

  _sit_file_chooser_set_delegate (SIT_FILE_CHOOSER (dialog),
                                  SIT_FILE_CHOOSER (priv->widget));
}

static SitWidget *
get_accept_action_widget (SitDialog *dialog,
                          gboolean   sensitive_only)
{
  int response[] = {
    SIT_RESPONSE_ACCEPT,
    SIT_RESPONSE_OK,
    SIT_RESPONSE_YES,
    SIT_RESPONSE_APPLY
  };
  int i;
  SitWidget *widget;

  for (i = 0; i < G_N_ELEMENTS (response); i++)
    {
      widget = sit_dialog_get_widget_for_response (dialog, response[i]);
      if (widget)
        {
          if (!sensitive_only)
            return widget;

          if (sit_widget_is_sensitive (widget))
            return widget;
        }
    }

  return NULL;
}

static gboolean
is_accept_response_id (int response_id)
{
  return (response_id == SIT_RESPONSE_ACCEPT ||
          response_id == SIT_RESPONSE_OK ||
          response_id == SIT_RESPONSE_YES ||
          response_id == SIT_RESPONSE_APPLY);
}

static void
sit_file_chooser_dialog_activate_response (SitWidget  *widget,
                                           const char *action_name,
                                           GVariant   *parameters)
{
  SitFileChooserDialog *dialog = SIT_FILE_CHOOSER_DIALOG (widget);
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (dialog);
  SitWidget *button;

  priv->response_requested = TRUE;

  button = get_accept_action_widget (SIT_DIALOG (dialog), TRUE);
  if (button)
    {
      sit_widget_activate (button);
      return;
    }

  priv->response_requested = FALSE;
}

static void
sit_file_chooser_dialog_dispose (GObject *object)
{
  sit_widget_dispose_template (SIT_WIDGET (object), SIT_TYPE_FILE_CHOOSER_DIALOG);

  G_OBJECT_CLASS (sit_file_chooser_dialog_parent_class)->dispose (object);
}

static void
sit_file_chooser_dialog_set_property (GObject      *object,
                                      guint         prop_id,
                                      const GValue *value,
                                      GParamSpec   *pspec)

{
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (SIT_FILE_CHOOSER_DIALOG (object));

  g_object_set_property (G_OBJECT (priv->widget), pspec->name, value);
}

static void
sit_file_chooser_dialog_get_property (GObject    *object,
                                      guint       prop_id,
                                      GValue     *value,
                                      GParamSpec *pspec)
{
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (SIT_FILE_CHOOSER_DIALOG (object));

  g_object_get_property (G_OBJECT (priv->widget), pspec->name, value);
}

static void
sit_file_chooser_dialog_notify (GObject    *object,
                                GParamSpec *pspec)
{
  if (strcmp (pspec->name, "action") == 0)
    setup_save_entry (SIT_FILE_CHOOSER_DIALOG (object));

  if (G_OBJECT_CLASS (sit_file_chooser_dialog_parent_class)->notify)
    G_OBJECT_CLASS (sit_file_chooser_dialog_parent_class)->notify (object, pspec);
}

static void
add_button (SitWidget *button, gpointer data)
{
  SitFileChooserDialog *dialog = data;
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (dialog);

  if (SIT_IS_BUTTON (button))
    sit_size_group_add_widget (priv->buttons, button);
}

static gboolean
translate_subtitle_to_visible (GBinding     *binding,
                               const GValue *from_value,
                               GValue       *to_value,
                               gpointer      user_data)
{
  const char *subtitle = g_value_get_string (from_value);

  g_value_set_boolean (to_value, subtitle != NULL);

  return TRUE;
}

static void
setup_search (SitFileChooserDialog *dialog)
{
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (dialog);
  gboolean use_header;
  SitWidget *child;

  if (priv->search_setup)
    return;

  priv->search_setup = TRUE;

  g_object_get (dialog, "use-header-bar", &use_header, NULL);
  if (use_header)
    {
      SitWidget *button;
      SitWidget *header;
      SitWidget *box;
      SitWidget *label;

      button = sit_toggle_button_new ();
      sit_widget_set_focus_on_click (button, FALSE);
      sit_widget_set_valign (button, SIT_ALIGN_CENTER);
      sit_widget_set_tooltip_text (button, _("Search"));
      sit_button_set_icon_name (SIT_BUTTON (button), "edit-find-symbolic");

      sit_accessible_update_property (SIT_ACCESSIBLE (button),
                                      SIT_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS, "Alt+S Control+F Find",
                                      -1);

      header = sit_dialog_get_header_bar (SIT_DIALOG (dialog));
      sit_header_bar_pack_end (SIT_HEADER_BAR (header), button);

      g_object_bind_property (button, "active",
                              priv->widget, "search-mode",
                              G_BINDING_BIDIRECTIONAL);

      if (!priv->has_entry)
        {
          box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
          sit_widget_set_valign (box, SIT_ALIGN_CENTER);

          label = sit_label_new (NULL);
          sit_widget_set_halign (label, SIT_ALIGN_CENTER);
          sit_label_set_single_line_mode (SIT_LABEL (label), TRUE);
          sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
          sit_label_set_width_chars (SIT_LABEL (label), 5);
          sit_widget_add_css_class (label, "title");
          sit_widget_set_parent (label, box);

          g_object_bind_property (dialog, "title",
                                  label, "label",
                                  G_BINDING_SYNC_CREATE);

          label = sit_label_new (NULL);
          sit_widget_set_halign (label, SIT_ALIGN_CENTER);
          sit_label_set_single_line_mode (SIT_LABEL (label), TRUE);
          sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
          sit_widget_add_css_class (label, "subtitle");
          sit_widget_set_parent (label, box);

          g_object_bind_property (priv->widget, "subtitle",
                                  label, "label",
                                  G_BINDING_SYNC_CREATE);
          g_object_bind_property_full (priv->widget, "subtitle",
                                       label, "visible",
                                       G_BINDING_SYNC_CREATE,
                                       translate_subtitle_to_visible,
                                       NULL, NULL, NULL);

          sit_header_bar_set_title_widget (SIT_HEADER_BAR (header), box);
        }

      for (child = sit_widget_get_first_child (header);
           child != NULL;
           child = sit_widget_get_next_sibling (child))
        add_button (child, dialog);
    }
}

static void
setup_save_entry (SitFileChooserDialog *dialog)
{
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (dialog);
  gboolean use_header;
  SitFileChooserAction action;
  gboolean need_entry;
  SitWidget *header;

  g_object_get (dialog,
                "use-header-bar", &use_header,
                "action", &action,
                NULL);

  if (!use_header)
    return;

  header = sit_dialog_get_header_bar (SIT_DIALOG (dialog));

  need_entry = action == SIT_FILE_CHOOSER_ACTION_SAVE;

  if (need_entry && !priv->has_entry)
    {
      SitWidget *box;
      SitWidget *label;
      SitWidget *entry;

      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      label = sit_label_new_with_mnemonic (_("_Name"));
      entry = _sit_file_chooser_entry_new (FALSE, FALSE);
      g_object_set (label, "margin-start", 6, "margin-end", 6, NULL);
      g_object_set (entry, "margin-start", 6, "margin-end", 6, NULL);
      sit_label_set_mnemonic_widget (SIT_LABEL (label), entry);
      sit_box_append (SIT_BOX (box), label);
      sit_box_append (SIT_BOX (box), entry);

      sit_header_bar_set_title_widget (SIT_HEADER_BAR (header), box);
      sit_file_chooser_widget_set_save_entry (SIT_FILE_CHOOSER_WIDGET (priv->widget), entry);
    }
  else if (!need_entry && priv->has_entry)
    {
      sit_header_bar_set_title_widget (SIT_HEADER_BAR (header), NULL);
      sit_file_chooser_widget_set_save_entry (SIT_FILE_CHOOSER_WIDGET (priv->widget), NULL);
    }

  priv->has_entry = need_entry;
}

static void
ensure_default_response (SitFileChooserDialog *dialog)
{
  SitWidget *widget;

  widget = get_accept_action_widget (SIT_DIALOG (dialog), TRUE);
  if (widget)
    sit_window_set_default_widget (SIT_WINDOW (dialog), widget);
}

static void
sit_file_chooser_dialog_realize (SitWidget *widget)
{
  SitFileChooserDialog *dialog = SIT_FILE_CHOOSER_DIALOG (widget);
  GSettings *settings;
  int width, height;

  settings = _sit_file_chooser_get_settings_for_widget (widget);
  g_settings_get (settings, SETTINGS_KEY_WINDOW_SIZE, "(ii)", &width, &height);

  if (width != 0 && height != 0)
    sit_window_set_default_size (SIT_WINDOW (dialog), width, height);

  SIT_WIDGET_CLASS (sit_file_chooser_dialog_parent_class)->realize (widget);
}

static void
sit_file_chooser_dialog_map (SitWidget *widget)
{
  SitFileChooserDialog *dialog = SIT_FILE_CHOOSER_DIALOG (widget);
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (dialog);

  setup_search (dialog);
  setup_save_entry (dialog);
  ensure_default_response (dialog);

  sit_file_chooser_widget_initial_focus (SIT_FILE_CHOOSER_WIDGET (priv->widget));

  SIT_WIDGET_CLASS (sit_file_chooser_dialog_parent_class)->map (widget);
}

static void
save_dialog_geometry (SitFileChooserDialog *dialog)
{
  SitWindow *window;
  GSettings *settings;
  int old_width, old_height;
  int width, height;

  settings = _sit_file_chooser_get_settings_for_widget (SIT_WIDGET (dialog));

  window = SIT_WINDOW (dialog);

  sit_window_get_default_size (window, &width, &height);

  g_settings_get (settings, SETTINGS_KEY_WINDOW_SIZE, "(ii)", &old_width, &old_height);
  if (old_width != width || old_height != height)
    g_settings_set (settings, SETTINGS_KEY_WINDOW_SIZE, "(ii)", width, height);

  g_settings_apply (settings);
}

static void
sit_file_chooser_dialog_unmap (SitWidget *widget)
{
  SitFileChooserDialog *dialog = SIT_FILE_CHOOSER_DIALOG (widget);

  save_dialog_geometry (dialog);

  SIT_WIDGET_CLASS (sit_file_chooser_dialog_parent_class)->unmap (widget);
}

static void
sit_file_chooser_dialog_size_allocate (SitWidget *widget,
                                       int        width,
                                       int        height,
                                       int        baseline)
{
  SIT_WIDGET_CLASS (sit_file_chooser_dialog_parent_class)->size_allocate (widget,
                                                                          width,
                                                                          height,
                                                                          baseline);
  if (sit_widget_is_drawable (widget))
    save_dialog_geometry (SIT_FILE_CHOOSER_DIALOG (widget));
}

/* We do a signal connection here rather than overriding the method in
 * class_init because SitDialog::response is a RUN_LAST signal.  We want *our*
 * handler to be run *first*, regardless of whether the user installs response
 * handlers of his own.
 */
static void
response_cb (SitDialog *dialog,
             int        response_id)
{
  SitFileChooserDialogPrivate *priv = sit_file_chooser_dialog_get_instance_private (SIT_FILE_CHOOSER_DIALOG (dialog));

  /* Act only on response IDs we recognize */
  if (is_accept_response_id (response_id) &&
      !priv->response_requested &&
      !sit_file_chooser_widget_should_respond (SIT_FILE_CHOOSER_WIDGET (priv->widget)))
    {
      g_signal_stop_emission_by_name (dialog, "response");
    }

  priv->response_requested = FALSE;
}

static SitWidget *
sit_file_chooser_dialog_new_valist (const char           *title,
                                    SitWindow            *parent,
                                    SitFileChooserAction  action,
                                    const char           *first_button_text,
                                    va_list               varargs)
{
  SitWidget *result;
  const char *button_text = first_button_text;
  int response_id;

  result = g_object_new (SIT_TYPE_FILE_CHOOSER_DIALOG,
                         "title", title,
                         "action", action,
                         NULL);

  if (parent)
    sit_window_set_transient_for (SIT_WINDOW (result), parent);

  while (button_text)
    {
      response_id = va_arg (varargs, int);
      sit_dialog_add_button (SIT_DIALOG (result), button_text, response_id);
      button_text = va_arg (varargs, const char *);
    }

  return result;
}

/**
 * sit_file_chooser_dialog_new:
 * @title: (nullable): Title of the dialog
 * @parent: (nullable): Transient parent of the dialog
 * @action: Open or save mode for the dialog
 * @first_button_text: (nullable): text to go in the first button
 * @...: response ID for the first button, then additional (button, id) pairs, ending with %NULL
 *
 * Creates a new `SitFileChooserDialog`.
 *
 * This function is analogous to [ctor@Sit.Dialog.new_with_buttons].
 *
 * Returns: a new `SitFileChooserDialog`
 *
 * Deprecated: 4.10: Use [class@Sit.FileDialog] instead
 */
SitWidget *
sit_file_chooser_dialog_new (const char           *title,
                             SitWindow            *parent,
                             SitFileChooserAction  action,
                             const char           *first_button_text,
                             ...)
{
  SitWidget *result;
  va_list varargs;

  va_start (varargs, first_button_text);
  result = sit_file_chooser_dialog_new_valist (title, parent, action,
                                               first_button_text,
                                               varargs);
  va_end (varargs);

  return result;
}
