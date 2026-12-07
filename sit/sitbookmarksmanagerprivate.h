/* -*- Mode: C; c-file-style: "gnu"; tab-width: 8 -*- */
/* GTK - The GIMP Toolkit
 * gtkbookmarksmanager.h: Utilities to manage and monitor ~/.gtk-bookmarks
 * Copyright (C) 2003, Red Hat, Inc.
 * Copyright (C) 2007-2008 Carlos Garnacho
 * Copyright (C) 2011 Suse
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2.1 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Federico Mena Quintero <federico@gnome.org>
 */

#pragma once

#include <gio/gio.h>

typedef void (* SitBookmarksChangedFunc) (gpointer data);

typedef struct
{
  /* This list contains SitBookmark structs */
  GSList *bookmarks;

  GFileMonitor *bookmarks_monitor;
  gulong bookmarks_monitor_changed_id;

  gpointer changed_func_data;
  SitBookmarksChangedFunc changed_func;

  GCancellable *cancellable;
} SitBookmarksManager;

typedef struct
{
  GFile *file;
  char *label;
} SitBookmark;

SitBookmarksManager *_sit_bookmarks_manager_new (SitBookmarksChangedFunc changed_func,
						 gpointer                changed_func_data);


void _sit_bookmarks_manager_free (SitBookmarksManager *manager);

GSList *_sit_bookmarks_manager_list_bookmarks (SitBookmarksManager *manager);

gboolean _sit_bookmarks_manager_insert_bookmark (SitBookmarksManager *manager,
						 GFile               *file,
						 int                  position,
						 GError             **error);

gboolean _sit_bookmarks_manager_remove_bookmark (SitBookmarksManager *manager,
						 GFile               *file,
						 GError             **error);

gboolean _sit_bookmarks_manager_reorder_bookmark (SitBookmarksManager *manager,
						  GFile               *file,
						  int                  new_position,
						  GError             **error);

gboolean _sit_bookmarks_manager_has_bookmark (SitBookmarksManager *manager,
                                              GFile               *file);

char * _sit_bookmarks_manager_get_bookmark_label (SitBookmarksManager *manager,
						   GFile               *file);

gboolean _sit_bookmarks_manager_set_bookmark_label (SitBookmarksManager *manager,
						    GFile               *file,
						    const char          *label,
						    GError             **error);

gboolean _sit_bookmarks_manager_get_is_builtin (SitBookmarksManager *manager,
                                                GFile               *file);

gboolean _sit_bookmarks_manager_get_is_xdg_dir_builtin (GUserDirectory xdg_type);

