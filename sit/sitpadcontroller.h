/* GTK - The GIMP Toolkit
 * Copyright (C) 2016, Red Hat, Inc.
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
 *
 * Author(s): Carlos Garnacho <carlosg@gnome.org>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gdk/gdk.h>
#include <sit/siteventcontroller.h>

G_BEGIN_DECLS

#define SIT_TYPE_PAD_CONTROLLER         (sit_pad_controller_get_type ())
#define SIT_PAD_CONTROLLER(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_PAD_CONTROLLER, SitPadController))
#define SIT_PAD_CONTROLLER_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_PAD_CONTROLLER, SitPadControllerClass))
#define SIT_IS_PAD_CONTROLLER(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_PAD_CONTROLLER))
#define SIT_IS_PAD_CONTROLLER_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_PAD_CONTROLLER))
#define SIT_PAD_CONTROLLER_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_PAD_CONTROLLER, SitPadControllerClass))

typedef struct _SitPadController SitPadController;
typedef struct _SitPadControllerClass SitPadControllerClass;
typedef struct _SitPadActionEntry SitPadActionEntry;

/**
 * SitPadActionType:
 * @SIT_PAD_ACTION_BUTTON: Action is triggered by a pad button
 * @SIT_PAD_ACTION_RING: Action is triggered by a pad ring
 * @SIT_PAD_ACTION_STRIP: Action is triggered by a pad strip
 * @SIT_PAD_ACTION_DIAL: Action is triggered by a pad dial
 *
 * The type of a pad action.
 */
typedef enum {
  SIT_PAD_ACTION_BUTTON,
  SIT_PAD_ACTION_RING,
  SIT_PAD_ACTION_STRIP,
  SIT_PAD_ACTION_DIAL
} SitPadActionType;

/**
 * SitPadActionEntry:
 * @type: the type of pad feature that will trigger this action entry.
 * @index: the 0-indexed button/ring/strip/dial number that will trigger this action
 *   entry.
 * @mode: the mode that will trigger this action entry, or -1 for all modes.
 * @label: Human readable description of this action entry, this string should
 *   be deemed user-visible.
 * @action_name: action name that will be activated in the `GActionGroup`.
 *
 * Struct defining a pad action entry.
 */
struct _SitPadActionEntry {
  SitPadActionType type;
  int index;
  int mode;
  const char *label;
  const char *action_name;
};

GDK_AVAILABLE_IN_ALL
GType sit_pad_controller_get_type           (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitPadController *sit_pad_controller_new    (GActionGroup     *group,
                                             GdkDevice        *pad);

GDK_AVAILABLE_IN_ALL
void  sit_pad_controller_set_action_entries (SitPadController        *controller,
                                             const SitPadActionEntry *entries,
                                             int                      n_entries);
GDK_AVAILABLE_IN_ALL
void  sit_pad_controller_set_action         (SitPadController *controller,
                                             SitPadActionType  type,
                                             int               index,
                                             int               mode,
                                             const char       *label,
                                             const char       *action_name);

G_END_DECLS

