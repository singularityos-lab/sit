/*
 * Copyright © 2010 Codethink Limited
 * Copyright © 2013 Canonical Limited
 * Copyright © 2020 Emmanuel Gil Peyrot
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Ryan Lortie <desrt@desrt.ca>
 */

#include "config.h"

#include "sitapplicationprivate.h"
#include "sitapplicationwindowprivate.h"
#include "sitnative.h"
#include "sitprivate.h"

#include <gdk/wayland/gdkwayland.h>
#include <gdk/wayland/gdktoplevel-wayland-private.h>
#include <gdk/wayland/gdkdisplay-wayland.h>

#include "a11y/sitatspicontextprivate.h"
#include "sitatcontextprivate.h"

typedef struct
{
  SitApplicationImplDBusClass parent_class;
} SitApplicationImplWaylandClass;

typedef struct
{
  guint cookie;
  guint dbus_cookie;
  SitApplicationInhibitFlags flags;
  GdkSurface *surface;

} SitApplicationWaylandInhibitor;

static void
sit_application_wayland_inhibitor_free (SitApplicationWaylandInhibitor *inhibitor)
{
  g_free (inhibitor);
}

typedef struct
{
  SitApplicationImplDBus dbus;
  GSList *inhibitors;
  guint next_cookie;
  gboolean session_mgmt_supported;
} SitApplicationImplWayland;

G_DEFINE_TYPE (SitApplicationImplWayland, sit_application_impl_wayland, SIT_TYPE_APPLICATION_IMPL_DBUS)

static void
restore_wayland_fallback_state (SitWindow *window,
                                GVariant  *state)
{
  int width, height;
  gboolean is_maximized = FALSE;
  gboolean is_fullscreen = FALSE;

  SIT_DEBUG (SESSION, "No Wayland session management state found! Restoring fallback state");

  if (g_variant_lookup (state, "size", "(ii)", &width, &height))
    sit_window_set_default_size (window, width, height);

  g_variant_lookup (state, "is-maximized", "b", &is_maximized);
  g_variant_lookup (state, "is-fullscreen", "b", &is_fullscreen);

  g_object_set (window,
                "maximized", is_maximized,
                "fullscreened", is_fullscreen,
                NULL);
}

static void
set_a11y_properties (SitWindow *window)
{
  GdkSurface *gdk_surface;
  SitATContext *at_context;

  gdk_surface = sit_native_get_surface (SIT_NATIVE (window));

  at_context = sit_accessible_get_at_context (SIT_ACCESSIBLE (window));

  if (SIT_IS_AT_SPI_CONTEXT (at_context))
    {
      const char *dbus_name = NULL, *object_path = NULL;
      GVariant *ref_data;

      sit_at_context_realize (at_context);

      ref_data = sit_at_spi_context_to_ref (SIT_AT_SPI_CONTEXT (at_context));

      g_variant_get (ref_data, "(&s&o)", &dbus_name, &object_path);

      gdk_wayland_toplevel_set_a11y_properties (GDK_TOPLEVEL (gdk_surface),
                                                dbus_name, object_path);
      g_variant_unref (ref_data);
    }

  g_clear_object (&at_context);
}

static void
sit_application_impl_wayland_handle_window_realize (SitApplicationImpl *impl,
                                                    SitWindow          *window)
{
  SitApplicationImplClass *impl_class =
    SIT_APPLICATION_IMPL_CLASS (sit_application_impl_wayland_parent_class);
  SitApplicationImplDBus *dbus = (SitApplicationImplDBus *) impl;
  GdkSurface *gdk_surface;
  char *window_path;
  GVariant *state;
  char *id = NULL;
  SitATContext *at_context = NULL;

  SIT_DEBUG (SESSION, "Handle window realize");

  gdk_surface = sit_native_get_surface (SIT_NATIVE (window));

  if (!GDK_IS_WAYLAND_TOPLEVEL (gdk_surface))
    return;

  window_path = sit_application_impl_dbus_get_window_path (dbus, window);

  gdk_wayland_toplevel_set_dbus_properties (GDK_TOPLEVEL (gdk_surface),
                                            dbus->application_id,
                                            dbus->app_menu_path,
                                            dbus->menubar_path,
                                            window_path,
                                            dbus->object_path,
                                            dbus->unique_name);

  g_free (window_path);

  state = sit_application_impl_dbus_get_window_state (dbus, window);
  if (state)
    {
      if (g_variant_lookup (state, "session-id", "s", &id))
        SIT_DEBUG (SESSION, "Found saved session ID %s", id);
      else
        restore_wayland_fallback_state (window, state);
    }

  if (!id)
    {
      id = g_uuid_string_random ();
      SIT_DEBUG (SESSION, "No saved session ID, using %s", id);
    }

  SIT_DEBUG (SESSION, "Set Wayland toplevel session ID: %s", id);
  gdk_wayland_toplevel_set_session_id (GDK_TOPLEVEL (gdk_surface), id);
  gdk_wayland_toplevel_restore_from_session (GDK_TOPLEVEL (gdk_surface));
  g_free (id);

  at_context = sit_accessible_get_at_context (SIT_ACCESSIBLE (window));
  if (at_context)
    {
      if (sit_at_context_is_realized (at_context))
        set_a11y_properties (window);
      else
        g_signal_connect_object (at_context, "notify::realized", (GCallback) set_a11y_properties, window, G_CONNECT_SWAPPED);
      g_clear_object (&at_context);
    }

  impl_class->handle_window_realize (impl, window);
}

static void
sit_application_impl_wayland_before_emit (SitApplicationImpl *impl,
                                          GVariant           *platform_data)
{
  const char *startup_notification_id = NULL;

  g_variant_lookup (platform_data, "activation-token", "&s", &startup_notification_id);
  if (!startup_notification_id)
    g_variant_lookup (platform_data, "desktop-startup-id", "&s", &startup_notification_id);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  gdk_wayland_display_set_startup_notification_id (gdk_display_get_default (), startup_notification_id);
G_GNUC_END_IGNORE_DEPRECATIONS
}

static void
sit_application_impl_wayland_window_removed (SitApplicationImpl *impl,
                                             SitWindow          *window)
{
  SitApplicationImplWayland *wayland = (SitApplicationImplWayland *) impl;
  GSList *iter = wayland->inhibitors;

  SIT_APPLICATION_IMPL_CLASS (sit_application_impl_wayland_parent_class)->window_removed (impl, window);

  while (iter)
    {
      SitApplicationWaylandInhibitor *inhibitor = iter->data;
      GSList *next = iter->next;

      if (inhibitor->surface && inhibitor->surface == sit_native_get_surface (SIT_NATIVE (window)))
        {
          inhibitor->surface = NULL;

          if (!inhibitor->dbus_cookie)
            {
              sit_application_wayland_inhibitor_free (inhibitor);
              wayland->inhibitors = g_slist_delete_link (wayland->inhibitors, iter);
            }
        }

      iter = next;
    }
}

static void
sit_application_impl_wayland_window_forget (SitApplicationImpl *impl,
                                            SitWindow          *window)
{
  GdkSurface *surface;

  SIT_APPLICATION_IMPL_CLASS (sit_application_impl_wayland_parent_class)->window_forget (impl, window);

  surface = sit_native_get_surface (SIT_NATIVE (window));
  if (GDK_IS_WAYLAND_TOPLEVEL (surface))
    gdk_wayland_toplevel_remove_from_session (GDK_TOPLEVEL (surface));
}

static guint
sit_application_impl_wayland_inhibit (SitApplicationImpl         *impl,
                                      SitWindow                  *window,
                                      SitApplicationInhibitFlags  flags,
                                      const char                 *reason)
{
  SitApplicationImplWayland *wayland = (SitApplicationImplWayland *) impl;
  GdkSurface *surface;
  SitApplicationWaylandInhibitor *inhibitor;
  gboolean success;

  if (!flags)
    return 0;

  inhibitor = g_new0 (SitApplicationWaylandInhibitor, 1);
  inhibitor->cookie = ++wayland->next_cookie;
  inhibitor->flags = flags;
  wayland->inhibitors = g_slist_prepend (wayland->inhibitors, inhibitor);

  if (flags & SIT_APPLICATION_INHIBIT_IDLE && window && impl->application == sit_window_get_application (window))
    {
      surface = sit_native_get_surface (SIT_NATIVE (window));
      if (GDK_IS_WAYLAND_TOPLEVEL (surface))
        {
          success = gdk_wayland_toplevel_inhibit_idle (GDK_TOPLEVEL (surface));
          if (success)
            {
              flags &= ~SIT_APPLICATION_INHIBIT_IDLE;
              inhibitor->surface = surface;
            }
        }
    }

  if (flags)
    inhibitor->dbus_cookie = SIT_APPLICATION_IMPL_CLASS (sit_application_impl_wayland_parent_class)->inhibit (impl, window, flags, reason);

  return inhibitor->cookie;
}

static void
sit_application_impl_wayland_uninhibit (SitApplicationImpl *impl,
                                        guint               cookie)
{
  SitApplicationImplWayland *wayland = (SitApplicationImplWayland *) impl;
  GSList *iter;

  for (iter = wayland->inhibitors; iter; iter = iter->next)
    {
      SitApplicationWaylandInhibitor *inhibitor = iter->data;

      if (inhibitor->cookie == cookie)
        {
          if (inhibitor->dbus_cookie)
            SIT_APPLICATION_IMPL_CLASS (sit_application_impl_wayland_parent_class)->uninhibit (impl, inhibitor->dbus_cookie);
          if (inhibitor->surface)
            gdk_wayland_toplevel_uninhibit_idle (GDK_TOPLEVEL (inhibitor->surface));
          sit_application_wayland_inhibitor_free (inhibitor);
          wayland->inhibitors = g_slist_delete_link (wayland->inhibitors, iter);
          return;
        }
    }

  g_warning ("Invalid inhibitor cookie");
}

static void
sit_application_impl_wayland_startup (SitApplicationImpl *impl,
                                      gboolean            support_save)
{
  SitApplicationImplWayland *wayland = (SitApplicationImplWayland *) impl;
  GdkDisplay *display = gdk_display_get_default ();
  enum xx_session_manager_v1_reason wl_reason;
  char *id = NULL;
  GVariant *state;

  SIT_APPLICATION_IMPL_CLASS (sit_application_impl_wayland_parent_class)->startup (impl, support_save);

  if (!support_save)
    return;

  state = sit_application_impl_retrieve_state (impl);
  if (state)
    {
      GVariant *global = g_variant_get_child_value (state, 0);
      g_variant_lookup (global, "wayland-session", "s", &id);
      g_clear_pointer (&global, g_variant_unref);
      g_clear_pointer (&state, g_variant_unref);
    }

  switch (wayland->dbus.reason)
    {
    case SIT_RESTORE_REASON_LAUNCH:
      wl_reason = XX_SESSION_MANAGER_V1_REASON_LAUNCH;
      break;

    case SIT_RESTORE_REASON_RESTORE:
      wl_reason = XX_SESSION_MANAGER_V1_REASON_SESSION_RESTORE;
      break;

    case SIT_RESTORE_REASON_RECOVER:
      wl_reason = XX_SESSION_MANAGER_V1_REASON_RECOVER;
      break;

    case SIT_RESTORE_REASON_PRISTINE:
      wl_reason = XX_SESSION_MANAGER_V1_REASON_LAUNCH;
      g_clear_pointer (&id, g_free);
      break;
    default:
      g_assert_not_reached ();
    }

  SIT_DEBUG (SESSION, "Wayland register session ID %s", id);
  wayland->session_mgmt_supported = gdk_wayland_display_register_session (display, wl_reason, id);
  g_free (id);
}

static void
collect_wayland_fallback_state (SitWindow       *window,
                                GVariantBuilder *state)
{
  int width, height;
  gboolean is_maximized;
  gboolean is_fullscreen;

  SIT_DEBUG (SESSION, "Wayland compositor doesn't appear to support session management! Collecting fallback state");

  sit_window_get_default_size (window, &width, &height);
  g_variant_builder_add (state, "{sv}", "size", g_variant_new ("(ii)", width, height));

  is_maximized = sit_window_is_maximized (window);
  g_variant_builder_add (state, "{sv}", "is-maximized", g_variant_new_boolean (is_maximized));

  is_fullscreen = sit_window_is_fullscreen (window);
  g_variant_builder_add (state, "{sv}", "is-fullscreen", g_variant_new_boolean (is_fullscreen));
}

static void
sit_application_impl_wayland_collect_window_state (SitApplicationImpl *impl,
                                                   SitWindow          *window,
                                                   GVariantBuilder    *state)
{
  SitApplicationImplWayland *wayland = (SitApplicationImplWayland*) impl;
  GdkSurface *surface;
  const char *session_id;

  if (!wayland->session_mgmt_supported)
    {
      collect_wayland_fallback_state (window, state);
      return;
    }

  surface = sit_native_get_surface (SIT_NATIVE (window));
  if (!GDK_IS_WAYLAND_TOPLEVEL (surface))
    return;

  session_id = gdk_wayland_toplevel_get_session_id (GDK_TOPLEVEL (surface));
  if (session_id)
    g_variant_builder_add (state, "{sv}", "session-id", g_variant_new_string (session_id));
}

static void
sit_application_impl_wayland_collect_global_state (SitApplicationImpl *impl,
                                                   GVariantBuilder    *state)
{
  GdkDisplay *display = gdk_display_get_default ();
  const char *id;

  SIT_APPLICATION_IMPL_CLASS (sit_application_impl_wayland_parent_class)->collect_global_state (impl, state);

  id = gdk_wayland_display_get_session_id (display);

  if (id)
    g_variant_builder_add (state, "{sv}", "wayland-session", g_variant_new_string (id));
}

static void
sit_application_impl_wayland_init (SitApplicationImplWayland *wayland)
{
}

static void
sit_application_impl_wayland_class_init (SitApplicationImplWaylandClass *class)
{
  SitApplicationImplClass *impl_class = SIT_APPLICATION_IMPL_CLASS (class);

  impl_class->handle_window_realize = sit_application_impl_wayland_handle_window_realize;
  impl_class->before_emit = sit_application_impl_wayland_before_emit;
  impl_class->window_removed = sit_application_impl_wayland_window_removed;
  impl_class->window_forget = sit_application_impl_wayland_window_forget;
  impl_class->inhibit = sit_application_impl_wayland_inhibit;
  impl_class->uninhibit = sit_application_impl_wayland_uninhibit;
  impl_class->startup = sit_application_impl_wayland_startup;
  impl_class->collect_window_state = sit_application_impl_wayland_collect_window_state;
  impl_class->collect_global_state = sit_application_impl_wayland_collect_global_state;
}
