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
#include <sit/sitgraphicsoffload.h>

G_BEGIN_DECLS

#define SIT_TYPE_VIDEO         (sit_video_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitVideo, sit_video, SIT, VIDEO, SitWidget)

GDK_AVAILABLE_IN_ALL
SitWidget *     sit_video_new                           (void);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_video_new_for_media_stream          (SitMediaStream         *stream);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_video_new_for_file                  (GFile                  *file);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_video_new_for_filename              (const char             *filename);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_video_new_for_resource              (const char             *resource_path);

GDK_AVAILABLE_IN_ALL
SitMediaStream *sit_video_get_media_stream              (SitVideo               *self);
GDK_AVAILABLE_IN_ALL
void            sit_video_set_media_stream              (SitVideo               *self,
                                                         SitMediaStream         *stream);
GDK_AVAILABLE_IN_ALL
GFile *         sit_video_get_file                      (SitVideo               *self);
GDK_AVAILABLE_IN_ALL
void            sit_video_set_file                      (SitVideo               *self,
                                                         GFile                  *file);
GDK_AVAILABLE_IN_ALL
void            sit_video_set_filename                  (SitVideo               *self,
                                                         const char             *filename);
GDK_AVAILABLE_IN_ALL
void            sit_video_set_resource                  (SitVideo               *self,
                                                         const char             *resource_path);
GDK_AVAILABLE_IN_ALL
gboolean        sit_video_get_autoplay                  (SitVideo               *self);
GDK_AVAILABLE_IN_ALL
void            sit_video_set_autoplay                  (SitVideo               *self,
                                                         gboolean                autoplay);
GDK_AVAILABLE_IN_ALL
gboolean        sit_video_get_loop                      (SitVideo               *self);
GDK_AVAILABLE_IN_ALL
void            sit_video_set_loop                      (SitVideo               *self,
                                                         gboolean                loop);

GDK_AVAILABLE_IN_4_14
SitGraphicsOffloadEnabled
                sit_video_get_graphics_offload          (SitVideo               *self);
GDK_AVAILABLE_IN_4_14
void            sit_video_set_graphics_offload          (SitVideo               *self,
                                                         SitGraphicsOffloadEnabled enabled);

G_END_DECLS

