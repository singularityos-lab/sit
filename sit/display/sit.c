/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

#include "version/sitversionmacros.h"

#include "sitdisplayresources.h"

#include "sitconstructorprivate.h"
#include "sitdisplaydebugprivate.h"
#include "sitcontentformatsprivate.h"
#include "sitdisplaydisplayprivate.h"
#include "sitglcontextprivate.h"
#include <glib/gi18n-lib.h>
#include "sitdisplayprivate.h"
#include <glib/gprintf.h>

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

#include <fribidi.h>

/* SIT has a general architectural assumption that gsize is pointer-sized
 * (equivalent to uintptr_t), making it non-portable to architectures like
 * CHERI where that isn't true. If a future release relaxes that
 * assumption, changes will be needed in numerous places.
 * See also https://gitlab.gnome.org/GNOME/glib/-/issues/2842 for the
 * equivalent in GLib, which would be a prerequisite. */
G_STATIC_ASSERT (sizeof (gsize) == sizeof (void *));
G_STATIC_ASSERT (G_ALIGNOF (gsize) == G_ALIGNOF (void *));

/**
 * SIT_WINDOWING_WAYLAND:
 *
 * The `SIT_WINDOWING_WAYLAND` macro is defined if the Wayland backend
 * is supported.
 *
 * Use this macro to guard code that is specific to the Wayland backend.
 */

/**
 * SIT_DISABLE_DEPRECATION_WARNINGS:
 *
 * A macro that should be defined before including the ../display.h header.
 *
 * If it is defined, no compiler warnings will be produced for uses
 * of deprecated SIT APIs.
 */

typedef struct _SitThreadsDispatch SitThreadsDispatch;

struct _SitThreadsDispatch
{
  GSourceFunc func;
  gpointer data;
  GDestroyNotify destroy;
};


/* Private variable declarations
 */
static int sit_display_initialized = 0;                     /* 1 if the library is initialized,
                                                     * 0 otherwise.
                                                     */

gboolean
sit_display_is_initialized (void)
{
  return sit_display_initialized != 0;
}

static const SitDebugKey sit_display_debug_keys[] = {
  { "misc",            SIT_DISPLAY_DEBUG_MISC, "Miscellaneous information" },
  { "events",          SIT_DISPLAY_DEBUG_EVENTS, "Information about events" },
  { "dnd",             SIT_DISPLAY_DEBUG_DND, "Information about Drag-and-Drop" },
  { "input",           SIT_DISPLAY_DEBUG_INPUT, "Information about input (Windows)" },
  { "eventloop",       SIT_DISPLAY_DEBUG_EVENTLOOP, "Information about event loop operation (Quartz)" },
  { "frames",          SIT_DISPLAY_DEBUG_FRAMES, "Information about the frame clock" },
  { "settings",        SIT_DISPLAY_DEBUG_SETTINGS, "Information about xsettings" },
  { "opengl",          SIT_DISPLAY_DEBUG_OPENGL, "Information about OpenGL" },
  { "vulkan",          SIT_DISPLAY_DEBUG_VULKAN, "Information about Vulkan" },
  { "selection",       SIT_DISPLAY_DEBUG_SELECTION, "Information about selections" },
  { "clipboard",       SIT_DISPLAY_DEBUG_CLIPBOARD, "Information about clipboards" },
  { "dmabuf",          SIT_DISPLAY_DEBUG_DMABUF, "Information about dmabuf buffers" },
  { "d3d12",           SIT_DISPLAY_DEBUG_D3D12, "Information about Direct3D12" },
  { "offload",         SIT_DISPLAY_DEBUG_OFFLOAD, "Information about subsurfaces and graphics offload" },

  { "linear",          SIT_DISPLAY_DEBUG_LINEAR, "Enable linear rendering" },
  { "hdr",             SIT_DISPLAY_DEBUG_HDR, "Force HDR rendering" },
  { "portals",         SIT_DISPLAY_DEBUG_PORTALS, "Force use of portals" },
  { "no-portals",      SIT_DISPLAY_DEBUG_NO_PORTALS, "Disable use of portals" },
  { "force-offload",   SIT_DISPLAY_DEBUG_FORCE_OFFLOAD, "Force graphics offload for all textures" },
  { "gl-debug",        SIT_DISPLAY_DEBUG_GL_DEBUG, "Insert debugging information in OpenGL" },
  { "gl-prefer-gl",    SIT_DISPLAY_DEBUG_GL_PREFER_GL, "Prefer GL over GLES API" },
  { "default-settings",SIT_DISPLAY_DEBUG_DEFAULT_SETTINGS, "Force default values for xsettings" },
  { "high-depth",      SIT_DISPLAY_DEBUG_HIGH_DEPTH, "Use high bit depth rendering if possible" },
  { "no-vsync",        SIT_DISPLAY_DEBUG_NO_VSYNC, "Repaint instantly (uses 100% CPU with animations)" },
  { "color-mgmt",      SIT_DISPLAY_DEBUG_COLOR_MANAGEMENT, "Enable color management" },
  { "session-mgmt",    SIT_DISPLAY_DEBUG_SESSION_MANAGEMENT, "Enable session management" },
};

static const SitDebugKey sit_feature_keys[] = {
  { "gl",         SIT_FEATURE_OPENGL,           "Disable OpenGL support" },
  { "gl-api",     SIT_FEATURE_GL_API,           "Disable non-GLES GL API" },
  { "gles-api",   SIT_FEATURE_GLES_API,         "Disable GLES GL API" },
  { "egl",        SIT_FEATURE_EGL,              "Disable EGL" },
  { "glx",        SIT_FEATURE_GLX,              "Disable GLX" },
  { "wgl",        SIT_FEATURE_WGL,              "Disable WGL" },
  { "vulkan",     SIT_FEATURE_VULKAN,           "Disable Vulkan support" },
  { "dmabuf",     SIT_FEATURE_DMABUF,           "Disable dmabuf support" },
  { "d3d11",      SIT_FEATURE_D3D11,            "Disable Direct3D 11" },
  { "d3d12",      SIT_FEATURE_D3D12,            "Disable Direct3D 12" },
  { "dcomp",      SIT_FEATURE_DCOMP,            "Disable Direct Composition" },
  { "offload",    SIT_FEATURE_OFFLOAD,          "Disable graphics offload" },
  { "threads",    SIT_FEATURE_THREADS,          "Disable threads where possible" },
  { "icon-nodes", SIT_FEATURE_ICON_NODES,       "Disable svg->node conversion for symbolic icons" },
};

static SitFeatures sit_features;

gboolean
sit_has_feature (SitFeatures features)
{
  return (features & sit_features) == features;
}

#ifdef G_HAS_CONSTRUCTORS
#ifdef G_DEFINE_CONSTRUCTOR_NEEDS_PRAGMA
#pragma G_DEFINE_CONSTRUCTOR_PRAGMA_ARGS(stash_and_unset_environment)
#endif
G_DEFINE_CONSTRUCTOR(stash_and_unset_environment)
#endif

static char *startup_notification_id = NULL;
static char *xdg_activation_token = NULL;

static void
stash_and_unset_environment (void)
{
  /* Copies environment variables and unsets them so they won't be inherited by
   * child processes and confuse things.
   *
   * Changing environment variables can be racy so we try to do this as early as
   * possible in the program flow and before any printing that might involve
   * environment variables.
   */
  struct {
    const char *key;
    char **dst;
  } vars[] = {
    { "DESKTOP_STARTUP_ID", &startup_notification_id },
    { "XDG_ACTIVATION_TOKEN", &xdg_activation_token },
  };
  size_t i;

  for (i = 0; i < G_N_ELEMENTS (vars); i++)
    *vars[i].dst = g_strdup (g_getenv (vars[i].key));

  for (i = 0; i < G_N_ELEMENTS (vars); i++)
    g_unsetenv (vars[i].key);

  for (i = 0; i < G_N_ELEMENTS (vars); i++)
    {
      if (*vars[i].dst == NULL)
        continue;

      if (!g_utf8_validate (*vars[i].dst, -1, NULL))
        {
          g_warning ("%s contains invalid UTF-8", vars[i].key);
          g_clear_pointer (vars[i].dst, g_free);
        }
    }
}

static gpointer
register_resources (gpointer dummy G_GNUC_UNUSED)
{
  _sit_display_register_resource ();

  return NULL;
}

static void
sit_display_ensure_resources (void)
{
  static GOnce register_resources_once = G_ONCE_INIT;

  g_once (&register_resources_once, register_resources, NULL);
}

guint
sit_parse_debug_var (const char        *variable,
                     const char        *docs,
                     const SitDebugKey *keys,
                     guint              nkeys)
{
  guint i;
  guint result = 0;
  const char *string;
  const char *p;
  const char *q;
  gboolean invert;
  gboolean help;

  string = g_getenv (variable);
  if (string == NULL)
    return 0;

  p = string;
  invert = FALSE;
  help = FALSE;

  while (*p)
    {
      q = strpbrk (p, ":;, \t");
      if (!q)
        q = p + strlen (p);

      if (3 == q - p && g_ascii_strncasecmp ("all", p, q - p) == 0)
        {
          invert = TRUE;
        }
      else if (4 == q - p && g_ascii_strncasecmp ("help", p, q - p) == 0)
        {
          help = TRUE;
        }
      else
        {
          for (i = 0; i < nkeys; i++)
            {
              if (strlen (keys[i].key) == q - p &&
                  g_ascii_strncasecmp (keys[i].key, p, q - p) == 0)
                {
                  result |= keys[i].value;
                  break;
                }
            }
          if (i == nkeys)
            sit_help_message ("Unrecognized value \"%.*s\". Try %s=help", (int) (q - p), p, variable);
         }

      p = q;
      if (*p)
        p++;
    }

  if (help)
    {
      int max_width = 4;
      for (i = 0; i < nkeys; i++)
        max_width = MAX (max_width, strlen (keys[i].key));
      max_width += 4;

      sit_help_message ("%s", docs);
      sit_help_message ("Supported %s values:", variable);
      for (i = 0; i < nkeys; i++)
        sit_help_message ("  %s%*s%s", keys[i].key, (int)(max_width - strlen (keys[i].key)), " ", keys[i].help);
      sit_help_message ("  %s%*s%s", "all", max_width - 3, " ", "Enable all values. Other given values are subtracted");
      sit_help_message ("  %s%*s%s", "help", max_width - 4, " ", "Print this help");
      sit_help_message ("\nMultiple values can be given, separated by : or space.");
    }

  if (invert)
    {
      guint all_flags = 0;

      for (i = 0; i < nkeys; i++)
        {
          all_flags |= keys[i].value;
        }

      result = all_flags & (~result);
    }

  return result;
}

void
sit_pre_parse (void)
{
  SitFeatures disabled_features;

  sit_display_initialized = TRUE;

  sit_display_ensure_resources ();

  _sit_debug_flags = sit_parse_debug_var ("SIT_DISPLAY_DEBUG",
      "SIT_DISPLAY_DEBUG can be set to values that make SIT print out different\n"
      "types of debugging information or change the behavior of SIT for\n"
      "debugging purposes.\n",
      sit_display_debug_keys,
      G_N_ELEMENTS (sit_display_debug_keys));

  disabled_features = sit_parse_debug_var ("SIT_DISABLE",
      "SIT_DISABLE can be set to values which cause SIT to disable\n"
      "certain features.\n",
      sit_feature_keys,
      G_N_ELEMENTS (sit_feature_keys));

  sit_features = SIT_ALL_FEATURES & ~disabled_features;

#ifndef G_HAS_CONSTRUCTORS
  stash_and_unset_environment ();
#endif

  sit_content_init_serializers ();
  sit_content_init_deserializers ();
}

/*< private >
 * sit_display_open_default:
 *
 * Opens the default display specified by command line arguments or
 * environment variables, sets it as the default display, and returns
 * it. If the default display has previously been set, simply returns
 * that. An internal function that should not be used by applications.
 *
 * Returns: (nullable) (transfer none): the default display, if it
 *   could be opened, otherwise %NULL.
 */
SitDisplay *
sit_display_open_default (void)
{
  SitDisplay *display;

  sit_ensure_initialized ();

  display = sit_display_get_default ();

  if (!display)
    display = sit_display_open (NULL);

  return display;
}

/*< private >
 * sit_get_startup_notification_id:
 *
 * Returns the original value of the XDG_ACTIVATION_TOKEN environment
 * variable if it was defined and valid, otherwise it returns the original
 * value of the DESKTOP_STARTUP_ID environment variable if it was defined
 * and valid, or %NULL if neither of them were defined and valid.
 *
 * Returns: (nullable) (transfer none): the original value of the
 *   XDG_ACTIVATION_TOKEN or DESKTOP_STARTUP_ID environment variable
 */
const char *
sit_get_startup_notification_id (void)
{
  if (xdg_activation_token)
    return xdg_activation_token;

  return startup_notification_id;
}

gboolean
sit_running_in_sandbox (void)
{
  return g_file_test ("/.flatpak-info", G_FILE_TEST_EXISTS);
}

#define DBUS_BUS_NAME "org.freedesktop.DBus"
#define DBUS_OBJECT_PATH "/org/freedesktop/DBus"
#define DBUS_BUS_INTERFACE "org.freedesktop.DBus"
#define PORTAL_BUS_NAME "org.freedesktop.portal.Desktop"
#define PORTAL_OBJECT_PATH "/org/freedesktop/portal/desktop"
#define PORTAL_HOST_REGISTRY_INTERFACE "org.freedesktop.host.portal.Registry"

static gboolean portals_disabled;
static GHashTable *disabled_portals = NULL;
static char *portals_app_id;

void
sit_display_disable_portals (const char **portal_interfaces)
{
  if (G_LIKELY (disabled_portals == NULL))
    disabled_portals = g_hash_table_new (g_str_hash, g_str_equal);

  for (unsigned int i = 0; portal_interfaces[i] != NULL; i++)
    {
      const char *interface_name = portal_interfaces[i];

      g_hash_table_add (disabled_portals, g_strdup (interface_name));
    }
}

void
sit_disable_all_portals (void)
{
  portals_disabled = TRUE;
}

void
sit_set_portals_app_id (const char *app_id)
{
  portals_app_id = g_strdup (app_id);
}

static gboolean
environment_has_portals (void)
{
  static gboolean cached = FALSE;
  static gboolean has_portals = FALSE;
  GDBusConnection *bus = NULL;
  GVariant *result = NULL;
  GVariantIter *activatable_names = NULL;
  const char *name = NULL;
  GError *error = NULL;

  if (cached)
    return has_portals;

  bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
  if (!bus)
    return FALSE;

  result = g_dbus_connection_call_sync (bus,
                                        DBUS_BUS_NAME,
                                        DBUS_OBJECT_PATH,
                                        DBUS_BUS_INTERFACE,
                                        "ListActivatableNames",
                                        NULL,
                                        G_VARIANT_TYPE ("(as)"),
                                        G_DBUS_CALL_FLAGS_NONE,
                                        25000,
                                        NULL,
                                        &error);
  g_object_unref (bus);
  if (error != NULL)
    {
      g_warning ("Cannot list activatable names: %s", error->message);
      g_clear_error (&error);
      return FALSE;
    }

  g_variant_get (result, "(as)", &activatable_names);
  while (g_variant_iter_next (activatable_names, "&s", &name))
    if (g_str_equal (name, PORTAL_BUS_NAME))
      {
        has_portals = TRUE;
        break;
      }
  g_variant_iter_free (activatable_names);
  g_variant_unref (result);

  cached = TRUE;
  return has_portals;
}

static gboolean
check_portal_interface (const char *portal_interface,
                        guint       min_version)
{
  static GHashTable *versions = NULL;
  GDBusConnection *bus = NULL;
  guint version = 0;
  gpointer val;
  GError *error = NULL;

  /* Portal versions start at 1, and we use 0 as marker
   * for unsupported interfaces.
   */
  min_version = MAX (min_version, 1);

  bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
  if (bus == NULL)
    return FALSE;

  if (!versions)
    versions = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);

  if (!g_hash_table_lookup_extended (versions, portal_interface, NULL, &val))
    {
      GVariant *result;

      result = g_dbus_connection_call_sync (bus,
                                            PORTAL_BUS_NAME,
                                            PORTAL_OBJECT_PATH,
                                            "org.freedesktop.DBus.Properties",
                                            "Get",
                                            g_variant_new ("(ss)", portal_interface, "version"),
                                            NULL,
                                            G_DBUS_CALL_FLAGS_NONE,
                                            25000,
                                            NULL,
                                            &error);

      if (error != NULL)
        {
          g_warning ("Cannot get portal %s version: %s", portal_interface, error->message);
          g_clear_error (&error);
          version = 0;
        }
      else
        {
          GVariant *v;

          g_variant_get (result, "(v)", &v);
          version = g_variant_get_uint32 (v);
          g_variant_unref (v);
          g_variant_unref (result);
        }

      val = GUINT_TO_POINTER (version);
      g_hash_table_insert (versions, g_strdup (portal_interface), val);
    }
  else
    {
      version = GPOINTER_TO_UINT (val);
    }

  g_object_unref (bus);

  return version >= min_version;
}

static void
ensure_portals_app_id_registered (void)
{
  char *app_id;
  GDBusConnection *bus;
  GVariantBuilder options_builder;

  if (!portals_app_id)
    return;

  app_id = g_steal_pointer (&portals_app_id);

  if (!check_portal_interface (PORTAL_HOST_REGISTRY_INTERFACE, 1))
    {
      g_free (app_id);
      return;
    }

  bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
  if (!bus)
    {
      g_free (app_id);
      return;
    }

  g_variant_builder_init (&options_builder, G_VARIANT_TYPE_VARDICT);

  g_dbus_connection_call (bus,
                          PORTAL_BUS_NAME,
                          PORTAL_OBJECT_PATH,
                          PORTAL_HOST_REGISTRY_INTERFACE,
                          "Register",
                          g_variant_new ("(sa{sv})", app_id, &options_builder),
                          NULL,
                          G_DBUS_CALL_FLAGS_NONE,
                          -1, NULL, NULL, NULL);

  g_free (app_id);
  g_object_unref (bus);
}

/* Here we decide whether we should use a given portal or not.
 * - If the SIT_DISPLAY_NOTE flags are set, they always win
 * - If we are in a sandbox, we always want to use portals
 * - Otherwise, we want to use the portal if it is available
 *
 * The upshot is: if this functions return true and using the
 * portal fails, we should treat it as an error, not fall back
 * to something else.
 */
gboolean
sit_display_should_use_portal (SitDisplay *display,
                               const char *portal_interface,
                               guint       min_version)
{
  gboolean sandboxed;

  if (sit_display_get_debug_flags (display) & SIT_DISPLAY_DEBUG_NO_PORTALS)
    return FALSE;

  if (sit_display_get_debug_flags (display) & SIT_DISPLAY_DEBUG_PORTALS)
    return TRUE;

  if (portals_disabled)
    return FALSE;

  if (disabled_portals != NULL &&
      g_hash_table_contains (disabled_portals, portal_interface))
    return FALSE;

  sandboxed = sit_running_in_sandbox ();
  if (sandboxed)
    return TRUE;

  if (!environment_has_portals ())
    return FALSE;

  if (!sandboxed)
    ensure_portals_app_id_registered ();

  if (portal_interface == NULL)
    return TRUE;

  return check_portal_interface (portal_interface, min_version);
}

PangoDirection
sit_unichar_direction (gunichar ch)
{
  FriBidiCharType fribidi_ch_type;

  G_STATIC_ASSERT (sizeof (FriBidiChar) == sizeof (gunichar));

  fribidi_ch_type = fribidi_get_bidi_type (ch);

  if (!FRIBIDI_IS_STRONG (fribidi_ch_type))
    return PANGO_DIRECTION_NEUTRAL;
  else if (FRIBIDI_IS_RTL (fribidi_ch_type))
    return PANGO_DIRECTION_RTL;
  else
    return PANGO_DIRECTION_LTR;
}

PangoDirection
sit_find_base_dir (const char *text,
                   int          length)
{
  PangoDirection dir = PANGO_DIRECTION_NEUTRAL;
  const char *p;

  g_return_val_if_fail (text != NULL || length == 0, PANGO_DIRECTION_NEUTRAL);

  p = text;
  while ((length < 0 || p < text + length) && *p)
    {
      gunichar wc = g_utf8_get_char (p);

      dir = sit_unichar_direction (wc);

      if (dir != PANGO_DIRECTION_NEUTRAL)
        break;

      p = g_utf8_next_char (p);
    }

  return dir;
}

void
sit_source_set_static_name_by_id (guint           tag,
                                  const char     *name)
{
  GSource *source;

  g_return_if_fail (tag > 0);

  source = g_main_context_find_source_by_id (NULL, tag);
  if (source == NULL)
    return;

  g_source_set_static_name (source, name);
}
