/* sitshortcutsshortcutprivate.h
 *
 * Copyright (C) 2015 Christian Hergert <christian@hergert.me>
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public License as
 *  published by the Free Software Foundation; either version 2 of the
 *  License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Library General Public License for more details.
 *
 *  You should have received a copy of the GNU Library General Public
 *  License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_SHORTCUTS_SHORTCUT (sit_shortcuts_shortcut_get_type())
#define SIT_SHORTCUTS_SHORTCUT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_SHORTCUTS_SHORTCUT, SitShortcutsShortcut))
#define SIT_IS_SHORTCUTS_SHORTCUT(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_SHORTCUTS_SHORTCUT))


typedef struct _SitShortcutsShortcut      SitShortcutsShortcut;
typedef struct _SitShortcutsShortcutClass SitShortcutsShortcutClass;

/**
 * SitShortcutType:
 * @SIT_SHORTCUT_ACCELERATOR:
 *   The shortcut is a keyboard accelerator. The SitShortcutsShortcut:accelerator
 *   property will be used.
 * @SIT_SHORTCUT_GESTURE_PINCH:
 *   The shortcut is a pinch gesture. SIT provides an icon and subtitle.
 * @SIT_SHORTCUT_GESTURE_STRETCH:
 *   The shortcut is a stretch gesture. SIT provides an icon and subtitle.
 * @SIT_SHORTCUT_GESTURE_ROTATE_CLOCKWISE:
 *   The shortcut is a clockwise rotation gesture. SIT provides an icon and subtitle.
 * @SIT_SHORTCUT_GESTURE_ROTATE_COUNTERCLOCKWISE:
 *   The shortcut is a counterclockwise rotation gesture. SIT provides an icon and subtitle.
 * @SIT_SHORTCUT_GESTURE_TWO_FINGER_SWIPE_LEFT:
 *   The shortcut is a two-finger swipe gesture. SIT provides an icon and subtitle.
 * @SIT_SHORTCUT_GESTURE_TWO_FINGER_SWIPE_RIGHT:
 *   The shortcut is a two-finger swipe gesture. SIT provides an icon and subtitle.
 * @SIT_SHORTCUT_GESTURE:
 *   The shortcut is a gesture. The SitShortcutsShortcut:icon property will be
 *   used.
 * @SIT_SHORTCUT_GESTURE_SWIPE_LEFT:
 *   The shortcut is a swipe gesture. SIT provides an icon and subtitle.
 * @SIT_SHORTCUT_GESTURE_SWIPE_RIGHT:
 *   The shortcut is a swipe gesture. SIT provides an icon and subtitle.
 *
 * SitShortcutType specifies the kind of shortcut that is being described.
 *
 * More values may be added to this enumeration over time.
 */
typedef enum {
  SIT_SHORTCUT_ACCELERATOR,
  SIT_SHORTCUT_GESTURE_PINCH,
  SIT_SHORTCUT_GESTURE_STRETCH,
  SIT_SHORTCUT_GESTURE_ROTATE_CLOCKWISE,
  SIT_SHORTCUT_GESTURE_ROTATE_COUNTERCLOCKWISE,
  SIT_SHORTCUT_GESTURE_TWO_FINGER_SWIPE_LEFT,
  SIT_SHORTCUT_GESTURE_TWO_FINGER_SWIPE_RIGHT,
  SIT_SHORTCUT_GESTURE,
  SIT_SHORTCUT_GESTURE_SWIPE_LEFT,
  SIT_SHORTCUT_GESTURE_SWIPE_RIGHT
} SitShortcutType;

SIT_AVAILABLE_IN_ALL
GType        sit_shortcuts_shortcut_get_type (void) G_GNUC_CONST;

G_END_DECLS

