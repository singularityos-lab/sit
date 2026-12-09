/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2000 Red Hat, Inc.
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

#include "sitdisplayconfig.h"
#include "sitdisplaymanagerprivate.h"
#include "sitdisplaydisplayprivate.h"
#include "sitkeysprivate.h"
#include "sitdisplayprivate.h"
#include <glib/gi18n-lib.h>



#ifdef SIT_WINDOWING_BROADWAY
#include "broadway/sitdisplayprivate-broadway.h"
#endif



#ifdef SIT_WINDOWING_WAYLAND
#include "wayland/sitdisplay-wayland.h"
#endif

/**
 * SitDisplayManager:
 *
 * Offers notification when displays appear or disappear.
 *
 * `SitDisplayManager` is a singleton object.
 *
 * You can use [func@Sit.DisplayManager.get] to obtain the `SitDisplayManager`
 * singleton, but that should be rarely necessary. Typically, initializing
 * SIT opens a display that you can work with without ever accessing the
 * `SitDisplayManager`.
 *
 * The SIT library can be built with support for multiple backends.
 * The `SitDisplayManager` object determines which backend is used
 * at runtime.
 *
 * In the rare case that you need to influence which of the backends
 * is being used, you can use [func@Sit.set_allowed_backends]. Note
 * that you need to call this function before initializing SIT.
 *
 * ## Backend-specific code
 *
 * When writing backend-specific code that is supposed to work with
 * multiple SIT backends, you have to consider both compile time and
 * runtime. At compile time, use the `SIT_WINDOWING_WAYLAND`
 * macros, etc. to find out which backends are present in the SIT library
 * you are building your application against. At runtime, use type-check
 * macros like SIT_IS_WAYLAND_DISPLAY() to find out which backend is in use:
 *
 * ```c
 * #ifdef SIT_WINDOWING_WAYLAND
 *   if (SIT_IS_WAYLAND_DISPLAY (display))
 *     {
 *       // make Wayland-specific calls here
 *     }
 *   else
 * #endif
 *   g_error ("Unsupported SIT backend");
 * ```
 */

enum {
  PROP_0,
  PROP_DEFAULT_DISPLAY
};

enum {
  DISPLAY_OPENED,
  LAST_SIGNAL
};

static void sit_display_manager_set_property (GObject                *object,
                                              guint                   prop_id,
                                              const GValue           *value,
                                              GParamSpec             *pspec);
static void sit_display_manager_get_property (GObject                *object,
                                              guint                   prop_id,
                                              GValue                 *value,
                                              GParamSpec             *pspec);

static guint signals[LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE (SitDisplayManager, sit_display_manager, G_TYPE_OBJECT)

static void
sit_display_manager_class_init (SitDisplayManagerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->set_property = sit_display_manager_set_property;
  object_class->get_property = sit_display_manager_get_property;

  /**
   * SitDisplayManager::display-opened:
   * @manager: the object on which the signal is emitted
   * @display: the opened display
   *
   * Emitted when a display is opened.
   */
  signals[DISPLAY_OPENED] =
    g_signal_new (g_intern_static_string ("display-opened"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitDisplayManagerClass, display_opened),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  1,
                  SIT_TYPE_DISPLAY);

  /**
   * SitDisplayManager:default-display:
   *
   * The default display.
   */
  g_object_class_install_property (object_class,
                                   PROP_DEFAULT_DISPLAY,
                                   g_param_spec_object ("default-display", NULL, NULL,
                                                        SIT_TYPE_DISPLAY,
                                                        G_PARAM_READWRITE|G_PARAM_STATIC_STRINGS));
}

static void
sit_display_manager_init (SitDisplayManager *manager)
{
}

static void
sit_display_manager_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  switch (prop_id)
    {
    case PROP_DEFAULT_DISPLAY:
      sit_display_manager_set_default_display (SIT_DISPLAY_MANAGER (object),
                                               g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_display_manager_get_property (GObject      *object,
                                  guint         prop_id,
                                  GValue       *value,
                                  GParamSpec   *pspec)
{
  switch (prop_id)
    {
    case PROP_DEFAULT_DISPLAY:
      g_value_set_object (value,
                          sit_display_manager_get_default_display (SIT_DISPLAY_MANAGER (object)));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static const char *allowed_backends;

/**
 * sit_set_allowed_backends:
 * @backends: a comma-separated list of backends
 *
 * Sets a list of backends that SIT should try to use.
 *
 * This can be useful if your application does not
 * work with certain SIT backends.
 *
 * By default, SIT tries all included backends.
 *
 * For example:
 *
 * ```c
 * sit_set_allowed_backends ("wayland,*");
 * ```
 *
 * instructs SIT to try the Wayland backend first, and then all others.
 *
 * If the `SIT_BACKEND` environment variable is set, it determines
 * what backends are tried in what order, while still respecting the
 * set of allowed backends that are specified by this function.
 *
 * The possible backend names are:
 *
 *   - `broadway`
 *   - `wayland`
 *
 * You can also include a `*` in the list to try all remaining backends.
 *
 * This call must happen prior to functions that open a display, such
 * as [func@Sit.Display.open], `sit_init()`, or `sit_init_check()`
 * in order to take effect.
 */
void
sit_set_allowed_backends (const char *backends)
{
  allowed_backends = g_strdup (backends);
}

typedef struct _SitBackend SitBackend;

struct _SitBackend {
  const char *name;
  SitDisplay * (* open_display) (const char *name);
};

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitBackend sit_backends[] = {
#ifdef SIT_WINDOWING_WAYLAND
  { "wayland",  _sit_wayland_display_open },
#endif
#ifdef SIT_WINDOWING_BROADWAY
  { "broadway", _sit_broadway_display_open },
#endif
  /* NULL-terminating this array so we can use commas above */
  { NULL, NULL }
};

G_GNUC_END_IGNORE_DEPRECATIONS

/**
 * sit_display_manager_get:
 *
 * Gets the singleton `SitDisplayManager` object.
 *
 * When called for the first time, this function consults the
 * `SIT_BACKEND` environment variable to find out which of the
 * supported SIT backends to use (in case SIT has been compiled
 * with multiple backends).
 *
 * Applications can use [func@set_allowed_backends] to limit what
 * backends will be used.
 *
 * Returns: (transfer none): The global `SitDisplayManager` singleton
 */
SitDisplayManager*
sit_display_manager_get (void)
{
  static SitDisplayManager *manager = NULL;

  sit_ensure_initialized ();

  if (manager == NULL)
    manager = g_object_new (SIT_TYPE_DISPLAY_MANAGER, NULL);

  return manager;
}

/**
 * sit_display_manager_get_default_display:
 * @manager: a `SitDisplayManager`
 *
 * Gets the default `SitDisplay`.
 *
 * Returns: (nullable) (transfer none): a `SitDisplay`
 */
SitDisplay *
sit_display_manager_get_default_display (SitDisplayManager *manager)
{
  return manager->default_display;
}

/**
 * sit_display_get_default:
 *
 * Gets the default `SitDisplay`.
 *
 * This is a convenience function for:
 *
 *     sit_display_manager_get_default_display (sit_display_manager_get ())
 *
 * Returns: (nullable) (transfer none): a `SitDisplay`, or %NULL if
 *   there is no default display
 */
SitDisplay *
sit_display_get_default (void)
{
  if (!sit_display_is_initialized ())
    return NULL;

  return sit_display_manager_get_default_display (sit_display_manager_get ());
}

/**
 * sit_display_manager_set_default_display:
 * @manager: a `SitDisplayManager`
 * @display: a `SitDisplay`
 *
 * Sets @display as the default display.
 */
void
sit_display_manager_set_default_display (SitDisplayManager *manager,
                                         SitDisplay        *display)
{
  manager->default_display = display;

  if (display)
    SIT_DISPLAY_GET_CLASS (display)->make_default (display);

  g_object_notify (G_OBJECT (manager), "default-display");
}

/**
 * sit_display_manager_list_displays:
 * @manager: a `SitDisplayManager`
 *
 * List all currently open displays.
 *
 * Returns: (transfer container) (element-type SitDisplay): a newly
 *   allocated `GSList` of `SitDisplay` objects
 */
GSList *
sit_display_manager_list_displays (SitDisplayManager *manager)
{
  return g_slist_copy (manager->displays);
}

/**
 * sit_display_manager_open_display:
 * @manager: a `SitDisplayManager`
 * @name: (nullable): the name of the display to open
 *
 * Opens a display.
 *
 * Returns: (nullable) (transfer none): a `SitDisplay`, or %NULL
 *   if the display could not be opened
 */
SitDisplay *
sit_display_manager_open_display (SitDisplayManager *manager,
                                  const char        *name)
{
  const char *backend_list;
  SitDisplay *display;
  char **backends;
  int i, j;
  gboolean allow_any;

  if (allowed_backends == NULL)
    allowed_backends = "*";
  allow_any = strstr (allowed_backends, "*") != NULL;

  backend_list = g_getenv ("SIT_BACKEND");
  if (backend_list == NULL)
    backend_list = allowed_backends;
  else if (g_strcmp0 (backend_list, "help") == 0)
    {
      fprintf (stderr, "Supported SIT backends:");
      for (i = 0; sit_backends[i].name != NULL; i++)
        fprintf (stderr, " %s", sit_backends[i].name);
      fprintf (stderr, "\n");

      backend_list = allowed_backends;
    }
  backends = g_strsplit (backend_list, ",", 0);

  display = NULL;

  for (i = 0; display == NULL && backends[i] != NULL; i++)
    {
      const char *backend = backends[i];
      gboolean any = g_str_equal (backend, "*");
      gboolean found = FALSE;

      if (!allow_any && !any && !strstr (allowed_backends, backend))
        {
          SIT_DISPLAY_NOTE (MISC, "Skipping %s backend", backend);
          continue;
        }

      for (j = 0; sit_backends[j].name != NULL; j++)
        {
          if (g_str_equal (backend, sit_backends[j].name))
            found = TRUE;

          if ((any && allow_any) ||
              (any && strstr (allowed_backends, sit_backends[j].name)) ||
              g_str_equal (backend, sit_backends[j].name))
            {
              SIT_DISPLAY_NOTE (MISC, "Trying %s backend", sit_backends[j].name);
              display = sit_backends[j].open_display (name);
              if (display)
                {
                  SIT_DISPLAY_NOTE (MISC, "Using %s display %s", sit_backends[j].name, sit_display_get_name (display));
                  break;
                }
            }
        }

      if (!found && !any && !display)
        g_warning ("No such backend: %s", backend);
    }

  g_strfreev (backends);

  return display;
}

void
_sit_display_manager_add_display (SitDisplayManager *manager,
                                  SitDisplay        *display)
{
  if (manager->displays == NULL)
    sit_display_manager_set_default_display (manager, display);

  manager->displays = g_slist_prepend (manager->displays, display);

  g_signal_emit (manager, signals[DISPLAY_OPENED], 0, display);
}

/* NB: This function can be called multiple times per display. */
void
_sit_display_manager_remove_display (SitDisplayManager *manager,
                                     SitDisplay        *display)
{
  manager->displays = g_slist_remove (manager->displays, display);

  if (manager->default_display == display)
    {
      if (manager->displays)
        sit_display_manager_set_default_display (manager, manager->displays->data);
      else
        sit_display_manager_set_default_display (manager, NULL);
    }
}
