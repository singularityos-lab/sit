/*
 * sitappchooserdialog.c: an app-chooser dialog
 *
 * Copyright (C) 2004 Novell, Inc.
 * Copyright (C) 2007, 2010 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Dave Camp <dave@novell.com>
 *          Alexander Larsson <alexl@redhat.com>
 *          Cosimo Cecchi <ccecchi@redhat.com>
 */

/**
 * SitAppChooserDialog:
 *
 * `SitAppChooserDialog` shows a `SitAppChooserWidget` inside a `SitDialog`.
 *
 * <picture>
 *   <source srcset="appchooserdialog-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitAppChooserDialog" src="appchooserdialog.png">
 * </picture>
 *
 * Note that `SitAppChooserDialog` does not have any interesting methods
 * of its own. Instead, you should get the embedded `SitAppChooserWidget`
 * using [method@Sit.AppChooserDialog.get_widget] and call its methods if
 * the generic [iface@Sit.AppChooser] interface is not sufficient for
 * your needs.
 *
 * To set the heading that is shown above the `SitAppChooserWidget`,
 * use [method@Sit.AppChooserDialog.set_heading].
 *
 * ## CSS nodes
 *
 * `SitAppChooserDialog` has a single CSS node with the name `window` and style
 * class `.appchooser`.
 *
 * Deprecated: 4.10: The application selection widgets should be
 *   implemented according to the design of each platform and/or
 *   application requiring them.
 */
#include "config.h"

#include "sitappchooserdialog.h"

#include "sitappchooser.h"
#include "sitappchooserprivate.h"

#include "sitmessagedialog.h"
#include "sitsettings.h"
#include "sitlabel.h"
#include "sitbox.h"
#include "sitbutton.h"
#include "sitentry.h"
#include "sittogglebutton.h"
#include "sitheaderbar.h"
#include "sitdialogprivate.h"
#include "sitsearchbar.h"
#include "sitsizegroup.h"

#include <string.h>
#include <glib/gi18n-lib.h>
#include <gio/gio.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct _SitAppChooserDialogClass   SitAppChooserDialogClass;

struct _SitAppChooserDialog {
  SitDialog parent;

  char *content_type;
  GFile *gfile;
  char *heading;

  SitWidget *label;
  SitWidget *inner_box;

  SitWidget *open_label;

  SitWidget *search_bar;
  SitWidget *search_entry;
  SitWidget *app_chooser_widget;
  SitWidget *show_more_button;
  SitWidget *software_button;

  SitSizeGroup *buttons;

  gboolean show_more_clicked;
  gboolean dismissed;
};

struct _SitAppChooserDialogClass {
  SitDialogClass parent_class;
};

enum {
  PROP_GFILE = 1,
  PROP_CONTENT_TYPE,
  PROP_HEADING
};

static void sit_app_chooser_dialog_iface_init (SitAppChooserIface *iface);
G_DEFINE_TYPE_WITH_CODE (SitAppChooserDialog, sit_app_chooser_dialog, SIT_TYPE_DIALOG,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_APP_CHOOSER,
                                                sit_app_chooser_dialog_iface_init));


static void
add_or_find_application (SitAppChooserDialog *self)
{
  GAppInfo *app;

  app = sit_app_chooser_get_app_info (SIT_APP_CHOOSER (self));

  if (app)
    {
      /* we don't care about reporting errors here */
      if (self->content_type)
        g_app_info_set_as_last_used_for_type (app,
                                              self->content_type,
                                              NULL);
      g_object_unref (app);
    }
}

static void
sit_app_chooser_dialog_response (SitDialog *dialog,
                                 int        response_id,
                                 gpointer   user_data)
{
  SitAppChooserDialog *self = SIT_APP_CHOOSER_DIALOG (dialog);

  switch (response_id)
    {
    case SIT_RESPONSE_OK:
      add_or_find_application (self);
      break;
    case SIT_RESPONSE_CANCEL:
    case SIT_RESPONSE_DELETE_EVENT:
      self->dismissed = TRUE;
      break;
    default:
      break;
    }
}

static void
widget_application_selected_cb (SitAppChooserWidget *widget,
                                GAppInfo            *app_info,
                                gpointer             user_data)
{
  sit_dialog_set_response_sensitive (SIT_DIALOG (user_data), SIT_RESPONSE_OK, TRUE);
}

static void
widget_application_activated_cb (SitAppChooserWidget *widget,
                                 GAppInfo            *app_info,
                                 gpointer             user_data)
{
  sit_dialog_response (SIT_DIALOG (user_data), SIT_RESPONSE_OK);
}

static char *
get_extension (const char *basename)
{
  const char *p;

  p = strrchr (basename, '.');

  if (p && *(p + 1) != '\0')
    return g_strdup (p + 1);

  return NULL;
}

static void
set_dialog_properties (SitAppChooserDialog *self)
{
  char *name;
  char *extension;
  char *description;
  char *string;
  gboolean unknown;
  char *title;
  char *subtitle;
  gboolean use_header;
  SitWidget *header;

  name = NULL;
  extension = NULL;
  description = NULL;
  unknown = TRUE;

  if (self->gfile != NULL)
    {
      name = g_file_get_basename (self->gfile);
      extension = get_extension (name);
    }

  if (self->content_type)
    {
      description = g_content_type_get_description (self->content_type);
      unknown = g_content_type_is_unknown (self->content_type);
    }

  title = g_strdup (_("Select Application"));
  subtitle = NULL;
  string = NULL;

  if (name != NULL)
    {
      /* Translators: %s is a filename */
      subtitle = g_strdup_printf (_("Opening “%s”."), name);
      string = g_strdup_printf (_("No applications found for “%s”"), name);
    }
  else if (self->content_type)
    {
      /* Translators: %s is a file type description */
      subtitle = g_strdup_printf (_("Opening “%s” files."),
                                  unknown ? self->content_type : description);
      string = g_strdup_printf (_("No applications found for “%s” files"),
                                unknown ? self->content_type : description);
    }

  g_object_get (self, "use-header-bar", &use_header, NULL);
  if (use_header)
    {
      SitWidget *box, *label;

      header = sit_dialog_get_header_bar (SIT_DIALOG (self));

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_widget_set_valign (box, SIT_ALIGN_CENTER);

      label = sit_label_new (title);
      sit_widget_set_halign (label, SIT_ALIGN_CENTER);
      sit_label_set_single_line_mode (SIT_LABEL (label), TRUE);
      sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
      sit_label_set_width_chars (SIT_LABEL (label), 5);
      sit_widget_add_css_class (label, "title");
      sit_widget_set_parent (label, box);

      if (subtitle)
        {
          label = sit_label_new (subtitle);
          sit_widget_set_halign (label, SIT_ALIGN_CENTER);
          sit_label_set_single_line_mode (SIT_LABEL (label), TRUE);
          sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
          sit_widget_add_css_class (label, "subtitle");
          sit_widget_set_parent (label, box);
        }

      sit_header_bar_set_title_widget (SIT_HEADER_BAR (header), box);
    }
  else
    {
      sit_window_set_title (SIT_WINDOW (self), _("Select Application"));
    }

  if (self->heading != NULL)
    {
      sit_label_set_markup (SIT_LABEL (self->label), self->heading);
      sit_widget_show (self->label);
    }
  else
    {
      sit_widget_hide (self->label);
    }

  sit_app_chooser_widget_set_default_text (SIT_APP_CHOOSER_WIDGET (self->app_chooser_widget),
                                           string);

  g_free (title);
  g_free (subtitle);
  g_free (name);
  g_free (extension);
  g_free (description);
  g_free (string);
}

static void
show_more_button_clicked_cb (SitButton *button,
                             gpointer   user_data)
{
  SitAppChooserDialog *self = user_data;

  g_object_set (self->app_chooser_widget,
                "show-recommended", TRUE,
                "show-fallback", TRUE,
                "show-other", TRUE,
                NULL);

  sit_widget_hide (self->show_more_button);
  self->show_more_clicked = TRUE;
}

static void
widget_notify_for_button_cb (GObject    *source,
                             GParamSpec *pspec,
                             gpointer    user_data)
{
  SitAppChooserDialog *self = user_data;
  SitAppChooserWidget *widget = SIT_APP_CHOOSER_WIDGET (source);
  gboolean should_hide;

  should_hide = sit_app_chooser_widget_get_show_other (widget) ||
    self->show_more_clicked;

  if (should_hide)
    sit_widget_hide (self->show_more_button);
}

static void
construct_appchooser_widget (SitAppChooserDialog *self)
{
  GAppInfo *info;

  /* Need to build the appchooser widget after, because of the content-type construct-only property */
  self->app_chooser_widget = sit_app_chooser_widget_new (self->content_type);
  sit_widget_set_vexpand (self->app_chooser_widget, TRUE);
  sit_box_append (SIT_BOX (self->inner_box), self->app_chooser_widget);

  g_signal_connect (self->app_chooser_widget, "application-selected",
                    G_CALLBACK (widget_application_selected_cb), self);
  g_signal_connect (self->app_chooser_widget, "application-activated",
                    G_CALLBACK (widget_application_activated_cb), self);
  g_signal_connect (self->app_chooser_widget, "notify::show-other",
                    G_CALLBACK (widget_notify_for_button_cb), self);

  /* Add the custom button to the new appchooser */
  sit_box_append (SIT_BOX (self->inner_box),
                     self->show_more_button);

  sit_box_append (SIT_BOX (self->inner_box),
                     self->software_button);

  info = sit_app_chooser_get_app_info (SIT_APP_CHOOSER (self->app_chooser_widget));
  sit_dialog_set_response_sensitive (SIT_DIALOG (self), SIT_RESPONSE_OK, info != NULL);
  if (info)
    g_object_unref (info);

  _sit_app_chooser_widget_set_search_entry (SIT_APP_CHOOSER_WIDGET (self->app_chooser_widget),
                                            SIT_EDITABLE (self->search_entry));

  sit_search_bar_set_key_capture_widget (SIT_SEARCH_BAR (self->search_bar),
                                         SIT_WIDGET (self));
}

static void
set_gfile_and_content_type (SitAppChooserDialog *self,
                            GFile               *file)
{
  GFileInfo *info;

  if (file == NULL)
    return;

  self->gfile = g_object_ref (file);

  info = g_file_query_info (self->gfile,
                            G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE,
                            0, NULL, NULL);
  self->content_type = g_strdup (g_file_info_get_content_type (info));

  g_object_unref (info);
}

static GAppInfo *
sit_app_chooser_dialog_get_app_info (SitAppChooser *object)
{
  SitAppChooserDialog *self = SIT_APP_CHOOSER_DIALOG (object);

  return sit_app_chooser_get_app_info (SIT_APP_CHOOSER (self->app_chooser_widget));
}

static void
sit_app_chooser_dialog_refresh (SitAppChooser *object)
{
  SitAppChooserDialog *self = SIT_APP_CHOOSER_DIALOG (object);

  sit_app_chooser_refresh (SIT_APP_CHOOSER (self->app_chooser_widget));
}

static void
show_error_dialog (const char *primary,
                   const char *secondary,
                   SitWindow   *parent)
{
  SitWidget *message_dialog;

  message_dialog = sit_message_dialog_new (parent, 0,
                                           SIT_MESSAGE_ERROR,
                                           SIT_BUTTONS_OK,
                                           NULL);
  g_object_set (message_dialog,
                "text", primary,
                "secondary-text", secondary,
                NULL);
  sit_dialog_set_default_response (SIT_DIALOG (message_dialog), SIT_RESPONSE_OK);

  sit_widget_show (message_dialog);

  g_signal_connect (message_dialog, "response",
                    G_CALLBACK (sit_window_destroy), NULL);
}

static void
software_button_clicked_cb (SitButton           *button,
                            SitAppChooserDialog *self)
{
  GSubprocess *process;
  GError *error = NULL;
  char *option;

  if (self->content_type)
    option = g_strconcat ("--search=", self->content_type, NULL);
  else
    option = g_strdup ("--mode=overview");

  process = g_subprocess_new (0, &error, "gnome-software", option, NULL);
  if (!process)
    {
      show_error_dialog (_("Failed to start GNOME Software"),
                         error->message, SIT_WINDOW (self));
      g_error_free (error);
    }
  else
    g_object_unref (process);

  g_free (option);
}

static void
ensure_software_button (SitAppChooserDialog *self)
{
  char *path;

  path = g_find_program_in_path ("gnome-software");
  if (path != NULL)
    sit_widget_show (self->software_button);
  else
    sit_widget_hide (self->software_button);

  g_free (path);
}

static void
setup_search (SitAppChooserDialog *self)
{
  gboolean use_header;

  g_object_get (self, "use-header-bar", &use_header, NULL);
  if (use_header)
    {
      SitWidget *button;
      SitWidget *image;
      SitWidget *header;

      button = sit_toggle_button_new ();
      sit_widget_set_tooltip_text (button, _("Search"));
      sit_widget_set_valign (button, SIT_ALIGN_CENTER);
      image = sit_image_new_from_icon_name ("edit-find-symbolic");
      sit_button_set_child (SIT_BUTTON (button), image);
      sit_widget_add_css_class (button, "image-button");
      sit_widget_remove_css_class (button, "text-button");

      header = sit_dialog_get_header_bar (SIT_DIALOG (self));
      sit_header_bar_pack_end (SIT_HEADER_BAR (header), button);
      sit_size_group_add_widget (self->buttons, button);

      g_object_bind_property (button, "active",
                              self->search_bar, "search-mode-enabled",
                              G_BINDING_BIDIRECTIONAL);
      g_object_bind_property (self->search_entry, "sensitive",
                              button, "sensitive",
                              G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);
    }
}

static void
sit_app_chooser_dialog_constructed (GObject *object)
{
  SitAppChooserDialog *self = SIT_APP_CHOOSER_DIALOG (object);

  if (G_OBJECT_CLASS (sit_app_chooser_dialog_parent_class)->constructed != NULL)
    G_OBJECT_CLASS (sit_app_chooser_dialog_parent_class)->constructed (object);

  construct_appchooser_widget (self);
  set_dialog_properties (self);
  ensure_software_button (self);
  setup_search (self);
}

static void
sit_app_chooser_dialog_dispose (GObject *object)
{
  SitAppChooserDialog *self = SIT_APP_CHOOSER_DIALOG (object);

  g_clear_object (&self->gfile);

  self->dismissed = TRUE;

  G_OBJECT_CLASS (sit_app_chooser_dialog_parent_class)->dispose (object);
}

static void
sit_app_chooser_dialog_finalize (GObject *object)
{
  SitAppChooserDialog *self = SIT_APP_CHOOSER_DIALOG (object);

  g_free (self->content_type);
  g_free (self->heading);

  G_OBJECT_CLASS (sit_app_chooser_dialog_parent_class)->finalize (object);
}

static void
sit_app_chooser_dialog_set_property (GObject      *object,
                                     guint         property_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  SitAppChooserDialog *self = SIT_APP_CHOOSER_DIALOG (object);

  switch (property_id)
    {
    case PROP_GFILE:
      set_gfile_and_content_type (self, g_value_get_object (value));
      break;
    case PROP_CONTENT_TYPE:
      /* don't try to override a value previously set with the GFile */
      if (self->content_type == NULL)
        self->content_type = g_value_dup_string (value);
      break;
    case PROP_HEADING:
      sit_app_chooser_dialog_set_heading (self, g_value_get_string (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_app_chooser_dialog_get_property (GObject    *object,
                                     guint       property_id,
                                     GValue     *value,
                                     GParamSpec *pspec)
{
  SitAppChooserDialog *self = SIT_APP_CHOOSER_DIALOG (object);

  switch (property_id)
    {
    case PROP_GFILE:
      if (self->gfile != NULL)
        g_value_set_object (value, self->gfile);
      break;
    case PROP_CONTENT_TYPE:
      g_value_set_string (value, self->content_type);
      break;
    case PROP_HEADING:
      g_value_set_string (value, self->heading);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_app_chooser_dialog_iface_init (SitAppChooserIface *iface)
{
  iface->get_app_info = sit_app_chooser_dialog_get_app_info;
  iface->refresh = sit_app_chooser_dialog_refresh;
}

static void
sit_app_chooser_dialog_class_init (SitAppChooserDialogClass *klass)
{
  GObjectClass *gobject_class;
  SitWidgetClass *widget_class;
  GParamSpec *pspec;

  gobject_class = G_OBJECT_CLASS (klass);
  widget_class = SIT_WIDGET_CLASS (klass);

  gobject_class->dispose = sit_app_chooser_dialog_dispose;
  gobject_class->finalize = sit_app_chooser_dialog_finalize;
  gobject_class->set_property = sit_app_chooser_dialog_set_property;
  gobject_class->get_property = sit_app_chooser_dialog_get_property;
  gobject_class->constructed = sit_app_chooser_dialog_constructed;

  g_object_class_override_property (gobject_class, PROP_CONTENT_TYPE, "content-type");

  /**
   * SitAppChooserDialog:gfile:
   *
   * The GFile used by the `SitAppChooserDialog`.
   *
   * The dialog's `SitAppChooserWidget` content type will
   * be guessed from the file, if present.
   */
  pspec = g_param_spec_object ("gfile", NULL, NULL,
                               G_TYPE_FILE,
                               G_PARAM_CONSTRUCT_ONLY | G_PARAM_READWRITE |
                               G_PARAM_STATIC_STRINGS);
  g_object_class_install_property (gobject_class, PROP_GFILE, pspec);

  /**
   * SitAppChooserDialog:heading:
   *
   * The text to show at the top of the dialog.
   *
   * The string may contain Pango markup.
   */
  pspec = g_param_spec_string ("heading", NULL, NULL,
                               NULL,
                               G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS |
                               G_PARAM_EXPLICIT_NOTIFY);
  g_object_class_install_property (gobject_class, PROP_HEADING, pspec);

  /* Bind class to template
   */
  sit_widget_class_set_template_from_resource (widget_class,
					       "/org/gtk/libgtk/ui/sitappchooserdialog.ui");
  sit_widget_class_bind_template_child (widget_class, SitAppChooserDialog, label);
  sit_widget_class_bind_template_child (widget_class, SitAppChooserDialog, show_more_button);
  sit_widget_class_bind_template_child (widget_class, SitAppChooserDialog, software_button);
  sit_widget_class_bind_template_child (widget_class, SitAppChooserDialog, inner_box);
  sit_widget_class_bind_template_child (widget_class, SitAppChooserDialog, search_bar);
  sit_widget_class_bind_template_child (widget_class, SitAppChooserDialog, search_entry);
  sit_widget_class_bind_template_child(widget_class, SitAppChooserDialog, buttons);
  sit_widget_class_bind_template_callback (widget_class, show_more_button_clicked_cb);
  sit_widget_class_bind_template_callback (widget_class, software_button_clicked_cb);
}

static void
sit_app_chooser_dialog_init (SitAppChooserDialog *self)
{
  sit_widget_init_template (SIT_WIDGET (self));
  sit_dialog_set_use_header_bar_from_setting (SIT_DIALOG (self));

  /* we can't override the class signal handler here, as it's a RUN_LAST;
   * we want our signal handler instead to be executed before any user code.
   */
  g_signal_connect (self, "response",
                    G_CALLBACK (sit_app_chooser_dialog_response), NULL);
}

static void
set_parent_and_flags (SitWidget      *dialog,
                      SitWindow      *parent,
                      SitDialogFlags  flags)
{
  if (parent != NULL)
    sit_window_set_transient_for (SIT_WINDOW (dialog), parent);

  if (flags & SIT_DIALOG_MODAL)
    sit_window_set_modal (SIT_WINDOW (dialog), TRUE);

  if (flags & SIT_DIALOG_DESTROY_WITH_PARENT)
    sit_window_set_destroy_with_parent (SIT_WINDOW (dialog), TRUE);
}

/**
 * sit_app_chooser_dialog_new:
 * @parent: (nullable): a `SitWindow`
 * @flags: flags for this dialog
 * @file: a `GFile`
 *
 * Creates a new `SitAppChooserDialog` for the provided `GFile`.
 *
 * The dialog will show applications that can open the file.
 *
 * Returns: a newly created `SitAppChooserDialog`
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
SitWidget *
sit_app_chooser_dialog_new (SitWindow      *parent,
                            SitDialogFlags  flags,
                            GFile          *file)
{
  SitWidget *retval;

  g_return_val_if_fail (G_IS_FILE (file), NULL);

  retval = g_object_new (SIT_TYPE_APP_CHOOSER_DIALOG,
                         "gfile", file,
                         NULL);

  set_parent_and_flags (retval, parent, flags);

  return retval;
}

/**
 * sit_app_chooser_dialog_new_for_content_type:
 * @parent: (nullable): a `SitWindow`
 * @flags: flags for this dialog
 * @content_type: a content type string
 *
 * Creates a new `SitAppChooserDialog` for the provided content type.
 *
 * The dialog will show applications that can open the content type.
 *
 * Returns: a newly created `SitAppChooserDialog`
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
SitWidget *
sit_app_chooser_dialog_new_for_content_type (SitWindow      *parent,
                                             SitDialogFlags  flags,
                                             const char     *content_type)
{
  SitWidget *retval;

  g_return_val_if_fail (content_type != NULL, NULL);

  retval = g_object_new (SIT_TYPE_APP_CHOOSER_DIALOG,
                         "content-type", content_type,
                         NULL);

  set_parent_and_flags (retval, parent, flags);

  return retval;
}

/**
 * sit_app_chooser_dialog_get_widget:
 * @self: a `SitAppChooserDialog`
 *
 * Returns the `SitAppChooserWidget` of this dialog.
 *
 * Returns: (transfer none): the `SitAppChooserWidget` of @self
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
SitWidget *
sit_app_chooser_dialog_get_widget (SitAppChooserDialog *self)
{
  g_return_val_if_fail (SIT_IS_APP_CHOOSER_DIALOG (self), NULL);

  return self->app_chooser_widget;
}

/**
 * sit_app_chooser_dialog_set_heading:
 * @self: a `SitAppChooserDialog`
 * @heading: a string containing Pango markup
 *
 * Sets the text to display at the top of the dialog.
 *
 * If the heading is not set, the dialog displays a default text.
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
void
sit_app_chooser_dialog_set_heading (SitAppChooserDialog *self,
                                    const char          *heading)
{
  g_return_if_fail (SIT_IS_APP_CHOOSER_DIALOG (self));

  g_free (self->heading);
  self->heading = g_strdup (heading);

  if (self->label)
    {
      if (self->heading)
        {
          sit_label_set_markup (SIT_LABEL (self->label), self->heading);
          sit_widget_show (self->label);
        }
      else
        {
          sit_widget_hide (self->label);
        }
    }

  g_object_notify (G_OBJECT (self), "heading");
}

/**
 * sit_app_chooser_dialog_get_heading:
 * @self: a `SitAppChooserDialog`
 *
 * Returns the text to display at the top of the dialog.
 *
 * Returns: (nullable): the text to display at the top of the dialog,
 *   or %NULL, in which case a default text is displayed
 *
 * Deprecated: 4.10: This widget will be removed in GTK 5
 */
const char *
sit_app_chooser_dialog_get_heading (SitAppChooserDialog *self)
{
  g_return_val_if_fail (SIT_IS_APP_CHOOSER_DIALOG (self), NULL);

  return self->heading;
}
