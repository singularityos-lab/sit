/* GTK - The GIMP Toolkit
 * Copyright (C) 2022 Red Hat, Inc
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

#include <glib-object.h>
#include <cairo.h>

#include "sitcsstypesprivate.h"
#include "sitcssboxesprivate.h"
#include "sittypes.h"

G_BEGIN_DECLS

void            sit_css_style_snapshot_layout (SitCssBoxes    *boxes,
                                               SitSnapshot    *snapshot,
                                               int             x,
                                               int             y,
                                               PangoLayout    *layout);

void            sit_css_style_snapshot_caret  (SitCssBoxes    *boxes,
                                               SitDisplay     *display,
                                               SitSnapshot    *snapshot,
                                               int             x,
                                               int             y,
                                               PangoLayout    *layout,
                                               int             index,
                                               PangoDirection  direction);


G_END_DECLS

