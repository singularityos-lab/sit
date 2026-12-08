/*
 * GTK - The GIMP Toolkit
 * Copyright (C) 2008  Jaap Haitsma <jaap@haitsma.org>
 *
 * All rights reserved.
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

#include <sit/display.h>

#include "sitshow.h"
#include "sitwindowprivate.h"
#include "sitalertdialog.h"
#include <glib/gi18n-lib.h>



G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct {
  SitWindow *parent;
  char *handle;
  GAppLaunchContext *context;
  char *uri;
  GTask *task;
} SitShowUriData;

static void
sit_show_uri_data_free (SitShowUriData *data)
{
  if (data->parent && data->handle)
    sit_window_unexport_handle (data->parent, data->handle);
  g_clear_object (&data->parent);
  g_free (data->handle);
  g_clear_object (&data->context);
  g_free (data->uri);
  g_clear_object (&data->task);
  g_free (data);
}

static void
launch_uri_done (GObject      *source,
                 GAsyncResult *result,
                 gpointer      user_data)
{
  SitShowUriData *data = user_data;
  GError *error = NULL;

  if (g_app_info_launch_default_for_uri_finish (result, &error))
    g_task_return_boolean (data->task, TRUE);
  else
    g_task_return_error (data->task, error);

  sit_show_uri_data_free (data);
}

static void
window_handle_exported (SitWindow  *window,
                        const char *handle,
                        gpointer    user_data)
{
  SitShowUriData *data = user_data;

  if (handle)
    {
      g_app_launch_context_setenv (data->context, "PARENT_WINDOW_ID", handle);
      data->handle = g_strdup (handle);
    }

  g_app_info_launch_default_for_uri_async (data->uri,
                                           data->context,
                                           g_task_get_cancellable (data->task),
                                           launch_uri_done,
                                           data);
}


/**
 * sit_show_uri_full:
 * @parent: (nullable): parent window
 * @uri: the uri to show
 * @timestamp: timestamp from the event that triggered this call, or %SIT_CURRENT_TIME
 * @cancellable: (nullable): a `GCancellable` to cancel the launch
 * @callback: (scope async) (closure user_data): a callback to call when the action is complete
 * @user_data: data to pass to @callback
 *
 * This function launches the default application for showing
 * a given uri.
 *
 * The @callback will be called when the launch is completed.
 *
 * This is the recommended call to be used as it passes information
 * necessary for sandbox helpers to parent their dialogs properly.
 *
 * Deprecated: 4.10: Use [method@Sit.FileLauncher.launch] or
 *   [method@Sit.UriLauncher.launch] instead
 */
void
sit_show_uri_full (SitWindow           *parent,
                   const char          *uri,
                   guint32              timestamp,
                   GCancellable        *cancellable,
                   GAsyncReadyCallback  callback,
                   gpointer             user_data)
{
  SitShowUriData *data;
  SitAppLaunchContext *context;
  SitDisplay *display;

  g_return_if_fail (parent == NULL || SIT_IS_WINDOW (parent));
  g_return_if_fail (uri != NULL);

  if (parent)
    display = sit_widget_get_display (SIT_WIDGET (parent));
  else
    display = sit_display_get_default ();

  context = sit_display_get_app_launch_context (display);
  sit_app_launch_context_set_timestamp (context, timestamp);

  data = g_new0 (SitShowUriData, 1);
  data->parent = parent ? g_object_ref (parent) : NULL;
  data->context = G_APP_LAUNCH_CONTEXT (context);
  data->uri = g_strdup (uri);
  data->task = g_task_new (parent, cancellable, callback, user_data);
  g_task_set_source_tag (data->task, sit_show_uri_full);

  if (!parent || !sit_window_export_handle (parent, window_handle_exported, data))
    window_handle_exported (parent, NULL, data);
}

/**
 * sit_show_uri_full_finish:
 * @parent: the `SitWindow` passed to sit_show_uri()
 * @result: `GAsyncResult` that was passed to @callback
 * @error: return location for an error
 *
 * Finishes the sit_show_uri() call and returns the result
 * of the operation.
 *
 * Returns: %TRUE if the URI was shown successfully.
 *   Otherwise, %FALSE is returned and @error is set
 *
 * Deprecated: 4.10: Use [method@Sit.FileLauncher.launch] or
 *   [method@Sit.UriLauncher.launch] instead
 */
gboolean
sit_show_uri_full_finish (SitWindow     *parent,
                          GAsyncResult  *result,
                          GError       **error)
{
  g_return_val_if_fail (parent == NULL || SIT_IS_WINDOW (parent), FALSE);
  g_return_val_if_fail (g_task_is_valid (result, parent), FALSE);
  g_return_val_if_fail (g_task_get_source_tag (G_TASK (result)) == sit_show_uri_full, FALSE);

  return g_task_propagate_boolean (G_TASK (result), error);
}

static void
show_uri_done (GObject      *object,
               GAsyncResult *result,
               gpointer      data)
{
  SitWindow *parent = SIT_WINDOW (object);
  GError *error = NULL;

  if (!sit_show_uri_full_finish (parent, result, &error))
    {
      SitAlertDialog *dialog;

      dialog = sit_alert_dialog_new ("%s", _("Could not show link"));
      sit_alert_dialog_set_detail (dialog, error->message);
      sit_alert_dialog_show (dialog, parent);
      g_object_unref (dialog);

      g_error_free (error);
    }
}

/**
 * sit_show_uri:
 * @parent: (nullable): parent window
 * @uri: the uri to show
 * @timestamp: timestamp from the event that triggered this call, or %SIT_CURRENT_TIME
 *
 * This function launches the default application for showing
 * a given uri, or shows an error dialog if that fails.
 *
 * Deprecated: 4.10: Use [method@Sit.FileLauncher.launch] or
 *   [method@Sit.UriLauncher.launch] instead
 */
void
sit_show_uri (SitWindow  *parent,
              const char *uri,
              guint32     timestamp)
{
  sit_show_uri_full (parent, uri, timestamp, NULL, show_uri_done, NULL);
}
