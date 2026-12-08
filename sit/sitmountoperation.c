/* -*- Mode: C; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/* GTK - The GIMP Toolkit
 * Copyright (C) Christian Kellner <gicmo@gnome.org>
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include <errno.h>
#include <string.h>

#include "sitmountoperationprivate.h"
#include "sitbox.h"
#include "sitdbusgenerated.h"
#include "sitentry.h"
#include "sitbox.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitalertdialog.h"
#include "sitmountoperation.h"
#include "sitprivate.h"
#include "sitcheckbutton.h"
#include "sitgrid.h"
#include "sitwindow.h"
#include "sitscrolledwindow.h"
#include "siticontheme.h"
#include "sitmain.h"
#include "sitsettings.h"
#include "deprecated/sitdialogprivate.h"
#include "sitpopover.h"
#include "sit/render/sitrendersnapshot.h"
#include "sittextureprivate.h"
#include <glib/gprintf.h>
#include "sitlistview.h"
#include "sitsignallistitemfactory.h"
#include "sitlistitem.h"
#include "sitsingleselection.h"
#include "sitpicture.h"


/**
 * SitMountOperation:
 *
 * Asks the user for passwords and other information required to
 * mount a volume.
 *
 * `SitMountOperation` is needed when mounting volumes:
 * It is an implementation of `GMountOperation` that can be used with
 * GIO functions for mounting volumes such as
 * [method@Gio.File.mount_enclosing_volume],
 * [method@Gio.File.mount_mountable],
 * [method@Gio.Volume.mount],
 * [method@Gio.Mount.unmount_with_operation] and others.
 *
 * When necessary, `SitMountOperation` shows dialogs to let the user
 * enter passwords, ask questions or show processes blocking unmount.
 */

static void   sit_mount_operation_finalize     (GObject          *object);
static void   sit_mount_operation_set_property (GObject          *object,
                                                guint             prop_id,
                                                const GValue     *value,
                                                GParamSpec       *pspec);
static void   sit_mount_operation_get_property (GObject          *object,
                                                guint             prop_id,
                                                GValue           *value,
                                                GParamSpec       *pspec);

static void   sit_mount_operation_ask_password (GMountOperation *op,
                                                const char      *message,
                                                const char      *default_user,
                                                const char      *default_domain,
                                                GAskPasswordFlags flags);

static void   sit_mount_operation_ask_question (GMountOperation *op,
                                                const char      *message,
                                                const char      *choices[]);

static void   sit_mount_operation_show_processes (GMountOperation *op,
                                                  const char      *message,
                                                  GArray          *processes,
                                                  const char      *choices[]);

static void   sit_mount_operation_aborted      (GMountOperation *op);

struct _SitMountOperationPrivate {
  SitWindow *parent_window;
  SitDialog *dialog;
  SitDisplay *display;

  /* bus proxy */
  _SitMountOperationHandler *handler;
  GCancellable *cancellable;
  gboolean handler_showing;

  /* for the ask-password dialog */
  SitWidget *grid;
  SitWidget *username_entry;
  SitWidget *domain_entry;
  SitWidget *password_entry;
  SitWidget *pim_entry;
  SitWidget *anonymous_toggle;
  SitWidget *tcrypt_hidden_toggle;
  SitWidget *tcrypt_system_toggle;
  GList *user_widgets;

  GAskPasswordFlags ask_flags;
  GPasswordSave     password_save;
  gboolean          anonymous;

  /* for the show-processes dialog */
  SitWidget *process_list_view;
  GListStore *process_list_store;
};

enum {
  PROP_0,
  PROP_PARENT,
  PROP_IS_SHOWING,
  PROP_DISPLAY

};

G_DEFINE_TYPE_WITH_PRIVATE (SitMountOperation, sit_mount_operation, G_TYPE_MOUNT_OPERATION)

static void
sit_mount_operation_class_init (SitMountOperationClass *klass)
{
  GObjectClass         *object_class = G_OBJECT_CLASS (klass);
  GMountOperationClass *mount_op_class = G_MOUNT_OPERATION_CLASS (klass);

  object_class->finalize     = sit_mount_operation_finalize;
  object_class->get_property = sit_mount_operation_get_property;
  object_class->set_property = sit_mount_operation_set_property;

  mount_op_class->ask_password = sit_mount_operation_ask_password;
  mount_op_class->ask_question = sit_mount_operation_ask_question;
  mount_op_class->show_processes = sit_mount_operation_show_processes;
  mount_op_class->aborted = sit_mount_operation_aborted;

  /**
   * SitMountOperation:parent:
   *
   * The parent window.
   */
  g_object_class_install_property (object_class,
                                   PROP_PARENT,
                                   g_param_spec_object ("parent", NULL, NULL,
                                                        SIT_TYPE_WINDOW,
                                                        SIT_PARAM_READWRITE));

  /**
   * SitMountOperation:is-showing:
   *
   * Whether a dialog is currently shown.
   */
  g_object_class_install_property (object_class,
                                   PROP_IS_SHOWING,
                                   g_param_spec_boolean ("is-showing", NULL, NULL,
                                                         FALSE,
                                                         SIT_PARAM_READABLE));

  /**
   * SitMountOperation:display:
   *
   * The display where dialogs will be shown.
   */
  g_object_class_install_property (object_class,
                                   PROP_DISPLAY,
                                   g_param_spec_object ("display", NULL, NULL,
                                                        SIT_TYPE_DISPLAY,
                                                        SIT_PARAM_READWRITE));
}

static void
sit_mount_operation_init (SitMountOperation *operation)
{
  char *name_owner;

  operation->priv = sit_mount_operation_get_instance_private (operation);

  operation->priv->handler =
    _sit_mount_operation_handler_proxy_new_for_bus_sync (G_BUS_TYPE_SESSION,
                                                         G_DBUS_PROXY_FLAGS_DO_NOT_AUTO_START,
                                                         "org.gtk.MountOperationHandler",
                                                         "/org/gtk/MountOperationHandler",
                                                         NULL, NULL);
  if (!operation->priv->handler)
    return;

  name_owner = g_dbus_proxy_get_name_owner (G_DBUS_PROXY (operation->priv->handler));
  if (!name_owner)
    g_clear_object (&operation->priv->handler);
  g_free (name_owner);

  if (operation->priv->handler)
    g_dbus_proxy_set_default_timeout (G_DBUS_PROXY (operation->priv->handler), G_MAXINT);
}

static void
parent_destroyed (SitWidget  *parent,
                  gpointer  **pointer)
{
  *pointer = NULL;
}

static void
sit_mount_operation_finalize (GObject *object)
{
  SitMountOperation *operation = SIT_MOUNT_OPERATION (object);
  SitMountOperationPrivate *priv = operation->priv;

  if (priv->user_widgets)
    g_list_free (priv->user_widgets);

  if (priv->parent_window)
    {
      g_signal_handlers_disconnect_by_func (priv->parent_window,
                                            parent_destroyed,
                                            &priv->parent_window);
      g_object_unref (priv->parent_window);
    }

  if (priv->display)
    g_object_unref (priv->display);

  if (priv->handler)
    g_object_unref (priv->handler);

  G_OBJECT_CLASS (sit_mount_operation_parent_class)->finalize (object);
}

static void
sit_mount_operation_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  SitMountOperation *operation = SIT_MOUNT_OPERATION (object);

  switch (prop_id)
    {
    case PROP_PARENT:
      sit_mount_operation_set_parent (operation, g_value_get_object (value));
      break;

    case PROP_DISPLAY:
      sit_mount_operation_set_display (operation, g_value_get_object (value));
      break;

    case PROP_IS_SHOWING:
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_mount_operation_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  SitMountOperation *operation = SIT_MOUNT_OPERATION (object);
  SitMountOperationPrivate *priv = operation->priv;

  switch (prop_id)
    {
    case PROP_PARENT:
      g_value_set_object (value, priv->parent_window);
      break;

    case PROP_IS_SHOWING:
      g_value_set_boolean (value, priv->dialog != NULL || priv->handler_showing);
      break;

    case PROP_DISPLAY:
      g_value_set_object (value, priv->display);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_mount_operation_proxy_finish (SitMountOperation     *op,
                                  GMountOperationResult  result)
{
  _sit_mount_operation_handler_call_close (op->priv->handler, NULL, NULL, NULL);

  op->priv->handler_showing = FALSE;
  g_object_notify (G_OBJECT (op), "is-showing");

  g_mount_operation_reply (G_MOUNT_OPERATION (op), result);

  /* drop the reference acquired when calling the proxy method */
  g_object_unref (op);
}

static void
remember_button_toggled (SitCheckButton    *button,
                         SitMountOperation *operation)
{
  SitMountOperationPrivate *priv = operation->priv;

  if (sit_check_button_get_active (button))
    {
      gpointer data;

      data = g_object_get_data (G_OBJECT (button), "password-save");
      priv->password_save = GPOINTER_TO_INT (data);
    }
}

static void
pw_dialog_got_response (SitDialog         *dialog,
                        int                response_id,
                        SitMountOperation *mount_op)
{
  SitMountOperationPrivate *priv = mount_op->priv;
  GMountOperation *op = G_MOUNT_OPERATION (mount_op);

  if (response_id == SIT_RESPONSE_OK)
    {
      const char *text;

      if (priv->ask_flags & G_ASK_PASSWORD_ANONYMOUS_SUPPORTED)
        g_mount_operation_set_anonymous (op, priv->anonymous);

      if (priv->username_entry)
        {
          text = sit_editable_get_text (SIT_EDITABLE (priv->username_entry));
          g_mount_operation_set_username (op, text);
        }

      if (priv->domain_entry)
        {
          text = sit_editable_get_text (SIT_EDITABLE (priv->domain_entry));
          g_mount_operation_set_domain (op, text);
        }

      if (priv->password_entry)
        {
          text = sit_editable_get_text (SIT_EDITABLE (priv->password_entry));
          g_mount_operation_set_password (op, text);
        }

      if (priv->pim_entry)
        {
          text = sit_editable_get_text (SIT_EDITABLE (priv->pim_entry));
          if (text && strlen (text) > 0)
            {
              guint64 pim;
              char *end = NULL;

              errno = 0;
              pim = g_ascii_strtoull (text, &end, 10);
              if (errno == 0 && pim <= G_MAXUINT && end != text)
                g_mount_operation_set_pim (op, (guint) pim);
            }
        }

      if (priv->tcrypt_hidden_toggle && sit_check_button_get_active (SIT_CHECK_BUTTON (priv->tcrypt_hidden_toggle)))
        g_mount_operation_set_is_tcrypt_hidden_volume (op, TRUE);

      if (priv->tcrypt_system_toggle && sit_check_button_get_active (SIT_CHECK_BUTTON (priv->tcrypt_system_toggle)))
        g_mount_operation_set_is_tcrypt_system_volume (op, TRUE);

      if (priv->ask_flags & G_ASK_PASSWORD_SAVING_SUPPORTED)
        g_mount_operation_set_password_save (op, priv->password_save);

      g_mount_operation_reply (op, G_MOUNT_OPERATION_HANDLED);
    }
  else
    g_mount_operation_reply (op, G_MOUNT_OPERATION_ABORTED);

  if (priv->user_widgets)
    g_list_free (priv->user_widgets);

  priv->user_widgets = NULL;
  priv->dialog = NULL;
  g_object_notify (G_OBJECT (op), "is-showing");
  sit_window_destroy (SIT_WINDOW (dialog));
  g_object_unref (op);
}

static gboolean
entry_has_input (SitWidget *entry_widget)
{
  const char *text;

  if (entry_widget == NULL)
    return TRUE;

  text = sit_editable_get_text (SIT_EDITABLE (entry_widget));

  return text != NULL && text[0] != '\0';
}

static gboolean
pim_entry_is_valid (SitWidget *entry_widget)
{
  const char *text;
  char *end = NULL;
  guint64 pim;

  if (entry_widget == NULL)
    return TRUE;

  text = sit_editable_get_text (SIT_EDITABLE (entry_widget));
  /* An empty PIM entry is OK */
  if (text == NULL || text[0] == '\0')
    return TRUE;

  errno = 0;
  pim = g_ascii_strtoull (text, &end, 10);
  if (errno || pim > G_MAXUINT || end == text)
    return FALSE;
  else
    return TRUE;
}

static gboolean
pw_dialog_input_is_valid (SitMountOperation *operation)
{
  SitMountOperationPrivate *priv = operation->priv;
  gboolean is_valid = TRUE;

  /* We don't require password to be non-empty here
   * since there are situations where it is not needed,
   * see bug 578365.
   * We may add a way for the backend to specify that it
   * definitively needs a password.
   */
  is_valid = entry_has_input (priv->username_entry) &&
             entry_has_input (priv->domain_entry) &&
             pim_entry_is_valid (priv->pim_entry);

  return is_valid;
}

static void
pw_dialog_verify_input (SitEditable       *editable,
                        SitMountOperation *operation)
{
  SitMountOperationPrivate *priv = operation->priv;
  gboolean is_valid;

  is_valid = pw_dialog_input_is_valid (operation);
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  sit_dialog_set_response_sensitive (SIT_DIALOG (priv->dialog),
                                     SIT_RESPONSE_OK,
                                     is_valid);
G_GNUC_END_IGNORE_DEPRECATIONS
}

static void
pw_dialog_anonymous_toggled (SitWidget         *widget,
                             SitMountOperation *operation)
{
  SitMountOperationPrivate *priv = operation->priv;
  gboolean is_valid;
  GList *l;

  priv->anonymous = widget == priv->anonymous_toggle;

  if (priv->anonymous)
    is_valid = TRUE;
  else
    is_valid = pw_dialog_input_is_valid (operation);

  for (l = priv->user_widgets; l != NULL; l = l->next)
    {
      sit_widget_set_sensitive (SIT_WIDGET (l->data), !priv->anonymous);
    }

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  sit_dialog_set_response_sensitive (SIT_DIALOG (priv->dialog),
                                     SIT_RESPONSE_OK,
                                     is_valid);
G_GNUC_END_IGNORE_DEPRECATIONS
}


static void
pw_dialog_cycle_focus (SitWidget         *widget,
                       SitMountOperation *operation)
{
  SitMountOperationPrivate *priv;
  SitWidget *next_widget = NULL;

  priv = operation->priv;

  if (widget == priv->username_entry)
    {
      if (priv->domain_entry != NULL)
        next_widget = priv->domain_entry;
      else if (priv->password_entry != NULL)
        next_widget = priv->password_entry;
    }
  else if (widget == priv->domain_entry && priv->password_entry)
    next_widget = priv->password_entry;

  if (next_widget)
    sit_widget_grab_focus (next_widget);
  else if (pw_dialog_input_is_valid (operation))
    sit_widget_activate_default (widget);
}

static SitWidget *
table_add_entry (SitMountOperation *operation,
                 int                row,
                 const char        *label_text,
                 const char        *value,
                 gpointer           user_data)
{
  SitWidget *entry;
  SitWidget *label;

  label = sit_label_new_with_mnemonic (label_text);
  sit_widget_set_halign (label, SIT_ALIGN_END);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);
  sit_widget_set_hexpand (label, FALSE);
  operation->priv->user_widgets = g_list_prepend (operation->priv->user_widgets, label);

  entry = sit_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);

  if (value)
    sit_editable_set_text (SIT_EDITABLE (entry), value);

  sit_grid_attach (SIT_GRID (operation->priv->grid), label, 0, row, 1, 1);
  sit_grid_attach (SIT_GRID (operation->priv->grid), entry, 1, row, 1, 1);
  sit_label_set_mnemonic_widget (SIT_LABEL (label), entry);
  operation->priv->user_widgets = g_list_prepend (operation->priv->user_widgets, entry);

  g_signal_connect (entry, "changed",
                    G_CALLBACK (pw_dialog_verify_input), user_data);

  g_signal_connect (entry, "activate",
                    G_CALLBACK (pw_dialog_cycle_focus), user_data);

  return entry;
}

static void
sit_mount_operation_ask_password_do_sit (SitMountOperation *operation,
                                         const char        *message,
                                         const char        *default_user,
                                         const char        *default_domain)
{
  SitMountOperationPrivate *priv;
  SitWidget *widget;
  SitDialog *dialog;
  SitWindow *window;
  SitWidget *hbox, *main_vbox, *icon;
  SitWidget *grid;
  SitWidget *label;
  SitWidget *content_area;
  gboolean   can_anonymous;
  guint      rows;
  char *primary;
  const char *secondary;
  gboolean use_header;

  priv = operation->priv;

  g_object_get (sit_settings_get_default (),
                "sit-dialogs-use-header", &use_header,
                NULL);
  widget = g_object_new (SIT_TYPE_DIALOG,
                         "use-header-bar", use_header,
                         NULL);
  dialog = SIT_DIALOG (widget);
  window = SIT_WINDOW (widget);

  priv->dialog = dialog;

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  content_area = sit_dialog_get_content_area (dialog);

  sit_window_set_resizable (window, FALSE);
  sit_window_set_title (window, "");
  sit_window_set_icon_name (window, "dialog-password");

  sit_dialog_add_buttons (dialog,
                          _("_Cancel"), SIT_RESPONSE_CANCEL,
                          _("Co_nnect"), SIT_RESPONSE_OK,
                          NULL);
  sit_dialog_set_default_response (dialog, SIT_RESPONSE_OK);
G_GNUC_END_IGNORE_DEPRECATIONS


  /* Build contents */
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
  g_object_set (hbox,
                "margin-start", 12,
                "margin-end", 12,
                "margin-top", 12,
                "margin-bottom", 12,
                NULL);
  sit_box_append (SIT_BOX (content_area), hbox);

  icon = sit_image_new_from_icon_name ("dialog-password");
  sit_image_set_icon_size (SIT_IMAGE (icon), SIT_ICON_SIZE_LARGE);

  sit_widget_set_halign (icon, SIT_ALIGN_CENTER);
  sit_widget_set_valign (icon, SIT_ALIGN_START);
  sit_box_append (SIT_BOX (hbox), icon);

  main_vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 18);
  sit_box_append (SIT_BOX (hbox), main_vbox);

  secondary = strstr (message, "\n");
  if (secondary)
    {
      primary = g_strndup (message, secondary - message);
      secondary++;
    }
  else
    primary = NULL;

  label = sit_label_new (primary != NULL ? primary : message);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_box_append (SIT_BOX (main_vbox), SIT_WIDGET (label));
  g_free (primary);
  sit_widget_add_css_class (label, "title-3");

  if (secondary != NULL)
    {
      label = sit_label_new (secondary);
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_box_append (SIT_BOX (main_vbox), SIT_WIDGET (label));
    }

  grid = sit_grid_new ();
  operation->priv->grid = grid;
  sit_grid_set_row_spacing (SIT_GRID (grid), 12);
  sit_grid_set_column_spacing (SIT_GRID (grid), 12);
  sit_widget_set_margin_bottom (grid, 12);
  sit_box_append (SIT_BOX (main_vbox), grid);

  can_anonymous = priv->ask_flags & G_ASK_PASSWORD_ANONYMOUS_SUPPORTED;

  rows = 0;

  priv->anonymous_toggle = NULL;
  if (can_anonymous)
    {
      SitWidget *anon_box;
      SitWidget *choice;

      label = sit_label_new (_("Connect As"));
      sit_widget_set_halign (label, SIT_ALIGN_END);
      sit_widget_set_valign (label, SIT_ALIGN_START);
      sit_widget_set_hexpand (label, FALSE);
      sit_grid_attach (SIT_GRID (grid), label, 0, rows, 1, 1);

      anon_box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_grid_attach (SIT_GRID (grid), anon_box, 1, rows++, 1, 1);

      choice = sit_check_button_new_with_mnemonic (_("_Anonymous"));
      sit_check_button_set_active (SIT_CHECK_BUTTON (choice), TRUE);
      sit_box_append (SIT_BOX (anon_box), choice);
      g_signal_connect (choice, "toggled",
                        G_CALLBACK (pw_dialog_anonymous_toggled), operation);
      priv->anonymous_toggle = choice;

      choice = sit_check_button_new_with_mnemonic (_("Registered U_ser"));
      sit_check_button_set_group (SIT_CHECK_BUTTON (choice), SIT_CHECK_BUTTON (priv->anonymous_toggle));
      sit_box_append (SIT_BOX (anon_box), choice);
      g_signal_connect (choice, "toggled",
                        G_CALLBACK (pw_dialog_anonymous_toggled), operation);
    }

  priv->username_entry = NULL;

  if (priv->ask_flags & G_ASK_PASSWORD_NEED_USERNAME)
    priv->username_entry = table_add_entry (operation, rows++, _("_Username"),
                                            default_user, operation);

  priv->domain_entry = NULL;
  if (priv->ask_flags & G_ASK_PASSWORD_NEED_DOMAIN)
    priv->domain_entry = table_add_entry (operation, rows++, _("_Domain"),
                                          default_domain, operation);

  priv->pim_entry = NULL;
  if (priv->ask_flags & G_ASK_PASSWORD_TCRYPT)
    {
      SitWidget *volume_type_label;
      SitWidget *volume_type_box;

      volume_type_label = sit_label_new (_("Volume type"));
      sit_widget_set_halign (volume_type_label, SIT_ALIGN_END);
      sit_widget_set_hexpand (volume_type_label, FALSE);
      sit_grid_attach (SIT_GRID (grid), volume_type_label, 0, rows, 1, 1);
      priv->user_widgets = g_list_prepend (priv->user_widgets, volume_type_label);

      volume_type_box =  sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      sit_grid_attach (SIT_GRID (grid), volume_type_box, 1, rows++, 1, 1);
      priv->user_widgets = g_list_prepend (priv->user_widgets, volume_type_box);

      priv->tcrypt_hidden_toggle = sit_check_button_new_with_mnemonic (_("_Hidden"));
      sit_box_append (SIT_BOX (volume_type_box), priv->tcrypt_hidden_toggle);

      priv->tcrypt_system_toggle = sit_check_button_new_with_mnemonic (_("_Windows system"));
      sit_box_append (SIT_BOX (volume_type_box), priv->tcrypt_system_toggle);

      priv->pim_entry = table_add_entry (operation, rows++, _("_PIM"), NULL, operation);
    }

  priv->password_entry = NULL;
  if (priv->ask_flags & G_ASK_PASSWORD_NEED_PASSWORD)
    {
      priv->password_entry = table_add_entry (operation, rows++, _("_Password"),
                                              NULL, operation);
      sit_entry_set_visibility (SIT_ENTRY (priv->password_entry), FALSE);
      sit_entry_set_input_purpose (SIT_ENTRY (priv->password_entry), SIT_INPUT_PURPOSE_PASSWORD);
    }

   if (priv->ask_flags & G_ASK_PASSWORD_SAVING_SUPPORTED)
    {
      SitWidget    *remember_box;
      SitWidget    *choice;
      SitWidget    *group;
      GPasswordSave password_save;

      remember_box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_grid_attach (SIT_GRID (grid), remember_box, 0, rows++, 2, 1);
      priv->user_widgets = g_list_prepend (priv->user_widgets, remember_box);

      label = sit_label_new ("");
      sit_box_append (SIT_BOX (remember_box), label);

      password_save = g_mount_operation_get_password_save (G_MOUNT_OPERATION (operation));
      priv->password_save = password_save;

      choice = sit_check_button_new_with_mnemonic (_("Forget password _immediately"));
      sit_check_button_set_active (SIT_CHECK_BUTTON (choice),
                                   password_save == G_PASSWORD_SAVE_NEVER);
      g_object_set_data (G_OBJECT (choice), "password-save",
                         GINT_TO_POINTER (G_PASSWORD_SAVE_NEVER));
      g_signal_connect (choice, "toggled",
                        G_CALLBACK (remember_button_toggled), operation);
      sit_box_append (SIT_BOX (remember_box), choice);
      group = choice;

      choice = sit_check_button_new_with_mnemonic (_("Remember password until you _logout"));
      sit_check_button_set_group (SIT_CHECK_BUTTON (choice), SIT_CHECK_BUTTON (group));
      sit_check_button_set_active (SIT_CHECK_BUTTON (choice),
                                   password_save == G_PASSWORD_SAVE_FOR_SESSION);
      g_object_set_data (G_OBJECT (choice), "password-save",
                         GINT_TO_POINTER (G_PASSWORD_SAVE_FOR_SESSION));
      g_signal_connect (choice, "toggled",
                        G_CALLBACK (remember_button_toggled), operation);
      sit_box_append (SIT_BOX (remember_box), choice);
      group = choice;

      choice = sit_check_button_new_with_mnemonic (_("Remember _forever"));
      sit_check_button_set_group (SIT_CHECK_BUTTON (choice), SIT_CHECK_BUTTON (group));
      sit_check_button_set_active (SIT_CHECK_BUTTON (choice),
                                   password_save == G_PASSWORD_SAVE_PERMANENTLY);
      g_object_set_data (G_OBJECT (choice), "password-save",
                         GINT_TO_POINTER (G_PASSWORD_SAVE_PERMANENTLY));
      g_signal_connect (choice, "toggled",
                        G_CALLBACK (remember_button_toggled), operation);
      sit_box_append (SIT_BOX (remember_box), choice);
    }

  g_signal_connect (G_OBJECT (dialog), "response",
                    G_CALLBACK (pw_dialog_got_response), operation);

  if (can_anonymous)
    {
      /* The anonymous option will be active by default,
       * ensure the toggled signal is emitted for it.
       */
      g_signal_emit_by_name (priv->anonymous_toggle, "toggled");
    }
  else if (! pw_dialog_input_is_valid (operation))
    {
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
      sit_dialog_set_response_sensitive (dialog, SIT_RESPONSE_OK, FALSE);
G_GNUC_END_IGNORE_DEPRECATIONS
    }

  g_object_notify (G_OBJECT (operation), "is-showing");

  if (priv->parent_window)
    {
      sit_window_set_transient_for (window, priv->parent_window);
      sit_window_set_modal (window, TRUE);
    }
  else if (priv->display)
    sit_window_set_display (SIT_WINDOW (dialog), priv->display);

  sit_window_present (SIT_WINDOW (dialog));

  g_object_ref (operation);
}

static void
call_password_proxy_cb (GObject      *source,
                        GAsyncResult *res,
                        gpointer      user_data)
{
  _SitMountOperationHandler *proxy = _SIT_MOUNT_OPERATION_HANDLER (source);
  GMountOperation *op = user_data;
  guint result;
  GVariant *result_details;
  GVariantIter iter;
  const char *key;
  GVariant *value;
  GError *error = NULL;

  if (!_sit_mount_operation_handler_call_ask_password_finish (proxy,
                                                              &result,
                                                              &result_details,
                                                              res,
                                                              &error))
    {
      result = G_MOUNT_OPERATION_ABORTED;
      g_warning ("Shell mount operation error: %s", error->message);
      g_error_free (error);
      goto out;
    }

  g_variant_iter_init (&iter, result_details);
  while (g_variant_iter_loop (&iter, "{&sv}", &key, &value))
    {
      if (strcmp (key, "password") == 0)
        g_mount_operation_set_password (op, g_variant_get_string (value, NULL));
      else if (strcmp (key, "password_save") == 0)
        g_mount_operation_set_password_save (op, g_variant_get_uint32 (value));
      else if (strcmp (key, "hidden_volume") == 0)
        g_mount_operation_set_is_tcrypt_hidden_volume (op, g_variant_get_boolean (value));
      else if (strcmp (key, "system_volume") == 0)
        g_mount_operation_set_is_tcrypt_system_volume (op, g_variant_get_boolean (value));
      else if (strcmp (key, "pim") == 0)
        g_mount_operation_set_pim (op, g_variant_get_uint32 (value));
    }

 out:
  sit_mount_operation_proxy_finish (SIT_MOUNT_OPERATION (op), result);
}

static void
sit_mount_operation_ask_password_do_proxy (SitMountOperation *operation,
                                           const char        *message,
                                           const char        *default_user,
                                           const char        *default_domain)
{
  char id[255];
  g_sprintf(id, "SitMountOperation%p", operation);

  operation->priv->handler_showing = TRUE;
  g_object_notify (G_OBJECT (operation), "is-showing");

  /* keep a ref to the operation while the handler is showing */
  g_object_ref (operation);

  _sit_mount_operation_handler_call_ask_password (operation->priv->handler, id,
                                                  message, "drive-harddisk",
                                                  default_user, default_domain,
                                                  operation->priv->ask_flags, NULL,
                                                  call_password_proxy_cb, operation);
}

static void
sit_mount_operation_ask_password (GMountOperation   *mount_op,
                                  const char        *message,
                                  const char        *default_user,
                                  const char        *default_domain,
                                  GAskPasswordFlags  flags)
{
  SitMountOperation *operation;
  SitMountOperationPrivate *priv;
  gboolean use_sit;

  operation = SIT_MOUNT_OPERATION (mount_op);
  priv = operation->priv;
  priv->ask_flags = flags;

  use_sit = (operation->priv->handler == NULL) ||
    (priv->ask_flags & G_ASK_PASSWORD_NEED_DOMAIN) ||
    (priv->ask_flags & G_ASK_PASSWORD_NEED_USERNAME);

  if (use_sit)
    sit_mount_operation_ask_password_do_sit (operation, message, default_user, default_domain);
  else
    sit_mount_operation_ask_password_do_proxy (operation, message, default_user, default_domain);
}

static void
question_dialog_button_clicked (GObject      *source,
                                GAsyncResult *result,
                                void         *user_data)
{
  SitAlertDialog *dialog = SIT_ALERT_DIALOG (source);
  GMountOperation *op = user_data;
  SitMountOperation *operation;
  int button;

  operation = SIT_MOUNT_OPERATION (op);

  button = sit_alert_dialog_choose_finish (dialog, result, NULL);
  if (button >= 0)
    {
      g_mount_operation_set_choice (op, button);
      g_mount_operation_reply (op, G_MOUNT_OPERATION_HANDLED);
    }
  else
    g_mount_operation_reply (op, G_MOUNT_OPERATION_ABORTED);

  g_object_notify (G_OBJECT (operation), "is-showing");
  g_object_unref (op);
}

static void
sit_mount_operation_ask_question_do_sit (SitMountOperation *op,
                                         const char        *message,
                                         const char        *choices[])
{
  SitMountOperationPrivate *priv;
  SitAlertDialog *dialog;
  const char *secondary;
  char       *primary;

  g_return_if_fail (SIT_IS_MOUNT_OPERATION (op));
  g_return_if_fail (message != NULL);
  g_return_if_fail (choices != NULL);

  priv = op->priv;

  secondary = strstr (message, "\n");
  if (secondary)
    {
      primary = g_strndup (message, secondary - message);
      secondary++;
    }
  else
    primary = NULL;

  dialog = sit_alert_dialog_new ("%s", primary ? primary : message);
  if (secondary)
    sit_alert_dialog_set_detail (dialog, secondary);

  sit_alert_dialog_set_buttons (dialog, choices);

  sit_alert_dialog_choose (dialog, priv->parent_window,
                           NULL,
                           question_dialog_button_clicked, g_object_ref (op));
  g_object_unref (dialog);
  g_free (primary);

  g_object_notify (G_OBJECT (op), "is-showing");
}

static void
call_question_proxy_cb (GObject      *source,
                        GAsyncResult *res,
                        gpointer      user_data)
{
  _SitMountOperationHandler *proxy = _SIT_MOUNT_OPERATION_HANDLER (source);
  GMountOperation *op = user_data;
  guint result;
  GVariant *result_details;
  GVariantIter iter;
  const char *key;
  GVariant *value;
  GError *error = NULL;

  if (!_sit_mount_operation_handler_call_ask_question_finish (proxy,
                                                              &result,
                                                              &result_details,
                                                              res,
                                                              &error))
    {
      result = G_MOUNT_OPERATION_ABORTED;
      g_warning ("Shell mount operation error: %s", error->message);
      g_error_free (error);
      goto out;
    }

  g_variant_iter_init (&iter, result_details);
  while (g_variant_iter_loop (&iter, "{&sv}", &key, &value))
    {
      if (strcmp (key, "choice") == 0)
        g_mount_operation_set_choice (op, g_variant_get_int32 (value));
    }
 
 out:
  sit_mount_operation_proxy_finish (SIT_MOUNT_OPERATION (op), result);
}

static void
sit_mount_operation_ask_question_do_proxy (SitMountOperation *operation,
                                           const char        *message,
                                           const char        *choices[])
{
  char id[255];
  g_sprintf(id, "SitMountOperation%p", operation);

  operation->priv->handler_showing = TRUE;
  g_object_notify (G_OBJECT (operation), "is-showing");

  /* keep a ref to the operation while the handler is showing */
  g_object_ref (operation);

  _sit_mount_operation_handler_call_ask_question (operation->priv->handler, id,
                                                  message, "drive-harddisk",
                                                  choices, NULL,
                                                  call_question_proxy_cb, operation);
}

static void
sit_mount_operation_ask_question (GMountOperation *op,
                                  const char      *message,
                                  const char      *choices[])
{
  SitMountOperation *operation;
  gboolean use_sit;

  operation = SIT_MOUNT_OPERATION (op);
  use_sit = (operation->priv->handler == NULL);

  if (use_sit)
    sit_mount_operation_ask_question_do_sit (operation, message, choices);
  else
    sit_mount_operation_ask_question_do_proxy (operation, message, choices);
}

static void
show_processes_button_clicked (SitWidget       *button,
                               GMountOperation *op)
{
  SitMountOperationPrivate *priv;
  SitMountOperation *operation;
  int button_number;
  SitDialog *dialog;

  button_number = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (button), "choice"));
  dialog = SIT_DIALOG (sit_widget_get_ancestor (button, SIT_TYPE_DIALOG));


  operation = SIT_MOUNT_OPERATION (op);
  priv = operation->priv;

  if (button_number >= 0)
    {
      g_mount_operation_set_choice (op, button_number);
      g_mount_operation_reply (op, G_MOUNT_OPERATION_HANDLED);
    }
  else
    g_mount_operation_reply (op, G_MOUNT_OPERATION_ABORTED);

  priv->dialog = NULL;
  g_object_notify (G_OBJECT (operation), "is-showing");
  sit_window_destroy (SIT_WINDOW (dialog));
  g_object_unref (op);
}

static int
pid_equal (gconstpointer a,
           gconstpointer b)
{
  GPid pa, pb;

  pa = *((GPid *) a);
  pb = *((GPid *) b);

  return GPOINTER_TO_INT(pb) - GPOINTER_TO_INT(pa);
}

static void
diff_sorted_arrays (GArray         *array1,
                    GArray         *array2,
                    GCompareFunc   compare,
                    GArray         *added_indices,
                    GArray         *removed_indices)
{
  int order;
  guint n1, n2;
  guint elem_size;

  n1 = n2 = 0;

  elem_size = g_array_get_element_size (array1);
  g_assert (elem_size == g_array_get_element_size (array2));

  while (n1 < array1->len && n2 < array2->len)
    {
      order = (*compare) (((const char*) array1->data) + n1 * elem_size,
                          ((const char*) array2->data) + n2 * elem_size);
      if (order < 0)
        {
          g_array_append_val (removed_indices, n1);
          n1++;
        }
      else if (order > 0)
        {
          g_array_append_val (added_indices, n2);
          n2++;
        }
      else
        { /* same item */
          n1++;
          n2++;
        }
    }

  while (n1 < array1->len)
    {
      g_array_append_val (removed_indices, n1);
      n1++;
    }
  while (n2 < array2->len)
    {
      g_array_append_val (added_indices, n2);
      n2++;
    }
}

static SitTexture *
render_paintable_to_texture (SitPaintable *paintable)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;
  int width, height;
  cairo_surface_t *surface;
  cairo_t *cr;
  SitTexture *texture;

  width = sit_paintable_get_intrinsic_width (paintable);
  height = sit_paintable_get_intrinsic_height (paintable);

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);

  snapshot = sit_snapshot_new ();
  sit_paintable_snapshot (paintable, snapshot, width, height);
  node = sit_snapshot_free_to_node (snapshot);

  cr = cairo_create (surface);
  sit_render_node_draw (node, cr);
  cairo_destroy (cr);

  sit_render_node_unref (node);

  texture = sit_texture_new_for_surface (surface);
  cairo_surface_destroy (surface);

  return texture;
}

typedef struct _ProcessData ProcessData;

G_DECLARE_FINAL_TYPE (ProcessData, process_data, PROCESS, DATA, GObject);

struct _ProcessData
{
  GObject parent;

  SitTexture *texture;
  char *name;
  GPid pid;
};

G_DEFINE_TYPE (ProcessData, process_data, G_TYPE_OBJECT);

static void
process_data_init (ProcessData *self)
{
}

static void
process_data_finalize (GObject *object)
{
  ProcessData *pd = PROCESS_DATA (object);

  g_free (pd->name);
  g_object_unref (pd->texture);

  G_OBJECT_CLASS (process_data_parent_class)->finalize (object);
}

static void
process_data_class_init (ProcessDataClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize = process_data_finalize;
}

static ProcessData *
process_data_new (const char *name,
                  GPid        pid,
                  SitTexture *texture)
{
  ProcessData *self;

  self = g_object_new (process_data_get_type (), NULL);
  self->name = g_strdup (name);
  self->pid = pid;
  g_set_object (&self->texture, texture);

  return self;
}

static void
add_pid_to_process_list_store (SitMountOperation              *mount_operation,
                               SitMountOperationLookupContext *lookup_context,
                               GListStore                     *list_store,
                               GPid                            pid)
{
  char *command_line;
  char *name;
  SitTexture *texture;
  char *markup;

  name = NULL;
  texture = NULL;
  command_line = NULL;
  _sit_mount_operation_lookup_info (lookup_context,
                                    pid,
                                    24,
                                    &name,
                                    &command_line,
                                    &texture);

  if (name == NULL)
    name = g_strdup_printf (_("Unknown Application (PID %d)"), (int) (gssize) pid);

  if (command_line == NULL)
    command_line = g_strdup ("");

  if (texture == NULL)
    {
      SitIconTheme *theme;
      SitIconPaintable *icon;

      theme = sit_icon_theme_get_for_display (sit_widget_get_display (SIT_WIDGET (mount_operation->priv->dialog)));
      icon = sit_icon_theme_lookup_icon (theme,
                                         "application-x-executable",
                                         NULL,
                                         24, 1,
                                         sit_widget_get_direction (SIT_WIDGET (mount_operation->priv->dialog)),
                                         0);
      texture = render_paintable_to_texture (SIT_PAINTABLE (icon));
      g_object_unref (icon);
    }

  markup = g_strdup_printf ("<b>%s</b>\n"
                            "<small>%s</small>",
                            name,
                            command_line);

  g_list_store_append (list_store, process_data_new (markup, pid, texture));

  if (texture != NULL)
    g_object_unref (texture);
  g_free (markup);
  g_free (name);
  g_free (command_line);
}

static void
remove_pid_from_process_list_store (SitMountOperation *mount_operation,
                                    GListStore        *list_store,
                                    GPid               pid)
{
  for (guint i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (list_store)); i++)
    {
      ProcessData *data = g_list_model_get_item (G_LIST_MODEL (list_store), i);

      g_object_unref (data);

      if (data->pid == pid)
        {
          g_list_store_remove (list_store, i);
          break;
        }
    }
}


static void
update_process_list_store (SitMountOperation *mount_operation,
                           GListStore        *list_store,
                           GArray            *processes)
{
  guint n;
  SitMountOperationLookupContext *lookup_context;
  GArray *current_pids;
  GArray *pid_indices_to_add;
  GArray *pid_indices_to_remove;
  GPid pid;

  /* Just removing all items and adding new ones will screw up the
   * focus handling in the treeview - so compute the delta, and add/remove
   * items as appropriate
   */
  current_pids = g_array_new (FALSE, FALSE, sizeof (GPid));
  pid_indices_to_add = g_array_new (FALSE, FALSE, sizeof (int));
  pid_indices_to_remove = g_array_new (FALSE, FALSE, sizeof (int));

  for (guint i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (list_store)); i++)
    {
      ProcessData *data = g_list_model_get_item (G_LIST_MODEL (list_store), i);

      g_array_append_val (current_pids, data->pid);

      g_object_unref (data);
    }

  g_array_sort (current_pids, pid_equal);
  g_array_sort (processes, pid_equal);

  diff_sorted_arrays (current_pids, processes, pid_equal, pid_indices_to_add, pid_indices_to_remove);

  for (n = 0; n < pid_indices_to_remove->len; n++)
    {
      pid = g_array_index (current_pids, GPid, n);
      remove_pid_from_process_list_store (mount_operation, list_store, pid);
    }

  if (pid_indices_to_add->len > 0)
    {
      lookup_context = _sit_mount_operation_lookup_context_get (sit_widget_get_display (mount_operation->priv->process_list_view));
      for (n = 0; n < pid_indices_to_add->len; n++)
        {
          pid = g_array_index (processes, GPid, n);
          add_pid_to_process_list_store (mount_operation, lookup_context, list_store, pid);
        }
      _sit_mount_operation_lookup_context_free (lookup_context);
    }

  g_array_unref (current_pids);
  g_array_unref (pid_indices_to_add);
  g_array_unref (pid_indices_to_remove);
}

static void
on_end_process_activated (SitButton         *button,
                          SitMountOperation *op)
{
  SitSelectionModel *selection;
  ProcessData *data;
  GError *error;

  selection = sit_list_view_get_model (SIT_LIST_VIEW (op->priv->process_list_view));
  if (sit_single_selection_get_selected (SIT_SINGLE_SELECTION (selection)) == SIT_INVALID_LIST_POSITION)
    goto out;

  data = sit_single_selection_get_selected_item (SIT_SINGLE_SELECTION (selection));

  /* TODO: We might want to either
   *
   *       - Be smart about things and send SIGKILL rather than SIGTERM if
   *         this is the second time the user requests killing a process
   *
   *       - Or, easier (but worse user experience), offer both "End Process"
   *         and "Terminate Process" options
   *
   *      But that's not how things work right now....
   */
  error = NULL;
  if (!_sit_mount_operation_kill_process (data->pid, &error))
    {
      SitAlertDialog *dialog;

      /* Use SIT_DIALOG_DESTROY_WITH_PARENT here since the parent dialog can be
       * indeed be destroyed via the GMountOperation::abort signal... for example,
       * this is triggered if the user yanks the device while we are showing
       * the dialog...
       */
      dialog = sit_alert_dialog_new (_("Unable to end process"));
      sit_alert_dialog_set_detail (dialog, error->message);
      sit_alert_dialog_show (dialog, SIT_WINDOW (op->priv->dialog));
      g_object_unref (dialog);

      g_error_free (error);
    }

 out:
  ;
}

static void
setup_process_row (SitListItemFactory *factory,
                   SitListItem        *item)
{
  SitWidget *box, *picture, *label;

  picture = sit_picture_new ();
  label = sit_label_new (NULL);
  sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_MIDDLE);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
  sit_box_append (SIT_BOX (box), picture);
  sit_box_append (SIT_BOX (box), label);

  sit_list_item_set_child (item, box);
}

static void
bind_process_row (SitListItemFactory *factory,
                  SitListItem        *item)
{
  SitWidget *box, *picture, *label;
  ProcessData *data;

  data = sit_list_item_get_item (item);

  box = sit_list_item_get_child (item);
  picture = sit_widget_get_first_child (box);
  label = sit_widget_get_next_sibling (picture);

  sit_picture_set_paintable (SIT_PICTURE (picture), SIT_PAINTABLE (data->texture));
  sit_label_set_markup (SIT_LABEL (label), data->name);
}

static SitWidget *
create_show_processes_dialog (SitMountOperation *op,
                              const char      *message,
                              const char      *choices[])
{
  SitMountOperationPrivate *priv;
  SitWidget  *dialog;
  const char *secondary;
  char       *primary;
  int        count, len = 0;
  SitWidget *label;
  SitWidget *list_view;
  SitWidget *scrolled_window;
  SitWidget *vbox;
  SitWidget *hbox;
  SitWidget *content_area;
  char *s;
  GListStore *store;
  SitListItemFactory *factory;
  SitWidget *button;

  priv = op->priv;

  secondary = strstr (message, "\n");
  if (secondary)
    {
      primary = g_strndup (message, secondary - message);
      secondary++;
    }
  else
    primary = g_strdup (message);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  dialog = sit_dialog_new ();
G_GNUC_END_IGNORE_DEPRECATIONS

  if (priv->parent_window != NULL)
    sit_window_set_transient_for (SIT_WINDOW (dialog), priv->parent_window);
  sit_window_set_title (SIT_WINDOW (dialog), "");

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  content_area = sit_dialog_get_content_area (SIT_DIALOG (dialog));
G_GNUC_END_IGNORE_DEPRECATIONS
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 12);
  sit_widget_set_margin_top (vbox, 12);
  sit_widget_set_margin_bottom (vbox, 12);
  sit_widget_set_margin_start (vbox, 12);
  sit_widget_set_margin_end (vbox, 12);
  sit_box_append (SIT_BOX (content_area), vbox);

  if (secondary != NULL)
    s = g_strdup_printf ("<big><b>%s</b></big>\n\n%s", primary, secondary);
  else
    s = g_strdup_printf ("%s", primary);

  g_free (primary);
  label = sit_label_new (NULL);
  sit_label_set_markup (SIT_LABEL (label), s);
  g_free (s);
  sit_box_append (SIT_BOX (vbox), label);

  /* First count the items in the list then
   * add the buttons in reverse order
   */

  while (choices[len] != NULL)
    len++;

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
  for (count = len - 1; count >= 0; count--)
    {
      button = sit_button_new_with_label (choices[count]);
      g_object_set_data (G_OBJECT (button), "choice", GINT_TO_POINTER (count));
      g_signal_connect (button, "clicked", G_CALLBACK (show_processes_button_clicked), op);
      sit_box_append (SIT_BOX (hbox), button);
    }
  sit_widget_set_halign (hbox, SIT_ALIGN_END);
  sit_box_append (SIT_BOX (vbox), hbox);

  priv->dialog = SIT_DIALOG (dialog);
  g_object_notify (G_OBJECT (op), "is-showing");

  if (priv->parent_window == NULL && priv->display)
    sit_window_set_display (SIT_WINDOW (dialog), priv->display);

  store = g_list_store_new (process_data_get_type ());
  factory = sit_signal_list_item_factory_new ();

  g_signal_connect (factory, "setup", G_CALLBACK (setup_process_row), op);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_process_row), op);

  list_view = sit_list_view_new (SIT_SELECTION_MODEL (sit_single_selection_new (G_LIST_MODEL (store))), factory);

  sit_widget_set_size_request (list_view, 300, 120);

  scrolled_window = sit_scrolled_window_new ();
  sit_widget_set_vexpand (scrolled_window, TRUE);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
                                  SIT_POLICY_NEVER,
                                  SIT_POLICY_AUTOMATIC);
  sit_scrolled_window_set_propagate_natural_height (SIT_SCROLLED_WINDOW (scrolled_window), TRUE);
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (scrolled_window), TRUE);

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), list_view);
  sit_box_append (SIT_BOX (vbox), scrolled_window);

  button = sit_button_new_with_mnemonic (_("_End Process"));
  sit_widget_set_halign (button, SIT_ALIGN_END);
  g_signal_connect (button, "clicked", G_CALLBACK (on_end_process_activated), op);
  sit_box_append (SIT_BOX (vbox), button);

  priv->process_list_store = store;
  priv->process_list_view = list_view;
  /* set pointers to NULL when dialog goes away */
  g_object_add_weak_pointer (G_OBJECT (priv->process_list_store), (gpointer *) &priv->process_list_store);
  g_object_add_weak_pointer (G_OBJECT (priv->process_list_view), (gpointer *) &priv->process_list_view);

  g_object_ref (op);

  return dialog;
}

static void
call_processes_proxy_cb (GObject     *source,
                        GAsyncResult *res,
                        gpointer      user_data)
{
  _SitMountOperationHandler *proxy = _SIT_MOUNT_OPERATION_HANDLER (source);
  GMountOperation *op = user_data;
  guint result;
  GVariant *result_details;
  GVariantIter iter;
  const char *key;
  GVariant *value;
  GError *error = NULL;

  if (!_sit_mount_operation_handler_call_show_processes_finish (proxy,
                                                                &result,
                                                                &result_details,
                                                                res,
                                                                &error))
    {
      result = G_MOUNT_OPERATION_ABORTED;
      g_warning ("Shell mount operation error: %s", error->message);
      g_error_free (error);
      goto out;
    }

  /* If the request was unhandled it means we called the method again;
   * in this case, just return and wait for the next response.
   */
  if (result == G_MOUNT_OPERATION_UNHANDLED)
    return;

  g_variant_iter_init (&iter, result_details);
  while (g_variant_iter_loop (&iter, "{&sv}", &key, &value))
    {
      if (strcmp (key, "choice") == 0)
        g_mount_operation_set_choice (op, g_variant_get_int32 (value));
    }

 out:
  sit_mount_operation_proxy_finish (SIT_MOUNT_OPERATION (op), result);
}

static void
sit_mount_operation_show_processes_do_proxy (SitMountOperation *operation,
                                             const char        *message,
                                             GArray            *processes,
                                             const char        *choices[])
{
  char id[255];
  g_sprintf(id, "SitMountOperation%p", operation);

  operation->priv->handler_showing = TRUE;
  g_object_notify (G_OBJECT (operation), "is-showing");

  /* keep a ref to the operation while the handler is showing */
  g_object_ref (operation);

  _sit_mount_operation_handler_call_show_processes (operation->priv->handler, id,
                                                    message, "drive-harddisk",
                                                    g_variant_new_fixed_array (G_VARIANT_TYPE_INT32,
                                                                               processes->data, processes->len,
                                                                               sizeof (GPid)),
                                                    choices, NULL,
                                                    call_processes_proxy_cb, operation);
}

static void
sit_mount_operation_show_processes_do_sit (SitMountOperation *op,
                                           const char        *message,
                                           GArray            *processes,
                                           const char        *choices[])
{
  SitMountOperationPrivate *priv;
  SitWidget *dialog = NULL;

  g_return_if_fail (SIT_IS_MOUNT_OPERATION (op));
  g_return_if_fail (message != NULL);
  g_return_if_fail (processes != NULL);
  g_return_if_fail (choices != NULL);

  priv = op->priv;

  if (priv->process_list_store == NULL)
    {
      /* need to create the dialog */
      dialog = create_show_processes_dialog (op, message, choices);
    }

  /* otherwise, we're showing the dialog, assume messages+choices hasn't changed */

  update_process_list_store (op,
                             priv->process_list_store,
                             processes);

  if (dialog != NULL)
    sit_window_present (SIT_WINDOW (dialog));
}


static void
sit_mount_operation_show_processes (GMountOperation *op,
                                    const char      *message,
                                    GArray          *processes,
                                    const char      *choices[])
{

  SitMountOperation *operation;
  gboolean use_sit;

  operation = SIT_MOUNT_OPERATION (op);
  use_sit = (operation->priv->handler == NULL);

  if (use_sit)
    sit_mount_operation_show_processes_do_sit (operation, message, processes, choices);
  else
    sit_mount_operation_show_processes_do_proxy (operation, message, processes, choices);
}

static void
sit_mount_operation_aborted (GMountOperation *op)
{
  SitMountOperationPrivate *priv;

  priv = SIT_MOUNT_OPERATION (op)->priv;

  if (priv->dialog != NULL)
    {
      sit_window_destroy (SIT_WINDOW (priv->dialog));
      priv->dialog = NULL;
      g_object_notify (G_OBJECT (op), "is-showing");
      g_object_unref (op);
    }

  if (priv->handler != NULL)
    {
      _sit_mount_operation_handler_call_close (priv->handler, NULL, NULL, NULL);

      priv->handler_showing = FALSE;
      g_object_notify (G_OBJECT (op), "is-showing");
    }
}

/**
 * sit_mount_operation_new:
 * @parent: (nullable): transient parent of the window
 *
 * Creates a new `SitMountOperation`.
 *
 * Returns: a new `SitMountOperation`
 */
GMountOperation *
sit_mount_operation_new (SitWindow *parent)
{
  GMountOperation *mount_operation;

  mount_operation = g_object_new (SIT_TYPE_MOUNT_OPERATION,
                                  "parent", parent, NULL);

  return mount_operation;
}

/**
 * sit_mount_operation_is_showing:
 * @op: a `SitMountOperation`
 *
 * Returns whether the `SitMountOperation` is currently displaying
 * a window.
 *
 * Returns: %TRUE if @op is currently displaying a window
 */
gboolean
sit_mount_operation_is_showing (SitMountOperation *op)
{
  g_return_val_if_fail (SIT_IS_MOUNT_OPERATION (op), FALSE);

  return op->priv->dialog != NULL;
}

/**
 * sit_mount_operation_set_parent:
 * @op: a `SitMountOperation`
 * @parent: (nullable): transient parent of the window
 *
 * Sets the transient parent for windows shown by the
 * `SitMountOperation`.
 */
void
sit_mount_operation_set_parent (SitMountOperation *op,
                                SitWindow         *parent)
{
  SitMountOperationPrivate *priv;

  g_return_if_fail (SIT_IS_MOUNT_OPERATION (op));
  g_return_if_fail (parent == NULL || SIT_IS_WINDOW (parent));

  priv = op->priv;

  if (priv->parent_window == parent)
    return;

  if (priv->parent_window)
    {
      g_signal_handlers_disconnect_by_func (priv->parent_window,
                                            parent_destroyed,
                                            &priv->parent_window);
      g_object_unref (priv->parent_window);
    }
  priv->parent_window = parent;
  if (priv->parent_window)
    {
      g_object_ref (priv->parent_window);
      g_signal_connect (priv->parent_window, "destroy",
                        G_CALLBACK (parent_destroyed), &priv->parent_window);
    }

  if (priv->dialog)
    sit_window_set_transient_for (SIT_WINDOW (priv->dialog), priv->parent_window);

  g_object_notify (G_OBJECT (op), "parent");
}

/**
 * sit_mount_operation_get_parent:
 * @op: a `SitMountOperation`
 *
 * Gets the transient parent used by the `SitMountOperation`.
 *
 * Returns: (transfer none) (nullable): the transient parent for windows shown by @op
 */
SitWindow *
sit_mount_operation_get_parent (SitMountOperation *op)
{
  g_return_val_if_fail (SIT_IS_MOUNT_OPERATION (op), NULL);

  return op->priv->parent_window;
}

/**
 * sit_mount_operation_set_display:
 * @op: a `SitMountOperation`
 * @display: a `SitDisplay`
 *
 * Sets the display to show windows of the `SitMountOperation` on.
 */
void
sit_mount_operation_set_display (SitMountOperation *op,
                                 SitDisplay        *display)
{
  SitMountOperationPrivate *priv;

  g_return_if_fail (SIT_IS_MOUNT_OPERATION (op));
  g_return_if_fail (SIT_IS_DISPLAY (display));

  priv = op->priv;

  if (priv->display == display)
    return;

  if (priv->display)
    g_object_unref (priv->display);

  priv->display = g_object_ref (display);

  if (priv->dialog)
    sit_window_set_display (SIT_WINDOW (priv->dialog), display);

  g_object_notify (G_OBJECT (op), "display");
}

/**
 * sit_mount_operation_get_display:
 * @op: a `SitMountOperation`
 *
 * Gets the display on which windows of the `SitMountOperation`
 * will be shown.
 *
 * Returns: (transfer none): the display on which windows of @op are shown
 */
SitDisplay *
sit_mount_operation_get_display (SitMountOperation *op)
{
  SitMountOperationPrivate *priv;

  g_return_val_if_fail (SIT_IS_MOUNT_OPERATION (op), NULL);

  priv = op->priv;

  if (priv->dialog)
    return sit_widget_get_display (SIT_WIDGET (priv->dialog));
  else if (priv->parent_window)
    return sit_widget_get_display (SIT_WIDGET (priv->parent_window));
  else if (priv->display)
    return priv->display;
  else
    return sit_display_get_default ();
}
