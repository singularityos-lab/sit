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

#include <glib.h>
#include <gdk/gdk.h>

G_BEGIN_DECLS

/**
 * SitDebugFlags:
 * @SIT_DEBUG_TEXT: Information about SitTextView
 * @SIT_DEBUG_TREE: Information about SitTreeView
 * @SIT_DEBUG_KEYBINDINGS: Information about keyboard shortcuts
 * @SIT_DEBUG_MODULES: Information about modules and extensions
 * @SIT_DEBUG_GEOMETRY: Information about size allocation
 * @SIT_DEBUG_ICONTHEME: Information about icon themes
 * @SIT_DEBUG_PRINTING: Information about printing
 * @SIT_DEBUG_BUILDER_TRACE: Trace SitBuilder operation
 * @SIT_DEBUG_SIZE_REQUEST: Information about size requests
 * @SIT_DEBUG_NO_CSS_CACHE: Disable the style property cache
 * @SIT_DEBUG_INTERACTIVE: Open the GTK inspector
 * @SIT_DEBUG_ACTIONS: Information about actions and menu models
 * @SIT_DEBUG_LAYOUT: Information from layout managers
 * @SIT_DEBUG_SNAPSHOT: Include debug render nodes in the generated snapshots
 * @SIT_DEBUG_CONSTRAINTS: Information from the constraints solver
 * @SIT_DEBUG_BUILDER_OBJECTS: Log unused SitBuilder objects
 * @SIT_DEBUG_A11Y: Information about accessibility state changes
 *
 * Flags to use with sit_set_debug_flags().
 *
 * Settings these flags causes GTK to print out different
 * types of debugging information. Some of these flags are
 * only available when GTK has been configured with `-Ddebug=true`.
 */

/**
 * SIT_DEBUG_ICONFALLBACK:
 *
 * Information about icon fallback.
 *
 * Since: 4.2
 */

/**
 * SIT_DEBUG_INVERT_TEXT_DIR:
 *
 * Inverts the default text-direction.
 *
 * Since: 4.8
 */

/**
 * SIT_DEBUG_CSS:
 *
 * Information about deprecated CSS features.
 *
 * Since: 4.16
 */

/**
 * SIT_DEBUG_BUILDER:
 *
 * Information about deprecated SitBuilder features.
 *
 * Since: 4.18
 */

 /**
  * SIT_DEBUG_TOUCHSCREEN:
  *
  * Show touch UI elements for pointer events.
  *
  * Since: 4.20
  */

/**
 * SIT_DEBUG_SESSION:
 *
 * Information about session saving.
 *
 * Since: 4.22
 */
typedef enum {
  SIT_DEBUG_TEXT            = 1 <<  0,
  SIT_DEBUG_TREE            = 1 <<  1,
  SIT_DEBUG_KEYBINDINGS     = 1 <<  2,
  SIT_DEBUG_MODULES         = 1 <<  3,
  SIT_DEBUG_GEOMETRY        = 1 <<  4,
  SIT_DEBUG_ICONTHEME       = 1 <<  5,
  SIT_DEBUG_PRINTING        = 1 <<  6,
  SIT_DEBUG_BUILDER_TRACE   = 1 <<  7,
  SIT_DEBUG_SIZE_REQUEST    = 1 <<  8,
  SIT_DEBUG_NO_CSS_CACHE    = 1 <<  9,
  SIT_DEBUG_INTERACTIVE     = 1 << 10,
  SIT_DEBUG_TOUCHSCREEN     = 1 << 11,
  SIT_DEBUG_ACTIONS         = 1 << 12,
  SIT_DEBUG_LAYOUT          = 1 << 13,
  SIT_DEBUG_SNAPSHOT        = 1 << 14,
  SIT_DEBUG_CONSTRAINTS     = 1 << 15,
  SIT_DEBUG_BUILDER_OBJECTS = 1 << 16,
  SIT_DEBUG_A11Y            = 1 << 17,
  SIT_DEBUG_ICONFALLBACK    = 1 << 18,
  SIT_DEBUG_INVERT_TEXT_DIR = 1 << 19,
  SIT_DEBUG_CSS             = 1 << 20,
  SIT_DEBUG_BUILDER         = 1 << 21,
  SIT_DEBUG_SESSION         = 1 << 22,
} SitDebugFlags;

/**
 * SIT_DEBUG_CHECK:
 * @type: type to check
 *
 * Whether the `type` debug flag is set.
 **/
#define SIT_DEBUG_CHECK(type) G_UNLIKELY (sit_get_debug_flags () & SIT_DEBUG_##type)

GDK_AVAILABLE_IN_ALL
SitDebugFlags sit_get_debug_flags (void);
GDK_AVAILABLE_IN_ALL
void          sit_set_debug_flags (SitDebugFlags flags);

G_END_DECLS
