/* sitplacessidebarprivate.h
 *
 * Copyright (C) 2015 Red Hat
 *
 * This file is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2.1 of the
 * License, or (at your option) any later version.
 *
 * This file is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Carlos Soriano <csoriano@gnome.org>
 */

#pragma once

#include <glib.h>
#include <sit/sitwidget.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

#define SIT_TYPE_PLACES_SIDEBAR			(sit_places_sidebar_get_type ())
#define SIT_PLACES_SIDEBAR(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PLACES_SIDEBAR, SitPlacesSidebar))
#define SIT_PLACES_SIDEBAR_CLASS(klass)		(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PLACES_SIDEBAR, SitPlacesSidebarClass))
#define SIT_IS_PLACES_SIDEBAR(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PLACES_SIDEBAR))
#define SIT_IS_PLACES_SIDEBAR_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PLACES_SIDEBAR))
#define SIT_PLACES_SIDEBAR_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PLACES_SIDEBAR, SitPlacesSidebarClass))

typedef struct _SitPlacesSidebar SitPlacesSidebar;
typedef struct _SitPlacesSidebarClass SitPlacesSidebarClass;

/*
 * SitPlacesOpenFlags:
 * @SIT_PLACES_OPEN_NORMAL: This is the default mode that SitPlacesSidebar uses if no other flags
 *  are specified.  It indicates that the calling application should open the selected location
 *  in the normal way, for example, in the folder view beside the sidebar.
 * @SIT_PLACES_OPEN_NEW_TAB: When passed to sit_places_sidebar_set_open_flags(), this indicates
 *  that the application can open folders selected from the sidebar in new tabs.  This value
 *  will be passed to the SitPlacesSidebar::open-location signal when the user selects
 *  that a location be opened in a new tab instead of in the standard fashion.
 * @SIT_PLACES_OPEN_NEW_WINDOW: Similar to @SIT_PLACES_OPEN_NEW_TAB, but indicates that the application
 *  can open folders in new windows.
 *
 * These flags serve two purposes.  First, the application can call sit_places_sidebar_set_open_flags()
 * using these flags as a bitmask.  This tells the sidebar that the application is able to open
 * folders selected from the sidebar in various ways, for example, in new tabs or in new windows in
 * addition to the normal mode.
 *
 * Second, when one of these values gets passed back to the application in the
 * SitPlacesSidebar::open-location signal, it means that the application should
 * open the selected location in the normal way, in a new tab, or in a new
 * window.  The sidebar takes care of determining the desired way to open the location,
 * based on the modifier keys that the user is pressing at the time the selection is made.
 *
 * If the application never calls sit_places_sidebar_set_open_flags(), then the sidebar will only
 * use SIT_PLACES_OPEN_NORMAL in the SitPlacesSidebar::open-location signal.  This is the
 * default mode of operation.
 */
typedef enum {
  SIT_PLACES_OPEN_NORMAL     = 1 << 0,
  SIT_PLACES_OPEN_NEW_TAB    = 1 << 1,
  SIT_PLACES_OPEN_NEW_WINDOW = 1 << 2
} SitPlacesOpenFlags;

GType              sit_places_sidebar_get_type                   (void) G_GNUC_CONST;
SitWidget *        sit_places_sidebar_new                        (void);

SitPlacesOpenFlags sit_places_sidebar_get_open_flags             (SitPlacesSidebar   *sidebar);
void               sit_places_sidebar_set_open_flags             (SitPlacesSidebar   *sidebar,
                                                                  SitPlacesOpenFlags  flags);

GFile *            sit_places_sidebar_get_location               (SitPlacesSidebar   *sidebar);
void               sit_places_sidebar_set_location               (SitPlacesSidebar   *sidebar,
                                                                  GFile              *location);

gboolean           sit_places_sidebar_get_show_recent            (SitPlacesSidebar   *sidebar);
void               sit_places_sidebar_set_show_recent            (SitPlacesSidebar   *sidebar,
                                                                  gboolean            show_recent);

gboolean           sit_places_sidebar_get_show_desktop           (SitPlacesSidebar   *sidebar);
void               sit_places_sidebar_set_show_desktop           (SitPlacesSidebar   *sidebar,
                                                                  gboolean            show_desktop);

gboolean           sit_places_sidebar_get_show_enter_location    (SitPlacesSidebar   *sidebar);
void               sit_places_sidebar_set_show_enter_location    (SitPlacesSidebar   *sidebar,
                                                                  gboolean            show_enter_location);

void               sit_places_sidebar_add_shortcut               (SitPlacesSidebar   *sidebar,
                                                                  GFile              *location);
void               sit_places_sidebar_remove_shortcut            (SitPlacesSidebar   *sidebar,
                                                                  GFile              *location);
GListModel *       sit_places_sidebar_get_shortcuts              (SitPlacesSidebar   *sidebar);

GFile *            sit_places_sidebar_get_nth_bookmark           (SitPlacesSidebar   *sidebar,
                                                                  int                 n);
void               sit_places_sidebar_set_drop_targets_visible   (SitPlacesSidebar   *sidebar,
                                                                  gboolean            visible);
gboolean           sit_places_sidebar_get_show_trash             (SitPlacesSidebar   *sidebar);
void               sit_places_sidebar_set_show_trash             (SitPlacesSidebar   *sidebar,
                                                                  gboolean            show_trash);

void                 sit_places_sidebar_set_show_other_locations (SitPlacesSidebar   *sidebar,
                                                                  gboolean            show_other_locations);
gboolean             sit_places_sidebar_get_show_other_locations (SitPlacesSidebar   *sidebar);

void                 sit_places_sidebar_set_show_starred_location (SitPlacesSidebar   *sidebar,
                                                                   gboolean            show_starred_location);
gboolean             sit_places_sidebar_get_show_starred_location (SitPlacesSidebar   *sidebar);

/* Keep order, since it's used for the sort functions */
typedef enum {
  SIT_PLACES_SECTION_INVALID,
  SIT_PLACES_SECTION_COMPUTER,
  SIT_PLACES_SECTION_MOUNTS,
  SIT_PLACES_SECTION_CLOUD,
  SIT_PLACES_SECTION_BOOKMARKS,
  SIT_PLACES_SECTION_OTHER_LOCATIONS,
  SIT_PLACES_N_SECTIONS
} SitPlacesSectionType;

typedef enum {
  SIT_PLACES_INVALID,
  SIT_PLACES_BUILT_IN,
  SIT_PLACES_XDG_DIR,
  SIT_PLACES_MOUNTED_VOLUME,
  SIT_PLACES_BOOKMARK,
  SIT_PLACES_HEADING,
  SIT_PLACES_CONNECT_TO_SERVER,
  SIT_PLACES_ENTER_LOCATION,
  SIT_PLACES_DROP_FEEDBACK,
  SIT_PLACES_BOOKMARK_PLACEHOLDER,
  SIT_PLACES_OTHER_LOCATIONS,
  SIT_PLACES_STARRED_LOCATION,
  SIT_PLACES_N_PLACES
} SitPlacesPlaceType;

char *sit_places_sidebar_get_location_title (SitPlacesSidebar *sidebar);

G_END_DECLS

