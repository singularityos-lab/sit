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

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitapplication.h>
#include <sit/sitaccelgroup.h>
#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_WINDOW			(sit_window_get_type ())
#define SIT_WINDOW(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_WINDOW, SitWindow))
#define SIT_WINDOW_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_WINDOW, SitWindowClass))
#define SIT_IS_WINDOW(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_WINDOW))
#define SIT_IS_WINDOW_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_WINDOW))
#define SIT_WINDOW_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_WINDOW, SitWindowClass))

typedef struct _SitWindowClass        SitWindowClass;
typedef struct _SitWindowGroup        SitWindowGroup;
typedef struct _SitWindowGroupClass   SitWindowGroupClass;
typedef struct _SitWindowGroupPrivate SitWindowGroupPrivate;

struct _SitWindow
{
  SitWidget parent_instance;
};

/**
 * SitWindowClass:
 * @parent_class: The parent class.
 * @activate_focus: Activates the current focused widget within the window.
 * @activate_default: Activates the default widget for the window.
 * @keys_changed: Signal gets emitted when the set of accelerators or
 *   mnemonics that are associated with window changes.
 * @enable_debugging: Class handler for the `SitWindow::enable-debugging`
 *   keybinding signal.
 */
struct _SitWindowClass
{
  SitWidgetClass parent_class;

  /*< public >*/

  /* G_SIGNAL_ACTION signals for keybindings */

  void     (* activate_focus)   (SitWindow *window);
  void     (* activate_default) (SitWindow *window);
  void	   (* keys_changed)     (SitWindow *window);
  gboolean (* enable_debugging) (SitWindow *window,
                                 gboolean   toggle);
  /**
   * SitWindowClass::close_request:
   *
   * Class handler for the [signal@Window::close-request] signal.
   *
   * Returns: Whether the window should be destroyed
   */
  gboolean (* close_request)    (SitWindow *window);

  /*< private >*/
  gpointer padding[8];
};

GDK_AVAILABLE_IN_ALL
GType      sit_window_get_type                 (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget* sit_window_new                      (void);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_title                (SitWindow           *window,
						const char          *title);
GDK_AVAILABLE_IN_ALL
const char * sit_window_get_title             (SitWindow           *window);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_startup_id           (SitWindow           *window,
                                                const char          *startup_id);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_focus                (SitWindow           *window,
						SitWidget           *focus);
GDK_AVAILABLE_IN_ALL
SitWidget *sit_window_get_focus                (SitWindow           *window);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_default_widget       (SitWindow           *window,
						SitWidget           *default_widget);
GDK_AVAILABLE_IN_ALL
SitWidget *sit_window_get_default_widget       (SitWindow           *window);

GDK_AVAILABLE_IN_ALL
void       sit_window_set_transient_for        (SitWindow           *window,
						SitWindow           *parent);
GDK_AVAILABLE_IN_ALL
SitWindow *sit_window_get_transient_for        (SitWindow           *window);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_destroy_with_parent  (SitWindow           *window,
                                                gboolean             setting);
GDK_AVAILABLE_IN_ALL
gboolean   sit_window_get_destroy_with_parent  (SitWindow           *window);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_hide_on_close        (SitWindow           *window,
                                                gboolean             setting);
GDK_AVAILABLE_IN_ALL
gboolean   sit_window_get_hide_on_close        (SitWindow           *window);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_mnemonics_visible    (SitWindow           *window,
                                                gboolean             setting);
GDK_AVAILABLE_IN_ALL
gboolean   sit_window_get_mnemonics_visible    (SitWindow           *window);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_focus_visible        (SitWindow           *window,
                                                gboolean             setting);
GDK_AVAILABLE_IN_ALL
gboolean   sit_window_get_focus_visible        (SitWindow           *window);

GDK_AVAILABLE_IN_ALL
void       sit_window_set_resizable            (SitWindow           *window,
                                                gboolean             resizable);
GDK_AVAILABLE_IN_ALL
gboolean   sit_window_get_resizable            (SitWindow           *window);

GDK_AVAILABLE_IN_ALL
void	   sit_window_set_display              (SitWindow	    *window,
						GdkDisplay          *display);

GDK_AVAILABLE_IN_ALL
gboolean   sit_window_is_active                (SitWindow           *window);

GDK_AVAILABLE_IN_ALL
void       sit_window_set_decorated            (SitWindow *window,
                                                gboolean   setting);
GDK_AVAILABLE_IN_ALL
gboolean   sit_window_get_decorated            (SitWindow *window);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_deletable            (SitWindow *window,
                                                gboolean   setting);
GDK_AVAILABLE_IN_ALL
gboolean   sit_window_get_deletable            (SitWindow *window);

GDK_AVAILABLE_IN_ALL
void       sit_window_set_icon_name                (SitWindow   *window,
						    const char *name);
GDK_AVAILABLE_IN_ALL
const char * sit_window_get_icon_name             (SitWindow  *window);
GDK_AVAILABLE_IN_ALL
void       sit_window_set_default_icon_name        (const char *name);
GDK_AVAILABLE_IN_ALL
const char * sit_window_get_default_icon_name     (void);

GDK_AVAILABLE_IN_ALL
void       sit_window_set_auto_startup_notification (gboolean setting);

/* If window is set modal, input will be grabbed when show and released when hide */
GDK_AVAILABLE_IN_ALL
void       sit_window_set_modal      (SitWindow *window,
				      gboolean   modal);
GDK_AVAILABLE_IN_ALL
gboolean   sit_window_get_modal      (SitWindow *window);
GDK_AVAILABLE_IN_ALL
GListModel *sit_window_get_toplevels (void);
GDK_AVAILABLE_IN_ALL
GList*     sit_window_list_toplevels (void);

GDK_AVAILABLE_IN_ALL
void     sit_window_present            (SitWindow *window);
GDK_DEPRECATED_IN_4_14_FOR(sit_window_present)
void     sit_window_present_with_time  (SitWindow *window,
				        guint32    timestamp);
GDK_AVAILABLE_IN_ALL
void     sit_window_minimize      (SitWindow *window);
GDK_AVAILABLE_IN_ALL
void     sit_window_unminimize    (SitWindow *window);
GDK_AVAILABLE_IN_ALL
void     sit_window_maximize      (SitWindow *window);
GDK_AVAILABLE_IN_ALL
void     sit_window_unmaximize    (SitWindow *window);
GDK_AVAILABLE_IN_ALL
void     sit_window_fullscreen    (SitWindow *window);
GDK_AVAILABLE_IN_ALL
void     sit_window_unfullscreen  (SitWindow *window);
GDK_AVAILABLE_IN_ALL
void     sit_window_fullscreen_on_monitor (SitWindow  *window,
                                           GdkMonitor *monitor);
GDK_AVAILABLE_IN_ALL
void     sit_window_close         (SitWindow *window);

/* Set initial default size of the window (does not constrain user
 * resize operations)
 */
GDK_AVAILABLE_IN_ALL
void     sit_window_set_default_size (SitWindow   *window,
                                      int          width,
                                      int          height);
GDK_AVAILABLE_IN_ALL
void     sit_window_get_default_size (SitWindow   *window,
                                      int         *width,
                                      int         *height);

GDK_AVAILABLE_IN_ALL
SitWindowGroup *sit_window_get_group (SitWindow   *window);
GDK_AVAILABLE_IN_ALL
gboolean sit_window_has_group        (SitWindow   *window);


GDK_AVAILABLE_IN_ALL
SitApplication *sit_window_get_application      (SitWindow          *window);
GDK_AVAILABLE_IN_ALL
void            sit_window_set_application      (SitWindow          *window,
                                                 SitApplication     *application);

GDK_AVAILABLE_IN_ALL
void     sit_window_set_child              (SitWindow    *window,
                                            SitWidget    *child);
GDK_AVAILABLE_IN_ALL
SitWidget *sit_window_get_child            (SitWindow    *window);

GDK_AVAILABLE_IN_ALL
void     sit_window_set_titlebar           (SitWindow    *window,
                                            SitWidget    *titlebar);
GDK_AVAILABLE_IN_ALL
SitWidget *sit_window_get_titlebar         (SitWindow    *window);

GDK_AVAILABLE_IN_ALL
gboolean sit_window_is_maximized           (SitWindow    *window);

GDK_AVAILABLE_IN_ALL
gboolean sit_window_is_fullscreen          (SitWindow    *window);

GDK_AVAILABLE_IN_4_12
gboolean sit_window_is_suspended           (SitWindow    *window);

GDK_AVAILABLE_IN_ALL
void     sit_window_destroy                (SitWindow    *window);

GDK_AVAILABLE_IN_ALL
void     sit_window_set_interactive_debugging (gboolean enable);

GDK_AVAILABLE_IN_4_2
void     sit_window_set_handle_menubar_accel (SitWindow *window,
                                              gboolean   handle_menubar_accel);
GDK_AVAILABLE_IN_4_2
gboolean sit_window_get_handle_menubar_accel (SitWindow *window);

/**
 * SitWindowGravity:
 * @SIT_WINDOW_GRAVITY_TOP_LEFT: The top left corner
 * @SIT_WINDOW_GRAVITY_TOP: The top edge
 * @SIT_WINDOW_GRAVITY_TOP_RIGHT: The top right corner
 * @SIT_WINDOW_GRAVITY_LEFT: The left edge
 * @SIT_WINDOW_GRAVITY_CENTER: The center pointer
 * @SIT_WINDOW_GRAVITY_RIGHT: The right edge
 * @SIT_WINDOW_GRAVITY_BOTTOM_LEFT: The bottom left corner
 * @SIT_WINDOW_GRAVITY_BOTTOM: the bottom edge
 * @SIT_WINDOW_GRAVITY_BOTTOM_RIGHT: The bottom right corner
 * @SIT_WINDOW_GRAVITY_TOP_START: The top left or top right corner,
 *   depending on the text direction
 * @SIT_WINDOW_GRAVITY_TOP_END: The top right or top left corner,
 *   depending on the text direction
 * @SIT_WINDOW_GRAVITY_START: The left or right edge,
 *   depending on the text direction
 * @SIT_WINDOW_GRAVITY_END: The right or left edge,
 *   depending on the text direction
 * @SIT_WINDOW_GRAVITY_BOTTOM_START: The bottom left or top right corner,
 *   depending on the text direction
 * @SIT_WINDOW_GRAVITY_BOTTOM_END: The bottom right or top left corner,
 *   depending on the text direction
 *
 * Determines which point or edge of a window is meant to remain fixed
 * when a window changes size.
 *
 * Since: 4.20
 */
typedef enum
{
  SIT_WINDOW_GRAVITY_TOP_LEFT,
  SIT_WINDOW_GRAVITY_TOP,
  SIT_WINDOW_GRAVITY_TOP_RIGHT,
  SIT_WINDOW_GRAVITY_LEFT,
  SIT_WINDOW_GRAVITY_CENTER,
  SIT_WINDOW_GRAVITY_RIGHT,
  SIT_WINDOW_GRAVITY_BOTTOM_LEFT,
  SIT_WINDOW_GRAVITY_BOTTOM,
  SIT_WINDOW_GRAVITY_BOTTOM_RIGHT,
  SIT_WINDOW_GRAVITY_TOP_START,
  SIT_WINDOW_GRAVITY_TOP_END,
  SIT_WINDOW_GRAVITY_START,
  SIT_WINDOW_GRAVITY_END,
  SIT_WINDOW_GRAVITY_BOTTOM_START,
  SIT_WINDOW_GRAVITY_BOTTOM_END,
} SitWindowGravity;

GDK_AVAILABLE_IN_4_20
SitWindowGravity
         sit_window_get_gravity              (SitWindow        *window);
GDK_AVAILABLE_IN_4_20
void     sit_window_set_gravity              (SitWindow        *window,
                                              SitWindowGravity  gravity);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitWindow, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitWindowGroup, g_object_unref)

G_END_DECLS

