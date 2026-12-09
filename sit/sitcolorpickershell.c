/* GTK - The GIMP Toolkit
 * Copyright (C) 2018, Red Hat, Inc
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

#include "sitcolorpickershellprivate.h"
#include <gio/gio.h>

struct _SitColorPickerShell
{
  GObject parent_instance;

  GDBusProxy *shell_proxy;
  GTask *task;
};

struct _SitColorPickerShellClass
{
  GObjectClass parent_class;
};

static GInitableIface *initable_parent_iface;
static void sit_color_picker_shell_initable_iface_init (GInitableIface *iface);
static void sit_color_picker_shell_iface_init (SitColorPickerInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitColorPickerShell, sit_color_picker_shell, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_INITABLE, sit_color_picker_shell_initable_iface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_COLOR_PICKER, sit_color_picker_shell_iface_init))

static gboolean
sit_color_picker_shell_initable_init (GInitable     *initable,
                                      GCancellable  *cancellable,
                                      GError       **error)
{
  SitColorPickerShell *picker = SIT_COLOR_PICKER_SHELL (initable);
  char *owner;

  picker->shell_proxy = g_dbus_proxy_new_for_bus_sync (G_BUS_TYPE_SESSION,
                                                        G_DBUS_PROXY_FLAGS_NONE,
                                                        NULL,
                                                        "org.gnome.Shell.Screenshot",
                                                        "/org/gnome/Shell/Screenshot",
                                                        "org.gnome.Shell.Screenshot",
                                                        NULL,
                                                        error);

  if (picker->shell_proxy == NULL)
    {
      g_debug ("Failed to create shell screenshot proxy");
      return FALSE;
    }

  owner = g_dbus_proxy_get_name_owner (picker->shell_proxy);
  if (owner == NULL)
    {
      g_debug ("org.gnome.Shell.Screenshot not provided");
      g_clear_object (&picker->shell_proxy);
      return FALSE;
    }
  g_free (owner);

  return TRUE;
}

static void
sit_color_picker_shell_initable_iface_init (GInitableIface *iface)
{
  initable_parent_iface = g_type_interface_peek_parent (iface);
  iface->init = sit_color_picker_shell_initable_init;
}

static void
sit_color_picker_shell_init (SitColorPickerShell *picker)
{
}

static void
sit_color_picker_shell_finalize (GObject *object)
{
  SitColorPickerShell *picker = SIT_COLOR_PICKER_SHELL (object);

  g_clear_object (&picker->shell_proxy);

  G_OBJECT_CLASS (sit_color_picker_shell_parent_class)->finalize (object);
}

static void
sit_color_picker_shell_class_init (SitColorPickerShellClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize = sit_color_picker_shell_finalize;
}

SitColorPicker *
sit_color_picker_shell_new (void)
{
  return SIT_COLOR_PICKER (g_initable_new (SIT_TYPE_COLOR_PICKER_SHELL, NULL, NULL, NULL));
}

static void
color_picked (GObject      *source,
              GAsyncResult *res,
              gpointer      data)
{
  SitColorPickerShell *picker = SIT_COLOR_PICKER_SHELL (data);
  GError *error = NULL;
  GVariant *ret, *dict;

  ret = g_dbus_proxy_call_finish (picker->shell_proxy, res, &error);

  if (ret == NULL)
    {
      g_task_return_error (picker->task, error);
    }
  else
    {
      double d1, d2, d3;

      g_variant_get (ret, "(@a{sv})", &dict);

      if (!g_variant_lookup (dict, "color", "(ddd)", &d1, &d2, &d3))
        g_task_return_new_error (picker->task, G_IO_ERROR, G_IO_ERROR_FAILED, "No color received");
      else
        g_task_return_pointer (picker->task,
                               sit_rgba_copy (&(SitRGBA){d1, d2, d3, 1.0f}), (GDestroyNotify)sit_rgba_free);

      g_variant_unref (dict);
      g_variant_unref (ret);
    }

  g_clear_object (&picker->task);
}

static void
sit_color_picker_shell_pick (SitColorPicker      *cp,
                             GAsyncReadyCallback  callback,
                             gpointer             user_data)
{
  SitColorPickerShell *picker = SIT_COLOR_PICKER_SHELL (cp);

  if (picker->task)
    return;

  picker->task = g_task_new (picker, NULL, callback, user_data);

  g_dbus_proxy_call (picker->shell_proxy,
                     "PickColor",
                     NULL,
                     0,
                     -1,
                     NULL,
                     color_picked,
                     picker);
}

static SitRGBA *
sit_color_picker_shell_pick_finish (SitColorPicker  *cp,
                                     GAsyncResult    *res,
                                     GError         **error)
{
  g_return_val_if_fail (g_task_is_valid (res, cp), NULL);

  return g_task_propagate_pointer (G_TASK (res), error);
}

static void
sit_color_picker_shell_iface_init (SitColorPickerInterface *iface)
{
  iface->pick = sit_color_picker_shell_pick;
  iface->pick_finish = sit_color_picker_shell_pick_finish;
}
