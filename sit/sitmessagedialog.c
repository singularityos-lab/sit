/* -*- Mode: C; tab-width: 8; indent-tabs-mode: t; c-basic-offset: 2 -*- */
/* GTK - The GIMP Toolkit
 * Copyright (C) 2000 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2003.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "deprecated/sitmessagedialog.h"

#include "sitbox.h"
#include "sitbuildable.h"
#include "deprecated/sitdialogprivate.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"

#include <string.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitMessageDialog:
 *
 * `SitMessageDialog` presents a dialog with some message text.
 *
 * <picture>
 *   <source srcset="messagedialog-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitMessageDialog" src="messagedialog.png">
 * </picture>
 *
 * It’s simply a convenience widget; you could construct the equivalent of
 * `SitMessageDialog` from `SitDialog` without too much effort, but
 * `SitMessageDialog` saves typing.
 *
 * The easiest way to do a modal message dialog is to use the %SIT_DIALOG_MODAL
 * flag, which will call [method@Sit.Window.set_modal] internally. The dialog will
 * prevent interaction with the parent window until it's hidden or destroyed.
 * You can use the [signal@Sit.Dialog::response] signal to know when the user
 * dismissed the dialog.
 *
 * An example for using a modal dialog:
 * ```c
 * SitDialogFlags flags = SIT_DIALOG_DESTROY_WITH_PARENT | SIT_DIALOG_MODAL;
 * dialog = sit_message_dialog_new (parent_window,
 *                                  flags,
 *                                  SIT_MESSAGE_ERROR,
 *                                  SIT_BUTTONS_CLOSE,
 *                                  "Error reading “%s”: %s",
 *                                  filename,
 *                                  g_strerror (errno));
 * // Destroy the dialog when the user responds to it
 * // (e.g. clicks a button)
 *
 * g_signal_connect (dialog, "response",
 *                   G_CALLBACK (sit_window_destroy),
 *                   NULL);
 * ```
 *
 * You might do a non-modal `SitMessageDialog` simply by omitting the
 * %SIT_DIALOG_MODAL flag:
 *
 * ```c
 * SitDialogFlags flags = SIT_DIALOG_DESTROY_WITH_PARENT;
 * dialog = sit_message_dialog_new (parent_window,
 *                                  flags,
 *                                  SIT_MESSAGE_ERROR,
 *                                  SIT_BUTTONS_CLOSE,
 *                                  "Error reading “%s”: %s",
 *                                  filename,
 *                                  g_strerror (errno));
 *
 * // Destroy the dialog when the user responds to it
 * // (e.g. clicks a button)
 * g_signal_connect (dialog, "response",
 *                   G_CALLBACK (sit_window_destroy),
 *                   NULL);
 * ```
 *
 * # SitMessageDialog as SitBuildable
 *
 * The `SitMessageDialog` implementation of the `SitBuildable` interface exposes
 * the message area as an internal child with the name “message_area”.
 *
 * Deprecated: 4.10: Use [class@Sit.AlertDialog] instead
 */

typedef struct
{
  SitWidget     *label;
  SitWidget     *message_area; /* vbox for the primary and secondary labels, and any extra content from the caller */
  SitWidget     *secondary_label;

  guint          has_primary_markup : 1;
  guint          has_secondary_text : 1;
  guint          message_type       : 3;
} SitMessageDialogPrivate;

struct _SitMessageDialogClass
{
  SitDialogClass parent_class;
};

enum {
  PROP_0,
  PROP_MESSAGE_TYPE,
  PROP_BUTTONS,
  PROP_TEXT,
  PROP_USE_MARKUP,
  PROP_SECONDARY_TEXT,
  PROP_SECONDARY_USE_MARKUP,
  PROP_IMAGE,
  PROP_MESSAGE_AREA
};

G_DEFINE_TYPE_WITH_PRIVATE (SitMessageDialog, sit_message_dialog, SIT_TYPE_DIALOG)

static void
setup_type (SitMessageDialog *dialog,
            SitMessageType    type)
{
  SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private (dialog);

  if (priv->message_type == type)
    return;

  priv->message_type = type;

  g_object_notify (G_OBJECT (dialog), "message-type");
}

static void
sit_message_dialog_add_buttons (SitMessageDialog *message_dialog,
                                SitButtonsType    buttons)
{
  SitDialog* dialog = SIT_DIALOG (message_dialog);

  switch (buttons)
    {
    case SIT_BUTTONS_NONE:
      /* nothing */
      break;

    case SIT_BUTTONS_OK:
      sit_dialog_add_button (dialog, _("_OK"), SIT_RESPONSE_OK);
      break;

    case SIT_BUTTONS_CLOSE:
      sit_dialog_add_button (dialog, _("_Close"), SIT_RESPONSE_CLOSE);
      break;

    case SIT_BUTTONS_CANCEL:
      sit_dialog_add_button (dialog, _("_Cancel"), SIT_RESPONSE_CANCEL);
      break;

    case SIT_BUTTONS_YES_NO:
      sit_dialog_add_button (dialog, _("_No"), SIT_RESPONSE_NO);
      sit_dialog_add_button (dialog, _("_Yes"), SIT_RESPONSE_YES);
      break;

    case SIT_BUTTONS_OK_CANCEL:
      sit_dialog_add_button (dialog, _("_Cancel"), SIT_RESPONSE_CANCEL);
      sit_dialog_add_button (dialog, _("_OK"), SIT_RESPONSE_OK);
      break;

    default:
      g_warning ("Unknown SitButtonsType");
      break;
    }

  g_object_notify (G_OBJECT (message_dialog), "buttons");
}

static void
sit_message_dialog_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitMessageDialog *dialog = SIT_MESSAGE_DIALOG (object);
  SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private (dialog);

  switch (prop_id)
    {
    case PROP_MESSAGE_TYPE:
      setup_type (dialog, g_value_get_enum (value));
      break;
    case PROP_BUTTONS:
      sit_message_dialog_add_buttons (dialog, g_value_get_enum (value));
      break;
    case PROP_TEXT:
      if (priv->has_primary_markup)
        sit_label_set_markup (SIT_LABEL (priv->label), g_value_get_string (value));
      else
        sit_label_set_text (SIT_LABEL (priv->label), g_value_get_string (value));
      break;
    case PROP_USE_MARKUP:
      if (priv->has_primary_markup != g_value_get_boolean (value))
        {
          priv->has_primary_markup = g_value_get_boolean (value);
          sit_label_set_use_markup (SIT_LABEL (priv->label), priv->has_primary_markup);
          g_object_notify_by_pspec (object, pspec);
        }
      break;
    case PROP_SECONDARY_TEXT:
      {
        const char *txt = g_value_get_string (value);

        if (sit_label_get_use_markup (SIT_LABEL (priv->secondary_label)))
          sit_label_set_markup (SIT_LABEL (priv->secondary_label), txt);
        else
          sit_label_set_text (SIT_LABEL (priv->secondary_label), txt);

        if (txt)
          {
            priv->has_secondary_text = TRUE;
            sit_widget_add_css_class (priv->label, "title");
          }
        else
          {
            priv->has_secondary_text = FALSE;
            sit_widget_remove_css_class (priv->label, "title");
          }

        sit_widget_set_visible (priv->secondary_label, priv->has_secondary_text);
      }
      break;
    case PROP_SECONDARY_USE_MARKUP:
      if (sit_label_get_use_markup (SIT_LABEL (priv->secondary_label)) != g_value_get_boolean (value))
        {
          sit_label_set_use_markup (SIT_LABEL (priv->secondary_label), g_value_get_boolean (value));
          g_object_notify_by_pspec (object, pspec);
        }
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_message_dialog_get_property (GObject     *object,
                                 guint        prop_id,
                                 GValue      *value,
                                 GParamSpec  *pspec)
{
  SitMessageDialog *dialog = SIT_MESSAGE_DIALOG (object);
  SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private (dialog);

  switch (prop_id)
    {
    case PROP_MESSAGE_TYPE:
      g_value_set_enum (value, (SitMessageType) priv->message_type);
      break;
    case PROP_TEXT:
      g_value_set_string (value, sit_label_get_label (SIT_LABEL (priv->label)));
      break;
    case PROP_USE_MARKUP:
      g_value_set_boolean (value, priv->has_primary_markup);
      break;
    case PROP_SECONDARY_TEXT:
      if (priv->has_secondary_text)
      g_value_set_string (value,
                          sit_label_get_label (SIT_LABEL (priv->secondary_label)));
      else
        g_value_set_string (value, NULL);
      break;
    case PROP_SECONDARY_USE_MARKUP:
      if (priv->has_secondary_text)
        g_value_set_boolean (value,
                             sit_label_get_use_markup (SIT_LABEL (priv->secondary_label)));
      else
        g_value_set_boolean (value, FALSE);
      break;
    case PROP_MESSAGE_AREA:
      g_value_set_object (value, priv->message_area);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
update_title (GObject    *dialog,
              GParamSpec *pspec,
              SitWidget  *label)
{
  const char *title;

  title = sit_window_get_title (SIT_WINDOW (dialog));
  sit_label_set_label (SIT_LABEL (label), title);
  sit_widget_set_visible (label, title && title[0]);
}

static void
sit_message_dialog_constructed (GObject *object)
{
  SitMessageDialog *dialog = SIT_MESSAGE_DIALOG (object);
  gboolean use_header;

  G_OBJECT_CLASS (sit_message_dialog_parent_class)->constructed (object);

  g_object_get (sit_widget_get_settings (SIT_WIDGET (dialog)),
                "gtk-dialogs-use-header", &use_header,
                NULL);

  if (use_header)
    {
      SitWidget *box;
      SitWidget *label;

      box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_widget_set_size_request (box, -1, 16);
      label = sit_label_new ("");
      sit_widget_set_visible (label, FALSE);
      sit_widget_set_margin_top (label, 6);
      sit_widget_set_margin_bottom (label, 6);
      sit_widget_set_halign (label, SIT_ALIGN_CENTER);
      sit_widget_set_hexpand (label, TRUE);
      sit_widget_add_css_class (label, "title");
      sit_box_append (SIT_BOX (box), label);
      g_signal_connect_object (dialog, "notify::title", G_CALLBACK (update_title), label, 0);

      sit_window_set_titlebar (SIT_WINDOW (dialog), box);
    }
}

static void
sit_message_dialog_class_init (SitMessageDialogClass *class)
{
  SitWidgetClass *widget_class;
  GObjectClass *gobject_class;

  widget_class = SIT_WIDGET_CLASS (class);
  gobject_class = G_OBJECT_CLASS (class);

  gobject_class->constructed = sit_message_dialog_constructed;
  gobject_class->set_property = sit_message_dialog_set_property;
  gobject_class->get_property = sit_message_dialog_get_property;

  /**
   * SitMessageDialog:message-type:
   *
   * The type of the message.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_MESSAGE_TYPE,
                                   g_param_spec_enum ("message-type", NULL, NULL,
                                                      SIT_TYPE_MESSAGE_TYPE,
                                                      SIT_MESSAGE_INFO,
                                                      SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY));
  /**
   * SitMessageDialog:buttons:
   *
   * Set of buttons to display on the dialog.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_BUTTONS,
                                   g_param_spec_enum ("buttons", NULL, NULL,
                                                      SIT_TYPE_BUTTONS_TYPE,
                                                      SIT_BUTTONS_NONE,
                                                      SIT_PARAM_WRITABLE|G_PARAM_CONSTRUCT_ONLY));
  /**
   * SitMessageDialog:text:
   *
   * The primary text of the message dialog.
   *
   * If the dialog has a secondary text, this will appear as the title.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_TEXT,
                                   g_param_spec_string ("text", NULL, NULL,
                                                        "",
                                                        SIT_PARAM_READWRITE));
  /**
   * SitMessageDialog:use-markup:
   *
   * %TRUE if the primary text of the dialog includes Pango markup.
   *
   * See [func@Pango.parse_markup].
   */
  g_object_class_install_property (gobject_class,
                                   PROP_USE_MARKUP,
                                   g_param_spec_boolean ("use-markup", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));
  /**
   * SitMessageDialog:secondary-text:
   *
   * The secondary text of the message dialog.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_SECONDARY_TEXT,
                                   g_param_spec_string ("secondary-text", NULL, NULL,
                                                        NULL,
                                                        SIT_PARAM_READWRITE));
  /**
   * SitMessageDialog:secondary-use-markup:
   *
   * %TRUE if the secondary text of the dialog includes Pango markup.
   *
   * See [func@Pango.parse_markup].
   */
  g_object_class_install_property (gobject_class,
                                   PROP_SECONDARY_USE_MARKUP,
                                   g_param_spec_boolean ("secondary-use-markup", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));
  /**
   * SitMessageDialog:message-area:
   *
   * The `SitBox` that corresponds to the message area of this dialog.
   *
   * See [method@Sit.MessageDialog.get_message_area] for a detailed
   * description of this area.
   */
  g_object_class_install_property (gobject_class,
                                   PROP_MESSAGE_AREA,
                                   g_param_spec_object ("message-area", NULL, NULL,
                                                        SIT_TYPE_WIDGET,
                                                        SIT_PARAM_READABLE));

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/ui/sitmessagedialog.ui");
  sit_widget_class_bind_template_child_private (widget_class, SitMessageDialog, label);
  sit_widget_class_bind_template_child_private (widget_class, SitMessageDialog, secondary_label);
  sit_widget_class_bind_template_child_internal_private (widget_class, SitMessageDialog, message_area);
}

static void
sit_message_dialog_init (SitMessageDialog *dialog)
{
  SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private (dialog);
  SitWidget *action_area;
  SitSettings *settings;
  gboolean use_caret;

  priv->has_primary_markup = FALSE;
  priv->has_secondary_text = FALSE;
  priv->message_type = SIT_MESSAGE_OTHER;

  sit_widget_add_css_class (SIT_WIDGET (dialog), "message");

  sit_widget_init_template (SIT_WIDGET (dialog));
  action_area = sit_dialog_get_action_area (SIT_DIALOG (dialog));
  sit_widget_set_halign (action_area, SIT_ALIGN_FILL);
  sit_box_set_homogeneous (SIT_BOX (action_area), TRUE);

  settings = sit_widget_get_settings (SIT_WIDGET (dialog));
  g_object_get (settings, "gtk-keynav-use-caret", &use_caret, NULL);
  sit_label_set_selectable (SIT_LABEL (priv->label), use_caret);
  sit_label_set_selectable (SIT_LABEL (priv->secondary_label), use_caret);
}

/**
 * sit_message_dialog_new:
 * @parent: (nullable): transient parent
 * @flags: flags
 * @type: type of message
 * @buttons: set of buttons to use
 * @message_format: (nullable): printf()-style format string
 * @...: arguments for @message_format
 *
 * Creates a new message dialog.
 *
 * This is a simple dialog with some text the user may want to see.
 * When the user clicks a button a “response” signal is emitted with
 * response IDs from [enum@Sit.ResponseType]. See [class@Sit.Dialog]
 * for more details.
 *
 * Returns: (transfer none): a new `SitMessageDialog`
 *
 * Deprecated: 4.10: Use [class@Sit.AlertDialog] instead
 */
SitWidget*
sit_message_dialog_new (SitWindow     *parent,
                        SitDialogFlags flags,
                        SitMessageType type,
                        SitButtonsType buttons,
                        const char    *message_format,
                        ...)
{
  SitWidget *widget;
  SitDialog *dialog;
  char * msg = NULL;
  va_list args;

  g_return_val_if_fail (parent == NULL || SIT_IS_WINDOW (parent), NULL);

  widget = g_object_new (SIT_TYPE_MESSAGE_DIALOG,
                         "use-header-bar", FALSE,
                         "message-type", type,
                         "buttons", buttons,
                         NULL);
  dialog = SIT_DIALOG (widget);

  if (message_format)
    {
      SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private ((SitMessageDialog*)dialog);
      va_start (args, message_format);
      msg = g_strdup_vprintf (message_format, args);
      va_end (args);

      sit_label_set_text (SIT_LABEL (priv->label), msg);

      g_free (msg);
    }

  if (parent != NULL)
    sit_window_set_transient_for (SIT_WINDOW (widget), SIT_WINDOW (parent));

  if (flags & SIT_DIALOG_MODAL)
    sit_window_set_modal (SIT_WINDOW (dialog), TRUE);

  if (flags & SIT_DIALOG_DESTROY_WITH_PARENT)
    sit_window_set_destroy_with_parent (SIT_WINDOW (dialog), TRUE);

  return widget;
}

/**
 * sit_message_dialog_new_with_markup:
 * @parent: (nullable): transient parent
 * @flags: flags
 * @type: type of message
 * @buttons: set of buttons to use
 * @message_format: (nullable): printf()-style format string
 * @...: arguments for @message_format
 *
 * Creates a new message dialog.
 *
 * This is a simple dialog with some text that is marked up with
 * Pango markup. When the user clicks a button a “response” signal
 * is emitted with response IDs from [enum@Sit.ResponseType]. See
 * [class@Sit.Dialog] for more details.
 *
 * Special XML characters in the printf() arguments passed to this
 * function will automatically be escaped as necessary.
 * (See g_markup_printf_escaped() for how this is implemented.)
 * Usually this is what you want, but if you have an existing
 * Pango markup string that you want to use literally as the
 * label, then you need to use [method@Sit.MessageDialog.set_markup]
 * instead, since you can’t pass the markup string either
 * as the format (it might contain “%” characters) or as a string
 * argument.
 *
 * ```c
 * SitWidget *dialog;
 * SitDialogFlags flags = SIT_DIALOG_DESTROY_WITH_PARENT;
 * dialog = sit_message_dialog_new (parent_window,
 *                                  flags,
 *                                  SIT_MESSAGE_ERROR,
 *                                  SIT_BUTTONS_CLOSE,
 *                                  NULL);
 * sit_message_dialog_set_markup (SIT_MESSAGE_DIALOG (dialog),
 *                                markup);
 * ```
 *
 * Returns: a new `SitMessageDialog`
 *
 * Deprecated: 4.10: Use [class@Sit.AlertDialog] instead
 **/
SitWidget*
sit_message_dialog_new_with_markup (SitWindow     *parent,
                                    SitDialogFlags flags,
                                    SitMessageType type,
                                    SitButtonsType buttons,
                                    const char    *message_format,
                                    ...)
{
  SitWidget *widget;
  va_list args;
  char *msg = NULL;

  g_return_val_if_fail (parent == NULL || SIT_IS_WINDOW (parent), NULL);

  widget = sit_message_dialog_new (parent, flags, type, buttons, NULL);

  if (message_format)
    {
      va_start (args, message_format);
      msg = g_markup_vprintf_escaped (message_format, args);
      va_end (args);

      sit_message_dialog_set_markup (SIT_MESSAGE_DIALOG (widget), msg);

      g_free (msg);
    }

  return widget;
}

/**
 * sit_message_dialog_set_markup:
 * @message_dialog: a `SitMessageDialog`
 * @str: string with Pango markup
 *
 * Sets the text of the message dialog.
 *
 * Deprecated: 4.10: Use [class@Sit.AlertDialog] instead
 */
void
sit_message_dialog_set_markup (SitMessageDialog *message_dialog,
                               const char       *str)
{
  SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private (message_dialog);

  g_return_if_fail (SIT_IS_MESSAGE_DIALOG (message_dialog));

  priv->has_primary_markup = TRUE;
  sit_label_set_markup (SIT_LABEL (priv->label), str);
}

/**
 * sit_message_dialog_format_secondary_text:
 * @message_dialog: a `SitMessageDialog`
 * @message_format: (nullable): printf()-style format string
 * @...: arguments for @message_format
 *
 * Sets the secondary text of the message dialog.
 *
 * Deprecated: 4.10: Use [class@Sit.AlertDialog] instead
 */
void
sit_message_dialog_format_secondary_text (SitMessageDialog *message_dialog,
                                          const char       *message_format,
                                          ...)
{
  SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private (message_dialog);
  va_list args;
  char *msg = NULL;

  g_return_if_fail (SIT_IS_MESSAGE_DIALOG (message_dialog));

  if (message_format)
    {
      priv->has_secondary_text = TRUE;
      sit_widget_add_css_class (priv->label, "title");

      va_start (args, message_format);
      msg = g_strdup_vprintf (message_format, args);
      va_end (args);

      sit_label_set_text (SIT_LABEL (priv->secondary_label), msg);

      g_free (msg);
    }
  else
    {
      priv->has_secondary_text = FALSE;
      sit_widget_remove_css_class (priv->label, "title");
    }

  sit_widget_set_visible (priv->secondary_label, priv->has_secondary_text);
}

/**
 * sit_message_dialog_format_secondary_markup:
 * @message_dialog: a `SitMessageDialog`
 * @message_format: printf()-style string with Pango markup
 * @...: arguments for @message_format
 *
 * Sets the secondary text of the message dialog.
 *
 * The @message_format is assumed to contain Pango markup.
 *
 * Due to an oversight, this function does not escape special
 * XML characters like [ctor@Sit.MessageDialog.new_with_markup]
 * does. Thus, if the arguments may contain special XML characters,
 * you should use g_markup_printf_escaped() to escape it.
 *
 * ```c
 * char *msg;
 *
 * msg = g_markup_printf_escaped (message_format, ...);
 * sit_message_dialog_format_secondary_markup (message_dialog,
 *                                             "%s", msg);
 * g_free (msg);
 * ```
 *
 * Deprecated: 4.10: Use [class@Sit.AlertDialog] instead
 */
void
sit_message_dialog_format_secondary_markup (SitMessageDialog *message_dialog,
                                            const char       *message_format,
                                            ...)
{
  SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private (message_dialog);
  va_list args;
  char *msg = NULL;

  g_return_if_fail (SIT_IS_MESSAGE_DIALOG (message_dialog));

  if (message_format)
    {
      priv->has_secondary_text = TRUE;
      sit_widget_add_css_class (priv->label, "title");

      va_start (args, message_format);
      msg = g_strdup_vprintf (message_format, args);
      va_end (args);

      sit_label_set_markup (SIT_LABEL (priv->secondary_label), msg);

      g_free (msg);
    }
  else
    {
      priv->has_secondary_text = FALSE;
      sit_widget_remove_css_class (priv->label, "title");
    }

  sit_widget_set_visible (priv->secondary_label, priv->has_secondary_text);
}

/**
 * sit_message_dialog_get_message_area:
 * @message_dialog: a `SitMessageDialog`
 *
 * Returns the message area of the dialog.
 *
 * This is the box where the dialog’s primary and secondary labels
 * are packed. You can add your own extra content to that box and it
 * will appear below those labels. See [method@Sit.Dialog.get_content_area]
 * for the corresponding function in the parent [class@Sit.Dialog].
 *
 * Returns: (transfer none): A `SitBox` corresponding to the
 *   “message area” in the @message_dialog
 *
 * Deprecated: 4.10: Use [class@Sit.AlertDialog] instead
 */
SitWidget *
sit_message_dialog_get_message_area (SitMessageDialog *message_dialog)
{
  SitMessageDialogPrivate *priv = sit_message_dialog_get_instance_private (message_dialog);

  g_return_val_if_fail (SIT_IS_MESSAGE_DIALOG (message_dialog), NULL);

  return priv->message_area;
}
