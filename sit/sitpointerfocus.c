/* GTK - The GIMP Toolkit
 * Copyright (C) 2017 - Red Hat Inc.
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

#include "config.h"

#include "sitpointerfocusprivate.h"
#include "sitprivate.h"

static void
target_destroyed (gpointer  data,
                  GObject  *object_location)
{
  SitPointerFocus *focus = data;

  focus->target = NULL;
  sit_pointer_focus_repick_target (focus);
}

SitPointerFocus *
sit_pointer_focus_new (SitWindow        *toplevel,
                       SitWidget        *widget,
                       SitDevice        *device,
                       SitEventSequence *sequence,
                       double            x,
                       double            y)
{
  SitPointerFocus *focus;

  focus = g_new0 (SitPointerFocus, 1);
  focus->ref_count = 1;
  focus->toplevel = toplevel;
  focus->device = device;
  focus->sequence = sequence;
  sit_pointer_focus_set_target (focus, widget);
  sit_pointer_focus_set_coordinates (focus, x, y);

  return focus;
}

SitPointerFocus *
sit_pointer_focus_ref (SitPointerFocus *focus)
{
  focus->ref_count++;
  return focus;
}

void
sit_pointer_focus_unref (SitPointerFocus *focus)
{
  focus->ref_count--;

  if (focus->ref_count == 0)
    {
      sit_pointer_focus_set_target (focus, NULL);
      sit_pointer_focus_set_implicit_grab (focus, NULL);
      g_free (focus);
    }
}

void
sit_pointer_focus_set_target (SitPointerFocus *focus,
                              SitWidget       *target)
{
  if (focus->target == target)
    return;

  if (focus->target)
    g_object_weak_unref (G_OBJECT (focus->target), target_destroyed, focus);

  focus->target = target;

  if (focus->target)
    g_object_weak_ref (G_OBJECT (focus->target), target_destroyed, focus);
}

SitWidget *
sit_pointer_focus_get_target (SitPointerFocus *focus)
{
  return focus->target;
}

void
sit_pointer_focus_set_implicit_grab (SitPointerFocus *focus,
                                     SitWidget       *grab_widget)
{
  focus->grab_widget = grab_widget;
}

SitWidget *
sit_pointer_focus_get_implicit_grab (SitPointerFocus *focus)
{
  return focus->grab_widget;
}

void
sit_pointer_focus_set_coordinates (SitPointerFocus *focus,
                                   double           x,
                                   double           y)
{
  focus->x = x;
  focus->y = y;
}

SitWidget *
sit_pointer_focus_get_effective_target (SitPointerFocus *focus)
{
  SitWidget *target;

  target = focus->target;

  if (focus->grab_widget &&
      focus->grab_widget != target &&
      !sit_widget_is_ancestor (target, focus->grab_widget))
    target = focus->grab_widget;

  return target;
}

void
sit_pointer_focus_repick_target (SitPointerFocus *focus)
{
  SitWidget *target;

  target = sit_widget_pick (SIT_WIDGET (focus->toplevel), focus->x, focus->y, SIT_PICK_DEFAULT);
  if (target == NULL)
    target = SIT_WIDGET (focus->toplevel);
  sit_pointer_focus_set_target (focus, target);
}
