/* GTK - The GIMP Toolkit
 * Copyright 2015  Emmanuele Bassi 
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

#include <gio/gio.h>
#include <sit/sitwindow.h>

G_BEGIN_DECLS

#define SIT_TYPE_TOOLTIP_WINDOW (sit_tooltip_window_get_type ())

G_DECLARE_FINAL_TYPE (SitTooltipWindow, sit_tooltip_window, SIT, TOOLTIP_WINDOW, SitWidget)

SitWidget *     sit_tooltip_window_new                          (void);

void            sit_tooltip_window_present                      (SitTooltipWindow *window);

void            sit_tooltip_window_set_label_markup             (SitTooltipWindow *window,
                                                                 const char       *markup);
void            sit_tooltip_window_set_label_text               (SitTooltipWindow *window,
                                                                 const char       *text);
void            sit_tooltip_window_set_image_icon               (SitTooltipWindow *window,
                                                                 GdkPaintable     *paintable);
void            sit_tooltip_window_set_image_icon_from_name     (SitTooltipWindow *window,
                                                                 const char       *icon_name);
void            sit_tooltip_window_set_image_icon_from_gicon    (SitTooltipWindow *window,
                                                                 GIcon            *gicon);
void            sit_tooltip_window_set_custom_widget            (SitTooltipWindow *window,
                                                                 SitWidget        *custom_widget);
void            sit_tooltip_window_set_relative_to              (SitTooltipWindow *window,
                                                                 SitWidget        *relative_to);
void            sit_tooltip_window_position                     (SitTooltipWindow *window,
                                                                 GdkRectangle     *rect,
                                                                 GdkGravity        rect_anchor,
                                                                 GdkGravity        surface_anchor,
                                                                 GdkAnchorHints    anchor_hints,
                                                                 int               dx,
                                                                 int               dy);

G_END_DECLS

