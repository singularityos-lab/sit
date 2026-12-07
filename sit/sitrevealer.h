/*
 * Copyright (c) 2013 Red Hat, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by 
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public 
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License 
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Author: Alexander Larsson <alexl@redhat.com>
 *
 */

#pragma once

#include <sit/sitwidget.h>

G_BEGIN_DECLS


#define SIT_TYPE_REVEALER (sit_revealer_get_type ())
#define SIT_REVEALER(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_REVEALER, SitRevealer))
#define SIT_IS_REVEALER(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_REVEALER))

typedef struct _SitRevealer SitRevealer;

/**
 * SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_RIGHT:
 *
 * Combination of [enum@Sit.RevealerTransitionType.CROSSFADE]
 * and [enum@Sit.RevealerTransitionType.SLIDE_RIGHT].
 *
 * Since: 4.22
 */
/**
 * SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_LEFT:
 *
 * Combination of [enum@Sit.RevealerTransitionType.CROSSFADE]
 * and [enum@Sit.RevealerTransitionType.SLIDE_LEFT].
 *
 * Since: 4.22
 */
/**
 * SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_UP:
 *
 * Combination of [enum@Sit.RevealerTransitionType.CROSSFADE]
 * and [enum@Sit.RevealerTransitionType.SLIDE_UP].
 *
 * Since: 4.22
 */
/**
 * SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_DOWN:
 *
 * Combination of [enum@Sit.RevealerTransitionType.CROSSFADE]
 * and [enum@Sit.RevealerTransitionType.SLIDE_DOWN].
 *
 * Since: 4.22
 */
typedef enum {
  SIT_REVEALER_TRANSITION_TYPE_NONE,
  SIT_REVEALER_TRANSITION_TYPE_CROSSFADE,
  SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT,
  SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT,
  SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP,
  SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN,
  SIT_REVEALER_TRANSITION_TYPE_SWING_RIGHT,
  SIT_REVEALER_TRANSITION_TYPE_SWING_LEFT,
  SIT_REVEALER_TRANSITION_TYPE_SWING_UP,
  SIT_REVEALER_TRANSITION_TYPE_SWING_DOWN,
  SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_RIGHT,
  SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_LEFT,
  SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_UP,
  SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_DOWN
} SitRevealerTransitionType;

GDK_AVAILABLE_IN_ALL
GType                      sit_revealer_get_type                (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget*                 sit_revealer_new                     (void);
GDK_AVAILABLE_IN_ALL
gboolean                   sit_revealer_get_reveal_child        (SitRevealer               *revealer);
GDK_AVAILABLE_IN_ALL
void                       sit_revealer_set_reveal_child        (SitRevealer               *revealer,
                                                                 gboolean                   reveal_child);
GDK_AVAILABLE_IN_ALL
gboolean                   sit_revealer_get_child_revealed      (SitRevealer               *revealer);
GDK_AVAILABLE_IN_ALL
guint                      sit_revealer_get_transition_duration (SitRevealer               *revealer);
GDK_AVAILABLE_IN_ALL
void                       sit_revealer_set_transition_duration (SitRevealer               *revealer,
                                                                 guint                      duration);
GDK_AVAILABLE_IN_ALL
void                       sit_revealer_set_transition_type     (SitRevealer               *revealer,
                                                                 SitRevealerTransitionType  transition);
GDK_AVAILABLE_IN_ALL
SitRevealerTransitionType  sit_revealer_get_transition_type     (SitRevealer               *revealer);

GDK_AVAILABLE_IN_ALL
void                       sit_revealer_set_child               (SitRevealer               *revealer,
                                                                 SitWidget                 *child);
GDK_AVAILABLE_IN_ALL
SitWidget *                sit_revealer_get_child               (SitRevealer               *revealer);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRevealer, g_object_unref)

G_END_DECLS

