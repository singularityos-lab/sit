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

#pragma once

#include <sit/sittypes.h>

typedef struct _SitPointerFocus SitPointerFocus;

struct _SitPointerFocus
{
  int ref_count;
  GdkDevice *device;
  GdkEventSequence *sequence;
  SitWindow *toplevel;
  SitWidget *target; /* Unaffected by the implicit grab */
  SitWidget *grab_widget;
  double x, y; /* In toplevel coordinates */
};

SitPointerFocus * sit_pointer_focus_new  (SitWindow        *toplevel,
                                          SitWidget        *widget,
                                          GdkDevice        *device,
                                          GdkEventSequence *sequence,
                                          double            x,
                                          double            y);
SitPointerFocus * sit_pointer_focus_ref   (SitPointerFocus *focus);
void              sit_pointer_focus_unref (SitPointerFocus *focus);

void              sit_pointer_focus_set_coordinates (SitPointerFocus *focus,
                                                     double           x,
                                                     double           y);
void              sit_pointer_focus_set_target      (SitPointerFocus *focus,
                                                     SitWidget       *target);
SitWidget *       sit_pointer_focus_get_target      (SitPointerFocus *focus);

void              sit_pointer_focus_set_implicit_grab (SitPointerFocus *focus,
                                                       SitWidget       *grab_widget);
SitWidget *       sit_pointer_focus_get_implicit_grab (SitPointerFocus *focus);

SitWidget *       sit_pointer_focus_get_effective_target (SitPointerFocus *focus);

void              sit_pointer_focus_repick_target (SitPointerFocus *focus);

