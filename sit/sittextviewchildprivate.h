/* GTK - The GIMP Toolkit
 * gtktextviewchild-private.h Copyright (C) 2019 Red Hat, Inc.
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

#include <sit/sitwidget.h>
#include <sit/sittextview.h>

#define SIT_TYPE_TEXT_VIEW_CHILD (sit_text_view_child_get_type())

G_GNUC_INTERNAL
G_DECLARE_FINAL_TYPE (SitTextViewChild, sit_text_view_child, SIT, TEXT_VIEW_CHILD, SitWidget)

G_GNUC_INTERNAL
SitWidget         *sit_text_view_child_new             (SitTextWindowType  window_type);
G_GNUC_INTERNAL
SitTextWindowType  sit_text_view_child_get_window_type (SitTextViewChild  *self);

G_GNUC_INTERNAL
void               sit_text_view_child_add             (SitTextViewChild  *self,
                                                        SitWidget         *widget);
G_GNUC_INTERNAL
void               sit_text_view_child_remove          (SitTextViewChild  *self,
                                                        SitWidget         *widget);
G_GNUC_INTERNAL
void               sit_text_view_child_add_overlay     (SitTextViewChild  *self,
                                                        SitWidget         *widget,
                                                        int                xpos,
                                                        int                ypos);
G_GNUC_INTERNAL
void               sit_text_view_child_move_overlay    (SitTextViewChild  *self,
                                                        SitWidget         *widget,
                                                        int                xpos,
                                                        int                ypos);
G_GNUC_INTERNAL
void               sit_text_view_child_set_offset      (SitTextViewChild  *child,
                                                        int                xoffset,
                                                        int                yoffset);

