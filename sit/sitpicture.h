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

#include <gio/gio.h>
#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_PICTURE (sit_picture_get_type ())

GDK_AVAILABLE_IN_ALL
G_DECLARE_FINAL_TYPE (SitPicture, sit_picture, SIT, PICTURE, SitWidget)

GDK_AVAILABLE_IN_ALL
SitWidget*      sit_picture_new                         (void);
GDK_AVAILABLE_IN_ALL
SitWidget*      sit_picture_new_for_paintable           (GdkPaintable           *paintable);
GDK_DEPRECATED_IN_4_12_FOR(sit_pixbuf_new_for_paintable)
SitWidget*      sit_picture_new_for_pixbuf              (GdkPixbuf              *pixbuf);
GDK_AVAILABLE_IN_ALL
SitWidget*      sit_picture_new_for_file                (GFile                  *file);
GDK_AVAILABLE_IN_ALL
SitWidget*      sit_picture_new_for_filename            (const char             *filename);
GDK_AVAILABLE_IN_ALL
SitWidget*      sit_picture_new_for_resource            (const char             *resource_path);

GDK_AVAILABLE_IN_ALL
void            sit_picture_set_paintable               (SitPicture             *self,
                                                         GdkPaintable           *paintable);
GDK_AVAILABLE_IN_ALL
GdkPaintable *  sit_picture_get_paintable               (SitPicture             *self);
GDK_AVAILABLE_IN_ALL
void            sit_picture_set_file                    (SitPicture             *self,
                                                         GFile                  *file);
GDK_AVAILABLE_IN_ALL
GFile *         sit_picture_get_file                    (SitPicture             *self);
GDK_AVAILABLE_IN_ALL
void            sit_picture_set_filename                (SitPicture             *self,
                                                         const char             *filename);
GDK_AVAILABLE_IN_ALL
void            sit_picture_set_resource                (SitPicture             *self,
                                                         const char             *resource_path);
GDK_DEPRECATED_IN_4_12_FOR(sit_picture_set_paintable)
void            sit_picture_set_pixbuf                  (SitPicture             *self,
                                                         GdkPixbuf              *pixbuf);

GDK_DEPRECATED_IN_4_8_FOR(sit_picture_set_content_fit)
void            sit_picture_set_keep_aspect_ratio       (SitPicture             *self,
                                                         gboolean                keep_aspect_ratio);
GDK_DEPRECATED_IN_4_8_FOR(sit_picture_get_content_fit)
gboolean        sit_picture_get_keep_aspect_ratio       (SitPicture             *self);
GDK_AVAILABLE_IN_ALL
void            sit_picture_set_can_shrink              (SitPicture             *self,
                                                         gboolean                can_shrink);
GDK_AVAILABLE_IN_ALL
gboolean        sit_picture_get_can_shrink              (SitPicture             *self);

GDK_AVAILABLE_IN_4_8
void            sit_picture_set_content_fit             (SitPicture             *self,
                                                         SitContentFit           content_fit);
GDK_AVAILABLE_IN_4_8
SitContentFit   sit_picture_get_content_fit             (SitPicture             *self);

GDK_AVAILABLE_IN_4_22
void            sit_picture_set_isolate_contents        (SitPicture             *self,
                                                         gboolean                isolate_contents);
GDK_AVAILABLE_IN_4_22
gboolean        sit_picture_get_isolate_contents        (SitPicture             *self);

GDK_AVAILABLE_IN_ALL
void            sit_picture_set_alternative_text        (SitPicture             *self,
                                                         const char             *alternative_text);
GDK_AVAILABLE_IN_ALL
const char *    sit_picture_get_alternative_text        (SitPicture             *self);


G_END_DECLS

