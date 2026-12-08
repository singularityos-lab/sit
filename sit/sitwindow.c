/* GTK - The GIMP Toolkit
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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitwindowprivate.h"
#include "sitextras.h"

#include "sitaccessibleprivate.h"
#include "sitapplicationprivate.h"
#include "sitbox.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sitcheckbutton.h"
#include "sitcssshadowvalueprivate.h"
#include "sitdroptargetasync.h"
#include "siteventcontrollerlegacy.h"
#include "siteventcontrollerkey.h"
#include "siteventcontrollermotion.h"
#include "sitgestureclick.h"
#include "sitheaderbar.h"
#include "siticontheme.h"
#include <glib/gi18n-lib.h>
#include "sitmain.h"
#include "sitmarshalers.h"
#include "deprecated/sitmessagedialog.h"
#include "sitpointerfocusprivate.h"
#include "sitprivate.h"
#include "sitroot.h"
#include "sitnativeprivate.h"
#include "sitsettings.h"
#include "sitshortcut.h"
#include "sitshortcutcontrollerprivate.h"
#include "sitshortcutmanager.h"
#include "sitshortcuttrigger.h"
#include "sitsizerequest.h"
#include "sitsnapshot.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitwindowgroup.h"
#include "sitpopovermenubarprivate.h"
#include "sitcssboxesimplprivate.h"
#include "sittooltipprivate.h"
#include "sitmenubutton.h"

#include "inspector/window.h"

#include "gdk/gdkprofilerprivate.h"
#include "gdk/gdksurfaceprivate.h"
#include "gdk/gdktextureprivate.h"
#include "gdk/gdktoplevelprivate.h"

#include "gsk/gskrendererprivate.h"
#include "gsk/gskroundedrectprivate.h"

#include <cairo-gobject.h>
#include <errno.h>
#include <graphene.h>
#include <limits.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

#ifdef GDK_WINDOWING_X11
#include "x11/gdkx.h"
#endif

#ifdef GDK_WINDOWING_WIN32
#include "win32/gdkwin32.h"
#endif

#ifdef GDK_WINDOWING_WAYLAND
#include "wayland/gdkwayland.h"
#include "wayland/gdkdisplay-wayland.h"
#endif

#ifdef GDK_WINDOWING_MACOS
#include "macos/gdkmacos.h"
#endif

#ifdef GDK_WINDOWING_BROADWAY
#include "broadway/gdkbroadway.h"
#endif

#define GDK_ARRAY_ELEMENT_TYPE SitWidget *
#define GDK_ARRAY_TYPE_NAME SitWidgetStack
#define GDK_ARRAY_NAME sit_widget_stack
#define GDK_ARRAY_FREE_FUNC g_object_unref
#define GDK_ARRAY_PREALLOC 16
#include "gdk/gdkarrayimpl.c"

/**
 * SitWindow:
 *
 * A toplevel window which can contain other widgets.
 *
 * <picture>
 *   <source srcset="window-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitWindow" src="window.png">
 * </picture>
 *
 * Windows normally have decorations that are under the control
 * of the windowing system and allow the user to manipulate the window
 * (resize it, move it, close it,...).
 *
 * # SitWindow as SitBuildable
 *
 * The `SitWindow` implementation of the [iface@Sit.Buildable] interface supports
 * setting a child as the titlebar by specifying “titlebar” as the “type”
 * attribute of a `<child>` element.
 *
 * # Shortcuts and Gestures
 *
 * `SitWindow` supports the following keyboard shortcuts:
 *
 * - <kbd>F10</kbd> activates the menubar, if present.
 * - <kbd>Alt</kbd> makes the mnemonics visible while pressed.
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.Window::activate-default]
 * - [signal@Sit.Window::activate-focus]
 * - [signal@Sit.Window::enable-debugging]
 *
 * # Actions
 *
 * `SitWindow` defines a set of built-in actions:
 *
 * - `default.activate` activates the default widget.
 * - `window.minimize` minimizes the window.
 * - `window.toggle-maximized` maximizes or restores the window.
 * - `window.close` closes the window.
 *
 * # CSS nodes
 *
 * ```
 * window.background [.csd / .solid-csd / .ssd] [.maximized / .fullscreen / .tiled]
 * ├── <child>
 * ╰── <titlebar child>.titlebar [.default-decoration]
 * ```
 *
 * `SitWindow` has a main CSS node with name window and style class .background.
 *
 * Style classes that are typically used with the main CSS node are .csd (when
 * client-side decorations are in use), .solid-csd (for client-side decorations
 * without invisible borders), .ssd (used by mutter when rendering server-side
 * decorations). SitWindow also represents window states with the following
 * style classes on the main node: .maximized, .fullscreen, .tiled (when supported,
 * also .tiled-top, .tiled-left, .tiled-right, .tiled-bottom).
 *
 * `SitWindow` subclasses often add their own discriminating style classes,
 * such as .dialog, .popup or .tooltip.
 *
 * Generally, some CSS properties don't make sense on the toplevel window node,
 * such as margins or padding. When client-side decorations without invisible
 * borders are in use (i.e. the .solid-csd style class is added to the
 * main window node), the CSS border of the toplevel window is used for
 * resize drags. In the .csd case, the shadow area outside of the window
 * can be used to resize it.
 *
 * `SitWindow` adds the .titlebar and .default-decoration style classes to the
 * widget that is added as a titlebar child.
 *
 * # Accessibility
 *
 * `SitWindow` uses the [enum@Sit.AccessibleRole.window] role.
 *
 * From GTK 4.12 to 4.18, it used the [enum@Sit.AccessibleRole.application] role.
 */

#define MENU_BAR_ACCEL GDK_KEY_F10
#define RESIZE_HANDLE_SIZE 12 /* Width of resize borders */
#define RESIZE_HANDLE_CORNER_SIZE 24 /* How resize corners extend */
#define MNEMONICS_DELAY 300 /* ms */
#define NO_CONTENT_CHILD_NAT 200 /* ms */
#define VISIBLE_FOCUS_DURATION 3 /* s */


/* In case the content (excluding header bar and shadows) of the window
 * would be empty, either because there is no visible child widget or only an
 * empty container widget, we use NO_CONTENT_CHILD_NAT as natural width/height
 * instead.
 */

typedef struct _SitWindowGeometryInfo SitWindowGeometryInfo;

typedef struct
{
  SitWidget             *child;

  SitWidget             *default_widget;
  SitWidget             *focus_widget;
  SitWidget             *move_focus_widget;
  SitWindow             *transient_parent;
  SitWindowGeometryInfo *geometry_info;
  SitWindowGroup        *group;
  GdkDisplay            *display;
  SitApplication        *application;

  int default_width;
  int default_height;

  char    *startup_id;
  char    *title;

  guint    keys_changed_handler;

  guint32  initial_timestamp;

  guint    mnemonics_display_timeout_id;

  guint    focus_visible_timeout;

  int      scale;

  int title_height;
  SitWidget *title_box;
  SitWidget *titlebar;
  SitWidget *key_press_focus;

  SitWidget *sit_border_widget;
  cairo_region_t *sit_input_region;
  GskRoundedRect sit_input_box;
  double sit_input_x;
  double sit_input_y;
  int sit_input_width;
  int sit_input_height;
  guint sit_input_edges;
  SitBorder sit_input_handle;

  GdkMonitor *initial_fullscreen_monitor;
  guint      edge_constraints;

  GdkToplevelState state;

  /* The following flags are initially TRUE (before a window is mapped).
   * They cause us to compute a configure request that involves
   * default-only parameters. Once mapped, we set them to FALSE.
   * Then we set them to TRUE again on unmap (for position)
   * and on unrealize (for size).
   */
  guint    need_default_size         : 1;

  guint    decorated                 : 1;
  guint    deletable                 : 1;
  guint    destroy_with_parent       : 1;
  guint    minimize_initially        : 1;
  guint    is_active                 : 1;
  guint    mnemonics_visible         : 1;
  guint    focus_visible             : 1;
  guint    modal                     : 1;
  guint    resizable                 : 1;
  guint    transient_parent_group    : 1;
  guint    client_decorated          : 1; /* Decorations drawn client-side */
  guint    use_client_shadow         : 1; /* Decorations use client-side shadows */
  guint    maximized                 : 1;
  guint    is_set_maximized          : 1;
  guint    suspended                 : 1;
  guint    fullscreen                : 1;
  guint    is_set_fullscreen         : 1;
  guint    tiled                     : 1;

  guint    hide_on_close             : 1;
  guint    in_emit_close_request     : 1;
  guint    move_focus                : 1;
  guint    unset_default             : 1;
  guint    in_present                : 1;

  SitGesture *click_gesture;
  SitEventController *application_shortcut_controller;

  GdkSurface  *surface;
  GskRenderer *renderer;

  GList *foci;

  SitConstraintSolver *constraint_solver;

  int surface_width;
  int surface_height;

  SitWindowGravity gravity;

  GdkCursor *resize_cursor;

  SitEventController *menubar_controller;
} SitWindowPrivate;

enum {
  SET_FOCUS,
  ACTIVATE_FOCUS,
  ACTIVATE_DEFAULT,
  KEYS_CHANGED,
  ENABLE_DEBUGGING,
  CLOSE_REQUEST,
  LAST_SIGNAL
};

enum {
  PROP_0,

  /* Normal Props */
  PROP_TITLE,
  PROP_RESIZABLE,
  PROP_MODAL,
  PROP_DEFAULT_WIDTH,
  PROP_DEFAULT_HEIGHT,
  PROP_DESTROY_WITH_PARENT,
  PROP_HIDE_ON_CLOSE,
  PROP_ICON_NAME,
  PROP_DISPLAY,
  PROP_DECORATED,
  PROP_DELETABLE,
  PROP_TRANSIENT_FOR,
  PROP_APPLICATION,
  PROP_DEFAULT_WIDGET,
  PROP_FOCUS_WIDGET,
  PROP_CHILD,
  PROP_TITLEBAR,
  PROP_HANDLE_MENUBAR_ACCEL,
  PROP_GRAVITY,

  /* Readonly properties */
  PROP_IS_ACTIVE,
  PROP_SUSPENDED,

  /* Writeonly properties */
  PROP_STARTUP_ID,

  PROP_MNEMONICS_VISIBLE,
  PROP_FOCUS_VISIBLE,

  PROP_MAXIMIZED,
  PROP_FULLSCREENED,

  LAST_ARG
};

static GParamSpec *window_props[LAST_ARG] = { NULL, };

/* Must be kept in sync with GdkSurfaceEdge ! */
typedef enum
{
  SIT_WINDOW_REGION_EDGE_NW,
  SIT_WINDOW_REGION_EDGE_N,
  SIT_WINDOW_REGION_EDGE_NE,
  SIT_WINDOW_REGION_EDGE_W,
  SIT_WINDOW_REGION_EDGE_E,
  SIT_WINDOW_REGION_EDGE_SW,
  SIT_WINDOW_REGION_EDGE_S,
  SIT_WINDOW_REGION_EDGE_SE,
  SIT_WINDOW_REGION_CONTENT,
} SitWindowRegion;

typedef struct
{
  char      *icon_name;
  guint      realized : 1;
  guint      using_default_icon : 1;
  guint      using_themed_icon : 1;
} SitWindowIconInfo;

typedef struct {
  GdkGeometry    geometry; /* Last set of geometry hints we set */
  GdkSurfaceHints flags;
  GdkRectangle   configure_request;
} SitWindowLastGeometryInfo;

struct _SitWindowGeometryInfo
{
  SitWindowLastGeometryInfo last;
};

static void sit_window_constructed        (GObject           *object);
static void sit_window_dispose            (GObject           *object);
static void sit_window_finalize           (GObject           *object);
static void sit_window_show               (SitWidget         *widget);
static void sit_window_hide               (SitWidget         *widget);
static void sit_window_map                (SitWidget         *widget);
static void sit_window_unmap              (SitWidget         *widget);
static void sit_window_realize            (SitWidget         *widget);
static void sit_window_unrealize          (SitWidget         *widget);
static void sit_window_size_allocate      (SitWidget         *widget,
                                           int                width,
                                           int                height,
                                           int                  baseline);
static gboolean sit_window_close_request  (SitWindow         *window);
static gboolean sit_window_handle_focus   (SitWidget         *widget,
                                           GdkEvent          *event,
                                           double             x,
                                           double             y);
static gboolean sit_window_key_pressed    (SitWidget         *widget,
                                           guint              keyval,
                                           guint              keycode,
                                           GdkModifierType    state,
                                           gpointer           data);
static gboolean sit_window_key_released   (SitWidget         *widget,
                                           guint              keyval,
                                           guint              keycode,
                                           GdkModifierType    state,
                                           gpointer           data);

static void     surface_state_changed     (SitWidget          *widget);
static void     surface_size_changed      (SitWidget          *widget,
                                           int                 width,
                                           int                 height);
static gboolean surface_render            (GdkSurface         *surface,
                                           cairo_region_t     *region,
                                           SitWidget          *widget);
static gboolean surface_event             (GdkSurface         *surface,
                                           GdkEvent           *event,
                                           SitWidget          *widget);
static void     after_paint               (GdkFrameClock      *clock,
                                           SitWindow          *window);

static int sit_window_focus              (SitWidget        *widget,
				           SitDirectionType  direction);
static void sit_window_move_focus         (SitWidget         *widget,
                                           SitDirectionType   dir);

static void sit_window_real_activate_default (SitWindow         *window);
static void sit_window_real_activate_focus   (SitWindow         *window);
static void sit_window_keys_changed          (SitWindow         *window);
static gboolean sit_window_enable_debugging  (SitWindow         *window,
                                              gboolean           toggle);
static void sit_window_unset_transient_for         (SitWindow  *window);
static void sit_window_transient_parent_realized   (SitWidget  *parent,
						    SitWidget  *window);
static void sit_window_transient_parent_unrealized (SitWidget  *parent,
						    SitWidget  *window);

static SitWindowGeometryInfo* sit_window_get_geometry_info         (SitWindow    *window,
                                                                    gboolean      create);

static void     sit_window_set_default_size_internal (SitWindow    *window,
                                                      gboolean      change_width,
                                                      int           width,
                                                      gboolean      change_height,
                                                      int           height);

static void     update_themed_icon                    (SitWindow    *window);
static GList   *icon_list_from_theme                  (SitWindow    *window,
						       const char   *name);
static void     sit_window_realize_icon               (SitWindow    *window);
static void     sit_window_unrealize_icon             (SitWindow    *window);
static void     update_window_actions                 (SitWindow    *window);
static void     get_shadow_width                      (SitWindow    *window,
                                                       SitBorder    *shadow_width);

static gboolean    sit_window_activate_menubar        (SitWidget    *widget,
                                                       GVariant     *args,
                                                       gpointer      unused);
#ifdef GDK_WINDOWING_X11
static void        sit_window_on_theme_variant_changed (SitSettings *settings,
                                                        GParamSpec  *pspec,
                                                        SitWindow   *window);
#endif
static void        sit_window_set_theme_variant         (SitWindow  *window);

static void sit_window_activate_default_activate (SitWidget *widget,
                                                  const char *action_name,
                                                  GVariant *parameter);
static void sit_window_activate_minimize (SitWidget  *widget,
                                          const char *action_name,
                                          GVariant   *parameter);
static void sit_window_activate_toggle_maximized (SitWidget  *widget,
                                                  const char *name,
                                                  GVariant   *parameter);
static void sit_window_activate_close (SitWidget  *widget,
                                       const char *action_name,
                                       GVariant   *parameter);

static void _sit_window_set_is_active (SitWindow *window,
			               gboolean   is_active);
static void sit_window_present_toplevel (SitWindow *window);
static void sit_window_update_toplevel (SitWindow         *window,
                                        GdkToplevelLayout *layout);

static void sit_window_release_application (SitWindow *window);

static GListStore  *toplevel_list = NULL;
static guint        window_signals[LAST_SIGNAL] = { 0 };
static char        *default_icon_name = NULL;
static gboolean     disable_startup_notification = FALSE;

static GQuark       quark_gtk_window_icon_info = 0;

static SitBuildableIface *parent_buildable_iface;

static void sit_window_set_property (GObject         *object,
				     guint            prop_id,
				     const GValue    *value,
				     GParamSpec      *pspec);
static void sit_window_get_property (GObject         *object,
				     guint            prop_id,
				     GValue          *value,
				     GParamSpec      *pspec);

/* SitBuildable */
static void     sit_window_buildable_interface_init         (SitBuildableIface  *iface);
static void     sit_window_buildable_add_child              (SitBuildable       *buildable,
                                                             SitBuilder         *builder,
                                                             GObject            *child,
                                                             const char         *type);

static void             sit_window_shortcut_manager_interface_init      (SitShortcutManagerInterface *iface);
/* SitRoot */
static void             sit_window_root_interface_init (SitRootInterface *iface);
static void             sit_window_native_interface_init  (SitNativeInterface  *iface);

static void             sit_window_accessible_interface_init (SitAccessibleInterface *iface);


static void ensure_state_flag_backdrop (SitWidget *widget);
static void unset_titlebar (SitWindow *window);

#define INCLUDE_CSD_SIZE 1
#define EXCLUDE_CSD_SIZE -1

static void
sit_window_update_csd_size (SitWindow *window,
                            int       *width,
                            int       *height,
                            int        apply);

static void unset_fullscreen_monitor (SitWindow *window);

G_DEFINE_TYPE_WITH_CODE (SitWindow, sit_window, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitWindow)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE,
						sit_window_accessible_interface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
						sit_window_buildable_interface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_NATIVE,
						sit_window_native_interface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SHORTCUT_MANAGER,
						sit_window_shortcut_manager_interface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ROOT,
						sit_window_root_interface_init))

static SitAccessibleInterface *parent_accessible_iface;

static gboolean
sit_window_accessible_get_platform_state (SitAccessible              *self,
                                          SitAccessiblePlatformState  state)
{
  switch (state)
    {
    case SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSABLE:
    case SIT_ACCESSIBLE_PLATFORM_STATE_FOCUSED:
      return parent_accessible_iface->get_platform_state (self, state);
    case SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE:
      return sit_window_is_active (SIT_WINDOW (self));
    default:
      g_assert_not_reached ();
    }
}

static void
sit_window_accessible_interface_init (SitAccessibleInterface *iface)
{
  parent_accessible_iface = g_type_interface_peek_parent (iface);
  iface->get_at_context = parent_accessible_iface->get_at_context;
  iface->get_platform_state = sit_window_accessible_get_platform_state;
}

static void
add_tab_bindings (SitWidgetClass   *widget_class,
		  GdkModifierType   modifiers,
		  SitDirectionType  direction)
{
  SitShortcut *shortcut;

  shortcut = sit_shortcut_new_with_arguments (
                 sit_alternative_trigger_new (sit_keyval_trigger_new (GDK_KEY_Tab, modifiers),
                                              sit_keyval_trigger_new (GDK_KEY_KP_Tab, modifiers)),
                 sit_signal_action_new ("move-focus"),
                 "(i)", direction);

  sit_widget_class_add_shortcut (widget_class, shortcut);

  g_object_unref (shortcut);
}

static void
add_arrow_bindings (SitWidgetClass   *widget_class,
		    guint             keysym,
		    SitDirectionType  direction)
{
  guint keypad_keysym = keysym - GDK_KEY_Left + GDK_KEY_KP_Left;

  sit_widget_class_add_binding_signal (widget_class, keysym, 0,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keysym, GDK_CONTROL_MASK,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keypad_keysym, 0,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keypad_keysym, GDK_CONTROL_MASK,
                                       "move-focus",
                                       "(i)",
                                       direction);
}

static guint32
extract_time_from_startup_id (const char * startup_id)
{
  char *timestr = g_strrstr (startup_id, "_TIME");
  guint32 retval = GDK_CURRENT_TIME;

  if (timestr)
    {
      char *end;
      guint32 timestamp;

      /* Skip past the "_TIME" part */
      timestr += 5;

      end = NULL;
      errno = 0;
      timestamp = g_ascii_strtoull (timestr, &end, 0);
      if (errno == 0 && end != timestr)
        retval = timestamp;
    }

  return retval;
}

static gboolean
startup_id_is_fake (const char * startup_id)
{
  return strncmp (startup_id, "_TIME", 5) == 0;
}

static void
sit_window_measure (SitWidget      *widget,
                    SitOrientation  orientation,
                    int             for_size,
                    int            *minimum,
                    int            *natural,
                    int            *minimum_baseline,
                    int            *natural_baseline)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *child = priv->child;
  gboolean has_size_request = sit_widget_has_size_request (widget);
  int title_for_size = for_size;
  int title_min_size = 0;
  int title_nat_size = 0;
  int child_for_size = for_size;
  int child_min_size = 0;
  int child_nat_size = 0;

  if (priv->decorated && !priv->fullscreen)
    {
      if (priv->title_box != NULL &&
          sit_widget_get_visible (priv->title_box) &&
          sit_widget_get_child_visible (priv->title_box))
        {
          if (orientation == SIT_ORIENTATION_HORIZONTAL && for_size >= 0 &&
              child != NULL && sit_widget_get_visible (child))
            {
              SitRequestedSize sizes[2];

              sit_widget_measure (priv->title_box,
                                  SIT_ORIENTATION_VERTICAL,
                                  -1,
                                  &sizes[0].minimum_size, &sizes[0].natural_size,
                                  NULL, NULL);
              sit_widget_measure (child,
                                  SIT_ORIENTATION_VERTICAL,
                                  -1,
                                  &sizes[1].minimum_size, &sizes[1].natural_size,
                                  NULL, NULL);
              for_size -= sizes[0].minimum_size + sizes[1].minimum_size;
              for_size = sit_distribute_natural_allocation (for_size, 2, sizes);
              title_for_size = sizes[0].minimum_size;
              child_for_size = sizes[1].minimum_size + for_size;
            }

          sit_widget_measure (priv->title_box,
                              orientation,
                              title_for_size,
                              &title_min_size, &title_nat_size,
                              NULL, NULL);
        }
    }

  if (child != NULL && sit_widget_get_visible (child))
    {
      sit_widget_measure (child,
                          orientation,
                          child_for_size,
                          &child_min_size, &child_nat_size,
                          NULL, NULL);

      if (child_nat_size == 0 && !has_size_request)
        child_nat_size = NO_CONTENT_CHILD_NAT;
    }
  else if (!has_size_request)
    {
      child_nat_size = NO_CONTENT_CHILD_NAT;
    }

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      *minimum = MAX (title_min_size, child_min_size);
      *natural = MAX (title_nat_size, child_nat_size);
    }
  else
    {
      *minimum = title_min_size + child_min_size;
      *natural = title_nat_size + child_nat_size;
    }
}

static void
sit_window_compute_expand (SitWidget *widget,
                           gboolean  *hexpand,
                           gboolean  *vexpand)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->child)
    {
      *hexpand = sit_widget_compute_expand (priv->child, SIT_ORIENTATION_HORIZONTAL);
      *vexpand = sit_widget_compute_expand (priv->child, SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      *hexpand = FALSE;
      *vexpand = FALSE;
    }
}

static SitSizeRequestMode
sit_window_get_request_mode (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->child)
    return sit_widget_get_request_mode (priv->child);
  else
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static GdkGravity
get_gdk_gravity (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  switch (priv->gravity)
    {
    case SIT_WINDOW_GRAVITY_TOP_LEFT:
      return GDK_GRAVITY_NORTH_WEST;
    case SIT_WINDOW_GRAVITY_TOP:
      return GDK_GRAVITY_NORTH;
    case SIT_WINDOW_GRAVITY_TOP_RIGHT:
      return GDK_GRAVITY_NORTH_EAST;
    case SIT_WINDOW_GRAVITY_LEFT:
      return GDK_GRAVITY_WEST;
    case SIT_WINDOW_GRAVITY_CENTER:
      return GDK_GRAVITY_CENTER;
    case SIT_WINDOW_GRAVITY_RIGHT:
      return GDK_GRAVITY_EAST;
    case SIT_WINDOW_GRAVITY_BOTTOM_LEFT:
      return GDK_GRAVITY_SOUTH_WEST;
    case SIT_WINDOW_GRAVITY_BOTTOM:
      return GDK_GRAVITY_SOUTH;
    case SIT_WINDOW_GRAVITY_BOTTOM_RIGHT:
      return GDK_GRAVITY_SOUTH_EAST;
    case SIT_WINDOW_GRAVITY_TOP_START:
      if (sit_widget_get_direction (SIT_WIDGET (window)) == SIT_TEXT_DIR_RTL)
        return GDK_GRAVITY_NORTH_EAST;
      else
        return GDK_GRAVITY_NORTH_WEST;
    case SIT_WINDOW_GRAVITY_TOP_END:
      if (sit_widget_get_direction (SIT_WIDGET (window)) == SIT_TEXT_DIR_RTL)
        return GDK_GRAVITY_NORTH_WEST;
      else
        return GDK_GRAVITY_NORTH_EAST;
    case SIT_WINDOW_GRAVITY_START:
      if (sit_widget_get_direction (SIT_WIDGET (window)) == SIT_TEXT_DIR_RTL)
        return GDK_GRAVITY_EAST;
      else
        return GDK_GRAVITY_WEST;
    case SIT_WINDOW_GRAVITY_END:
      if (sit_widget_get_direction (SIT_WIDGET (window)) == SIT_TEXT_DIR_RTL)
        return GDK_GRAVITY_WEST;
      else
        return GDK_GRAVITY_EAST;
    case SIT_WINDOW_GRAVITY_BOTTOM_START:
      if (sit_widget_get_direction (SIT_WIDGET (window)) == SIT_TEXT_DIR_RTL)
        return GDK_GRAVITY_SOUTH_EAST;
      else
        return GDK_GRAVITY_SOUTH_WEST;
    case SIT_WINDOW_GRAVITY_BOTTOM_END:
      if (sit_widget_get_direction (SIT_WIDGET (window)) == SIT_TEXT_DIR_RTL)
        return GDK_GRAVITY_SOUTH_WEST;
      else
        return GDK_GRAVITY_SOUTH_EAST;
    default:
      g_assert_not_reached ();
    }
}

static void
sit_window_direction_changed (SitWidget        *widget,
                              SitTextDirection  previous_direction)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->surface)
    gdk_toplevel_set_gravity (GDK_TOPLEVEL (priv->surface), get_gdk_gravity (window));
}

static void
sit_window_class_init (SitWindowClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  quark_gtk_window_icon_info = g_quark_from_static_string ("gtk-window-icon-info");

  if (toplevel_list == NULL)
    toplevel_list = g_list_store_new (SIT_TYPE_WIDGET);

  gobject_class->constructed = sit_window_constructed;
  gobject_class->dispose = sit_window_dispose;
  gobject_class->finalize = sit_window_finalize;

  gobject_class->set_property = sit_window_set_property;
  gobject_class->get_property = sit_window_get_property;

  widget_class->show = sit_window_show;
  widget_class->hide = sit_window_hide;
  widget_class->map = sit_window_map;
  widget_class->unmap = sit_window_unmap;
  widget_class->realize = sit_window_realize;
  widget_class->unrealize = sit_window_unrealize;
  widget_class->size_allocate = sit_window_size_allocate;
  widget_class->compute_expand = sit_window_compute_expand;
  widget_class->get_request_mode = sit_window_get_request_mode;
  widget_class->focus = sit_window_focus;
  widget_class->move_focus = sit_window_move_focus;
  widget_class->measure = sit_window_measure;
  widget_class->direction_changed = sit_window_direction_changed;

  klass->activate_default = sit_window_real_activate_default;
  klass->activate_focus = sit_window_real_activate_focus;
  klass->keys_changed = sit_window_keys_changed;
  klass->enable_debugging = sit_window_enable_debugging;
  klass->close_request = sit_window_close_request;

  /**
   * SitWindow:title:
   *
   * The title of the window.
   */
  window_props[PROP_TITLE] =
      g_param_spec_string ("title", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE);

  /**
   * SitWindow:startup-id:
   *
   * A write-only property for setting window's startup notification identifier.
   */
  window_props[PROP_STARTUP_ID] =
      g_param_spec_string ("startup-id", NULL, NULL,
                           NULL,
                           SIT_PARAM_WRITABLE);

  /**
   * SitWindow:resizable:
   *
   * If true, users can resize the window.
   */
  window_props[PROP_RESIZABLE] =
      g_param_spec_boolean ("resizable", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:modal:
   *
   * If true, the window is modal.
   */
  window_props[PROP_MODAL] =
      g_param_spec_boolean ("modal", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:default-width:
   *
   * The default width of the window.
   */
  window_props[PROP_DEFAULT_WIDTH] =
      g_param_spec_int ("default-width", NULL, NULL,
                        -1, G_MAXINT,
                        0,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:default-height:
   *
   * The default height of the window.
   */
  window_props[PROP_DEFAULT_HEIGHT] =
      g_param_spec_int ("default-height", NULL, NULL,
                        -1, G_MAXINT,
                        0,
                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:destroy-with-parent:
   *
   * If this window should be destroyed when the parent is destroyed.
   */
  window_props[PROP_DESTROY_WITH_PARENT] =
      g_param_spec_boolean ("destroy-with-parent", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:hide-on-close:
   *
   * If this window should be hidden instead of destroyed when the user clicks
   * the close button.
   */
  window_props[PROP_HIDE_ON_CLOSE] =
      g_param_spec_boolean ("hide-on-close", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:mnemonics-visible:
   *
   * Whether mnemonics are currently visible in this window.
   *
   * This property is maintained by GTK based on user input,
   * and should not be set by applications.
   */
  window_props[PROP_MNEMONICS_VISIBLE] =
      g_param_spec_boolean ("mnemonics-visible", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:focus-visible:
   *
   * Whether 'focus rectangles' are currently visible in this window.
   *
   * This property is maintained by GTK based on user input
   * and should not be set by applications.
   */
  window_props[PROP_FOCUS_VISIBLE] =
      g_param_spec_boolean ("focus-visible", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:icon-name:
   *
   * Specifies the name of the themed icon to use as the window icon.
   *
   * See [class@Sit.IconTheme] for more details.
   */
  window_props[PROP_ICON_NAME] =
      g_param_spec_string ("icon-name", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:display:
   *
   * The display that will display this window.
   */
  window_props[PROP_DISPLAY] =
      g_param_spec_object ("display", NULL, NULL,
                           GDK_TYPE_DISPLAY,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:is-active:
   *
   * Whether the toplevel is the currently active window.
   */
  window_props[PROP_IS_ACTIVE] =
      g_param_spec_boolean ("is-active", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READABLE);

  /**
   * SitWindow:decorated:
   *
   * Whether the window should have a frame (also known as *decorations*).
   */
  window_props[PROP_DECORATED] =
      g_param_spec_boolean ("decorated", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:deletable:
   *
   * Whether the window frame should have a close button.
   */
  window_props[PROP_DELETABLE] =
      g_param_spec_boolean ("deletable", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:transient-for:
   *
   * The transient parent of the window.
   */
  window_props[PROP_TRANSIENT_FOR] =
      g_param_spec_object ("transient-for", NULL, NULL,
                           SIT_TYPE_WINDOW,
                           SIT_PARAM_READWRITE|G_PARAM_CONSTRUCT|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:maximized: (getter is_maximized)
   *
   * Whether the window is maximized.
   *
   * Setting this property is the equivalent of calling
   * [method@Sit.Window.maximize] or [method@Sit.Window.unmaximize];
   * either operation is asynchronous, which means you will need to
   * connect to the ::notify signal in order to know whether the
   * operation was successful.
   */
  window_props[PROP_MAXIMIZED] =
      g_param_spec_boolean ("maximized", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:fullscreened: (getter is_fullscreen)
   *
   * Whether the window is fullscreen.
   *
   * Setting this property is the equivalent of calling
   * [method@Sit.Window.fullscreen] or [method@Sit.Window.unfullscreen];
   * either operation is asynchronous, which means you will need to
   * connect to the ::notify signal in order to know whether the
   * operation was successful.
   */
  window_props[PROP_FULLSCREENED] =
      g_param_spec_boolean ("fullscreened", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:suspended: (getter is_suspended)
   *
   * Whether the window is suspended.
   *
   * See [method@Sit.Window.is_suspended] for details about what suspended means.
   *
   * Since: 4.12
   */
  window_props[PROP_SUSPENDED] =
      g_param_spec_boolean ("suspended", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READABLE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:application:
   *
   * The `SitApplication` associated with the window.
   *
   * The application will be kept alive for at least as long as it
   * has any windows associated with it (see g_application_hold()
   * for a way to keep it alive without windows).
   *
   * Normally, the connection between the application and the window
   * will remain until the window is destroyed, but you can explicitly
   * remove it by setting the this property to `NULL`.
   */
  window_props[PROP_APPLICATION] =
      g_param_spec_object ("application", NULL, NULL,
                           SIT_TYPE_APPLICATION,
                           SIT_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:default-widget:
   *
   * The default widget.
   */
  window_props[PROP_DEFAULT_WIDGET] =
      g_param_spec_object ("default-widget", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:focus-widget: (getter get_focus) (setter set_focus)
   *
   * The focus widget.
   */
  window_props[PROP_FOCUS_WIDGET] =
      g_param_spec_object ("focus-widget", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:child:
   *
   * The child widget.
   */
  window_props[PROP_CHILD] =
      g_param_spec_object ("child", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:titlebar:
   *
   * The titlebar widget.
   *
   * Since: 4.6
   */
  window_props[PROP_TITLEBAR] =
      g_param_spec_object ("titlebar", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:handle-menubar-accel:
   *
   * Whether the window frame should handle <kbd>F10</kbd> for activating
   * menubars.
   *
   * Since: 4.2
   */
  window_props[PROP_HANDLE_MENUBAR_ACCEL] =
      g_param_spec_boolean ("handle-menubar-accel", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitWindow:gravity:
   *
   * The gravity to use when resizing the window programmatically.
   *
   * Gravity describes which point of the window we want to keep
   * fixed (meaning that the window will grow in the opposite direction).
   * For example, a gravity of `SIT_WINDOW_GRAVITY_TOP_RIGHT` means that we
   * want the to fix top right corner of the window.
   *
   * Since: 4.20
   */
  window_props[PROP_GRAVITY] =
      g_param_spec_enum ("gravity", NULL, NULL,
                         SIT_TYPE_WINDOW_GRAVITY,
                         SIT_WINDOW_GRAVITY_TOP_START,
                         SIT_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, LAST_ARG, window_props);

  /**
   * SitWindow::activate-focus:
   * @window: the window which emitted the signal
   *
   * Emitted when the user activates the currently focused
   * widget of @window.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default binding for this signal is <kbd>␣</kbd>.
   */
  window_signals[ACTIVATE_FOCUS] =
    g_signal_new (I_("activate-focus"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitWindowClass, activate_focus),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

  /**
   * SitWindow::activate-default:
   * @window: the window which emitted the signal
   *
   * Emitted when the user activates the default widget.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The keybindings for this signal are all forms of the <kbd>Enter</kbd> key.
   */
  window_signals[ACTIVATE_DEFAULT] =
    g_signal_new (I_("activate-default"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitWindowClass, activate_default),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

  /**
   * SitWindow::keys-changed:
   * @window: the window which emitted the signal
   *
   * Emitted when the set of accelerators or mnemonics that
   * are associated with the window changes.
   *
   * Deprecated: 4.10: Use [class@Sit.Shortcut] and [class@Sit.EventController]
   *   to implement keyboard shortcuts
   */
  window_signals[KEYS_CHANGED] =
    g_signal_new (I_("keys-changed"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_FIRST | G_SIGNAL_DEPRECATED,
                  G_STRUCT_OFFSET (SitWindowClass, keys_changed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

  /**
   * SitWindow::enable-debugging:
   * @window: the window which emitted the signal
   * @toggle: toggle the debugger
   *
   * Emitted when the user enables or disables interactive debugging.
   *
   * When @toggle is true, interactive debugging is toggled on or off,
   * when it is false, the debugger will be pointed at the widget
   * under the pointer.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>I</kbd> and
   * <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>D</kbd>.
   *
   * Return: true if the key binding was handled
   */
  window_signals[ENABLE_DEBUGGING] =
    g_signal_new (I_("enable-debugging"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitWindowClass, enable_debugging),
                  NULL, NULL,
                  _sit_marshal_BOOLEAN__BOOLEAN,
                  G_TYPE_BOOLEAN,
                  1, G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (window_signals[ENABLE_DEBUGGING],
                              G_TYPE_FROM_CLASS (gobject_class),
                              _sit_marshal_BOOLEAN__BOOLEANv);

  /**
   * SitWindow::close-request:
   * @window: the window which emitted the signal
   *
   * Emitted when the user clicks on the close button of the window.
   *
   * Return: true to stop other handlers from being invoked for the signal
   */
  window_signals[CLOSE_REQUEST] =
    g_signal_new (I_("close-request"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitWindowClass, close_request),
                  _sit_boolean_handled_accumulator, NULL,
                  _sit_marshal_BOOLEAN__VOID,
                  G_TYPE_BOOLEAN,
                  0);
  g_signal_set_va_marshaller (window_signals[CLOSE_REQUEST],
                              SIT_TYPE_WINDOW,
                              _sit_marshal_BOOLEAN__VOIDv);


  /*
   * Key bindings
   */

  /**
   * SitWindow|default.activate:
   *
   * Activate the default widget.
   */
  sit_widget_class_install_action (widget_class, "default.activate", NULL,
                                   sit_window_activate_default_activate);

  /**
   * SitWindow|window.minimize:
   *
   * Minimize the window.
   */
  sit_widget_class_install_action (widget_class, "window.minimize", NULL,
                                   sit_window_activate_minimize);

  /**
   * SitWindow|window.toggle-maximized:
   *
   * Maximize or restore the window.
   */
  sit_widget_class_install_action (widget_class, "window.toggle-maximized", NULL,
                                   sit_window_activate_toggle_maximized);

  /**
   * SitWindow|window.close:
   *
   * Close the window.
   */
  sit_widget_class_install_action (widget_class, "window.close", NULL,
                                   sit_window_activate_close);

  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_space, 0,
                                       "activate-focus", NULL);
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_KP_Space, 0,
                                       "activate-focus", NULL);

  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_Return, 0,
                                       "activate-default", NULL);
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_ISO_Enter, 0,
                                       "activate-default", NULL);
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_KP_Enter, 0,
                                       "activate-default", NULL);

  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_I, GDK_CONTROL_MASK|GDK_SHIFT_MASK,
                                       "enable-debugging", "(b)", FALSE);
  sit_widget_class_add_binding_signal (widget_class, GDK_KEY_D, GDK_CONTROL_MASK|GDK_SHIFT_MASK,
                                       "enable-debugging", "(b)", TRUE);

  add_arrow_bindings (widget_class, GDK_KEY_Up, SIT_DIR_UP);
  add_arrow_bindings (widget_class, GDK_KEY_Down, SIT_DIR_DOWN);
  add_arrow_bindings (widget_class, GDK_KEY_Left, SIT_DIR_LEFT);
  add_arrow_bindings (widget_class, GDK_KEY_Right, SIT_DIR_RIGHT);

  add_tab_bindings (widget_class, 0, SIT_DIR_TAB_FORWARD);
  add_tab_bindings (widget_class, GDK_CONTROL_MASK, SIT_DIR_TAB_FORWARD);
  add_tab_bindings (widget_class, GDK_SHIFT_MASK, SIT_DIR_TAB_BACKWARD);
  add_tab_bindings (widget_class, GDK_CONTROL_MASK | GDK_SHIFT_MASK, SIT_DIR_TAB_BACKWARD);

  sit_widget_class_set_css_name (widget_class, I_("window"));

  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_WINDOW);
}

/**
 * sit_window_is_maximized: (get-property maximized)
 * @window: a window
 *
 * Retrieves the current maximized state of the window.
 *
 * Note that since maximization is ultimately handled by the window
 * manager and happens asynchronously to an application request, you
 * shouldn’t assume the return value of this function changing
 * immediately (or at all), as an effect of calling
 * [method@Sit.Window.maximize] or [method@Sit.Window.unmaximize].
 *
 * If the window isn't yet mapped, the value returned will whether the
 * initial requested state is maximized.
 *
 * Returns: whether the window is maximized
 */
gboolean
sit_window_is_maximized (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->maximized;
}

/**
 * sit_window_is_fullscreen: (get-property fullscreened)
 * @window: a window
 *
 * Retrieves the current fullscreen state of the window.
 *
 * Note that since fullscreening is ultimately handled by the window
 * manager and happens asynchronously to an application request, you
 * shouldn’t assume the return value of this function changing
 * immediately (or at all), as an effect of calling
 * [method@Sit.Window.fullscreen] or [method@Sit.Window.unfullscreen].
 *
 * If the window isn't yet mapped, the value returned will whether the
 * initial requested state is fullscreen.
 *
 * Returns: whether the window is fullscreen
 */
gboolean
sit_window_is_fullscreen (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->fullscreen;
}

/**
 * sit_window_is_suspended: (get-property suspended)
 * @window: a window
 *
 * Retrieves the current suspended state of the window.
 *
 * A window being suspended means it's currently not visible
 * to the user, for example by being on a inactive workspace,
 * minimized, obstructed.
 *
 * Returns: whether the window is suspended
 *
 * Since: 4.12
 */
gboolean
sit_window_is_suspended (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->suspended;
}

void
_sit_window_toggle_maximized (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->maximized)
    sit_window_unmaximize (window);
  else
    sit_window_maximize (window);
}

/**
 * sit_window_close:
 * @window: a window
 *
 * Requests that the window is closed.
 *
 * This is similar to what happens when a window manager
 * close button is clicked.
 *
 * This function can be used with close buttons in custom
 * titlebars.
 */
void
sit_window_close (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (!_sit_widget_get_realized (SIT_WIDGET (window)))
    return;

  if (priv->in_emit_close_request)
    return;

  g_object_ref (window);

  if (!sit_window_emit_close_request (window))
    sit_window_destroy (window);

  g_object_unref (window);
}

static guint
constraints_for_edge (GdkSurfaceEdge edge)
{
  switch (edge)
    {
    case GDK_SURFACE_EDGE_NORTH_WEST:
      return GDK_TOPLEVEL_STATE_LEFT_RESIZABLE | GDK_TOPLEVEL_STATE_TOP_RESIZABLE;
    case GDK_SURFACE_EDGE_NORTH:
      return GDK_TOPLEVEL_STATE_TOP_RESIZABLE;
    case GDK_SURFACE_EDGE_NORTH_EAST:
      return GDK_TOPLEVEL_STATE_RIGHT_RESIZABLE | GDK_TOPLEVEL_STATE_TOP_RESIZABLE;
    case GDK_SURFACE_EDGE_WEST:
      return GDK_TOPLEVEL_STATE_LEFT_RESIZABLE;
    case GDK_SURFACE_EDGE_EAST:
      return GDK_TOPLEVEL_STATE_RIGHT_RESIZABLE;
    case GDK_SURFACE_EDGE_SOUTH_WEST:
      return GDK_TOPLEVEL_STATE_LEFT_RESIZABLE | GDK_TOPLEVEL_STATE_BOTTOM_RESIZABLE;
    case GDK_SURFACE_EDGE_SOUTH:
      return GDK_TOPLEVEL_STATE_BOTTOM_RESIZABLE;
    case GDK_SURFACE_EDGE_SOUTH_EAST:
      return GDK_TOPLEVEL_STATE_RIGHT_RESIZABLE | GDK_TOPLEVEL_STATE_BOTTOM_RESIZABLE;
    default:
      g_warn_if_reached ();
      return 0;
    }
}

static int
get_number (SitCssValue *value)
{
  double d = sit_css_number_value_get (value, 100);

  if (d < 1)
    return ceil (d);
  else
    return floor (d);
}

static void
get_box_border (SitCssStyle *style,
                SitBorder   *border)
{
  border->top = get_number (style->border->border_top_width) + get_number (style->size->padding_top);
  border->left = get_number (style->border->border_left_width) + get_number (style->size->padding_left);
  border->bottom = get_number (style->border->border_bottom_width) + get_number (style->size->padding_bottom);
  border->right = get_number (style->border->border_right_width) + get_number (style->size->padding_right);
}

static guint
get_resize_edges (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  gboolean constraints;
  guint edges = 0;

  if (!priv->client_decorated || !priv->resizable || priv->fullscreen || priv->maximized)
    return 0;

  constraints = gdk_toplevel_supports_edge_constraints (GDK_TOPLEVEL (priv->surface));
  if (!constraints && priv->tiled)
    return 0;

  for (int edge = GDK_SURFACE_EDGE_NORTH_WEST; edge <= GDK_SURFACE_EDGE_SOUTH_EAST; edge++)
    if (!constraints || (priv->edge_constraints & constraints_for_edge (edge)) == constraints_for_edge (edge))
      edges |= 1u << edge;

  return edges;
}

static void
get_resize_handle (SitWindow *window,
                   SitBorder *handle_size)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  get_box_border (sit_css_node_get_style (sit_widget_get_css_node (SIT_WIDGET (window))),
                  handle_size);
  if (priv->use_client_shadow)
    {
      SitBorder shadow;

      get_shadow_width (window, &shadow);
      handle_size->left += shadow.left;
      handle_size->top += shadow.top;
      handle_size->right += shadow.right;
      handle_size->bottom += shadow.bottom;
    }
}

static int
edge_for_border (const GskRoundedRect *border,
                 const SitBorder      *handle_size,
                 guint                 edges,
                 double                x,
                 double                y)
{
  const graphene_rect_t *border_rect = &border->bounds;
  graphene_point_t p;
  float left, top;
  int resize_handle_size = RESIZE_HANDLE_CORNER_SIZE;

#define edge_or_minus_one(edge) ((edges & (1u << (edge))) ? (int)(edge) : -1)

  for (int i = 0; i < 4; i++)
    {
      resize_handle_size = MAX (resize_handle_size, border->corner[i].width);
      resize_handle_size = MAX (resize_handle_size, border->corner[i].height);
    }

  left = border_rect->origin.x;
  top = border_rect->origin.y;

  if (x < left && x >= left - handle_size->left)
    {
      if (y < top + resize_handle_size && y >= top - handle_size->top)
        return edge_or_minus_one (GDK_SURFACE_EDGE_NORTH_WEST);

      if (y > top + border_rect->size.height - resize_handle_size &&
          y <= top + border_rect->size.height + handle_size->bottom)
        return edge_or_minus_one (GDK_SURFACE_EDGE_SOUTH_WEST);

      return edge_or_minus_one (GDK_SURFACE_EDGE_WEST);
    }
  else if (x > left + border_rect->size.width &&
           x <= left + border_rect->size.width + handle_size->right)
    {
      if (y < top + resize_handle_size  && y >= top - handle_size->top)
        return edge_or_minus_one (GDK_SURFACE_EDGE_NORTH_EAST);

      if (y > top + border_rect->size.height - resize_handle_size &&
          y <= top + border_rect->size.height + handle_size->bottom)
        return edge_or_minus_one (GDK_SURFACE_EDGE_SOUTH_EAST);

      return edge_or_minus_one (GDK_SURFACE_EDGE_EAST);
    }
  else if (y < top && y >= top - handle_size->top)
    {
      if (x < left + resize_handle_size && x >= left - handle_size->left)
        return edge_or_minus_one (GDK_SURFACE_EDGE_NORTH_WEST);

      if (x > left + border_rect->size.width - resize_handle_size &&
          x <= left + border_rect->size.width + handle_size->right)
        return edge_or_minus_one (GDK_SURFACE_EDGE_NORTH_EAST);

      return edge_or_minus_one (GDK_SURFACE_EDGE_NORTH);
    }
  else if (y > top + border_rect->size.height &&
           y <= top + border_rect->size.height + handle_size->bottom)
    {
      if (x < left + resize_handle_size && x >= left - handle_size->left)
        return edge_or_minus_one (GDK_SURFACE_EDGE_SOUTH_WEST);

      if (x > left + border_rect->size.width - resize_handle_size &&
          x <= left + border_rect->size.width + handle_size->right)
        return edge_or_minus_one (GDK_SURFACE_EDGE_SOUTH_EAST);

      return edge_or_minus_one (GDK_SURFACE_EDGE_SOUTH);
    }

  p = GRAPHENE_POINT_INIT (x,y );
  if (!gsk_rounded_rect_contains_point (border, &p))
    {
      if (gsk_rounded_rect_corner_box_contains_point (border, GSK_CORNER_TOP_LEFT, &p))
        return edge_or_minus_one (GDK_SURFACE_EDGE_NORTH_WEST);

      if (gsk_rounded_rect_corner_box_contains_point (border, GSK_CORNER_TOP_RIGHT, &p))
        return edge_or_minus_one (GDK_SURFACE_EDGE_NORTH_EAST);

      if (gsk_rounded_rect_corner_box_contains_point (border, GSK_CORNER_BOTTOM_RIGHT, &p))
        return edge_or_minus_one (GDK_SURFACE_EDGE_SOUTH_EAST);

      if (gsk_rounded_rect_corner_box_contains_point (border, GSK_CORNER_BOTTOM_LEFT, &p))
        return edge_or_minus_one (GDK_SURFACE_EDGE_SOUTH_WEST);
    }

  return -1;

#undef edge_or_minus_one
}

static int
get_edge_for_coordinates (SitWindow *window,
                          double     x,
                          double     y)
{
  SitCssBoxes css_boxes;
  GskRoundedRect sit_border_rect;
  const GskRoundedRect *border;
  SitBorder handle_size;
  guint edges = get_resize_edges (window);

  if (edges == 0)
    return -1;

  sit_css_boxes_init (&css_boxes, SIT_WIDGET (window));
  border = sit_css_boxes_get_content_box (&css_boxes);
  if (_sit_window_get_border_box (window, &sit_border_rect))
    border = &sit_border_rect;
  get_resize_handle (window, &handle_size);

  return edge_for_border (border, &handle_size, edges, x, y);
}

static void
click_gesture_pressed_cb (SitGestureClick *gesture,
                          int              n_press,
                          double           x,
                          double           y,
                          SitWindow       *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkEventSequence *sequence;
  SitWindowRegion region;
  GdkEvent *event;
  GdkDevice *device;
  guint button;
  double tx, ty;
  int edge;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));
  event = sit_gesture_get_last_event (SIT_GESTURE (gesture), sequence);
  device = sit_gesture_get_device (SIT_GESTURE (gesture));

  if (!event)
    return;

  if (button != GDK_BUTTON_PRIMARY)
    return;

  if (priv->maximized)
    return;

  if (gdk_display_device_is_grabbed (sit_widget_get_display (SIT_WIDGET (window)), device))
    return;

  if (!priv->client_decorated)
    return;

  edge = get_edge_for_coordinates (window, x, y);

  if (edge == -1)
    return;

  region = (SitWindowRegion)edge;

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);

  gdk_event_get_position (event, &tx, &ty);
  gdk_toplevel_begin_resize (GDK_TOPLEVEL (priv->surface),
                             (GdkSurfaceEdge) region,
                             device,
                             GDK_BUTTON_PRIMARY,
                             tx, ty,
                             gdk_event_get_time (event));

  sit_event_controller_reset (SIT_EVENT_CONTROLLER (gesture));
}

static void
device_removed_cb (GdkSeat   *seat,
                   GdkDevice *device,
                   gpointer   user_data)
{
  SitWindow *window = user_data;
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *l = priv->foci;

  while (l)
    {
      GList *next;
      SitPointerFocus *focus = l->data;

      next = l->next;

      if (focus->device == device)
        {
          priv->foci = g_list_delete_link (priv->foci, l);
          sit_pointer_focus_unref (focus);
        }

      l = next;
    }
}

static void
sit_window_capture_motion (SitWidget *widget,
                           double     x,
                           double     y)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  const char *cursor_names[8] = {
    "nw-resize", "n-resize", "ne-resize",
    "w-resize",               "e-resize",
    "sw-resize", "s-resize", "se-resize"
  };
  int edge;

  edge = get_edge_for_coordinates (window, x, y);
  if (edge != -1 &&
      priv->resize_cursor &&
      strcmp (gdk_cursor_get_name (priv->resize_cursor), cursor_names[edge]) == 0)
    return;

  g_clear_object (&priv->resize_cursor);

  if (edge != -1)
    priv->resize_cursor = gdk_cursor_new_from_name (cursor_names[edge], NULL);

  sit_window_maybe_update_cursor (window, widget, NULL);
}

static void
sit_window_capture_leave (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_clear_object (&priv->resize_cursor);
}

static void
sit_window_activate_default_activate (SitWidget  *widget,
                                      const char *name,
                                      GVariant   *parameter)
{
  sit_window_real_activate_default (SIT_WINDOW (widget));
}

static void
sit_window_activate_minimize (SitWidget  *widget,
                              const char *name,
                              GVariant   *parameter)
{
  sit_window_minimize (SIT_WINDOW (widget));
}

static void
sit_window_activate_toggle_maximized (SitWidget  *widget,
                                      const char *name,
                                      GVariant   *parameter)
{
  _sit_window_toggle_maximized (SIT_WINDOW (widget));
}

static void
sit_window_activate_close (SitWidget  *widget,
                           const char *name,
                           GVariant   *parameter)
{
  sit_window_close (SIT_WINDOW (widget));
}

static gboolean
sit_window_accept_rootwindow_drop (SitDropTargetAsync *self,
                                   GdkDrop            *drop,
                                   double              x,
                                   double              y,
                                   gpointer            unused)
{
  gdk_drop_finish (drop, GDK_ACTION_MOVE);

  return TRUE;
}

static void
sit_window_init (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget;
  GdkSeat *seat;
  SitEventController *controller;
  SitDropTargetAsync *target;
  SitShortcut *shortcut;

  widget = SIT_WIDGET (window);

  sit_widget_set_overflow (widget, SIT_OVERFLOW_HIDDEN);

  priv->title = NULL;
  priv->geometry_info = NULL;
  priv->focus_widget = NULL;
  priv->default_widget = NULL;
  priv->resizable = TRUE;
  priv->need_default_size = TRUE;
  priv->modal = FALSE;
  priv->decorated = TRUE;
  priv->display = gdk_display_get_default ();

  priv->state = 0;

  priv->deletable = TRUE;
  priv->startup_id = NULL;
  priv->initial_timestamp = GDK_CURRENT_TIME;
  priv->mnemonics_visible = FALSE;
  priv->focus_visible = TRUE;
  priv->initial_fullscreen_monitor = NULL;
  priv->gravity = SIT_WINDOW_GRAVITY_TOP_START;

  g_object_ref_sink (window);

#ifdef GDK_WINDOWING_X11
  g_signal_connect (sit_settings_get_for_display (priv->display),
                    "notify::gtk-application-prefer-dark-theme",
                    G_CALLBACK (sit_window_on_theme_variant_changed), window);
#endif

  sit_widget_add_css_class (widget, "background");

  target = sit_drop_target_async_new (gdk_content_formats_new ((const char*[1]) { "application/x-rootwindow-drop" }, 1),
                                      GDK_ACTION_MOVE);
  sit_event_controller_set_static_name (SIT_EVENT_CONTROLLER (target),
                                        "gtk-window-rootwindow-drop");
  g_signal_connect (target, "drop", G_CALLBACK (sit_window_accept_rootwindow_drop), NULL);
  sit_widget_add_controller (SIT_WIDGET (window), SIT_EVENT_CONTROLLER (target));

  seat = gdk_display_get_default_seat (sit_widget_get_display (widget));
  if (seat)
    g_signal_connect (seat, "device-removed",
                      G_CALLBACK (device_removed_cb), window);

  controller = sit_event_controller_motion_new ();
  sit_event_controller_set_static_name (controller, "gtk-window-resize-cursor");
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);
  sit_event_controller_set_propagation_limit (controller, SIT_LIMIT_NONE);
  g_signal_connect_swapped (controller, "enter",
                            G_CALLBACK (sit_window_capture_motion), window);
  g_signal_connect_swapped (controller, "motion",
                            G_CALLBACK (sit_window_capture_motion), window);
  g_signal_connect_swapped (controller, "leave",
                            G_CALLBACK (sit_window_capture_leave), window);
  sit_widget_add_controller (widget, controller);

  controller = sit_event_controller_key_new ();
  sit_event_controller_set_static_name (controller, "gtk-window-visible-focus");
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);
  sit_event_controller_set_propagation_limit (controller, SIT_LIMIT_NONE);
  g_signal_connect_swapped (controller, "key-pressed",
                            G_CALLBACK (sit_window_key_pressed), window);
  g_signal_connect_swapped (controller, "key-released",
                            G_CALLBACK (sit_window_key_released), window);
  sit_widget_add_controller (widget, controller);

  controller = sit_event_controller_legacy_new ();
  sit_event_controller_set_static_name (controller, "gtk-window-toplevel-focus");
  g_signal_connect_swapped (controller, "event",
                            G_CALLBACK (sit_window_handle_focus), window);
  sit_widget_add_controller (widget, controller);

  controller = sit_shortcut_controller_new ();
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);

  shortcut = sit_shortcut_new (sit_keyval_trigger_new (MENU_BAR_ACCEL, 0),
                               sit_callback_action_new (sit_window_activate_menubar, NULL, NULL));
  sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller), shortcut);
  sit_event_controller_set_static_name (controller, "gtk-window-menubar-accel");
  sit_widget_add_controller (widget, controller);

  priv->menubar_controller = controller;
}

static void
sit_window_constructed (GObject *object)
{
  SitWindow *window = SIT_WINDOW (object);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  G_OBJECT_CLASS (sit_window_parent_class)->constructed (object);

  priv->click_gesture = sit_gesture_click_new ();
  sit_event_controller_set_static_name (SIT_EVENT_CONTROLLER (priv->click_gesture), "gtk-window-resize");
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (priv->click_gesture), 0);
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (priv->click_gesture),
                                              SIT_PHASE_BUBBLE);
  g_signal_connect (priv->click_gesture, "pressed",
                    G_CALLBACK (click_gesture_pressed_cb), object);
  sit_widget_add_controller (SIT_WIDGET (object), SIT_EVENT_CONTROLLER (priv->click_gesture));

  g_list_store_append (toplevel_list, window);

  sit_accessible_update_state (SIT_ACCESSIBLE (window),
                               SIT_ACCESSIBLE_STATE_HIDDEN, TRUE,
                               -1);

  g_object_unref (window);
}

static void
sit_window_set_property (GObject      *object,
			 guint         prop_id,
			 const GValue *value,
			 GParamSpec   *pspec)
{
  SitWindow  *window = SIT_WINDOW (object);

  switch (prop_id)
    {
    case PROP_TITLE:
      sit_window_set_title (window, g_value_get_string (value));
      break;
    case PROP_STARTUP_ID:
      sit_window_set_startup_id (window, g_value_get_string (value));
      break;
    case PROP_RESIZABLE:
      sit_window_set_resizable (window, g_value_get_boolean (value));
      break;
    case PROP_MODAL:
      sit_window_set_modal (window, g_value_get_boolean (value));
      break;
    case PROP_DEFAULT_WIDTH:
      sit_window_set_default_size_internal (window,
                                            TRUE, g_value_get_int (value),
                                            FALSE, -1);
      sit_widget_queue_resize (SIT_WIDGET (window));
      break;
    case PROP_DEFAULT_HEIGHT:
      sit_window_set_default_size_internal (window,
                                            FALSE, -1,
                                            TRUE, g_value_get_int (value));
      sit_widget_queue_resize (SIT_WIDGET (window));
      break;
    case PROP_DESTROY_WITH_PARENT:
      sit_window_set_destroy_with_parent (window, g_value_get_boolean (value));
      break;
    case PROP_HIDE_ON_CLOSE:
      sit_window_set_hide_on_close (window, g_value_get_boolean (value));
      break;
    case PROP_ICON_NAME:
      sit_window_set_icon_name (window, g_value_get_string (value));
      break;
    case PROP_DISPLAY:
      sit_window_set_display (window, g_value_get_object (value));
      break;
    case PROP_DECORATED:
      sit_window_set_decorated (window, g_value_get_boolean (value));
      break;
    case PROP_DELETABLE:
      sit_window_set_deletable (window, g_value_get_boolean (value));
      break;
    case PROP_TRANSIENT_FOR:
      sit_window_set_transient_for (window, g_value_get_object (value));
      break;
    case PROP_APPLICATION:
      sit_window_set_application (window, g_value_get_object (value));
      break;
    case PROP_DEFAULT_WIDGET:
      sit_window_set_default_widget (window, g_value_get_object (value));
      break;
    case PROP_MNEMONICS_VISIBLE:
      sit_window_set_mnemonics_visible (window, g_value_get_boolean (value));
      break;
    case PROP_FOCUS_VISIBLE:
      sit_window_set_focus_visible (window, g_value_get_boolean (value));
      break;
    case PROP_MAXIMIZED:
      if (g_value_get_boolean (value))
        sit_window_maximize (window);
      else
        sit_window_unmaximize (window);
      break;
    case PROP_FULLSCREENED:
      if (g_value_get_boolean (value))
        sit_window_fullscreen (window);
      else
        sit_window_unfullscreen (window);
      break;
    case PROP_FOCUS_WIDGET:
      sit_window_set_focus (window, g_value_get_object (value));
      break;
    case PROP_CHILD:
      sit_window_set_child (window, g_value_get_object (value));
      break;
    case PROP_TITLEBAR:
      sit_window_set_titlebar (window, g_value_get_object (value));
      break;
    case PROP_HANDLE_MENUBAR_ACCEL:
      sit_window_set_handle_menubar_accel (window, g_value_get_boolean (value));
      break;
    case PROP_GRAVITY:
      sit_window_set_gravity (window, g_value_get_enum (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_window_get_property (GObject      *object,
			 guint         prop_id,
			 GValue       *value,
			 GParamSpec   *pspec)
{
  SitWindow  *window = SIT_WINDOW (object);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  switch (prop_id)
    {
    case PROP_TITLE:
      g_value_set_string (value, priv->title);
      break;
    case PROP_RESIZABLE:
      g_value_set_boolean (value, priv->resizable);
      break;
    case PROP_MODAL:
      g_value_set_boolean (value, priv->modal);
      break;
    case PROP_DEFAULT_WIDTH:
      g_value_set_int (value, priv->default_width);
      break;
    case PROP_DEFAULT_HEIGHT:
      g_value_set_int (value, priv->default_height);
      break;
    case PROP_DESTROY_WITH_PARENT:
      g_value_set_boolean (value, priv->destroy_with_parent);
      break;
    case PROP_HIDE_ON_CLOSE:
      g_value_set_boolean (value, priv->hide_on_close);
      break;
    case PROP_ICON_NAME:
      g_value_set_string (value, sit_window_get_icon_name (window));
      break;
    case PROP_DISPLAY:
      g_value_set_object (value, priv->display);
      break;
    case PROP_IS_ACTIVE:
      g_value_set_boolean (value, priv->is_active);
      break;
    case PROP_DECORATED:
      g_value_set_boolean (value, sit_window_get_decorated (window));
      break;
    case PROP_DELETABLE:
      g_value_set_boolean (value, sit_window_get_deletable (window));
      break;
    case PROP_TRANSIENT_FOR:
      g_value_set_object (value, sit_window_get_transient_for (window));
      break;
    case PROP_APPLICATION:
      g_value_set_object (value, sit_window_get_application (window));
      break;
    case PROP_DEFAULT_WIDGET:
      g_value_set_object (value, sit_window_get_default_widget (window));
      break;
    case PROP_MNEMONICS_VISIBLE:
      g_value_set_boolean (value, priv->mnemonics_visible);
      break;
    case PROP_FOCUS_VISIBLE:
      g_value_set_boolean (value, priv->focus_visible);
      break;
    case PROP_MAXIMIZED:
      g_value_set_boolean (value, sit_window_is_maximized (window));
      break;
    case PROP_FULLSCREENED:
      g_value_set_boolean (value, sit_window_is_fullscreen (window));
      break;
    case PROP_SUSPENDED:
      g_value_set_boolean (value, sit_window_is_suspended (window));
      break;
    case PROP_FOCUS_WIDGET:
      g_value_set_object (value, sit_window_get_focus (window));
      break;
    case PROP_CHILD:
      g_value_set_object (value, sit_window_get_child (window));
      break;
    case PROP_TITLEBAR:
      g_value_set_object (value, sit_window_get_titlebar (window));
      break;
    case PROP_HANDLE_MENUBAR_ACCEL:
      g_value_set_boolean (value, sit_window_get_handle_menubar_accel (window));
      break;
    case PROP_GRAVITY:
      g_value_set_enum (value, sit_window_get_gravity (window));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_window_buildable_interface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);
  iface->add_child = sit_window_buildable_add_child;
}

static void
sit_window_buildable_add_child (SitBuildable *buildable,
                                SitBuilder   *builder,
                                GObject      *child,
                                const char   *type)
{
  if (type && strcmp (type, "titlebar") == 0)
    {
      sit_buildable_child_deprecation_warning (buildable, builder, "titlebar", "titlebar");
      sit_window_set_titlebar (SIT_WINDOW (buildable), SIT_WIDGET (child));
    }
  else if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_window_set_child (SIT_WINDOW (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_window_shortcut_manager_interface_init (SitShortcutManagerInterface *iface)
{
}

static GdkDisplay *
sit_window_root_get_display (SitRoot *root)
{
  SitWindow *window = SIT_WINDOW (root);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  return priv->display;
}

static GdkSurface *
sit_window_native_get_surface (SitNative *native)
{
  SitWindow *self = SIT_WINDOW (native);
  SitWindowPrivate *priv = sit_window_get_instance_private (self);

  return priv->surface;
}

static GskRenderer *
sit_window_native_get_renderer (SitNative *native)
{
  SitWindow *self = SIT_WINDOW (native);
  SitWindowPrivate *priv = sit_window_get_instance_private (self);

  return priv->renderer;
}

static SitConstraintSolver *
sit_window_root_get_constraint_solver (SitRoot *root)
{
  SitWindow *self = SIT_WINDOW (root);
  SitWindowPrivate *priv = sit_window_get_instance_private (self);

  if (!priv->constraint_solver)
    {
      /* Shared constraint solver */
      priv->constraint_solver = sit_constraint_solver_new ();
    }

  return priv->constraint_solver;
}

static SitWidget *
sit_window_root_get_focus (SitRoot *root)
{
  SitWindow *self = SIT_WINDOW (root);
  SitWindowPrivate *priv = sit_window_get_instance_private (self);

  return priv->focus_widget;
}

static void synthesize_focus_change_events (SitWindow       *window,
                                            SitWidget       *old_focus,
                                            SitWidget       *new_focus,
                                            SitCrossingType  type);

static void
sit_window_root_set_focus (SitRoot   *root,
                           SitWidget *focus)
{
  SitWindow *self = SIT_WINDOW (root);
  SitWindowPrivate *priv = sit_window_get_instance_private (self);
  SitWidget *old_focus = NULL;

  if (focus && !sit_widget_is_sensitive (focus))
    return;

  if (focus == priv->focus_widget)
    {
      if (priv->move_focus &&
          focus && sit_widget_is_visible (focus))
        {
          priv->move_focus = FALSE;
          g_clear_object (&priv->move_focus_widget);
        }
      return;
    }

  if (priv->focus_widget)
    old_focus = g_object_ref (priv->focus_widget);
  g_set_object (&priv->focus_widget, NULL);

  if (old_focus)
    sit_widget_set_has_focus (old_focus, FALSE);

  synthesize_focus_change_events (self, old_focus, focus, SIT_CROSSING_FOCUS);

  if (focus)
    sit_widget_set_has_focus (focus, priv->is_active);

  g_set_object (&priv->focus_widget, focus);

  g_clear_object (&old_focus);

  if (priv->move_focus &&
      focus && sit_widget_is_visible (focus))
    {
      priv->move_focus = FALSE;
      g_clear_object (&priv->move_focus_widget);
    }

  g_object_notify (G_OBJECT (self), "focus-widget");
}

static void
sit_window_native_get_surface_transform (SitNative *native,
                                         double    *x,
                                         double    *y)
{
  SitBorder shadow;
  SitCssBoxes css_boxes;
  const graphene_rect_t *margin_rect;

  get_shadow_width (SIT_WINDOW (native), &shadow);
  sit_css_boxes_init (&css_boxes, SIT_WIDGET (native));
  margin_rect = sit_css_boxes_get_margin_rect (&css_boxes);

  *x = shadow.left - margin_rect->origin.x;
  *y = shadow.top  - margin_rect->origin.y;
}

static void
sit_window_native_layout (SitNative *native,
                          int        width,
                          int        height)
{
  SitWindow *window = SIT_WINDOW (native);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget = SIT_WIDGET (native);

  if (priv->surface_width != width || priv->surface_height != height)
    {
      surface_size_changed (widget, width, height);
      priv->surface_width = width;
      priv->surface_height = height;
    }

  /* This fake motion event is needed for getting up to date pointer focus
   * and coordinates when tho pointer didn't move but the layout changed
   * within the window.
   */
  if (sit_widget_needs_allocate (widget))
    {
      GdkSeat *seat;

      seat = gdk_display_get_default_seat (sit_widget_get_display (widget));
      if (seat)
        {
          GdkDevice *device;
          SitWidget *focus;

          device = gdk_seat_get_pointer (seat);
          focus = sit_window_lookup_pointer_focus_widget (SIT_WINDOW (widget),
                                                          device, NULL);
          if (focus)
            {
              GdkSurface *surface;

              surface = sit_native_get_surface (sit_widget_get_native (focus));

              if (surface)
                gdk_surface_request_motion (surface);
            }
        }
    }

  if (sit_widget_needs_allocate (widget))
    {
      sit_window_update_csd_size (window,
                                  &width, &height,
                                  EXCLUDE_CSD_SIZE);
      sit_widget_allocate (widget, width, height, -1, NULL);
    }
  else
    {
      sit_widget_ensure_allocate (widget);
    }
}

static void
sit_window_root_interface_init (SitRootInterface *iface)
{
  iface->get_display = sit_window_root_get_display;
  iface->get_constraint_solver = sit_window_root_get_constraint_solver;
  iface->get_focus = sit_window_root_get_focus;
  iface->set_focus = sit_window_root_set_focus;
}

static void
sit_window_native_interface_init (SitNativeInterface *iface)
{
  iface->get_surface = sit_window_native_get_surface;
  iface->get_renderer = sit_window_native_get_renderer;
  iface->get_surface_transform = sit_window_native_get_surface_transform;
  iface->layout = sit_window_native_layout;
}

/**
 * sit_window_new:
 *
 * Creates a new `SitWindow`.
 *
 * To get an undecorated window (without window borders),
 * use [method@Sit.Window.set_decorated].
 *
 * All top-level windows created by this function are stored
 * in an internal top-level window list. This list can be obtained
 * from [func@Sit.Window.list_toplevels]. Due to GTK keeping a
 * reference to the window internally, this function does not
 * return a reference to the caller.
 *
 * To delete a `SitWindow`, call [method@Sit.Window.destroy].
 *
 * Returns: a new `SitWindow`
 */
SitWidget*
sit_window_new (void)
{
  return g_object_new (SIT_TYPE_WINDOW, NULL);
}

/**
 * sit_window_set_title:
 * @window: a window
 * @title: (nullable): title of the window
 *
 * Sets the title of the window.
 *
 * The title of a window will be displayed in its title bar; on the
 * X Window System, the title bar is rendered by the window manager
 * so exactly how the title appears to users may vary according to a
 * user’s exact configuration. The title should help a user distinguish
 * this window from other windows they may have open. A good title might
 * include the application name and current document filename, for example.
 *
 * Passing `NULL` does the same as setting the title to an empty string.
 */
void
sit_window_set_title (SitWindow  *window,
                      const char *title)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  char *new_title;

  g_return_if_fail (SIT_IS_WINDOW (window));

  new_title = g_strdup (title);
  g_free (priv->title);
  priv->title = new_title;

  if (_sit_widget_get_realized (SIT_WIDGET (window)))
    gdk_toplevel_set_title (GDK_TOPLEVEL (priv->surface), new_title != NULL ? new_title : "");

  sit_accessible_update_property (SIT_ACCESSIBLE (window),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, priv->title,
                                  -1);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_TITLE]);
}

/**
 * sit_window_get_title:
 * @window: a window
 *
 * Retrieves the title of the window.
 *
 * Returns: (nullable): the title
 */
const char *
sit_window_get_title (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  return priv->title;
}

/**
 * sit_window_set_default_widget:
 * @window: a window
 * @default_widget: (nullable): widget to be the default
 *
 * Sets the default widget.
 *
 * The default widget is the widget that is activated
 * when the user presses <kbd>Enter</kbd> in a dialog
 * (for example).
 */
void
sit_window_set_default_widget (SitWindow *window,
                               SitWidget *default_widget)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (priv->default_widget != default_widget)
    {
      SitWidget *old_default_widget = NULL;

      if (default_widget)
	g_object_ref (default_widget);

      if (priv->default_widget)
	{
          old_default_widget = priv->default_widget;

          if (priv->focus_widget != priv->default_widget ||
              !sit_widget_get_receives_default (priv->default_widget))
            _sit_widget_set_has_default (priv->default_widget, FALSE);

          sit_widget_queue_draw (priv->default_widget);
	}

      priv->default_widget = default_widget;

      priv->unset_default = FALSE;

      if (priv->default_widget)
	{
          if (priv->focus_widget == NULL ||
              !sit_widget_get_receives_default (priv->focus_widget))
            _sit_widget_set_has_default (priv->default_widget, TRUE);

          sit_widget_queue_draw (priv->default_widget);
	}

      if (old_default_widget)
	g_object_notify (G_OBJECT (old_default_widget), "has-default");

      if (default_widget)
	{
	  g_object_notify (G_OBJECT (default_widget), "has-default");
	  g_object_unref (default_widget);
	}

      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_DEFAULT_WIDGET]);
    }
}

/**
 * sit_window_get_default_widget:
 * @window: a window
 *
 * Returns the default widget for @window.
 *
 * Returns: (nullable) (transfer none): the default widget
 */
SitWidget *
sit_window_get_default_widget (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  return priv->default_widget;
}

static gboolean
handle_keys_changed (gpointer data)
{
  SitWindow *window = SIT_WINDOW (data);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->keys_changed_handler)
    {
      g_source_remove (priv->keys_changed_handler);
      priv->keys_changed_handler = 0;
    }

  if (priv->application_shortcut_controller)
    sit_shortcut_controller_update_accels (SIT_SHORTCUT_CONTROLLER (priv->application_shortcut_controller));
  g_signal_emit (window, window_signals[KEYS_CHANGED], 0);

  return FALSE;
}

void
_sit_window_notify_keys_changed (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (!priv->keys_changed_handler)
    {
      priv->keys_changed_handler = g_idle_add (handle_keys_changed, window);
      gdk_source_set_static_name_by_id (priv->keys_changed_handler, "[gtk] handle_keys_changed");
    }
}

/**
 * sit_window_get_focus: (get-property focus-widget)
 * @window: a window
 *
 * Retrieves the current focused widget within the window.
 *
 * Note that this is the widget that would have the focus
 * if the toplevel window focused; if the toplevel window
 * is not focused then `sit_widget_has_focus (widget)` will
 * not be false for the widget.
 *
 * Returns: (nullable) (transfer none): the currently focused widget
 */
SitWidget *
sit_window_get_focus (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  return priv->focus_widget;
}

static void
sit_window_real_activate_default (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->default_widget && sit_widget_is_sensitive (priv->default_widget) &&
      (!priv->focus_widget || !sit_widget_get_receives_default (priv->focus_widget)))
    sit_widget_activate (priv->default_widget);
  else if (priv->focus_widget && sit_widget_is_sensitive (priv->focus_widget))
    sit_widget_activate (priv->focus_widget);
}

/**
 * sit_window_set_modal:
 * @window: a window
 * @modal: whether the window is modal
 *
 * Sets a window modal or non-modal.
 *
 * Modal windows prevent interaction with other windows in the same
 * application. To keep modal dialogs on top of main application windows,
 * use [method@Sit.Window.set_transient_for] to make the dialog transient
 * for the parent; most window managers will then disallow lowering the
 * dialog below the parent.
 */
void
sit_window_set_modal (SitWindow *window,
                      gboolean   modal)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget;

  g_return_if_fail (SIT_IS_WINDOW (window));

  modal = modal != FALSE;
  if (priv->modal == modal)
    return;

  priv->modal = modal;
  widget = SIT_WIDGET (window);

  if (_sit_widget_get_realized (widget))
    gdk_toplevel_set_modal (GDK_TOPLEVEL (priv->surface), modal);

  if (sit_widget_get_visible (widget))
    {
      if (priv->modal)
        sit_grab_add (widget);
      else
        sit_grab_remove (widget);
    }

  update_window_actions (window);

  sit_accessible_update_property (SIT_ACCESSIBLE (window),
                                  SIT_ACCESSIBLE_PROPERTY_MODAL, modal,
                                  -1);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_MODAL]);
}

/**
 * sit_window_get_modal:
 * @window: a window
 *
 * Returns whether the window is modal.
 *
 * Returns: true if the window is set to be modal and
 *   establishes a grab when shown
 */
gboolean
sit_window_get_modal (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->modal;
}

/**
 * sit_window_get_toplevels:
 *
 * Returns the list of all existing toplevel windows.
 *
 * If you want to iterate through the list and perform actions involving
 * callbacks that might destroy the widgets or add new ones, be aware that
 * the list of toplevels will change and emit the "items-changed" signal.
 *
 * Returns: (transfer none) (attributes element-type=SitWindow): the list
 *   of toplevel widgets
 */
GListModel *
sit_window_get_toplevels (void)
{
  if (toplevel_list == NULL)
    toplevel_list = g_list_store_new (SIT_TYPE_WIDGET);

  return G_LIST_MODEL (toplevel_list);
}

/**
 * sit_window_list_toplevels:
 *
 * Returns the list of all existing toplevel windows.
 *
 * The widgets in the list are not individually referenced.
 * If you want to iterate through the list and perform actions
 * involving callbacks that might destroy the widgets, you must
 * call `g_list_foreach (result, (GFunc)g_object_ref, NULL)` first,
 * and then unref all the widgets afterwards.
 *
 * Returns: (element-type SitWidget) (transfer container): list of
 *   toplevel widgets
 */
GList *
sit_window_list_toplevels (void)
{
  GListModel *toplevels;
  GList *list = NULL;
  guint i;

  toplevels = sit_window_get_toplevels ();

  for (i = 0; i < g_list_model_get_n_items (toplevels); i++)
    {
      gpointer item = g_list_model_get_item (toplevels, i);
      list = g_list_prepend (list, item);
      g_object_unref (item);
    }

  return list;
}

static void
sit_window_dispose (GObject *object)
{
  SitWindow *window = SIT_WINDOW (object);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  sit_window_release_application (window);

  if (priv->transient_parent)
    sit_window_set_transient_for (window, NULL);

  if (priv->group)
    sit_window_group_remove_window (priv->group, window);

  unset_fullscreen_monitor (window);

  g_list_free_full (priv->foci, (GDestroyNotify) sit_pointer_focus_unref);
  priv->foci = NULL;

  g_clear_object (&priv->move_focus_widget);
  sit_window_set_focus (window, NULL);
  sit_window_set_default_widget (window, NULL);

  _sit_window_set_border_widget (window, NULL);
  g_clear_pointer (&priv->sit_input_region, cairo_region_destroy);

  g_clear_pointer (&priv->child, sit_widget_unparent);
  unset_titlebar (window);

  G_OBJECT_CLASS (sit_window_parent_class)->dispose (object);
}

static void
sit_window_transient_parent_destroyed (SitWindow *parent,
                                       SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (SIT_WINDOW (window));

  sit_window_unset_transient_for (window);

  if (priv->destroy_with_parent)
    sit_window_destroy (window);
}

static void
sit_window_transient_parent_realized (SitWidget *parent,
                                      SitWidget *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (SIT_WINDOW (window));
  SitWindowPrivate *parent_priv = sit_window_get_instance_private (SIT_WINDOW (parent));
  if (_sit_widget_get_realized (window))
    gdk_toplevel_set_transient_for (GDK_TOPLEVEL (priv->surface), parent_priv->surface);
}

static void
sit_window_transient_parent_unrealized (SitWidget *parent,
                                        SitWidget *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (SIT_WINDOW (window));
  if (_sit_widget_get_realized (window))
    gdk_toplevel_set_transient_for (GDK_TOPLEVEL (priv->surface), NULL);
}

static void
sit_window_transient_parent_display_changed (SitWindow  *parent,
                                             GParamSpec *pspec,
                                             SitWindow  *window)
{
  SitWindowPrivate *parent_priv = sit_window_get_instance_private (parent);

  sit_window_set_display (window, parent_priv->display);
}

static void
sit_window_unset_transient_for (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->transient_parent)
    {
      g_signal_handlers_disconnect_by_func (priv->transient_parent,
                                            sit_window_transient_parent_realized,
                                            window);
      g_signal_handlers_disconnect_by_func (priv->transient_parent,
                                            sit_window_transient_parent_unrealized,
                                            window);
      g_signal_handlers_disconnect_by_func (priv->transient_parent,
                                            sit_window_transient_parent_display_changed,
                                            window);
      g_signal_handlers_disconnect_by_func (priv->transient_parent,
                                            sit_window_transient_parent_destroyed,
                                            window);

      priv->transient_parent = NULL;

      if (priv->transient_parent_group)
        {
          priv->transient_parent_group = FALSE;
          sit_window_group_remove_window (priv->group, window);
        }
    }
}

/**
 * sit_window_set_transient_for:
 * @window: a window
 * @parent: (nullable): parent window
 *
 * Sets a transient parent for the window.
 *
 * Dialog windows should be set transient for the main application
 * window they were spawned from. This allows window managers to e.g.
 * keep the dialog on top of the main window, or center the dialog
 * over the main window. [ctor@Sit.Dialog.new_with_buttons] and other
 * convenience functions in GTK will sometimes call this function on
 * your behalf.
 *
 * Passing `NULL` for @parent unsets the current transient window.
 *
 * On Windows, this function puts the child window on top of the parent,
 * much as the window manager would have done on X.
 */
void
sit_window_set_transient_for (SitWindow *window,
                              SitWindow *parent)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (parent == NULL || SIT_IS_WINDOW (parent));
  g_return_if_fail (window != parent);

  if (priv->transient_parent)
    {
      if (_sit_widget_get_realized (SIT_WIDGET (window)) &&
          _sit_widget_get_realized (SIT_WIDGET (priv->transient_parent)) &&
          (!parent || !_sit_widget_get_realized (SIT_WIDGET (parent))))
        sit_window_transient_parent_unrealized (SIT_WIDGET (priv->transient_parent),
                                                SIT_WIDGET (window));
      sit_window_unset_transient_for (window);
    }

  priv->transient_parent = parent;

  if (parent)
    {
      SitWindowPrivate *parent_priv = sit_window_get_instance_private (parent);
      g_signal_connect (parent, "realize",
                        G_CALLBACK (sit_window_transient_parent_realized), window);
      g_signal_connect (parent, "unrealize",
                        G_CALLBACK (sit_window_transient_parent_unrealized), window);
      g_signal_connect (parent, "notify::display",
                        G_CALLBACK (sit_window_transient_parent_display_changed), window);
      g_signal_connect (parent, "destroy",
                        G_CALLBACK (sit_window_transient_parent_destroyed), window);

      sit_window_set_display (window, parent_priv->display);


      if (_sit_widget_get_realized (SIT_WIDGET (window)) &&
          _sit_widget_get_realized (SIT_WIDGET (parent)))
        sit_window_transient_parent_realized (SIT_WIDGET (parent), SIT_WIDGET (window));

      if (parent_priv->group)
        {
          sit_window_group_add_window (parent_priv->group, window);
          priv->transient_parent_group = TRUE;
        }
    }

  update_window_actions (window);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_TRANSIENT_FOR]);
}

/**
 * sit_window_get_transient_for:
 * @window: a window
 *
 * Fetches the transient parent for this window.
 *
 * Returns: (nullable) (transfer none): the transient parent
 */
SitWindow *
sit_window_get_transient_for (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  return priv->transient_parent;
}

/**
 * sit_window_get_application:
 * @window: a window
 *
 * Gets the application object associated with the window.
 *
 * Returns: (nullable) (transfer none): the application
 */
SitApplication *
sit_window_get_application (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  return priv->application;
}

static void
sit_window_release_application (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->application)
    {
      SitApplication *application;

      /* steal reference into temp variable */
      application = priv->application;
      priv->application = NULL;
      sit_widget_remove_controller (SIT_WIDGET (window),
                                    priv->application_shortcut_controller);
      priv->application_shortcut_controller = NULL;

      sit_application_remove_window (application, window);
      g_object_unref (application);
    }
}

/**
 * sit_window_set_application:
 * @window: a window
 * @application: (nullable): a `SitApplication`
 *
 * Sets or unsets the application object associated with the window.
 *
 * The application will be kept alive for at least as long as it has
 * any windows associated with it (see [method@Gio.Application.hold]
 * for a way to keep it alive without windows).
 *
 * Normally, the connection between the application and the window will
 * remain until the window is destroyed, but you can explicitly remove
 * it by setting the @application to %NULL.
 *
 * This is equivalent to calling [method@Sit.Application.remove_window]
 * and/or [method@Sit.Application.add_window] on the old/new applications
 * as relevant.
 */
void
sit_window_set_application (SitWindow      *window,
                            SitApplication *application)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (priv->application != application)
    {
      sit_window_release_application (window);

      priv->application = application;

      if (priv->application != NULL)
        {
          SitApplicationAccels *app_accels;

          g_object_ref (priv->application);

          sit_application_add_window (priv->application, window);

          app_accels = sit_application_get_application_accels (priv->application);
          priv->application_shortcut_controller = sit_shortcut_controller_new_for_model (sit_application_accels_get_shortcuts (app_accels));
          sit_event_controller_set_static_name (priv->application_shortcut_controller, "gtk-application-shortcuts");
          sit_event_controller_set_propagation_phase (priv->application_shortcut_controller, SIT_PHASE_CAPTURE);
          sit_shortcut_controller_set_scope (SIT_SHORTCUT_CONTROLLER (priv->application_shortcut_controller), SIT_SHORTCUT_SCOPE_GLOBAL);
          sit_widget_add_controller (SIT_WIDGET (window), priv->application_shortcut_controller);
        }

      _sit_widget_update_parent_muxer (SIT_WIDGET (window));

      _sit_window_notify_keys_changed (window);

      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_APPLICATION]);
    }
}

/**
 * sit_window_set_destroy_with_parent:
 * @window: a window
 * @setting: whether to destroy the window with its transient parent
 *
 * Sets whether to destroy the window when the transient parent is destroyed.
 *
 * This is useful for dialogs that shouldn’t persist beyond the lifetime
 * of the main window they are associated with, for example.
 */
void
sit_window_set_destroy_with_parent (SitWindow *window,
                                    gboolean   setting)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (priv->destroy_with_parent == (setting != FALSE))
    return;

  priv->destroy_with_parent = setting;

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_DESTROY_WITH_PARENT]);
}

/**
 * sit_window_get_destroy_with_parent:
 * @window: a window
 *
 * Returns whether the window will be destroyed with its transient parent.
 *
 * Returns: true if the window will be destroyed with its transient parent
 */
gboolean
sit_window_get_destroy_with_parent (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->destroy_with_parent;
}

/**
 * sit_window_set_hide_on_close:
 * @window: a window
 * @setting: whether to hide the window when it is closed
 *
 * Sets whether clicking the close button will hide the window instead
 * of destroying it.
 */
void
sit_window_set_hide_on_close (SitWindow *window,
                              gboolean   setting)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (priv->hide_on_close == setting)
    return;

  priv->hide_on_close = setting;

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_HIDE_ON_CLOSE]);
}

/**
 * sit_window_get_hide_on_close:
 * @window: a window
 *
 * Returns whether the window will be hidden instead of destroyed when the close
 * button is clicked.
 *
 * Returns: true if the window will be hidden
 */
gboolean
sit_window_get_hide_on_close (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->hide_on_close;
}

static SitWindowGeometryInfo*
sit_window_get_geometry_info (SitWindow *window,
			      gboolean   create)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWindowGeometryInfo *info;

  info = priv->geometry_info;
  if (!info && create)
    {
      info = g_new0 (SitWindowGeometryInfo, 1);

      info->last.configure_request.x = 0;
      info->last.configure_request.y = 0;
      info->last.configure_request.width = -1;
      info->last.configure_request.height = -1;
      priv->geometry_info = info;
    }

  return info;
}

static void
unset_titlebar (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->title_box != NULL)
    {
      sit_widget_unparent (priv->title_box);
      priv->title_box = NULL;
      priv->titlebar = NULL;
    }
}

static gboolean
sit_window_is_composited (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkDisplay *display;

  display = priv->display;

  return gdk_display_is_rgba (display) && gdk_display_is_composited (display);
}

static gboolean
sit_window_supports_client_shadow (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkDisplay *display;

  display = priv->display;

  return gdk_display_supports_shadow_width (display);
}

static void
sit_window_enable_csd (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget = SIT_WIDGET (window);

  /* We need a visual with alpha for rounded corners */
  if (sit_window_is_composited (window))
    {
      sit_widget_add_css_class (widget, "csd");
    }
  else
    {
      sit_widget_add_css_class (widget, "solid-csd");
    }

  priv->client_decorated = TRUE;
}

/**
 * sit_window_set_titlebar:
 * @window: a window
 * @titlebar: (nullable): the widget to use as titlebar
 *
 * Sets a custom titlebar for the window.
 *
 * A typical widget used here is [class@Sit.HeaderBar], as it
 * provides various features expected of a titlebar while allowing
 * the addition of child widgets to it.
 *
 * If you set a custom titlebar, GTK will do its best to convince
 * the window manager not to put its own titlebar on the window.
 * Depending on the system, this function may not work for a window
 * that is already visible, so you set the titlebar before calling
 * [method@Sit.Widget.show].
 */
void
sit_window_set_titlebar (SitWindow *window,
                         SitWidget *titlebar)
{
  SitWidget *widget = SIT_WIDGET (window);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  gboolean was_mapped;

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (priv->titlebar == titlebar)
    return;

  if ((!priv->title_box && titlebar) || (priv->title_box && !titlebar))
    {
      was_mapped = _sit_widget_get_mapped (widget);
      if (_sit_widget_get_realized (widget))
        {
          g_warning ("sit_window_set_titlebar() called on a realized window");
          sit_widget_unrealize (widget);
        }
    }
  else
    was_mapped = FALSE;

  unset_titlebar (window);

  if (titlebar == NULL)
    {
      /* these are updated in realize() */
      priv->client_decorated = FALSE;
      sit_widget_remove_css_class (widget, "csd");
      sit_widget_remove_css_class (widget, "solid-csd");
    }
  else
    {
      priv->use_client_shadow = sit_window_supports_client_shadow (window);
      sit_window_enable_csd (window);

      priv->titlebar = titlebar;
      priv->title_box = titlebar;
      sit_widget_insert_before (priv->title_box, widget, NULL);

      sit_widget_add_css_class (titlebar, "titlebar");
    }

  if (was_mapped)
    sit_widget_map (widget);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_TITLEBAR]);
}

/**
 * sit_window_get_titlebar:
 * @window: a window
 *
 * Returns the titlebar that has been set with
 * [method@Sit.Window.set_titlebar].
 *
 * Returns: (nullable) (transfer none): the titlebar
 */
SitWidget *
sit_window_get_titlebar (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  return priv->titlebar;
}

/**
 * sit_window_set_decorated:
 * @window: a window
 * @setting: true to decorate the window
 *
 * Sets whether the window should be decorated.
 *
 * By default, windows are decorated with a title bar, resize
 * controls, etc. Some window managers allow GTK to disable these
 * decorations, creating a borderless window. If you set the decorated
 * property to false using this function, GTK will do its best to
 * convince the window manager not to decorate the window. Depending on
 * the system, this function may not have any effect when called on a
 * window that is already visible, so you should call it before calling
 * [method@Sit.Widget.show].
 *
 * On Windows, this function always works, since there’s no window manager
 * policy involved.
 */
void
sit_window_set_decorated (SitWindow *window,
                          gboolean   setting)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  setting = setting != FALSE;

  if (setting == priv->decorated)
    return;

  priv->decorated = setting;

  if (priv->surface)
    gdk_toplevel_set_decorated (GDK_TOPLEVEL (priv->surface), priv->decorated && !priv->client_decorated);

  update_window_actions (window);
  sit_widget_queue_resize (SIT_WIDGET (window));

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_DECORATED]);
}

/**
 * sit_window_get_decorated:
 * @window: a window
 *
 * Returns whether the window has been set to have decorations.
 *
 * Returns: true if the window has been set to have decorations
 */
gboolean
sit_window_get_decorated (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), TRUE);

  return priv->decorated;
}

/**
 * sit_window_set_deletable:
 * @window: a window
 * @setting: true to decorate the window as deletable
 *
 * Sets whether the window should be deletable.
 *
 * By default, windows have a close button in the window frame.
 * Some  window managers allow GTK to disable this button. If you
 * set the deletable property to false using this function, GTK
 * will do its best to convince the window manager not to show a
 * close button. Depending on the system, this function may not
 * have any effect when called on a window that is already visible,
 * so you should call it before calling [method@Sit.Widget.show].
 *
 * On Windows, this function always works, since there’s no window
 * manager policy involved.
 */
void
sit_window_set_deletable (SitWindow *window,
			  gboolean   setting)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  setting = setting != FALSE;

  if (setting == priv->deletable)
    return;

  priv->deletable = setting;

  if (priv->surface)
    gdk_toplevel_set_deletable (GDK_TOPLEVEL (priv->surface), priv->deletable);

  update_window_actions (window);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_DELETABLE]);
}

/**
 * sit_window_get_deletable:
 * @window: a window
 *
 * Returns whether the window has been set to have a close button.
 *
 * Returns: true if the window has been set to have a close button
 */
gboolean
sit_window_get_deletable (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), TRUE);

  return priv->deletable;
}

static SitWindowIconInfo*
get_icon_info (SitWindow *window)
{
  return g_object_get_qdata (G_OBJECT (window), quark_gtk_window_icon_info);
}

static void
free_icon_info (SitWindowIconInfo *info)
{
  g_free (info->icon_name);
  g_free (info);
}


static SitWindowIconInfo*
ensure_icon_info (SitWindow *window)
{
  SitWindowIconInfo *info;

  info = get_icon_info (window);

  if (info == NULL)
    {
      info = g_new0 (SitWindowIconInfo, 1);
      g_object_set_qdata_full (G_OBJECT (window),
                              quark_gtk_window_icon_info,
                              info,
                              (GDestroyNotify)free_icon_info);
    }

  return info;
}

static int
icon_size_compare (GdkTexture *a,
                   GdkTexture *b)
{
  int area_a, area_b;

  area_a = gdk_texture_get_width (a) * gdk_texture_get_height (a);
  area_b = gdk_texture_get_width (b) * gdk_texture_get_height (b);

  return area_a - area_b;
}

static GdkTexture *
render_paintable_to_texture (GdkPaintable *paintable)
{
  SitSnapshot *snapshot;
  GskRenderNode *node;
  int width, height;
  cairo_surface_t *surface;
  cairo_t *cr;
  GdkTexture *texture;

  width = gdk_paintable_get_intrinsic_width (paintable);
  height = gdk_paintable_get_intrinsic_height (paintable);

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);

  snapshot = sit_snapshot_new ();
  gdk_paintable_snapshot (paintable, snapshot, width, height);
  node = sit_snapshot_free_to_node (snapshot);

  cr = cairo_create (surface);
  gsk_render_node_draw (node, cr);
  cairo_destroy (cr);

  gsk_render_node_unref (node);

  texture = gdk_texture_new_for_surface (surface);
  cairo_surface_destroy (surface);

  return texture;
}

static GList *
icon_list_from_theme (SitWindow   *window,
		      const char *name)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *list;
  SitIconTheme *icon_theme;
  SitIconPaintable *info;
  GdkTexture *texture;
  int *sizes;
  int i;
  int scale;

  icon_theme = sit_icon_theme_get_for_display (priv->display);

  sizes = sit_icon_theme_get_icon_sizes (icon_theme, name);

  scale = sit_widget_get_scale_factor (SIT_WIDGET (window));

  list = NULL;
  for (i = 0; sizes[i]; i++)
    {
      /* FIXME
       * We need an EWMH extension to handle scalable icons
       * by passing their name to the WM. For now just use a
       * fixed size of 48.
       */
      if (sizes[i] == -1)
        info = sit_icon_theme_lookup_icon (icon_theme, name, NULL,
                                           48, scale,
                                           sit_widget_get_direction (SIT_WIDGET (window)),
                                           0);
      else
        info = sit_icon_theme_lookup_icon (icon_theme, name, NULL,
                                           sizes[i], scale,
                                           sit_widget_get_direction (SIT_WIDGET (window)),
                                           0);

      texture = render_paintable_to_texture (GDK_PAINTABLE (info));
      list = g_list_insert_sorted (list, texture, (GCompareFunc) icon_size_compare);
      g_object_unref (info);
    }

  g_free (sizes);

  return list;
}

static void
sit_window_realize_icon (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWindowIconInfo *info;
  GList *icon_list = NULL;

  g_return_if_fail (priv->surface != NULL);

  info = ensure_icon_info (window);

  if (info->realized)
    return;

  info->using_default_icon = FALSE;
  info->using_themed_icon = FALSE;

  /* Look up themed icon */
  if (icon_list == NULL && info->icon_name)
    {
      icon_list = icon_list_from_theme (window, info->icon_name);
      if (icon_list)
        info->using_themed_icon = TRUE;
    }

  /* Look up themed icon */
  if (icon_list == NULL && default_icon_name)
    {
      icon_list = icon_list_from_theme (window, default_icon_name);
      info->using_default_icon = TRUE;
      info->using_themed_icon = TRUE;
    }

  info->realized = TRUE;

  gdk_toplevel_set_icon_list (GDK_TOPLEVEL (priv->surface), icon_list);

  if (info->using_themed_icon)
    g_list_free_full (icon_list, g_object_unref);
}

GdkPaintable *
sit_window_get_icon_for_size (SitWindow *window,
                              int        size)
{
  const char *name;
  SitIconPaintable *info;
  int scale;

  name = sit_window_get_icon_name (window);

  if (!name)
    name = default_icon_name;
  if (!name)
    return NULL;

  scale = sit_widget_get_scale_factor (SIT_WIDGET (window));

  info = sit_icon_theme_lookup_icon (sit_icon_theme_get_for_display (sit_widget_get_display (SIT_WIDGET (window))),
                                     name, NULL, size, scale,
                                     sit_widget_get_direction (SIT_WIDGET (window)),
                                     0);
  if (info == NULL)
    return NULL;

  return GDK_PAINTABLE (info);
}

static void
sit_window_unrealize_icon (SitWindow *window)
{
  SitWindowIconInfo *info;

  info = get_icon_info (window);

  if (info == NULL)
    return;

  /* We don't clear the properties on the window, just figure the
   * window is going away.
   */

  info->realized = FALSE;

}

static void
update_themed_icon (SitWindow *window)
{
  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_ICON_NAME]);

  sit_window_unrealize_icon (window);

  if (_sit_widget_get_realized (SIT_WIDGET (window)))
    sit_window_realize_icon (window);
}

/**
 * sit_window_set_icon_name:
 * @window: a window
 * @name: (nullable): the name of the themed icon
 *
 * Sets the icon for the window from a named themed icon.
 *
 * See the docs for [class@Sit.IconTheme] for more details.
 * On some platforms, the window icon is not used at all.
 *
 * Note that this has nothing to do with the WM_ICON_NAME
 * property which is mentioned in the ICCCM.
 */
void
sit_window_set_icon_name (SitWindow  *window,
			  const char *name)
{
  SitWindowIconInfo *info;
  char *tmp;

  g_return_if_fail (SIT_IS_WINDOW (window));

  info = ensure_icon_info (window);

  if (g_strcmp0 (info->icon_name, name) == 0)
    return;

  tmp = info->icon_name;
  info->icon_name = g_strdup (name);
  g_free (tmp);

  update_themed_icon (window);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_ICON_NAME]);
}

/**
 * sit_window_get_icon_name:
 * @window: a window
 *
 * Returns the name of the themed icon for the window.
 *
 * Returns: (nullable): the icon name
 */
const char *
sit_window_get_icon_name (SitWindow *window)
{
  SitWindowIconInfo *info;

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  info = ensure_icon_info (window);

  return info->icon_name;
}

/**
 * sit_window_set_default_icon_name:
 * @name: the name of the themed icon
 *
 * Sets an icon to be used as fallback.
 *
 * The fallback icon is used for windows that
 * haven't had [method@Sit.Window.set_icon_name]
 * called on them.
 */
void
sit_window_set_default_icon_name (const char *name)
{
  GList *tmp_list;
  GList *toplevels;

  g_free (default_icon_name);
  default_icon_name = g_strdup (name);

  /* Update all toplevels */
  toplevels = sit_window_list_toplevels ();
  tmp_list = toplevels;
  while (tmp_list != NULL)
    {
      SitWindowIconInfo *info;
      SitWindow *w = tmp_list->data;

      info = get_icon_info (w);
      if (info && info->using_default_icon && info->using_themed_icon)
        {
          sit_window_unrealize_icon (w);
          if (_sit_widget_get_realized (SIT_WIDGET (w)))
            sit_window_realize_icon (w);
        }

      tmp_list = tmp_list->next;
    }
  g_list_free (toplevels);
}

/**
 * sit_window_get_default_icon_name:
 *
 * Returns the fallback icon name for windows.
 *
 * The returned string is owned by GTK and should not
 * be modified. It is only valid until the next call to
 * [func@Sit.Window.set_default_icon_name].
 *
 * Returns: (nullable): the fallback icon name for windows
 */
const char *
sit_window_get_default_icon_name (void)
{
  return default_icon_name;
}

static void
sit_window_update_csd_size (SitWindow *window,
                            int       *width,
                            int       *height,
                            int        apply)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitBorder window_border = { 0 };
  int w, h;

  if (!priv->decorated ||
      priv->fullscreen)
    return;

  get_shadow_width (window, &window_border);
  w = *width + apply * (window_border.left + window_border.right);
  h = *height + apply * (window_border.top + window_border.bottom);

  /* Make sure the size remains acceptable */
  if (w < 1)
    w = 1;
  if (h < 1)
    h = 1;

  /* Only update given size if not negative */
  if (*width > -1)
    *width = w;
  if (*height > -1)
    *height = h;
}

static void
sit_window_set_default_size_internal (SitWindow    *window,
                                      gboolean      change_width,
                                      int           width,
                                      gboolean      change_height,
                                      int           height)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (change_width == FALSE || width >= -1);
  g_return_if_fail (change_height == FALSE || height >= -1);

  g_object_freeze_notify (G_OBJECT (window));

  if (change_width)
    {
      if (priv->default_width != width)
        {
          priv->default_width = width;
          g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_DEFAULT_WIDTH]);
        }
    }

  if (change_height)
    {
      if (priv->default_height != height)
        {
          priv->default_height = height;
          g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_DEFAULT_HEIGHT]);
        }
    }

  g_object_thaw_notify (G_OBJECT (window));
}

/**
 * sit_window_set_default_size:
 * @window: a window
 * @width: width in pixels, or -1 to unset the default width
 * @height: height in pixels, or -1 to unset the default height
 *
 * Sets the default size of a window.
 *
 * The default size of a window is the size that will be used
 * if no other constraints apply.
 *
 * The default size will be updated whenever the window is resized
 * to reflect the new size, unless the window is forced to a size,
 * like when it is maximized or fullscreened.
 *
 * If the window’s minimum size request is larger than
 * the default, the default will be ignored.
 *
 * Setting the default size to a value <= 0 will cause it to be
 * ignored and the natural size request will be used instead. It
 * is possible to do this while the window is showing to "reset"
 * it to its initial size.
 *
 * Unlike [method@Sit.Widget.set_size_request], which sets a size
 * request for a widget and thus would keep users from shrinking
 * the window, this function only sets the initial size, just as
 * if the user had resized the window themselves. Users can still
 * shrink the window again as they normally would. Setting a default
 * size of -1 means to use the “natural” default size (the size request
 * of the window).
 *
 * If you use this function to reestablish a previously saved window size,
 * note that the appropriate size to save is the one returned by
 * [method@Sit.Window.get_default_size]. Using the window allocation
 * directly will not work in all circumstances and can lead to growing
 * or shrinking windows.
 */
void
sit_window_set_default_size (SitWindow   *window,
			     int          width,
			     int          height)
{
  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (width >= -1);
  g_return_if_fail (height >= -1);

  sit_window_set_default_size_internal (window, TRUE, width, TRUE, height);
  sit_widget_queue_resize (SIT_WIDGET (window));
}

/**
 * sit_window_get_default_size:
 * @window: a window
 * @width: (out) (optional): location to store the default width
 * @height: (out) (optional): location to store the default height
 *
 * Gets the default size of the window.
 *
 * A value of 0 for the width or height indicates that a default
 * size has not been explicitly set for that dimension, so the
 * “natural” size of the window will be used.
 *
 * This function is the recommended way for [saving window state
 * across restarts of applications](https://developer.gnome.org/documentation/tutorials/save-state.html).
 */
void
sit_window_get_default_size (SitWindow *window,
			     int       *width,
			     int       *height)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (width != NULL)
    *width = priv->default_width;

  if (height != NULL)
    *height = priv->default_height;
}

static gboolean
sit_window_close_request (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->hide_on_close)
    {
      sit_widget_set_visible (SIT_WIDGET (window), FALSE);
      return TRUE;
    }

  return FALSE;
}

gboolean
sit_window_emit_close_request (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  gboolean handled;

  /* Avoid re-entrancy issues when calling sit_window_close from a
   * close-request handler */
  if (priv->in_emit_close_request)
    return TRUE;

  priv->in_emit_close_request = TRUE;
  g_signal_emit (window, window_signals[CLOSE_REQUEST], 0, &handled);
  priv->in_emit_close_request = FALSE;

  return handled;
}

static void
sit_window_finalize (GObject *object)
{
  SitWindow *window = SIT_WINDOW (object);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkSeat *seat;

  g_free (priv->title);
  sit_window_release_application (window);

  if (priv->geometry_info)
    {
      g_free (priv->geometry_info);
    }

  if (priv->keys_changed_handler)
    {
      g_source_remove (priv->keys_changed_handler);
      priv->keys_changed_handler = 0;
    }

  seat = gdk_display_get_default_seat (priv->display);
  if (seat)
    g_signal_handlers_disconnect_by_func (seat, device_removed_cb, window);

#ifdef GDK_WINDOWING_X11
  g_signal_handlers_disconnect_by_func (sit_settings_get_for_display (priv->display),
                                        sit_window_on_theme_variant_changed,
                                        window);
#endif

  g_free (priv->startup_id);

  if (priv->mnemonics_display_timeout_id)
    {
      g_source_remove (priv->mnemonics_display_timeout_id);
      priv->mnemonics_display_timeout_id = 0;
    }

  if (priv->focus_visible_timeout)
    {
      g_source_remove (priv->focus_visible_timeout);
      priv->focus_visible_timeout = 0;
    }

  g_clear_object (&priv->constraint_solver);
  g_clear_object (&priv->renderer);
  g_clear_object (&priv->resize_cursor);

  G_OBJECT_CLASS (sit_window_parent_class)->finalize (object);
}

static gboolean
update_csd_visibility (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  gboolean visible;

  if (priv->title_box == NULL)
    return FALSE;

  visible = !priv->fullscreen &&
            priv->decorated;

  sit_widget_set_child_visible (priv->title_box, visible);

  return visible;
}

static void
update_window_actions (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  gboolean is_sovereign_window = !priv->modal && !priv->transient_parent;
  GdkToplevelCapabilities capabilities;

  if (priv->surface)
    capabilities = gdk_toplevel_get_capabilities (GDK_TOPLEVEL (priv->surface));
  else
    capabilities = GDK_TOPLEVEL_CAPABILITIES_MINIMIZE |
                   GDK_TOPLEVEL_CAPABILITIES_MAXIMIZE;

  sit_widget_action_set_enabled (SIT_WIDGET (window), "window.minimize",
                                 is_sovereign_window && (capabilities & GDK_TOPLEVEL_CAPABILITIES_MINIMIZE));
  sit_widget_action_set_enabled (SIT_WIDGET (window), "window.toggle-maximized",
                                 is_sovereign_window && priv->resizable && (capabilities & GDK_TOPLEVEL_CAPABILITIES_MAXIMIZE));
  sit_widget_action_set_enabled (SIT_WIDGET (window), "window.close",
                                 priv->deletable);

  update_csd_visibility (window);
}

static gboolean
sit_window_should_use_csd (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  const char *csd_env;

  if (!priv->decorated)
    return FALSE;

  csd_env = g_getenv ("SIT_CSD");

#ifdef GDK_WINDOWING_BROADWAY
  if (GDK_IS_BROADWAY_DISPLAY (sit_widget_get_display (SIT_WIDGET (window))))
    return TRUE;
#endif

#ifdef GDK_WINDOWING_WAYLAND
  if (GDK_IS_WAYLAND_DISPLAY (sit_widget_get_display (SIT_WIDGET (window))))
    {
      GdkDisplay *gdk_display = sit_widget_get_display (SIT_WIDGET (window));
      return !gdk_wayland_display_prefers_ssd (gdk_display);
    }
#endif

#ifdef GDK_WINDOWING_WIN32
  if (g_strcmp0 (csd_env, "0") != 0 &&
      GDK_IS_WIN32_DISPLAY (sit_widget_get_display (SIT_WIDGET (window))))
    return TRUE;
#endif

  return (g_strcmp0 (csd_env, "1") == 0);
}

static void
sit_window_show (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (!g_list_store_find (toplevel_list, window, NULL))
    g_warning ("A window is shown after it has been destroyed. This will leave the window in an inconsistent state.");

  _sit_widget_set_visible_flag (widget, TRUE);

  sit_css_node_validate (sit_widget_get_css_node (widget));

  sit_widget_realize (widget);
  sit_widget_realize_at_context (widget);

  sit_window_present_toplevel (window);

  sit_widget_map (widget);

  if (!priv->focus_widget)
    sit_window_move_focus (widget, SIT_DIR_TAB_FORWARD);

  if (priv->modal)
    sit_grab_add (widget);
}

static void
sit_window_hide (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  _sit_widget_set_visible_flag (widget, FALSE);
  sit_widget_unmap (widget);

  if (priv->modal)
    sit_grab_remove (widget);
}

static GdkToplevelLayout *
sit_window_compute_base_layout (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkToplevelLayout *layout;

  layout = gdk_toplevel_layout_new ();

  gdk_toplevel_layout_set_resizable (layout, priv->resizable);

  return layout;
}

static void
sit_window_present_toplevel (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkToplevelLayout *layout;

  layout = sit_window_compute_base_layout (window);
  if (priv->is_set_maximized)
    gdk_toplevel_layout_set_maximized (layout, priv->maximized);
  if (priv->is_set_fullscreen)
    gdk_toplevel_layout_set_fullscreen (layout, priv->fullscreen,
                                        priv->initial_fullscreen_monitor);
  gdk_toplevel_present (GDK_TOPLEVEL (priv->surface), layout);
  gdk_toplevel_layout_unref (layout);
}

static void
sit_window_update_toplevel (SitWindow         *window,
                            GdkToplevelLayout *layout)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (_sit_widget_get_mapped (SIT_WIDGET (window)))
    gdk_toplevel_present (GDK_TOPLEVEL (priv->surface), layout);
  gdk_toplevel_layout_unref (layout);
}

static void
sit_window_notify_startup (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (!disable_startup_notification)
    {
      /* Do we have a custom startup-notification id? */
      if (priv->startup_id != NULL)
        {
          /* Make sure we have a "real" id */
          if (!startup_id_is_fake (priv->startup_id))
            gdk_toplevel_set_startup_id (GDK_TOPLEVEL (priv->surface), priv->startup_id);

          g_free (priv->startup_id);
          priv->startup_id = NULL;
        }
      else
        gdk_toplevel_set_startup_id (GDK_TOPLEVEL (priv->surface), NULL);
    }
}

static void
sit_window_map (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *child = priv->child;

  SIT_WIDGET_CLASS (sit_window_parent_class)->map (widget);

  if (child != NULL && sit_widget_get_visible (child))
    sit_widget_map (child);

  if (priv->title_box != NULL &&
      sit_widget_get_visible (priv->title_box) &&
      sit_widget_get_child_visible (priv->title_box))
    sit_widget_map (priv->title_box);

  sit_widget_realize_at_context (widget);

  sit_window_present_toplevel (window);

  if (priv->minimize_initially)
    gdk_toplevel_minimize (GDK_TOPLEVEL (priv->surface));

  sit_window_set_theme_variant (window);

  if (!priv->in_present)
    sit_window_notify_startup (window);

  /* inherit from transient parent, so that a dialog that is
   * opened via keynav shows focus initially
   */
  if (priv->transient_parent)
    sit_window_set_focus_visible (window, sit_window_get_focus_visible (priv->transient_parent));
  else
    sit_window_set_focus_visible (window, FALSE);

  if (priv->application)
    sit_application_handle_window_map (priv->application, window);
}

static void
sit_window_unmap (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *child = priv->child;

  SIT_WIDGET_CLASS (sit_window_parent_class)->unmap (widget);
  gdk_surface_hide (priv->surface);

  _sit_window_set_is_active (window, FALSE);

  sit_accessible_update_state (SIT_ACCESSIBLE (window),
                               SIT_ACCESSIBLE_STATE_HIDDEN, TRUE,
                               -1);

  sit_widget_unrealize_at_context (widget);

  if (priv->title_box != NULL)
    sit_widget_unmap (priv->title_box);

  if (child != NULL)
    sit_widget_unmap (child);
}

static void
get_shadow_width (SitWindow *window,
                  SitBorder *shadow_width)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitCssStyle *style;

  if (!priv->decorated)
    goto out;

  if (!priv->client_decorated ||
      !priv->use_client_shadow)
    goto out;

  if (priv->maximized ||
      priv->fullscreen)
    goto out;

  style = sit_css_node_get_style (sit_widget_get_css_node (SIT_WIDGET (window)));

  /* Calculate the size of the drop shadows ... */
  sit_css_shadow_value_get_extents (style->used->box_shadow, shadow_width);

  shadow_width->left = MAX (shadow_width->left, RESIZE_HANDLE_SIZE);
  shadow_width->top = MAX (shadow_width->top, RESIZE_HANDLE_SIZE);
  shadow_width->bottom = MAX (shadow_width->bottom, RESIZE_HANDLE_SIZE);
  shadow_width->right = MAX (shadow_width->right, RESIZE_HANDLE_SIZE);

  return;

out:
  *shadow_width = (SitBorder) {0, 0, 0, 0};
}

static void
border_widget_destroyed (gpointer data,
                         GObject *object)
{
  SitWindow *window = data;
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  priv->sit_border_widget = NULL;
  sit_widget_queue_draw (SIT_WIDGET (window));
}

gboolean
_sit_window_set_border_widget (SitWindow *window,
                               SitWidget *widget)
{
  SitWindowPrivate *priv;

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);
  g_return_val_if_fail (widget == NULL || SIT_IS_WIDGET (widget), FALSE);

  if (widget != NULL &&
      (widget == SIT_WIDGET (window) ||
       sit_widget_get_native (widget) != SIT_NATIVE (window) ||
       !sit_widget_is_ancestor (widget, SIT_WIDGET (window))))
    return FALSE;

  priv = sit_window_get_instance_private (window);
  if (priv->sit_border_widget == widget)
    return TRUE;

  if (priv->sit_border_widget != NULL)
    g_object_weak_unref (G_OBJECT (priv->sit_border_widget), border_widget_destroyed, window);
  priv->sit_border_widget = widget;
  if (widget != NULL)
    g_object_weak_ref (G_OBJECT (widget), border_widget_destroyed, window);
  g_clear_pointer (&priv->sit_input_region, cairo_region_destroy);

  sit_widget_queue_draw (SIT_WIDGET (window));
  return TRUE;
}

void
_sit_window_invalidate_border_region (SitWindow *window,
                                      SitWidget *widget)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->sit_border_widget != NULL &&
      (priv->sit_border_widget == widget ||
       sit_widget_is_ancestor (priv->sit_border_widget, widget)))
    g_clear_pointer (&priv->sit_input_region, cairo_region_destroy);
}

gboolean
_sit_window_get_border_box (SitWindow      *window,
                            GskRoundedRect *box)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget = priv->sit_border_widget;
  graphene_matrix_t matrix;
  GskRoundedRect border;
  double xx, yx, xy, yy, dx, dy;
  double x, y, width, height;
  unsigned flip;

  if (widget == NULL || !sit_widget_get_mapped (widget) ||
      sit_widget_get_native (widget) != SIT_NATIVE (window) ||
      !sit_widget_compute_transform (widget, SIT_WIDGET (window), &matrix) ||
      !graphene_matrix_to_2d (&matrix, &xx, &yx, &xy, &yy, &dx, &dy) ||
      xy != 0 || yx != 0 || xx == 0 || yy == 0 ||
      !isfinite (xx) || !isfinite (yy) || !isfinite (dx) || !isfinite (dy))
    return FALSE;

  sit_widget_get_border_box (widget, &border);
  if (border.bounds.size.width <= 0 || border.bounds.size.height <= 0)
    return FALSE;

  x = border.bounds.origin.x * xx + dx;
  y = border.bounds.origin.y * yy + dy;
  width = border.bounds.size.width * xx;
  height = border.bounds.size.height * yy;
  box->bounds = GRAPHENE_RECT_INIT (MIN (x, x + width), MIN (y, y + height),
                                   fabs (width), fabs (height));
  flip = (xx < 0 ? 1 : 0) ^ (yy < 0 ? 3 : 0);
  for (unsigned i = 0; i < 4; i++)
    {
      box->corner[i].width = border.corner[i ^ flip].width * fabs (xx);
      box->corner[i].height = border.corner[i ^ flip].height * fabs (yy);
      if (!isfinite (box->corner[i].width) || !isfinite (box->corner[i].height))
        return FALSE;
    }

  return isfinite (box->bounds.origin.x) && isfinite (box->bounds.origin.y) &&
         isfinite (box->bounds.size.width) && isfinite (box->bounds.size.height);
}

static void
add_resize_input (SitWindow            *window,
                  cairo_region_t       *region,
                  const GskRoundedRect *box,
                  double                native_x,
                  double                native_y,
                  guint                 edges,
                  const SitBorder      *handle_size)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  double left = box->bounds.origin.x + native_x;
  double top = box->bounds.origin.y + native_y;
  double right = left + box->bounds.size.width;
  double bottom = top + box->bounds.size.height;
  int width = gdk_surface_get_width (priv->surface);
  int height = gdk_surface_get_height (priv->surface);
  int first = CLAMP (ceil (top - RESIZE_HANDLE_SIZE - 0.5), 0, height);
  int last = CLAMP (ceil (bottom + RESIZE_HANDLE_SIZE - 0.5), 0, height);
  int x1 = CLAMP (ceil (left - RESIZE_HANDLE_SIZE - 0.5), 0, width);
  int x2 = CLAMP (ceil (right + RESIZE_HANDLE_SIZE - 0.5), 0, width);
  if (edges == 0xff &&
      handle_size->left >= RESIZE_HANDLE_SIZE && handle_size->right >= RESIZE_HANDLE_SIZE &&
      handle_size->top >= RESIZE_HANDLE_SIZE && handle_size->bottom >= RESIZE_HANDLE_SIZE &&
      floor (left) == left && floor (top) == top &&
      floor (right) == right && floor (bottom) == bottom)
    {
      cairo_rectangle_int_t outer = { x1, first, x2 - x1, last - first };
      int bx1 = CLAMP (left, 0, width);
      int by1 = CLAMP (top, 0, height);
      int bx2 = CLAMP (right, 0, width);
      int by2 = CLAMP (bottom, 0, height);
      cairo_rectangle_int_t inner = { bx1, by1, bx2 - bx1, by2 - by1 };
      cairo_region_t *handles = cairo_region_create_rectangle (&outer);

      cairo_region_subtract_rectangle (handles, &inner);
      cairo_region_union (region, handles);
      cairo_region_destroy (handles);
      return;
    }

  for (int y = first; y < last; y++)
    {
      int start[2] = { x1, CLAMP (ceil (right - 0.5), x1, x2) };
      int end[2] = { CLAMP (ceil (left - 0.5), x1, x2), x2 };
      int n = 2;

      if (y + 0.5 < top || y + 0.5 >= bottom)
        {
          end[0] = x2;
          n = 1;
        }

      for (int i = 0; i < n; i++)
        {
          int run = -1;

          for (int x = start[i]; x <= end[i]; x++)
            {
              gboolean resize = x < end[i] &&
                edge_for_border (box, handle_size, edges, x + 0.5 - native_x,
                                  y + 0.5 - native_y) != -1;

              if (resize && run < 0)
                run = x;
              else if (!resize && run >= 0)
                {
                  cairo_rectangle_int_t rect = { run, y, x - run, 1 };
                  cairo_region_union_rectangle (region, &rect);
                  run = -1;
                }
            }
        }
    }
}

static void
update_realized_window_properties (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkRectangle rect;
  SitCssBoxes css_boxes;
  const graphene_rect_t *border_rect;
  double native_x, native_y;

  GskRoundedRect border;

  if (priv->surface == NULL)
    return;

  sit_native_get_surface_transform (SIT_NATIVE (window), &native_x, &native_y);

  if (_sit_window_get_border_box (window, &border))
    {
      cairo_region_t *region;
      guint edges = get_resize_edges (window);
      int width = gdk_surface_get_width (priv->surface);
      int height = gdk_surface_get_height (priv->surface);
      SitBorder handle_size = { 0 };

      if (edges != 0)
        get_resize_handle (window, &handle_size);

      if (priv->sit_input_region != NULL &&
          gsk_rounded_rect_equal (&border, &priv->sit_input_box) &&
          native_x == priv->sit_input_x && native_y == priv->sit_input_y &&
          width == priv->sit_input_width && height == priv->sit_input_height &&
          edges == priv->sit_input_edges &&
          handle_size.left == priv->sit_input_handle.left &&
          handle_size.top == priv->sit_input_handle.top &&
          handle_size.right == priv->sit_input_handle.right &&
          handle_size.bottom == priv->sit_input_handle.bottom)
        return;

      region = sit_widget_create_border_region (priv->sit_border_widget, NULL, NULL);
      if (region != NULL)
        {
          if (edges != 0)
            add_resize_input (window, region, &border, native_x, native_y, edges, &handle_size);
          gdk_surface_set_input_region (priv->surface, region);
          g_clear_pointer (&priv->sit_input_region, cairo_region_destroy);
          priv->sit_input_region = region;
          priv->sit_input_box = border;
          priv->sit_input_x = native_x;
          priv->sit_input_y = native_y;
          priv->sit_input_width = width;
          priv->sit_input_height = height;
          priv->sit_input_edges = edges;
          priv->sit_input_handle = handle_size;
          return;
        }
    }

  if (!priv->client_decorated || !priv->use_client_shadow)
    {
      if (priv->sit_input_region != NULL)
        {
          gdk_surface_set_input_region (priv->surface, NULL);
          g_clear_pointer (&priv->sit_input_region, cairo_region_destroy);
        }
      return;
    }

  g_clear_pointer (&priv->sit_input_region, cairo_region_destroy);

  /* update the input shape, which makes it so that clicks
   * outside the border windows go through. */
  sit_css_boxes_init (&css_boxes, SIT_WIDGET (window));
  border_rect = sit_css_boxes_get_border_rect (&css_boxes);

  /* This logic is duplicated in get_edge_for_coordinates() */
  rect.x = native_x + border_rect->origin.x - RESIZE_HANDLE_SIZE;
  rect.y = native_y + border_rect->origin.y - RESIZE_HANDLE_SIZE;
  rect.width = border_rect->size.width + 2 * RESIZE_HANDLE_SIZE;
  rect.height = border_rect->size.height + 2 * RESIZE_HANDLE_SIZE;

  if (rect.width > 0 && rect.height > 0)
    {
      cairo_region_t *region = cairo_region_create_rectangle (&rect);

      gdk_surface_set_input_region (priv->surface, region);
      cairo_region_destroy (region);
    }
}

gboolean
_sit_window_update_border_geometry (SitWindow      *window,
                                    GskRoundedRect *box)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->sit_border_widget == NULL && priv->sit_input_region == NULL)
    return FALSE;

  update_realized_window_properties (window);
  return _sit_window_get_border_box (window, box);
}

/* NB: When orientation is VERTICAL, width/height are flipped.
 * The code uses the terms nonetheless to make it more intuitive
 * to understand.
 */
static void
sit_window_compute_min_size (SitWidget      *window,
                             SitOrientation  orientation,
                             int             current_width,
                             int             current_height,
                             int            *min_width,
                             int            *min_height)
{
  double current_ratio = (double) current_width / current_height;
  int start_width, end_width, start_height, end_height;

  /*
   * We'd want to do
   *     sit_widget_measure (window, orientation, current_height,
   *                         &start_width, NULL, NULL, NULL);
   * to find the smallest acceptable width for the 'start_width' bound
   * here; but it could be expensive to measure the whole window against
   * its preferred mode.  Instead, since we're doing a binary search
   * anyway, start with the overall minimum width, and reject widths
   * that would require a larger height in the loop below.
   */
  sit_widget_measure (window, orientation, -1, &start_width, NULL, NULL, NULL);
  sit_widget_measure (window, OPPOSITE_ORIENTATION (orientation),
                      start_width, &start_height, NULL, NULL, NULL);
  end_width = current_width;
  sit_widget_measure (window, OPPOSITE_ORIENTATION (orientation),
                      current_width, &end_height, NULL, NULL, NULL);

  if (end_height == current_height)
    {
      /* The current height is the minimum height for this width.  Don't
       * run the search, just find the minimum width for this height. */
      *min_height = current_height;
      sit_widget_measure (window, orientation, current_height,
                          min_width, NULL, NULL, NULL);
      return;
    }

  /* The width we're looking for is always between start_width and
   * end_width, inclusive.  We stop the search either when we discover
   * equal heights at both ends, or when there are just two options left
   * on either sides of the current ratio.
   */
  while (start_height > end_height && start_width + 1 < end_width)
    {
      int mid_width, mid_height;
      double mid_ratio;

      mid_width = (start_width + end_width) / 2;
      sit_widget_measure (window, OPPOSITE_ORIENTATION (orientation),
                          mid_width, &mid_height, NULL, NULL, NULL);

      mid_ratio = (double) mid_width / mid_height;
      if (mid_ratio == current_ratio)
        {
          *min_width = mid_width;
          *min_height = mid_height;
          return;
        }
      else if (mid_ratio < current_ratio)
        {
          /* This includes the case where mid_height > current_height */
          start_width = mid_width;
          start_height = mid_height;
        }
      else
        {
          end_width = mid_width;
          end_height = mid_height;
        }
    }

  /* Between the 'start' and 'end' points, whose widths could either be
   * the same or differ by one, pick 'end' because it's guaranteed
   * to be <= 'current' for both width and height, while 'start' may
   * have a larger height.
   */

  *min_height = end_height;

  if (start_height > end_height)
    {
      /* Must have broken out of the loop because we saw start_width and
       * end_width differ by exactly one.  This means end_width must be
       * the minimum width for end_height, so no need to measure the
       * widget here again, against its preferred size request mode.
       */
      g_assert (start_width + 1 == end_width);
      *min_width = end_width;
    }
  else
    sit_widget_measure (window, orientation, end_height,
                        min_width, NULL, NULL, NULL);
}

static void
sit_window_compute_default_size (SitWindow *window,
                                 int        cur_width,
                                 int        cur_height,
                                 int        max_width,
                                 int        max_height,
                                 int       *min_width,
                                 int       *min_height,
                                 int       *width,
                                 int       *height)
{
  SitWidget *widget = SIT_WIDGET (window);
  SitSizeRequestMode request_mode = sit_widget_get_request_mode (widget);

  if (request_mode == SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT)
    {
      int minimum, natural;

      sit_widget_measure (widget, SIT_ORIENTATION_VERTICAL, -1,
                          &minimum, &natural,
                          NULL, NULL);
      *min_height = minimum;
      if (cur_height <= 0)
        cur_height = natural;
      *height = MAX (minimum, MIN (max_height, cur_height));

      sit_widget_measure (widget, SIT_ORIENTATION_HORIZONTAL,
                          *height,
                          &minimum, &natural,
                          NULL, NULL);
      *min_width = minimum;
      if (cur_width <= 0)
        cur_width = natural;
      *width = MAX (minimum, MIN (max_width, cur_width));

      sit_window_compute_min_size (widget, SIT_ORIENTATION_VERTICAL,
                                   *height, *width,
                                   min_height, min_width);
    }
  else /* SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH or CONSTANT_SIZE */
    {
      int minimum, natural;

      sit_widget_measure (widget, SIT_ORIENTATION_HORIZONTAL, -1,
                          &minimum, &natural,
                          NULL, NULL);
      *min_width = minimum;
      if (cur_width <= 0)
        cur_width = natural;
      *width = MAX (minimum, MIN (max_width, cur_width));

      sit_widget_measure (widget, SIT_ORIENTATION_VERTICAL,
                          *width,
                          &minimum, &natural,
                          NULL, NULL);
      *min_height = minimum;
      if (cur_height <= 0)
        cur_height = natural;

      *height = MAX (minimum, MIN (max_height, cur_height));

      if (request_mode != SIT_SIZE_REQUEST_CONSTANT_SIZE)
        sit_window_compute_min_size (widget, SIT_ORIENTATION_HORIZONTAL,
                                     *width, *height,
                                     min_width, min_height);
    }
}

static gboolean
should_remember_size (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (!priv->resizable)
    return FALSE;

  return !(priv->state & (GDK_TOPLEVEL_STATE_FULLSCREEN |
                          GDK_TOPLEVEL_STATE_MAXIMIZED |
                          GDK_TOPLEVEL_STATE_TILED |
                          GDK_TOPLEVEL_STATE_TOP_TILED |
                          GDK_TOPLEVEL_STATE_RIGHT_TILED |
                          GDK_TOPLEVEL_STATE_BOTTOM_TILED |
                          GDK_TOPLEVEL_STATE_LEFT_TILED |
                          GDK_TOPLEVEL_STATE_MINIMIZED));
}

static void
toplevel_compute_size (GdkToplevel     *toplevel,
                       GdkToplevelSize *size,
                       SitWidget       *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  int width, height;
  SitBorder shadow;
  int bounds_width, bounds_height;
  int min_width, min_height;

  gdk_toplevel_size_get_bounds (size, &bounds_width, &bounds_height);

  sit_window_compute_default_size (window,
                                   priv->default_width, priv->default_height,
                                   bounds_width, bounds_height,
                                   &min_width, &min_height,
                                   &width, &height);

  if (width < min_width)
    width = min_width;
  if (height < min_height)
    height = min_height;

  if (should_remember_size (window))
    sit_window_set_default_size_internal (window, TRUE, width, TRUE, height);

  sit_window_update_csd_size (window,
                              &width, &height,
                              INCLUDE_CSD_SIZE);
  sit_window_update_csd_size (window,
                              &min_width, &min_height,
                              INCLUDE_CSD_SIZE);

  gdk_toplevel_size_set_min_size (size, min_width, min_height);

  gdk_toplevel_size_set_size (size, width, height);

  if (priv->use_client_shadow)
    {
      get_shadow_width (window, &shadow);
      gdk_toplevel_size_set_shadow_width (size,
                                          shadow.left, shadow.right,
                                          shadow.top, shadow.bottom);
    }

  sit_widget_clear_resize_queued (widget);
}

static void
sit_window_realize (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkSurface *surface;
  GdkFrameClock *frame_clock;
  int old_scale;

  old_scale = sit_widget_get_scale_factor (widget);

  /* Create default title bar */
  if (!priv->client_decorated && sit_window_should_use_csd (window))
    {
      if (sit_window_is_composited (window))
        {
          priv->use_client_shadow = sit_window_supports_client_shadow (window);
          sit_window_enable_csd (window);

          if (priv->title_box == NULL)
            {
              priv->title_box = sit_header_bar_new ();
              sit_widget_add_css_class (priv->title_box, "titlebar");
              sit_widget_add_css_class (priv->title_box, "default-decoration");

              sit_widget_insert_before (priv->title_box, widget, NULL);
            }

          update_window_actions (window);
        }
      else
        priv->use_client_shadow = FALSE;
    }

  surface = gdk_surface_new_toplevel (sit_widget_get_display (widget));
  priv->surface = surface;
  gdk_surface_set_widget (surface, widget);

  if (priv->renderer == NULL)
    priv->renderer = gsk_renderer_new_for_surface_full (surface, TRUE);

  g_signal_connect_swapped (surface, "notify::state", G_CALLBACK (surface_state_changed), widget);
  g_signal_connect_swapped (surface, "notify::mapped", G_CALLBACK (surface_state_changed), widget);
  g_signal_connect_swapped (surface, "notify::capabilities", G_CALLBACK (update_window_actions), widget);
  g_signal_connect (surface, "render", G_CALLBACK (surface_render), widget);
  g_signal_connect (surface, "event", G_CALLBACK (surface_event), widget);
  g_signal_connect (surface, "compute-size", G_CALLBACK (toplevel_compute_size), widget);

  frame_clock = gdk_surface_get_frame_clock (surface);
  g_signal_connect (frame_clock, "after-paint", G_CALLBACK (after_paint), widget);

  SIT_WIDGET_CLASS (sit_window_parent_class)->realize (widget);

  sit_root_start_layout (SIT_ROOT (window));

  if (priv->transient_parent &&
      _sit_widget_get_realized (SIT_WIDGET (priv->transient_parent)))
    {
      SitWindowPrivate *parent_priv = sit_window_get_instance_private (priv->transient_parent);
      gdk_toplevel_set_transient_for (GDK_TOPLEVEL (surface), parent_priv->surface);
    }

  if (priv->title)
    gdk_toplevel_set_title (GDK_TOPLEVEL (surface), priv->title);

  gdk_toplevel_set_decorated (GDK_TOPLEVEL (surface), priv->decorated && !priv->client_decorated);
  gdk_toplevel_set_deletable (GDK_TOPLEVEL (surface), priv->deletable);
  gdk_toplevel_set_modal (GDK_TOPLEVEL (surface), priv->modal);
  gdk_toplevel_set_gravity (GDK_TOPLEVEL (surface), get_gdk_gravity (window));

#ifdef GDK_WINDOWING_X11

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

  if (priv->startup_id)
    {
      if (GDK_IS_X11_SURFACE (surface))
        {
          guint32 timestamp = extract_time_from_startup_id (priv->startup_id);
          if (timestamp != GDK_CURRENT_TIME)
            gdk_x11_surface_set_user_time (surface, timestamp);
        }
    }

  if (priv->initial_timestamp != GDK_CURRENT_TIME)
    {
      if (GDK_IS_X11_SURFACE (surface))
        gdk_x11_surface_set_user_time (surface, priv->initial_timestamp);
    }

G_GNUC_END_IGNORE_DEPRECATIONS
#endif

  update_realized_window_properties (window);

  if (priv->application)
    sit_application_handle_window_realize (priv->application, window);

  sit_window_realize_icon (window);

  if (old_scale != sit_widget_get_scale_factor (widget))
    _sit_widget_scale_changed (widget);

  sit_native_realize (SIT_NATIVE (window));

  update_window_actions (window);
}

static void
sit_window_unrealize (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWindowGeometryInfo *info;
  GdkSurface *surface;
  GdkFrameClock *frame_clock;

  sit_native_unrealize (SIT_NATIVE (window));

  g_clear_pointer (&priv->sit_input_region, cairo_region_destroy);

  /* On unrealize, we reset the size of the window such
   * that we will re-apply the default sizing stuff
   * next time we show the window.
   *
   * Default positioning is reset on unmap, instead of unrealize.
   */
  priv->need_default_size = TRUE;
  info = sit_window_get_geometry_info (window, FALSE);
  if (info)
    {
      info->last.configure_request.x = 0;
      info->last.configure_request.y = 0;
      info->last.configure_request.width = -1;
      info->last.configure_request.height = -1;
      /* be sure we reset geom hints on re-realize */
      info->last.flags = 0;
    }

  gsk_renderer_unrealize (priv->renderer);

  /* Icons */
  sit_window_unrealize_icon (window);

  if (priv->title_box)
    sit_widget_unrealize (priv->title_box);

  if (priv->child)
    sit_widget_unrealize (priv->child);

  g_clear_object (&priv->renderer);

  surface = priv->surface;

  g_signal_handlers_disconnect_by_func (surface, surface_state_changed, widget);
  g_signal_handlers_disconnect_by_func (surface, update_window_actions, widget);
  g_signal_handlers_disconnect_by_func (surface, surface_render, widget);
  g_signal_handlers_disconnect_by_func (surface, surface_event, widget);
  g_signal_handlers_disconnect_by_func (surface, toplevel_compute_size, widget);

  frame_clock = gdk_surface_get_frame_clock (surface);

  g_signal_handlers_disconnect_by_func (frame_clock, after_paint, widget);

  sit_root_stop_layout (SIT_ROOT (window));

  SIT_WIDGET_CLASS (sit_window_parent_class)->unrealize (widget);

  gdk_surface_set_widget (surface, NULL);
  g_clear_pointer (&priv->surface, gdk_surface_destroy);

  priv->use_client_shadow = FALSE;
}

static inline void
add_or_remove_class (SitWidget  *widget,
                     gboolean    add,
                     const char *class)
{
  if (add)
    sit_widget_add_css_class (widget, class);
  else
    sit_widget_remove_css_class (widget, class);
}

static void
update_window_style_classes (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget = SIT_WIDGET (window);
  guint constraints;

  constraints = priv->edge_constraints;

  if (!constraints)
    {
      sit_widget_remove_css_class (widget, "tiled-top");
      sit_widget_remove_css_class (widget, "tiled-right");
      sit_widget_remove_css_class (widget, "tiled-bottom");
      sit_widget_remove_css_class (widget, "tiled-left");

      add_or_remove_class (widget, priv->tiled, "tiled");
    }
  else
    {
      sit_widget_remove_css_class (widget, "tiled");
      add_or_remove_class (widget, constraints & GDK_TOPLEVEL_STATE_TOP_TILED, "tiled-top");
      add_or_remove_class (widget, constraints & GDK_TOPLEVEL_STATE_RIGHT_TILED, "tiled-right");
      add_or_remove_class (widget, constraints & GDK_TOPLEVEL_STATE_BOTTOM_TILED, "tiled-bottom");
      add_or_remove_class (widget, constraints & GDK_TOPLEVEL_STATE_LEFT_TILED, "tiled-left");
      add_or_remove_class (widget, constraints & GDK_TOPLEVEL_STATE_TOP_RESIZABLE, "resizable-top");
      add_or_remove_class (widget, constraints & GDK_TOPLEVEL_STATE_RIGHT_RESIZABLE, "resizable-right");
      add_or_remove_class (widget, constraints & GDK_TOPLEVEL_STATE_BOTTOM_RESIZABLE, "resizable-bottom");
      add_or_remove_class (widget, constraints & GDK_TOPLEVEL_STATE_LEFT_RESIZABLE, "resizable-left");
    }

  add_or_remove_class (widget, priv->maximized, "maximized");
  add_or_remove_class (widget, priv->fullscreen, "fullscreen");
}

/* _sit_window_set_allocation:
 * @window: a `SitWindow`
 * @width: the original width for the window
 * @height: the original height for the window
 * @allocation_out: (out): @allocation taking decorations
 * into consideration
 *
 * This function is like sit_widget_set_allocation()
 * but does the necessary extra work to update
 * the resize grip positioning, etc.
 *
 * Call this instead of sit_widget_set_allocation()
 * when overriding ::size_allocate in a SitWindow
 * subclass without chaining up.
 *
 * The @allocation parameter will be adjusted to
 * reflect any internal decorations that the window
 * may have. That revised allocation will then be
 * returned in the @allocation_out parameter.
 */
void
_sit_window_set_allocation (SitWindow           *window,
                            int                  width,
                            int                  height,
                            SitAllocation       *allocation_out)
{
  SitWidget *widget = (SitWidget *)window;
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitAllocation child_allocation;

  g_assert (allocation_out != NULL);

  child_allocation.x = 0;
  child_allocation.y = 0;
  child_allocation.width = width;
  child_allocation.height = height;

  if (_sit_widget_get_realized (widget))
    {
      update_realized_window_properties (window);
    }

  priv->title_height = 0;

  if (priv->title_box != NULL &&
      sit_widget_get_visible (priv->title_box) &&
      sit_widget_get_child_visible (priv->title_box) &&
      priv->decorated &&
      !priv->fullscreen)
    {
      SitAllocation title_allocation;

      title_allocation.x = 0;
      title_allocation.y = 0;
      title_allocation.width = width;

      sit_widget_measure (priv->title_box, SIT_ORIENTATION_VERTICAL,
                          title_allocation.width,
                          NULL, &priv->title_height,
                          NULL, NULL);

      title_allocation.height = priv->title_height;

      sit_widget_size_allocate (priv->title_box, &title_allocation, -1);
    }

  if (priv->decorated &&
      !priv->fullscreen)
    {
      child_allocation.y += priv->title_height;
      child_allocation.height -= priv->title_height;
    }

  *allocation_out = child_allocation;
}

static void
sit_window_size_allocate (SitWidget *widget,
                          int        width,
                          int        height,
                          int        baseline)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *child = priv->child;
  SitAllocation child_allocation;

  _sit_window_set_allocation (window, width, height, &child_allocation);

  if (child && sit_widget_get_visible (child))
    sit_widget_size_allocate (child, &child_allocation, -1);

  sit_tooltip_maybe_allocate (SIT_NATIVE (widget));
}

static void
update_edge_constraints (SitWindow      *window,
                         GdkToplevelState  state)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  priv->edge_constraints = (state & GDK_TOPLEVEL_STATE_TOP_TILED) |
                           (state & GDK_TOPLEVEL_STATE_TOP_RESIZABLE) |
                           (state & GDK_TOPLEVEL_STATE_RIGHT_TILED) |
                           (state & GDK_TOPLEVEL_STATE_RIGHT_RESIZABLE) |
                           (state & GDK_TOPLEVEL_STATE_BOTTOM_TILED) |
                           (state & GDK_TOPLEVEL_STATE_BOTTOM_RESIZABLE) |
                           (state & GDK_TOPLEVEL_STATE_LEFT_TILED) |
                           (state & GDK_TOPLEVEL_STATE_LEFT_RESIZABLE);

  priv->tiled = (state & GDK_TOPLEVEL_STATE_TILED) ? 1 : 0;
}

static void
surface_state_changed (SitWidget *widget)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GdkToplevelState new_surface_state;
  GdkToplevelState changed_mask;

  new_surface_state = gdk_toplevel_get_state (GDK_TOPLEVEL (priv->surface));
  changed_mask = new_surface_state ^ priv->state;
  priv->state = new_surface_state;

  if (changed_mask & GDK_TOPLEVEL_STATE_FOCUSED)
    {
      gboolean focused = new_surface_state & GDK_TOPLEVEL_STATE_FOCUSED;

      ensure_state_flag_backdrop (widget);

      if (!focused)
        sit_window_set_mnemonics_visible (window, FALSE);
    }

  if (changed_mask & GDK_TOPLEVEL_STATE_FULLSCREEN)
    {
      priv->fullscreen = (new_surface_state & GDK_TOPLEVEL_STATE_FULLSCREEN) ? TRUE : FALSE;

      g_object_notify_by_pspec (G_OBJECT (widget), window_props[PROP_FULLSCREENED]);
    }

  if (changed_mask & GDK_TOPLEVEL_STATE_MAXIMIZED)
    {
      priv->maximized = (new_surface_state & GDK_TOPLEVEL_STATE_MAXIMIZED) ? TRUE : FALSE;

      g_object_notify_by_pspec (G_OBJECT (widget), window_props[PROP_MAXIMIZED]);
    }

  if (changed_mask & GDK_TOPLEVEL_STATE_SUSPENDED)
    {
      priv->suspended = (new_surface_state & GDK_TOPLEVEL_STATE_SUSPENDED) ? TRUE : FALSE;

      g_object_notify_by_pspec (G_OBJECT (widget), window_props[PROP_SUSPENDED]);
    }

  update_edge_constraints (window, new_surface_state);

  if (changed_mask & (GDK_TOPLEVEL_STATE_FULLSCREEN |
                      GDK_TOPLEVEL_STATE_MAXIMIZED |
                      GDK_TOPLEVEL_STATE_TILED |
                      GDK_TOPLEVEL_STATE_TOP_TILED |
                      GDK_TOPLEVEL_STATE_RIGHT_TILED |
                      GDK_TOPLEVEL_STATE_BOTTOM_TILED |
                      GDK_TOPLEVEL_STATE_LEFT_TILED |
                      GDK_TOPLEVEL_STATE_MINIMIZED))
    {
      update_window_style_classes (window);
      update_window_actions (window);
      sit_widget_queue_resize (widget);
    }
}

static void
surface_size_changed (SitWidget *widget,
                      int        width,
                      int        height)
{
  SitWindow *window = SIT_WINDOW (widget);

  if (should_remember_size (window))
    {
      int width_to_remember;
      int height_to_remember;

      width_to_remember = width;
      height_to_remember = height;
      sit_window_update_csd_size (window,
                                  &width_to_remember, &height_to_remember,
                                  EXCLUDE_CSD_SIZE);
      sit_window_set_default_size_internal (window,
                                            TRUE, width_to_remember,
                                            TRUE, height_to_remember);
    }

  sit_widget_queue_allocate (widget);
}

static void
maybe_unset_focus_and_default (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->move_focus)
    {
      SitWidget *parent;

      parent = _sit_widget_get_parent (priv->move_focus_widget);

      while (parent)
        {
          if (_sit_widget_get_visible (parent))
            {
              if (sit_widget_grab_focus (parent))
                break;
            }

          parent = _sit_widget_get_parent (parent);
        }

      if (!parent)
        sit_widget_child_focus (SIT_WIDGET (window), SIT_DIR_TAB_FORWARD);

      priv->move_focus = FALSE;
      g_clear_object (&priv->move_focus_widget);
    }

  if (priv->unset_default)
    sit_window_set_default_widget (window, NULL);
}

static gboolean
surface_render (GdkSurface     *surface,
                cairo_region_t *region,
                SitWidget      *widget)
{
  sit_widget_render (widget, surface, region);

  return TRUE;
}

static void
after_paint (GdkFrameClock *clock,
             SitWindow     *window)
{
  maybe_unset_focus_and_default (window);
}

static gboolean
surface_event (GdkSurface *surface,
               GdkEvent   *event,
               SitWidget  *widget)
{
  return sit_main_do_event (event);
}

static void
sit_window_real_activate_focus (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->focus_widget && sit_widget_is_sensitive (priv->focus_widget))
    sit_widget_activate (priv->focus_widget);
}

static gboolean
sit_window_has_mnemonic_modifier_pressed (SitWindow *window)
{
  GList *seats, *s;
  gboolean retval = FALSE;

  seats = gdk_display_list_seats (sit_widget_get_display (SIT_WIDGET (window)));

  for (s = seats; s; s = s->next)
    {
      GdkDevice *dev = gdk_seat_get_keyboard (s->data);
      GdkModifierType mask;

      mask = gdk_device_get_modifier_state (dev);
      if ((mask & sit_accelerator_get_default_mod_mask ()) == GDK_ALT_MASK)
        {
          retval = TRUE;
          break;
        }
    }

  g_list_free (seats);

  return retval;
}

static gboolean
sit_window_handle_focus (SitWidget *widget,
                         GdkEvent  *event,
                         double     x,
                         double     y)
{
  SitWindow *window = SIT_WINDOW (widget);

  if (gdk_event_get_event_type (event) != GDK_FOCUS_CHANGE)
    return FALSE;

  if (gdk_focus_event_get_in (event))
    {
      _sit_window_set_is_active (window, TRUE);

      if (sit_window_has_mnemonic_modifier_pressed (window))
        _sit_window_schedule_mnemonics_visible (window);
    }
  else
    {
      _sit_window_set_is_active (window, FALSE);

      sit_window_set_mnemonics_visible (window, FALSE);
    }

  return TRUE;
}

static void
update_mnemonics_visible (SitWindow       *window,
                          guint            keyval,
                          GdkModifierType  state,
                          gboolean         visible)
{
  if ((keyval == GDK_KEY_Alt_L || keyval == GDK_KEY_Alt_R) &&
      ((state & (sit_accelerator_get_default_mod_mask ()) & ~(GDK_ALT_MASK)) == 0))
    {
      if (visible)
        _sit_window_schedule_mnemonics_visible (window);
      else
        sit_window_set_mnemonics_visible (window, FALSE);
    }
}

void
_sit_window_update_focus_visible (SitWindow       *window,
                                  guint            keyval,
                                  GdkModifierType  state,
                                  gboolean         visible)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (visible)
    {
      if (priv->focus_visible)
        priv->key_press_focus = NULL;
      else
        priv->key_press_focus = priv->focus_widget;

      if ((keyval == GDK_KEY_Alt_L || keyval == GDK_KEY_Alt_R) &&
               ((state & (sit_accelerator_get_default_mod_mask ()) & ~(GDK_ALT_MASK)) == 0))
        sit_window_set_focus_visible (window, TRUE);
    }
  else
    {
      if (priv->key_press_focus == priv->focus_widget)
        sit_window_set_focus_visible (window, FALSE);
      else
        sit_window_set_focus_visible (window, TRUE);

      priv->key_press_focus = NULL;
    }
}

static gboolean
sit_window_key_pressed (SitWidget       *widget,
                        guint            keyval,
                        guint            keycode,
                        GdkModifierType  state,
                        gpointer         data)
{
  SitWindow *window = SIT_WINDOW (widget);

  _sit_window_update_focus_visible (window, keyval, state, TRUE);
  update_mnemonics_visible (window, keyval, state, TRUE);

  return FALSE;
}

static gboolean
sit_window_key_released (SitWidget       *widget,
                         guint            keyval,
                         guint            keycode,
                         GdkModifierType  state,
                         gpointer         data)
{
  SitWindow *window = SIT_WINDOW (widget);

  _sit_window_update_focus_visible (window, keyval, state, FALSE);
  update_mnemonics_visible (window, keyval, state, FALSE);

  return FALSE;
}

static gboolean
sit_window_focus (SitWidget        *widget,
                  SitDirectionType  direction)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *child;
  SitWidget *old_focus_child;
  SitWidget *parent;

  old_focus_child = sit_widget_get_focus_child (widget);

  /* We need a special implementation here to deal properly with wrapping
   * around in the tab chain without the danger of going into an
   * infinite loop.
   */
  if (old_focus_child)
    {
      if (sit_widget_child_focus (old_focus_child, direction))
        return TRUE;
    }

  if (priv->focus_widget)
    {
      if (direction == SIT_DIR_LEFT ||
          direction == SIT_DIR_RIGHT ||
          direction == SIT_DIR_UP ||
          direction == SIT_DIR_DOWN)
        {
          return FALSE;
        }

      /* Wrapped off the end, clear the focus setting for the toplpevel */
      parent = _sit_widget_get_parent (priv->focus_widget);
      while (parent)
        {
          sit_widget_set_focus_child (parent, NULL);
          parent = _sit_widget_get_parent (parent);
        }

      sit_window_set_focus (window, NULL);
    }

  /* Now try to focus the first widget in the window,
   * taking care to hook titlebar widgets into the
   * focus chain.
  */
  if (priv->title_box != NULL &&
      old_focus_child != NULL &&
      priv->title_box != old_focus_child)
    child = priv->title_box;
  else
    child = priv->child;

  if (child)
    {
      if (sit_widget_child_focus (child, direction))
        return TRUE;
      else if (priv->title_box != NULL &&
               priv->title_box != child &&
               sit_widget_child_focus (priv->title_box, direction))
        return TRUE;
      else if (priv->title_box == child &&
               sit_widget_child_focus (priv->child, direction))
        return TRUE;
    }

  return FALSE;
}

static void
sit_window_move_focus (SitWidget        *widget,
                       SitDirectionType  dir)
{
  sit_widget_child_focus (widget, dir);

  if (!sit_widget_get_focus_child (widget))
    sit_window_set_focus (SIT_WINDOW (widget), NULL);
}

void
check_crossing_invariants (SitWidget       *widget,
                           SitCrossingData *crossing)
{
#ifdef G_ENABLE_DEBUG
  if (crossing->old_target == NULL)
    {
      g_assert (crossing->old_descendent == NULL);
    }
  else if (crossing->old_descendent == NULL)
    {
      g_assert (crossing->old_target == widget || !sit_widget_is_ancestor (crossing->old_target, widget));
    }
  else
    {
      g_assert (sit_widget_get_parent (crossing->old_descendent) == widget);
      g_assert (crossing->old_target == crossing->old_descendent || sit_widget_is_ancestor (crossing->old_target, crossing->old_descendent));
    }
  if (crossing->new_target == NULL)
    {
      g_assert (crossing->new_descendent == NULL);
    }
  else if (crossing->new_descendent == NULL)
    {
      g_assert (crossing->new_target == widget || !sit_widget_is_ancestor (crossing->new_target, widget));
    }
  else
    {
      g_assert (sit_widget_get_parent (crossing->new_descendent) == widget);
      g_assert (crossing->new_target == crossing->new_descendent || sit_widget_is_ancestor (crossing->new_target, crossing->new_descendent));
    }
#endif
}

static void
synthesize_focus_change_events (SitWindow       *window,
                                SitWidget       *old_focus,
                                SitWidget       *new_focus,
                                SitCrossingType  type)
{
  SitCrossingData crossing;
  SitWidget *ancestor;
  SitWidget *widget, *focus_child;
  SitStateFlags flags;
  SitWidget *prev;
  gboolean seen_ancestor;
  SitWidgetStack focus_array;
  int i;

  if (old_focus == new_focus)
    return;

  if (old_focus && new_focus)
    ancestor = sit_widget_common_ancestor (old_focus, new_focus);
  else
    ancestor = NULL;

  flags = SIT_STATE_FLAG_FOCUSED | SIT_STATE_FLAG_FOCUS_WITHIN;
  if (sit_window_get_focus_visible (SIT_WINDOW (window)))
    flags |= SIT_STATE_FLAG_FOCUS_VISIBLE;

  crossing.type = type;
  crossing.mode = GDK_CROSSING_NORMAL;
  crossing.old_target = old_focus ? g_object_ref (old_focus) : NULL;
  crossing.old_descendent = NULL;
  crossing.new_target = new_focus ? g_object_ref (new_focus) : NULL;
  crossing.new_descendent = NULL;

  crossing.direction = SIT_CROSSING_OUT;

  prev = NULL;
  seen_ancestor = FALSE;
  widget = old_focus;
  while (widget)
    {
      crossing.old_descendent = prev;
      if (seen_ancestor)
        {
          crossing.new_descendent = new_focus ? prev : NULL;
        }
      else if (widget == ancestor)
        {
          SitWidget *w;

          crossing.new_descendent = NULL;
          for (w = new_focus; w != ancestor; w = sit_widget_get_parent (w))
            crossing.new_descendent = w;

          seen_ancestor = TRUE;
        }
      else
        {
          crossing.new_descendent = NULL;
        }

      check_crossing_invariants (widget, &crossing);
      sit_widget_handle_crossing (widget, &crossing, 0, 0);
      sit_widget_unset_state_flags (widget, flags);
      sit_widget_set_focus_child (widget, NULL);
      prev = widget;
      widget = sit_widget_get_parent (widget);

      flags = flags & ~SIT_STATE_FLAG_FOCUSED;
    }

  flags = SIT_STATE_FLAG_FOCUS_WITHIN;
  if (sit_window_get_focus_visible (SIT_WINDOW (window)))
    flags |= SIT_STATE_FLAG_FOCUS_VISIBLE;

  sit_widget_stack_init (&focus_array);
  for (widget = new_focus; widget; widget = _sit_widget_get_parent (widget))
    sit_widget_stack_append (&focus_array, g_object_ref (widget));

  crossing.direction = SIT_CROSSING_IN;

  seen_ancestor = FALSE;
  for (i = sit_widget_stack_get_size (&focus_array) - 1; i >= 0; i--)
    {
      widget = sit_widget_stack_get (&focus_array, i);

      if (i > 0)
        focus_child = sit_widget_stack_get (&focus_array, i - 1);
      else
        focus_child = NULL;

      crossing.new_descendent = focus_child;
      if (seen_ancestor)
        {
          crossing.old_descendent = NULL;
        }
      else if (widget == ancestor)
        {
          SitWidget *w;

          crossing.old_descendent = NULL;
          for (w = old_focus; w != ancestor; w = sit_widget_get_parent (w))
            {
              crossing.old_descendent = w;
            }

          seen_ancestor = TRUE;
        }
      else
        {
          crossing.old_descendent = (old_focus && ancestor) ? focus_child : NULL;
        }

      check_crossing_invariants (widget, &crossing);
      sit_widget_handle_crossing (widget, &crossing, 0, 0);

      if (i == 0)
        flags = flags | SIT_STATE_FLAG_FOCUSED;

      sit_widget_set_state_flags (widget, flags, FALSE);
      sit_widget_set_focus_child (widget, focus_child);
    }

  g_clear_object (&crossing.old_target);
  g_clear_object (&crossing.new_target);

  sit_widget_stack_clear (&focus_array);
}

/**
 * sit_window_set_focus: (set-property focus-widget)
 * @window: a window
 * @focus: (nullable): the new focus widget
 *
 * Sets the focus widget.
 *
 * If @focus is not the current focus widget, and is focusable,
 * sets it as the focus widget for the window. If @focus is %NULL,
 * unsets the focus widget for this window. To set the focus to a
 * particular widget in the toplevel, it is usually more convenient
 * to use [method@Sit.Widget.grab_focus] instead of this function.
 */
void
sit_window_set_focus (SitWindow *window,
                      SitWidget *focus)
{
  g_return_if_fail (SIT_IS_WINDOW (window));

  if (focus)
    sit_widget_grab_focus (focus);
  else
    sit_window_root_set_focus (SIT_ROOT (window), NULL);
}

/*
 * _sit_window_unset_focus_and_default:
 * @window: a window
 * @widget: a widget inside of @window
 *
 * Checks whether the focus and default widgets of @window are
 * @widget or a descendent of @widget, and if so, unset them.
 */
void
_sit_window_unset_focus_and_default (SitWindow *window,
                                     SitWidget *widget)

{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *child;

  child = priv->focus_widget;
  if (child && (child == widget || sit_widget_is_ancestor (child, widget)))
    {
      priv->move_focus_widget = g_object_ref (widget);
      priv->move_focus = TRUE;
    }

  child = priv->default_widget;
  if (child && (child == widget || sit_widget_is_ancestor (child, widget)))
    priv->unset_default = TRUE;

  if ((priv->move_focus || priv->unset_default) &&
      priv->surface != NULL)
    {
      GdkFrameClock *frame_clock;

      frame_clock = gdk_surface_get_frame_clock (priv->surface);
      gdk_frame_clock_request_phase (frame_clock,
                                     GDK_FRAME_CLOCK_PHASE_AFTER_PAINT);
    }
}

#undef INCLUDE_CSD_SIZE
#undef EXCLUDE_CSD_SIZE

static void
_sit_window_present (SitWindow *window,
                     guint32    timestamp)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget = SIT_WIDGET (window);

  if (sit_widget_get_visible (widget))
    {
      /* Translate a timestamp of GDK_CURRENT_TIME appropriately */
      if (timestamp == GDK_CURRENT_TIME)
        {
#ifdef GDK_WINDOWING_X11

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

          if (GDK_IS_X11_SURFACE (priv->surface))
            {
              GdkDisplay *display = sit_widget_get_display (widget);
              timestamp = gdk_x11_display_get_user_time (display);
            }
          else

G_GNUC_END_IGNORE_DEPRECATIONS

#endif
            timestamp = sit_get_current_event_time ();
        }
    }
  else
    {
      priv->initial_timestamp = timestamp;
      priv->in_present = TRUE;
      sit_widget_set_visible (widget, TRUE);
      priv->in_present = FALSE;
    }

  gdk_toplevel_focus (GDK_TOPLEVEL (priv->surface), timestamp);
  sit_window_notify_startup (window);
}

/**
 * sit_window_set_startup_id:
 * @window: a window
 * @startup_id: a string with startup-notification identifier
 *
 * Sets the startup notification ID.
 *
 * Startup notification identifiers are used by desktop environment
 * to track application startup, to provide user feedback and other
 * features. This function changes the corresponding property on the
 * underlying `GdkSurface`.
 *
 * Normally, startup identifier is managed automatically and you should
 * only use this function in special cases like transferring focus from
 * other processes. You should use this function before calling
 * [method@Sit.Window.present] or any equivalent function generating
 * a window map event.
 *
 * This function is only useful on Wayland or X11, not with other GDK
 * backends.
 */
void
sit_window_set_startup_id (SitWindow   *window,
                           const char *startup_id)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget;

  g_return_if_fail (SIT_IS_WINDOW (window));

  widget = SIT_WIDGET (window);

  g_free (priv->startup_id);
  priv->startup_id = g_strdup (startup_id);

  if (_sit_widget_get_realized (widget))
    {
      guint32 timestamp = extract_time_from_startup_id (priv->startup_id);

#ifdef GDK_WINDOWING_X11

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

      if (timestamp != GDK_CURRENT_TIME && GDK_IS_X11_SURFACE (priv->surface))
        gdk_x11_surface_set_user_time (priv->surface, timestamp);

G_GNUC_END_IGNORE_DEPRECATIONS

#endif

      /* Here we differentiate real and "fake" startup notification IDs,
       * constructed on purpose just to pass interaction timestamp
       */
      if (startup_id_is_fake (priv->startup_id))
        _sit_window_present (window, timestamp);
      else
        {
          /* If window is mapped, terminate the startup-notification */
          if (_sit_widget_get_mapped (widget) && !disable_startup_notification)
            gdk_toplevel_set_startup_id (GDK_TOPLEVEL (priv->surface), priv->startup_id);
        }
    }

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_STARTUP_ID]);
}

/**
 * sit_window_present:
 * @window: a window
 *
 * Presents a window to the user.
 *
 * This may mean raising the window in the stacking order,
 * unminimizing it, moving it to the current desktop and/or
 * giving it the keyboard focus (possibly dependent on the user’s
 * platform, window manager and preferences).
 *
 * If @window is hidden, this function also makes it visible.
 */
void
sit_window_present (SitWindow *window)
{
  g_return_if_fail (SIT_IS_WINDOW (window));

  _sit_window_present (window, GDK_CURRENT_TIME);
}

/**
 * sit_window_present_with_time:
 * @window: a window
 * @timestamp: the timestamp of the user interaction (typically a
 *   button or key press event) which triggered this call
 *
 * Presents a window to the user in response to an user interaction.
 *
 * See [method@Sit.Window.present] for more details.
 *
 * The timestamp should be gathered when the window was requested
 * to be shown (when clicking a link for example), rather than once
 * the window is ready to be shown.
 *
 * Deprecated: 4.14: Use [method@Sit.Window.present]
 */
void
sit_window_present_with_time (SitWindow *window,
                              guint32    timestamp)
{
  g_return_if_fail (SIT_IS_WINDOW (window));

  _sit_window_present (window, timestamp);
}

/**
 * sit_window_minimize:
 * @window: a window
 *
 * Asks to minimize the window.
 *
 * Note that you shouldn’t assume the window is definitely minimized
 * afterward, because the windowing system might not support this
 * functionality; other entities (e.g. the user or the window manager)
 * could unminimize it again, or there may not be a window manager in
 * which case minimization isn’t possible, etc.
 *
 * It’s permitted to call this function before showing a window,
 * in which case the window will be minimized before it ever appears
 * onscreen.
 *
 * You can track result of this operation via the
 * [property@Gdk.Toplevel:state] property.
 */
void
sit_window_minimize (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  priv->minimize_initially = TRUE;

  if (priv->surface)
    gdk_toplevel_minimize (GDK_TOPLEVEL (priv->surface));
}

/**
 * sit_window_unminimize:
 * @window: a window
 *
 * Asks to unminimize the window.
 *
 * Note that you shouldn’t assume the window is definitely unminimized
 * afterward, because the windowing system might not support this
 * functionality; other entities (e.g. the user or the window manager)
 * could minimize it again, or there may not be a window manager in
 * which case minimization isn’t possible, etc.
 *
 * You can track result of this operation via the
 * [property@Gdk.Toplevel:state] property.
 */
void
sit_window_unminimize (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  priv->minimize_initially = FALSE;

  sit_window_update_toplevel (window,
                              sit_window_compute_base_layout (window));
}

/**
 * sit_window_maximize:
 * @window: a window
 *
 * Asks to maximize the window, so that it fills the screen.
 *
 * Note that you shouldn’t assume the window is definitely maximized
 * afterward, because other entities (e.g. the user or window manager)
 * could unmaximize it again, and not all window managers support
 * maximization.
 *
 * It’s permitted to call this function before showing a window,
 * in which case the window will be maximized when it appears onscreen
 * initially.
 *
 * If a window is not explicitly maximized or unmaximized before it is
 * shown, the initial state is at the window managers discretion. For
 * example, it might decide to maximize a window that almost fills the
 * screen.
 *
 * You can track the result of this operation via the
 * [property@Gdk.Toplevel:state] property, or by listening to
 * notifications on the [property@Sit.Window:maximized]
 * property.
 */
void
sit_window_maximize (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  priv->is_set_maximized = TRUE;
  if (_sit_widget_get_mapped (SIT_WIDGET (window)))
    {
      GdkToplevelLayout *layout;

      layout = sit_window_compute_base_layout (window);
      gdk_toplevel_layout_set_maximized (layout, TRUE);
      sit_window_update_toplevel (window, layout);
    }
  else if (!priv->maximized)
    {
      priv->maximized = TRUE;
      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_MAXIMIZED]);
    }
}

/**
 * sit_window_unmaximize:
 * @window: a window
 *
 * Asks to unmaximize the window.
 *
 * Note that you shouldn’t assume the window is definitely unmaximized
 * afterward, because other entities (e.g. the user or window manager)
 * maximize it again, and not all window managers honor requests to
 * unmaximize.
 *
 * If a window is not explicitly maximized or unmaximized before it is
 * shown, the initial state is at the window managers discretion. For
 * example, it might decide to maximize a window that almost fills the
 * screen.
 *
 * You can track the result of this operation via the
 * [property@Gdk.Toplevel:state] property, or by listening to
 * notifications on the [property@Sit.Window:maximized] property.
 */
void
sit_window_unmaximize (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  priv->is_set_maximized = TRUE;
  if (_sit_widget_get_mapped (SIT_WIDGET (window)))
    {
      GdkToplevelLayout *layout;

      layout = sit_window_compute_base_layout (window);
      gdk_toplevel_layout_set_maximized (layout, FALSE);
      sit_window_update_toplevel (window, layout);
    }
  else if (priv->maximized)
    {
      priv->maximized = FALSE;
      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_MAXIMIZED]);
    }
}

static void
unset_fullscreen_monitor (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->initial_fullscreen_monitor)
    {
      g_signal_handlers_disconnect_by_func (priv->initial_fullscreen_monitor, unset_fullscreen_monitor, window);
      g_object_unref (priv->initial_fullscreen_monitor);
      priv->initial_fullscreen_monitor = NULL;
    }
}

/**
 * sit_window_fullscreen:
 * @window: a window
 *
 * Asks to place the window in the fullscreen state.
 *
 * Note that you shouldn’t assume the window is definitely fullscreen
 * afterward, because other entities (e.g. the user or window manager)
 * unfullscreen it again, and not all window managers honor requests
 * to fullscreen windows.
 *
 * If a window is not explicitly fullscreened or unfullscreened before
 * it is shown, the initial state is at the window managers discretion.
 *
 * You can track the result of this operation via the
 * [property@Gdk.Toplevel:state] property, or by listening to
 * notifications of the [property@Sit.Window:fullscreened] property.
 */
void
sit_window_fullscreen (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  unset_fullscreen_monitor (window);

  priv->is_set_fullscreen = TRUE;
  if (_sit_widget_get_mapped (SIT_WIDGET (window)))
    {
      GdkToplevelLayout *layout;

      layout = sit_window_compute_base_layout (window);
      gdk_toplevel_layout_set_fullscreen (layout, TRUE, NULL);
      sit_window_update_toplevel (window, layout);
    }
  else if (!priv->fullscreen)
    {
      priv->fullscreen = TRUE;
      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_FULLSCREENED]);
    }
}

/**
 * sit_window_fullscreen_on_monitor:
 * @window: a window
 * @monitor: which monitor to go fullscreen on
 *
 * Asks to place the window in the fullscreen state on the given monitor.
 *
 * Note that you shouldn't assume the window is definitely fullscreen
 * afterward, or that the windowing system allows fullscreen windows on
 * any given monitor.
 *
 * You can track the result of this operation via the
 * [property@Gdk.Toplevel:state] property, or by listening to
 * notifications of the [property@Sit.Window:fullscreened] property.
 */
void
sit_window_fullscreen_on_monitor (SitWindow  *window,
                                  GdkMonitor *monitor)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (GDK_IS_MONITOR (monitor));
  g_return_if_fail (gdk_monitor_is_valid (monitor));

  sit_window_set_display (window, gdk_monitor_get_display (monitor));

  unset_fullscreen_monitor (window);
  priv->initial_fullscreen_monitor = monitor;
  g_signal_connect_swapped (priv->initial_fullscreen_monitor, "invalidate",
                            G_CALLBACK (unset_fullscreen_monitor), window);
  g_object_ref (priv->initial_fullscreen_monitor);

  priv->is_set_fullscreen = TRUE;
  if (_sit_widget_get_mapped (SIT_WIDGET (window)))
    {
      GdkToplevelLayout *layout;

      layout = sit_window_compute_base_layout (window);
      gdk_toplevel_layout_set_fullscreen (layout, TRUE, monitor);
      sit_window_update_toplevel (window, layout);
    }
  else if (!priv->fullscreen)
    {
      priv->fullscreen = TRUE;
      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_FULLSCREENED]);
    }
}

/**
 * sit_window_unfullscreen:
 * @window: a window
 *
 * Asks to remove the fullscreen state for the window, and return to
 * its previous state.
 *
 * Note that you shouldn’t assume the window is definitely not
 * fullscreen afterward, because other entities (e.g. the user or
 * window manager) could fullscreen it again, and not all window
 * managers honor requests to unfullscreen windows; normally the
 * window will end up restored to its normal state. Just don’t
 * write code that crashes if not.
 *
 * If a window is not explicitly fullscreened or unfullscreened before
 * it is shown, the initial state is at the window managers discretion.
 *
 * You can track the result of this operation via the
 * [property@Gdk.Toplevel:state] property, or by listening to
 * notifications of the [property@Sit.Window:fullscreened] property.
 */
void
sit_window_unfullscreen (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  unset_fullscreen_monitor (window);

  priv->is_set_fullscreen = TRUE;
  if (_sit_widget_get_mapped (SIT_WIDGET (window)))
    {
      GdkToplevelLayout *layout;

      layout = sit_window_compute_base_layout (window);
      gdk_toplevel_layout_set_fullscreen (layout, FALSE, NULL);
      sit_window_update_toplevel (window, layout);
    }
  else if (priv->fullscreen)
    {
      priv->fullscreen = FALSE;
      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_FULLSCREENED]);
    }
}

/**
 * sit_window_set_resizable:
 * @window: a window
 * @resizable: true if the user can resize this window
 *
 * Sets whether the user can resize a window.
 *
 * Windows are user resizable by default.
 **/
void
sit_window_set_resizable (SitWindow *window,
                          gboolean   resizable)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  resizable = (resizable != FALSE);

  if (priv->resizable != resizable)
    {
      priv->resizable = resizable;

      update_window_actions (window);

      sit_window_update_toplevel (window,
                                  sit_window_compute_base_layout (window));

      sit_widget_queue_resize (SIT_WIDGET (window));

      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_RESIZABLE]);
    }
}

/**
 * sit_window_get_resizable:
 * @window: a window
 *
 * Gets whether the user can resize the window.
 *
 * Returns: true if the user can resize the window
 **/
gboolean
sit_window_get_resizable (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->resizable;
}

/**
 * sit_window_set_display:
 * @window: a window
 * @display: a display
 *
 * Sets the display where the window is displayed.
 *
 * If the window is already mapped, it will be unmapped,
 * and then remapped on the new display.
 */
void
sit_window_set_display (SitWindow  *window,
		        GdkDisplay *display)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitWidget *widget;
  gboolean was_mapped;
  int old_scale;

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (GDK_IS_DISPLAY (display));

  if (display == priv->display)
    return;

  old_scale = sit_widget_get_scale_factor (SIT_WIDGET (window));

  /* reset initial_fullscreen_monitor since they are relative to the screen */
  unset_fullscreen_monitor (window);

  widget = SIT_WIDGET (window);

  was_mapped = _sit_widget_get_mapped (widget);

  if (was_mapped)
    sit_widget_unmap (widget);
  if (_sit_widget_get_realized (widget))
    sit_widget_unrealize (widget);

  if (priv->transient_parent && sit_widget_get_display (SIT_WIDGET (priv->transient_parent)) != display)
    sit_window_set_transient_for (window, NULL);

#ifdef GDK_WINDOWING_X11
  g_signal_handlers_disconnect_by_func (sit_settings_get_for_display (priv->display),
                                        sit_window_on_theme_variant_changed, window);
  g_signal_connect (sit_settings_get_for_display (display),
                    "notify::gtk-application-prefer-dark-theme",
                    G_CALLBACK (sit_window_on_theme_variant_changed), window);
#endif

  sit_widget_unroot (widget);
  priv->display = display;

  sit_widget_root (widget);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_DISPLAY]);

  if (was_mapped)
    sit_widget_map (widget);

  if (old_scale != sit_widget_get_scale_factor (SIT_WIDGET (window)))
    _sit_widget_scale_changed (SIT_WIDGET (window));

  sit_widget_system_setting_changed (SIT_WIDGET (window), SIT_SYSTEM_SETTING_DISPLAY);
}

static void
sit_window_set_theme_variant (SitWindow *window)
{
#ifdef GDK_WINDOWING_X11
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  gboolean   dark_theme_requested;

  g_object_get (sit_settings_get_for_display (priv->display),
                "gtk-application-prefer-dark-theme", &dark_theme_requested,
                NULL);

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

  if (GDK_IS_X11_SURFACE (priv->surface))
    gdk_x11_surface_set_theme_variant (priv->surface,
                                       dark_theme_requested ? "dark" : NULL);

G_GNUC_END_IGNORE_DEPRECATIONS

#endif
}

#ifdef GDK_WINDOWING_X11
static void
sit_window_on_theme_variant_changed (SitSettings *settings,
                                     GParamSpec  *pspec,
                                     SitWindow   *window)
{
  sit_window_set_theme_variant (window);
}
#endif

/**
 * sit_window_is_active:
 * @window: a window
 *
 * Returns whether the window is part of the current active toplevel.
 *
 * The active toplevel is the window receiving keystrokes.
 *
 * The return value is %TRUE if the window is active toplevel itself.
 * You might use this function if you wanted to draw a widget
 * differently in an active window from a widget in an inactive window.
 *
 * Returns: true if the window part of the current active window.
 */
gboolean
sit_window_is_active (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->is_active;
}

/**
 * sit_window_get_group:
 * @window: (nullable): a window
 *
 * Returns the group for the window.
 *
 * If the window has no group, then the default group is returned.
 *
 * Returns: (transfer none): the window group for @window
 *   or the default group
 */
SitWindowGroup *
sit_window_get_group (SitWindow *window)
{
  static SitWindowGroup *default_group = NULL;

  if (window)
    {
      SitWindowPrivate *priv = sit_window_get_instance_private (window);

      if (priv->group)
        return priv->group;
    }

  if (!default_group)
    default_group = sit_window_group_new ();

  return default_group;
}

/**
 * sit_window_has_group:
 * @window: a window
 *
 * Returns whether the window has an explicit window group.
 *
 * Returns: true if @window has an explicit window group
 */
gboolean
sit_window_has_group (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->group != NULL;
}

SitWindowGroup *
_sit_window_get_window_group (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  return priv->group;
}

void
_sit_window_set_window_group (SitWindow      *window,
                              SitWindowGroup *group)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  priv->group = group;
}

static gboolean
sit_window_activate_menubar (SitWidget *widget,
                             GVariant  *args,
                             gpointer   unused)
{
  SitWindow *window = SIT_WINDOW (widget);
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *tmp_menubars, *l;
  GPtrArray *menubars;
  SitWidget *focus;
  SitWidget *first;

  tmp_menubars = sit_popover_menu_bar_get_viewable_menu_bars (window);
  if (tmp_menubars == NULL)
    {
      focus = sit_window_get_focus (window);
      return priv->title_box != NULL &&
             (focus == NULL || !sit_widget_is_ancestor (focus, priv->title_box)) &&
             sit_widget_child_focus (priv->title_box, SIT_DIR_TAB_FORWARD);
    }

  menubars = g_ptr_array_sized_new (g_list_length (tmp_menubars));;
  for (l = tmp_menubars; l; l = l->next)
    g_ptr_array_add (menubars, l->data);

  g_list_free (tmp_menubars);

  sit_widget_focus_sort (SIT_WIDGET (window), SIT_DIR_TAB_FORWARD, menubars);

  first = g_ptr_array_index (menubars, 0);
  if (SIT_IS_POPOVER_MENU_BAR (first))
    sit_popover_menu_bar_select_first (SIT_POPOVER_MENU_BAR (first));
  else if (SIT_IS_MENU_BUTTON (first))
    sit_menu_button_popup (SIT_MENU_BUTTON (first));

  g_ptr_array_free (menubars, TRUE);

  return TRUE;
}

static void
sit_window_keys_changed (SitWindow *window)
{
}

/*
 * _sit_window_set_is_active:
 * @window: a window
 * @is_active: true if the window is in the currently active toplevel
 *
 * Internal function that sets whether the window is part
 * of the currently active toplevel window (taking into account
 * inter-process embedding).
 */
static void
_sit_window_set_is_active (SitWindow *window,
                           gboolean   is_active)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (priv->is_active == is_active)
    return;

  priv->is_active = is_active;

  if (priv->focus_widget)
    {
      SitWidget *focus;

      focus = g_object_ref (priv->focus_widget);

      if (is_active)
        {
          synthesize_focus_change_events (window, NULL, focus, SIT_CROSSING_ACTIVE);
          sit_widget_set_has_focus (focus, TRUE);
        }
      else
        {
          synthesize_focus_change_events (window, focus, NULL, SIT_CROSSING_ACTIVE);
          sit_widget_set_has_focus (focus, FALSE);
        }

      g_object_unref (focus);
    }

  sit_accessible_update_platform_state (SIT_ACCESSIBLE (window),
                                        SIT_ACCESSIBLE_PLATFORM_STATE_ACTIVE);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_IS_ACTIVE]);
}

/**
 * sit_window_set_auto_startup_notification:
 * @setting: true to automatically do startup notification
 *
 * Sets whether the window should request startup notification.
 *
 * By default, after showing the first window, GTK calls
 * [method@Gdk.Toplevel.set_startup_id]. Call this function
 * to disable the automatic startup notification. You might do this
 * if your first window is a splash screen, and you want to delay
 * notification until after your real main window has been shown,
 * for example.
 *
 * In that example, you would disable startup notification
 * temporarily, show your splash screen, then re-enable it so that
 * showing the main window would automatically result in notification.
 */
void
sit_window_set_auto_startup_notification (gboolean setting)
{
  disable_startup_notification = !setting;
}

/**
 * sit_window_get_mnemonics_visible:
 * @window: a window
 *
 * Gets whether mnemonics are supposed to be visible.
 *
 * Returns: true if mnemonics are supposed to be visible
 *   in this window
 */
gboolean
sit_window_get_mnemonics_visible (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->mnemonics_visible;
}

/**
 * sit_window_set_mnemonics_visible:
 * @window: a window
 * @setting: the new value
 *
 * Sets whether mnemonics are supposed to be visible.
 *
 * This property is maintained by GTK based on user input,
 * and should not be set by applications.
 */
void
sit_window_set_mnemonics_visible (SitWindow *window,
                                  gboolean   setting)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  setting = setting != FALSE;

  if (priv->mnemonics_visible != setting)
    {
      priv->mnemonics_visible = setting;
      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_MNEMONICS_VISIBLE]);
    }

  if (priv->mnemonics_display_timeout_id)
    {
      g_source_remove (priv->mnemonics_display_timeout_id);
      priv->mnemonics_display_timeout_id = 0;
    }
}

static gboolean
schedule_mnemonics_visible_cb (gpointer data)
{
  SitWindow *window = data;
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  priv->mnemonics_display_timeout_id = 0;

  sit_window_set_mnemonics_visible (window, TRUE);

  return FALSE;
}

void
_sit_window_schedule_mnemonics_visible (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (priv->mnemonics_display_timeout_id)
    return;

  priv->mnemonics_display_timeout_id =
    g_timeout_add (MNEMONICS_DELAY, schedule_mnemonics_visible_cb, window);
  gdk_source_set_static_name_by_id (priv->mnemonics_display_timeout_id, "[gtk] schedule_mnemonics_visible_cb");
}

/**
 * sit_window_get_focus_visible:
 * @window: a window
 *
 * Gets whether “focus rectangles” are supposed to be visible.
 *
 * Returns: true if “focus rectangles” are supposed to be visible
 *   in this window
 */
gboolean
sit_window_get_focus_visible (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), FALSE);

  return priv->focus_visible;
}

static gboolean
unset_focus_visible (gpointer data)
{
  SitWindow *window = data;
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  priv->focus_visible_timeout = 0;

  sit_window_set_focus_visible (window, FALSE);

  return G_SOURCE_REMOVE;
}

/**
 * sit_window_set_focus_visible:
 * @window: a window
 * @setting: the new value
 *
 * Sets whether “focus rectangles” are supposed to be visible.
 *
 * This property is maintained by GTK based on user input,
 * and should not be set by applications.
 */
void
sit_window_set_focus_visible (SitWindow *window,
                              gboolean   setting)
{
  gboolean changed;

  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  changed = priv->focus_visible != setting;

  priv->focus_visible = setting;

  if (priv->focus_visible_timeout)
    {
      g_source_remove (priv->focus_visible_timeout);
      priv->focus_visible_timeout = 0;
    }

  if (priv->focus_visible)
    {
      priv->focus_visible_timeout = g_timeout_add_seconds (VISIBLE_FOCUS_DURATION, unset_focus_visible, window);
      gdk_source_set_static_name_by_id (priv->focus_visible_timeout, "[gtk] unset_focus_visible");
    }

  if (changed)
    {
      if (priv->focus_widget)
        {
          SitWidget *widget;

          for (widget = priv->focus_widget; widget; widget = sit_widget_get_parent (widget))
            {
              if (priv->focus_visible)
                sit_widget_set_state_flags (widget, SIT_STATE_FLAG_FOCUS_VISIBLE, FALSE);
              else
                sit_widget_unset_state_flags (widget, SIT_STATE_FLAG_FOCUS_VISIBLE);
            }
        }
      g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_FOCUS_VISIBLE]);
    }
}

static void
ensure_state_flag_backdrop (SitWidget *widget)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (SIT_WINDOW (widget));
  gboolean surface_focused = TRUE;

  surface_focused = gdk_toplevel_get_state (GDK_TOPLEVEL (priv->surface)) & GDK_TOPLEVEL_STATE_FOCUSED;

  if (!surface_focused)
    sit_widget_set_state_flags (widget, SIT_STATE_FLAG_BACKDROP, FALSE);
  else
    sit_widget_unset_state_flags (widget, SIT_STATE_FLAG_BACKDROP);
}

static void set_warn_again (gboolean warn);
static void sit_window_set_debugging (GdkDisplay *display,
                                      gboolean    enable,
                                      gboolean    toggle,
                                      gboolean    select,
                                      gboolean    warn);

static void
warn_response (SitDialog *dialog,
               int        response)
{
  SitWidget *check;
  gboolean remember;
  SitWidget *inspector_window;
  GdkDisplay *display;

  inspector_window = SIT_WIDGET (sit_window_get_transient_for (SIT_WINDOW (dialog)));
  display = sit_inspector_window_get_inspected_display (SIT_INSPECTOR_WINDOW (inspector_window));

  check = g_object_get_data (G_OBJECT (dialog), "check");
  remember = sit_check_button_get_active (SIT_CHECK_BUTTON (check));

  sit_window_destroy (SIT_WINDOW (dialog));
  g_object_set_data (G_OBJECT (inspector_window), "warning_dialog", NULL);

  if (response == SIT_RESPONSE_NO)
    sit_window_set_debugging (display, FALSE, FALSE, FALSE, FALSE);
  else
    set_warn_again (!remember);
}

static void
sit_window_set_debugging (GdkDisplay *display,
                          gboolean    enable,
                          gboolean    toggle,
                          gboolean    select,
                          gboolean    warn)
{
  SitWidget *dialog = NULL;
  SitWidget *area;
  SitWidget *check;
  SitWidget *inspector_window;
  gboolean was_debugging;

  was_debugging = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (display), "-gtk-debugging-enabled"));

  if (toggle)
    enable = !was_debugging;

  g_object_set_data (G_OBJECT (display), "-gtk-debugging-enabled", GINT_TO_POINTER (enable));

  if (enable)
    {
      inspector_window = sit_inspector_window_get (display);

      sit_window_present (SIT_WINDOW (inspector_window));

      if (warn)
        {
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
          dialog = sit_message_dialog_new (SIT_WINDOW (inspector_window),
                                           SIT_DIALOG_MODAL|SIT_DIALOG_DESTROY_WITH_PARENT,
                                           SIT_MESSAGE_QUESTION,
                                           SIT_BUTTONS_NONE,
                                           _("Do you want to use GTK Inspector?"));
          sit_message_dialog_format_secondary_text (SIT_MESSAGE_DIALOG (dialog),
              _("GTK Inspector is an interactive debugger that lets you explore and "
                "modify the internals of any GTK application. Using it may cause the "
                "application to break or crash."));

          area = sit_message_dialog_get_message_area (SIT_MESSAGE_DIALOG (dialog));
          check = sit_check_button_new_with_label (_("Don’t show this message again"));
          sit_widget_set_margin_start (check, 10);
          sit_box_append (SIT_BOX (area), check);
          g_object_set_data (G_OBJECT (dialog), "check", check);
          sit_dialog_add_button (SIT_DIALOG (dialog), _("_Cancel"), SIT_RESPONSE_NO);
          sit_dialog_add_button (SIT_DIALOG (dialog), _("_OK"), SIT_RESPONSE_YES);
          g_signal_connect (dialog, "response", G_CALLBACK (warn_response), inspector_window);
          g_object_set_data (G_OBJECT (inspector_window), "warning_dialog", dialog);

          sit_window_present (SIT_WINDOW (dialog));
G_GNUC_END_IGNORE_DEPRECATIONS
        }

      if (select)
        sit_inspector_window_select_widget_under_pointer (SIT_INSPECTOR_WINDOW (inspector_window));
    }
  else if (was_debugging)
    {
      inspector_window = sit_inspector_window_get (display);

      sit_widget_set_visible (inspector_window, FALSE);
    }
}

/**
 * sit_window_set_interactive_debugging:
 * @enable: true to enable interactive debugging
 *
 * Opens or closes the [interactive debugger](running.html#interactive-debugging).
 *
 * The debugger offers access to the widget hierarchy of the application
 * and to useful debugging tools.
 *
 * This function allows applications that already use
 * <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>I</kbd>
 * (or <kbd>Ctrl</kbd>+<kbd>Shift</kbd>+<kbd>D</kbd>)
 * for their own key shortcuts to add a different shortcut to open the Inspector.
 *
 * If you are not overriding the default key shortcuts for the Inspector,
 * you should not use this function.
 */
void
sit_window_set_interactive_debugging (gboolean enable)
{
  GdkDisplay *display = gdk_display_get_default ();

  sit_window_set_debugging (display, enable, FALSE, FALSE, FALSE);
}

static gboolean
inspector_keybinding_enabled (gboolean *warn)
{
  GSettingsSchema *schema;
  GSettings *settings;
  gboolean enabled;

  enabled = TRUE;
  *warn = TRUE;

  schema = g_settings_schema_source_lookup (g_settings_schema_source_get_default (),
                                            "org.sinty.sit.Settings.Debug",
                                            TRUE);

  if (schema)
    {
      settings = g_settings_new_full (schema, NULL, NULL);
      enabled = g_settings_get_boolean (settings, "enable-inspector-keybinding");
      *warn = g_settings_get_boolean (settings, "inspector-warning");
      g_object_unref (settings);
      g_settings_schema_unref (schema);
    }

  return enabled;
}

static void
set_warn_again (gboolean warn)
{
  GSettingsSchema *schema;
  GSettings *settings;

  schema = g_settings_schema_source_lookup (g_settings_schema_source_get_default (),
                                            "org.sinty.sit.Settings.Debug",
                                            TRUE);

  if (schema)
    {
      settings = g_settings_new_full (schema, NULL, NULL);
      g_settings_set_boolean (settings, "inspector-warning", warn);
      g_object_unref (settings);
      g_settings_schema_unref (schema);
    }
}

static gboolean
sit_window_enable_debugging (SitWindow *window,
                             gboolean   toggle)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  gboolean warn;

  if (!inspector_keybinding_enabled (&warn))
    return FALSE;

  sit_window_set_debugging (priv->display, TRUE, toggle, !toggle, warn);

  return TRUE;
}

typedef struct {
  SitWindow *window;
  SitWindowHandleExported callback;
  gpointer user_data;
} ExportHandleData;

static char *
prefix_handle (GdkDisplay *display,
               char       *handle)
{
#ifdef GDK_WINDOWING_WAYLAND
  if (GDK_IS_WAYLAND_DISPLAY (display))
    return g_strconcat ("wayland:", handle, NULL);
  else
#endif
#ifdef GDK_WINDOWING_X11
  if (GDK_IS_X11_DISPLAY (display))
    return g_strconcat ("x11:", handle, NULL);
  else
#endif
    return NULL;
}

static const char *
unprefix_handle (const char *handle)
{
  if (g_str_has_prefix (handle, "wayland:"))
    return handle + strlen ("wayland:");
  else if (g_str_has_prefix (handle, "x11:"))
    return handle + strlen ("x11:");
  else
    return handle;
}

static void
export_handle_done (GObject      *source,
                    GAsyncResult *result,
                    void         *user_data)
{
  ExportHandleData *data = (ExportHandleData *)user_data;
  SitWindowPrivate *priv = sit_window_get_instance_private (data->window);
  char *handle;

  handle = gdk_toplevel_export_handle_finish (GDK_TOPLEVEL (priv->surface), result, NULL);
  if (handle)
    {
      char *prefixed;

      prefixed = prefix_handle (priv->display, handle);
      data->callback (data->window, prefixed, data->user_data);
      g_free (prefixed);
      g_free (handle);
    }
  else
    data->callback (data->window, NULL, data->user_data);


  g_free (data);
}

gboolean
sit_window_export_handle (SitWindow               *window,
                          SitWindowHandleExported  callback,
                          gpointer                 user_data)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  ExportHandleData *data;

  if (G_UNLIKELY (!priv->surface))
    return FALSE;

  data = g_new (ExportHandleData, 1);
  data->window = window;
  data->callback = callback;
  data->user_data = user_data;

  gdk_toplevel_export_handle (GDK_TOPLEVEL (priv->surface), NULL, export_handle_done, data);

  return TRUE;
}

void
sit_window_unexport_handle (SitWindow  *window,
                            const char *handle)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  if (G_LIKELY (priv->surface))
    gdk_toplevel_unexport_handle (GDK_TOPLEVEL (priv->surface), unprefix_handle (handle));
}

static SitPointerFocus *
sit_window_lookup_pointer_focus (SitWindow        *window,
                                 GdkDevice        *device,
                                 GdkEventSequence *sequence)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *l;

  for (l = priv->foci; l; l = l->next)
    {
      SitPointerFocus *focus = l->data;

      if (focus->device == device && focus->sequence == sequence)
        return focus;
    }

  return NULL;
}

SitWidget *
sit_window_lookup_pointer_focus_widget (SitWindow        *window,
                                        GdkDevice        *device,
                                        GdkEventSequence *sequence)
{
  SitPointerFocus *focus;

  focus = sit_window_lookup_pointer_focus (window, device, sequence);
  return focus ? sit_pointer_focus_get_target (focus) : NULL;
}

SitWidget *
sit_window_lookup_effective_pointer_focus_widget (SitWindow        *window,
                                                  GdkDevice        *device,
                                                  GdkEventSequence *sequence)
{
  SitPointerFocus *focus;

  focus = sit_window_lookup_pointer_focus (window, device, sequence);
  return focus ? sit_pointer_focus_get_effective_target (focus) : NULL;
}

SitWidget *
sit_window_lookup_pointer_focus_implicit_grab (SitWindow        *window,
                                               GdkDevice        *device,
                                               GdkEventSequence *sequence)
{
  SitPointerFocus *focus;

  focus = sit_window_lookup_pointer_focus (window, device, sequence);
  return focus ? sit_pointer_focus_get_implicit_grab (focus) : NULL;
}

static void
set_widget_active_state (SitWidget *widget,
                         SitWidget *topmost,
                         gboolean   active)
{
  SitWidget *w = widget;

  while (w)
    {
      sit_widget_set_active_state (w, active);
      if (w == topmost)
        break;
      w = _sit_widget_get_parent (w);
    }
}

void
sit_window_update_pointer_focus (SitWindow        *window,
                                 GdkDevice        *device,
                                 GdkEventSequence *sequence,
                                 SitWidget        *target,
                                 double            x,
                                 double            y)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitPointerFocus *focus;

  focus = sit_window_lookup_pointer_focus (window, device, sequence);
  if (focus)
    {
      sit_pointer_focus_ref (focus);

      if (target)
        {
          sit_pointer_focus_set_target (focus, target);
          sit_pointer_focus_set_coordinates (focus, x, y);
        }
      else
        {
          GList *pos;

          pos = g_list_find (priv->foci, focus);
          if (pos)
            {
              if (focus->grab_widget)
                {
                  set_widget_active_state (focus->grab_widget, NULL, FALSE);
                  sit_pointer_focus_set_implicit_grab (focus, NULL);
                }

              priv->foci = g_list_remove (priv->foci, focus);
              sit_pointer_focus_unref (focus);
            }
        }

      sit_pointer_focus_unref (focus);
    }
  else if (target)
    {
      focus = sit_pointer_focus_new (window, target, device, sequence, x, y);
      priv->foci = g_list_prepend (priv->foci, focus);
    }
}

static void
repick_pointer_focus (SitWindow       *window,
                      SitPointerFocus *focus)
{
  SitWidget *old_target;

  old_target = g_object_ref (focus->target);
  sit_pointer_focus_repick_target (focus);
  if (sit_widget_get_native (focus->target) == sit_widget_get_native (old_target))
    {
      sit_synthesize_crossing_events (SIT_ROOT (window),
                                      SIT_CROSSING_POINTER,
                                      old_target, focus->target,
                                      focus->x, focus->y,
                                      GDK_CROSSING_NORMAL,
                                      NULL);
    }
  g_object_unref (old_target);
}

void
sit_window_update_pointer_focus_on_state_change (SitWindow *window,
                                                 SitWidget *widget)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *l = priv->foci;

  while (l)
    {
      GList *next;

      SitPointerFocus *focus = l->data;

      next = l->next;

      sit_pointer_focus_ref (focus);

      if (focus->grab_widget &&
          (focus->grab_widget == widget ||
           sit_widget_is_ancestor (focus->grab_widget, widget)))
        {
          set_widget_active_state (focus->grab_widget, widget, FALSE);
          sit_pointer_focus_set_implicit_grab (focus,
                                               sit_widget_get_parent (widget));
        }

      if (SIT_WIDGET (focus->toplevel) == widget)
        {
          /* Unmapping the toplevel, remove pointer focus */
          priv->foci = g_list_remove_link (priv->foci, l);
          sit_pointer_focus_unref (focus);
          g_list_free (l);
        }
      else if (focus->target == widget ||
               sit_widget_is_ancestor (focus->target, widget))
        {
          repick_pointer_focus (window, focus);
        }

      sit_pointer_focus_unref (focus);

      l = next;
    }
}

void
sit_window_update_pointer_focus_on_transform (SitWindow *window,
                                              SitWidget *widget)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *l = priv->foci;

  while (l)
    {
      SitPointerFocus *focus = l->data;
      GList *next = l->next;

      sit_pointer_focus_ref (focus);

      if (focus->grab_widget == NULL &&
          (focus->target == widget ||
           sit_widget_is_ancestor (focus->target, widget)))
        repick_pointer_focus (window, focus);

      sit_pointer_focus_unref (focus);

      l = next;
    }
}

void
sit_window_maybe_revoke_implicit_grab (SitWindow *window,
                                       GdkDevice *device,
                                       SitWidget *grab_widget)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *l = priv->foci;

  while (l)
    {
      SitPointerFocus *focus = l->data;

      l = l->next;

      if (focus->toplevel != window)
        continue;

      if ((!device || focus->device == device) &&
          focus->target != grab_widget &&
          !sit_widget_is_ancestor (focus->target, grab_widget))
        sit_window_set_pointer_focus_grab (window,
                                           focus->device,
                                           focus->sequence,
                                           NULL);
    }
}

void
sit_window_set_pointer_focus_grab (SitWindow        *window,
                                   GdkDevice        *device,
                                   GdkEventSequence *sequence,
                                   SitWidget        *grab_widget)
{
  SitPointerFocus *focus;
  SitWidget *current;

  focus = sit_window_lookup_pointer_focus (window, device, sequence);
  if (!focus && !grab_widget)
    return;
  g_assert (focus != NULL);

  current = sit_pointer_focus_get_implicit_grab (focus);

  if (current == grab_widget)
    return;

  if (current)
    set_widget_active_state (current, NULL, FALSE);

  sit_pointer_focus_set_implicit_grab (focus, grab_widget);

  if (grab_widget)
    set_widget_active_state (grab_widget, NULL, TRUE);
}

static void
update_cursor (SitWindow *toplevel,
               GdkDevice *device,
               SitWidget *grab_widget,
               SitWidget *target)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (toplevel);
  GdkCursor *cursor = NULL;
  SitNative *native;
  GdkSurface *surface;

  native = sit_widget_get_native (target);
  surface = sit_native_get_surface (native);

  if (grab_widget && !sit_widget_is_ancestor (target, grab_widget) && target != grab_widget)
    {
      /* Outside the grab widget, cursor stays to whatever the grab
       * widget says.
       */
      if (sit_widget_get_native (grab_widget) == native)
        cursor = sit_widget_get_cursor (grab_widget);
      else
        cursor = NULL;
    }
  else
    {
      /* Inside the grab widget or in absence of grabs, allow walking
       * up the hierarchy to find out the cursor.
       */
      while (target)
        {
          /* Don't inherit cursors across surfaces */
          if (native != sit_widget_get_native (target))
            break;

          if (target == SIT_WIDGET (toplevel) && priv->resize_cursor != NULL)
            cursor = priv->resize_cursor;
          else
            cursor = sit_widget_get_cursor (target);

          if (cursor)
            break;

          if (grab_widget && target == grab_widget)
            break;

          target = _sit_widget_get_parent (target);
        }
    }

  gdk_surface_set_device_cursor (surface, device, cursor);
}

void
sit_window_maybe_update_cursor (SitWindow *window,
                                SitWidget *widget,
                                GdkDevice *device)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *l;

  for (l = priv->foci; l; l = l->next)
    {
      SitPointerFocus *focus = l->data;
      SitWidget *grab_widget, *target;
      SitWindowGroup *group;

      if (focus->sequence)
        continue;
      if (device && device != focus->device)
        continue;

      group = sit_window_get_group (window);

      grab_widget = sit_window_group_get_current_grab (group);
      if (!grab_widget)
        grab_widget = sit_pointer_focus_get_implicit_grab (focus);

      target = sit_pointer_focus_get_target (focus);

      if (widget)
        {
          /* Check whether the changed widget affects the current cursor
           * lookups.
           */
          if (grab_widget && grab_widget != widget &&
              !sit_widget_is_ancestor (widget, grab_widget))
            continue;
          if (target != widget &&
              !sit_widget_is_ancestor (target, widget))
            continue;
        }

      update_cursor (focus->toplevel, focus->device, grab_widget, target);

      if (device)
        break;
    }
}

/**
 * sit_window_set_child:
 * @window: a window
 * @child: (nullable): the child widget
 *
 * Sets the child widget of the window.
 */
void
sit_window_set_child (SitWindow *window,
                      SitWidget *child)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));
  g_return_if_fail (child == NULL || priv->child == child || sit_widget_get_parent (child) == NULL);

  if (priv->child == child)
    return;

  g_clear_pointer (&priv->child, sit_widget_unparent);

  if (child)
    {
      priv->child = child;
      sit_widget_insert_before (child, SIT_WIDGET (window), priv->title_box);
    }

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_CHILD]);
}

/**
 * sit_window_get_child:
 * @window: a window
 *
 * Gets the child widget of the window.
 *
 * Returns: (nullable) (transfer none): the child widget of @window
 */
SitWidget *
sit_window_get_child (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), NULL);

  return priv->child;
}

/**
 * sit_window_destroy:
 * @window: the window to destroy
 *
 * Drops the internal reference GTK holds on toplevel windows.
 */
void
sit_window_destroy (SitWindow *window)
{
  guint i;

  g_return_if_fail (SIT_IS_WINDOW (window));

  /* If sit_window_destroy() has been called before. Can happen
   * when destroying a dialog manually in a ::close handler for example.
   */
  if (!g_list_store_find (toplevel_list, window, &i))
    return;

  g_object_ref (window);

  sit_tooltip_unset_surface (SIT_NATIVE (window));

  sit_window_hide (SIT_WIDGET (window));

  g_list_store_remove (toplevel_list, i);

  sit_window_release_application (window);

  sit_widget_unrealize (SIT_WIDGET (window));

  g_object_unref (window);
}

GdkDevice**
sit_window_get_foci_on_widget (SitWindow *window,
                               SitWidget *widget,
                               guint     *n_devices)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GPtrArray *array = g_ptr_array_new ();
  GList *l;

  for (l = priv->foci; l; l = l->next)
    {
      SitPointerFocus *focus = l->data;
      SitWidget *target;

      target = sit_pointer_focus_get_effective_target (focus);

      if (target == widget || sit_widget_is_ancestor (target, widget))
        g_ptr_array_add (array, focus->device);
    }

  if (n_devices)
    *n_devices = array->len;

  return (GdkDevice**) g_ptr_array_free (array, FALSE);
}

static void
sit_synthesize_grab_crossing (SitWidget *child,
                              GdkDevice *device,
                              SitWidget *new_grab_widget,
                              SitWidget *old_grab_widget,
                              gboolean   from_grab,
                              gboolean   was_shadowed,
                              gboolean   is_shadowed)
{
  g_object_ref (child);

  if (is_shadowed)
    {
      if (!was_shadowed &&
          sit_widget_is_sensitive (child))
        _sit_widget_synthesize_crossing (child,
                                         new_grab_widget,
                                         device,
                                         GDK_CROSSING_GTK_GRAB);
    }
  else
    {
      if (was_shadowed &&
          sit_widget_is_sensitive (child))
        _sit_widget_synthesize_crossing (old_grab_widget, child,
                                         device,
                                         from_grab ? GDK_CROSSING_GTK_GRAB :
                                         GDK_CROSSING_GTK_UNGRAB);
    }

  g_object_unref (child);
}

static void
sit_window_propagate_grab_notify (SitWindow *window,
                                  SitWidget *target,
                                  GdkDevice *device,
                                  SitWidget *old_grab_widget,
                                  SitWidget *new_grab_widget,
                                  gboolean   from_grab)
{
  GList *l, *widgets = NULL;
  gboolean was_grabbed = FALSE, is_grabbed = FALSE;

  while (target)
    {
      if (target == old_grab_widget)
        was_grabbed = TRUE;
      if (target == new_grab_widget)
        is_grabbed = TRUE;
      widgets = g_list_prepend (widgets, g_object_ref (target));
      target = sit_widget_get_parent (target);
    }

  widgets = g_list_reverse (widgets);

  for (l = widgets; l; l = l->next)
    {
      gboolean was_shadowed, is_shadowed;

      was_shadowed = old_grab_widget && !was_grabbed;
      is_shadowed = new_grab_widget && !is_grabbed;

      if (l->data == old_grab_widget)
        was_grabbed = FALSE;
      if (l->data == new_grab_widget)
        is_grabbed = FALSE;

      if (was_shadowed == is_shadowed)
        break;

      sit_synthesize_grab_crossing (l->data,
                                    device,
                                    old_grab_widget,
                                    new_grab_widget,
                                    from_grab,
                                    was_shadowed,
                                    is_shadowed);

      sit_widget_reset_controllers (l->data);
    }

  g_list_free_full (widgets, g_object_unref);
}

void
sit_window_grab_notify (SitWindow *window,
                        SitWidget *old_grab_widget,
                        SitWidget *new_grab_widget,
                        gboolean   from_grab)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  GList *l;

  for (l = priv->foci; l; l = l->next)
    {
      SitPointerFocus *focus = l->data;

      sit_window_propagate_grab_notify (window,
                                        sit_pointer_focus_get_effective_target (focus),
                                        focus->device,
                                        old_grab_widget,
                                        new_grab_widget,
                                        from_grab);
    }
}

/**
 * sit_window_set_handle_menubar_accel:
 * @window: a window
 * @handle_menubar_accel: true to make @window handle <kbd>F10</kbd>
 *
 * Sets whether this window should react to <kbd>F10</kbd>
 * presses by activating a menubar it contains.
 *
 * Since: 4.2
 */
void
sit_window_set_handle_menubar_accel (SitWindow *window,
                                     gboolean   handle_menubar_accel)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitPropagationPhase phase;

  g_return_if_fail (SIT_IS_WINDOW (window));

  phase = handle_menubar_accel ? SIT_PHASE_CAPTURE : SIT_PHASE_NONE;

  if (sit_event_controller_get_propagation_phase (priv->menubar_controller) == phase)
    return;

  sit_event_controller_set_propagation_phase (priv->menubar_controller, phase);

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_HANDLE_MENUBAR_ACCEL]);
}

/**
 * sit_window_get_handle_menubar_accel:
 * @window: a window
*
* Returns whether this window reacts to <kbd>F10</kbd>
* presses by activating a menubar it contains.
 *
 * Returns: true if the window handles <kbd>F10</kbd>
 *
 * Since: 4.2
 */
gboolean
sit_window_get_handle_menubar_accel (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);
  SitPropagationPhase phase;

  g_return_val_if_fail (SIT_IS_WINDOW (window), TRUE);

  phase = sit_event_controller_get_propagation_phase (priv->menubar_controller);

  return phase == SIT_PHASE_CAPTURE;
}

/**
 * sit_window_get_gravity:
 * @window: a window
 *
 * Returns the gravity that is used when changing the window size programmatically.
 *
 * Returns: the gravity
 *
 * Since: 4.20
 */
SitWindowGravity
sit_window_get_gravity (SitWindow *window)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_val_if_fail (SIT_IS_WINDOW (window), SIT_WINDOW_GRAVITY_TOP_START);

  return priv->gravity;
}

/**
 * sit_window_set_gravity:
 * @window: a window
 * @gravity: the new gravity
 *
 * Sets the gravity that is used when changing the window size programmatically.
 *
 * Since: 4.20
 */
void
sit_window_set_gravity (SitWindow        *window,
                        SitWindowGravity  gravity)
{
  SitWindowPrivate *priv = sit_window_get_instance_private (window);

  g_return_if_fail (SIT_IS_WINDOW (window));

  if (priv->gravity == gravity)
    return;

  priv->gravity = gravity;

  if (priv->surface)
    gdk_toplevel_set_gravity (GDK_TOPLEVEL (priv->surface), get_gdk_gravity (window));

  g_object_notify_by_pspec (G_OBJECT (window), window_props[PROP_GRAVITY]);
}
