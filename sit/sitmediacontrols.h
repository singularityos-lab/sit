/*
 * Copyright © 2018 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitmediastream.h>
#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_MEDIA_CONTROLS         (sit_media_controls_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitMediaControls, sit_media_controls, SIT, MEDIA_CONTROLS, SitWidget)

SIT_AVAILABLE_IN_ALL
SitWidget      *sit_media_controls_new                  (SitMediaStream         *stream);

SIT_AVAILABLE_IN_ALL
SitMediaStream *sit_media_controls_get_media_stream     (SitMediaControls       *controls);
SIT_AVAILABLE_IN_ALL
void            sit_media_controls_set_media_stream     (SitMediaControls       *controls,
                                                         SitMediaStream         *stream);


G_END_DECLS

