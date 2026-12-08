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


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <gio/gio.h>
#include <sit/sitwidget.h>


G_BEGIN_DECLS

#define SIT_TYPE_IMAGE                  (sit_image_get_type ())
#define SIT_IMAGE(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_IMAGE, SitImage))
#define SIT_IS_IMAGE(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_IMAGE))

typedef struct _SitImage              SitImage;

/**
 * SitImageType:
 * @SIT_IMAGE_EMPTY: there is no image displayed by the widget
 * @SIT_IMAGE_ICON_NAME: the widget contains a named icon
 * @SIT_IMAGE_GICON: the widget contains a `GIcon`
 * @SIT_IMAGE_PAINTABLE: the widget contains a `GdkPaintable`
 *
 * Describes the image data representation used by a [class@Sit.Image].
 *
 * If you want to get the image from the widget, you can only get the
 * currently-stored representation; for instance, if the sit_image_get_storage_type()
 * returns %SIT_IMAGE_PAINTABLE, then you can call sit_image_get_paintable().
 *
 * For empty images, you can request any storage type (call any of the "get"
 * functions), but they will all return %NULL values.
 */
typedef enum
{
  SIT_IMAGE_EMPTY,
  SIT_IMAGE_ICON_NAME,
  SIT_IMAGE_GICON,
  SIT_IMAGE_PAINTABLE
} SitImageType;

GDK_AVAILABLE_IN_ALL
GType      sit_image_get_type (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget* sit_image_new                (void);
GDK_AVAILABLE_IN_ALL
SitWidget* sit_image_new_from_file      (const char      *filename);
GDK_AVAILABLE_IN_ALL
SitWidget* sit_image_new_from_resource  (const char      *resource_path);
GDK_DEPRECATED_IN_4_12_FOR(sit_image_new_from_paintable)
SitWidget* sit_image_new_from_pixbuf    (GdkPixbuf       *pixbuf);
GDK_AVAILABLE_IN_ALL
SitWidget* sit_image_new_from_paintable (GdkPaintable    *paintable);
GDK_AVAILABLE_IN_ALL
SitWidget* sit_image_new_from_icon_name (const char      *icon_name);
GDK_AVAILABLE_IN_ALL
SitWidget* sit_image_new_from_gicon     (GIcon           *icon);

GDK_AVAILABLE_IN_ALL
void sit_image_clear              (SitImage        *image);
GDK_AVAILABLE_IN_ALL
void sit_image_set_from_file      (SitImage        *image,
                                   const char      *filename);
GDK_AVAILABLE_IN_ALL
void sit_image_set_from_resource  (SitImage        *image,
                                   const char      *resource_path);
GDK_DEPRECATED_IN_4_12_FOR(sit_image_set_from_paintable)
void sit_image_set_from_pixbuf    (SitImage        *image,
                                   GdkPixbuf       *pixbuf);
GDK_AVAILABLE_IN_ALL
void sit_image_set_from_paintable (SitImage        *image,
                                   GdkPaintable    *paintable);
GDK_AVAILABLE_IN_ALL
void sit_image_set_from_icon_name (SitImage        *image,
				   const char      *icon_name);
GDK_AVAILABLE_IN_ALL
void sit_image_set_from_gicon     (SitImage        *image,
				   GIcon           *icon);
GDK_AVAILABLE_IN_ALL
void sit_image_set_pixel_size     (SitImage        *image,
				   int              pixel_size);
GDK_AVAILABLE_IN_ALL
void sit_image_set_icon_size      (SitImage        *image,
                                   SitIconSize      icon_size);

GDK_AVAILABLE_IN_ALL
SitImageType sit_image_get_storage_type (SitImage   *image);

GDK_AVAILABLE_IN_ALL
GdkPaintable *sit_image_get_paintable (SitImage       *image);

GDK_AVAILABLE_IN_ALL
const char *sit_image_get_icon_name (SitImage     *image);
GDK_AVAILABLE_IN_ALL
GIcon *    sit_image_get_gicon     (SitImage              *image);
GDK_AVAILABLE_IN_ALL
int        sit_image_get_pixel_size (SitImage             *image);
GDK_AVAILABLE_IN_ALL
SitIconSize sit_image_get_icon_size (SitImage             *image);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitImage, g_object_unref)

G_END_DECLS

