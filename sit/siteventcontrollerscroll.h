/* GTK - The GIMP Toolkit
 * Copyright (C) 2017, Red Hat, Inc.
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

#include <sit/display.h>
#include <sit/siteventcontroller.h>

G_BEGIN_DECLS

#define SIT_TYPE_EVENT_CONTROLLER_SCROLL         (sit_event_controller_scroll_get_type ())
#define SIT_EVENT_CONTROLLER_SCROLL(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_EVENT_CONTROLLER_SCROLL, SitEventControllerScroll))
#define SIT_EVENT_CONTROLLER_SCROLL_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_EVENT_CONTROLLER_SCROLL, SitEventControllerScrollClass))
#define SIT_IS_EVENT_CONTROLLER_SCROLL(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_EVENT_CONTROLLER_SCROLL))
#define SIT_IS_EVENT_CONTROLLER_SCROLL_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_EVENT_CONTROLLER_SCROLL))
#define SIT_EVENT_CONTROLLER_SCROLL_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_EVENT_CONTROLLER_SCROLL, SitEventControllerScrollClass))

typedef struct _SitEventControllerScroll SitEventControllerScroll;
typedef struct _SitEventControllerScrollClass SitEventControllerScrollClass;

/**
 * SitEventControllerScrollFlags:
 * @SIT_EVENT_CONTROLLER_SCROLL_NONE: Don't emit scroll.
 * @SIT_EVENT_CONTROLLER_SCROLL_VERTICAL: Emit scroll with vertical deltas.
 * @SIT_EVENT_CONTROLLER_SCROLL_HORIZONTAL: Emit scroll with horizontal deltas.
 * @SIT_EVENT_CONTROLLER_SCROLL_DISCRETE: Only emit deltas that are multiples of 1.
 * @SIT_EVENT_CONTROLLER_SCROLL_KINETIC: Emit ::decelerate after continuous scroll finishes.
 * @SIT_EVENT_CONTROLLER_SCROLL_BOTH_AXES: Emit scroll on both axes.
 *
 * Describes the behavior of a `SitEventControllerScroll`.
 **/

/**
 * SIT_EVENT_CONTROLLER_SCROLL_PHYSICAL_DIRECTION:
 *
 * A #SitEventControllerScrollFlags value to prefer physical direction over
 * logical direction (i.e. oblivious to natural scroll).
 *
 * Since: 4.20
 */
typedef enum {
  SIT_EVENT_CONTROLLER_SCROLL_NONE       = 0,
  SIT_EVENT_CONTROLLER_SCROLL_VERTICAL   = 1 << 0,
  SIT_EVENT_CONTROLLER_SCROLL_HORIZONTAL = 1 << 1,
  SIT_EVENT_CONTROLLER_SCROLL_DISCRETE   = 1 << 2,
  SIT_EVENT_CONTROLLER_SCROLL_KINETIC    = 1 << 3,
  SIT_EVENT_CONTROLLER_SCROLL_PHYSICAL_DIRECTION = 1 << 4,
  SIT_EVENT_CONTROLLER_SCROLL_BOTH_AXES  = (SIT_EVENT_CONTROLLER_SCROLL_VERTICAL | SIT_EVENT_CONTROLLER_SCROLL_HORIZONTAL),
} SitEventControllerScrollFlags;

SIT_AVAILABLE_IN_ALL
GType               sit_event_controller_scroll_get_type  (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitEventController *sit_event_controller_scroll_new       (SitEventControllerScrollFlags  flags);
SIT_AVAILABLE_IN_ALL
void                sit_event_controller_scroll_set_flags (SitEventControllerScroll      *scroll,
                                                           SitEventControllerScrollFlags  flags);
SIT_AVAILABLE_IN_ALL
SitEventControllerScrollFlags
                    sit_event_controller_scroll_get_flags (SitEventControllerScroll      *scroll);

SIT_AVAILABLE_IN_4_8
SitScrollUnit       sit_event_controller_scroll_get_unit (SitEventControllerScroll       *scroll);

G_END_DECLS

