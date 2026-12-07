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


#include <sit/sitrange.h>


G_BEGIN_DECLS

void               _sit_range_set_has_origin               (SitRange      *range,
                                                            gboolean       has_origin);
gboolean           _sit_range_get_has_origin               (SitRange      *range);
void               _sit_range_set_stop_values              (SitRange      *range,
                                                            double        *values,
                                                            int            n_values);
int                _sit_range_get_stop_positions           (SitRange      *range,
                                                            int          **values);

SitWidget         *sit_range_get_slider_widget             (SitRange *range);
SitWidget         *sit_range_get_trough_widget             (SitRange *range);


void               sit_range_start_autoscroll              (SitRange      *range,
                                                            SitScrollType  scroll_type);
void               sit_range_stop_autoscroll               (SitRange      *range);

G_END_DECLS


