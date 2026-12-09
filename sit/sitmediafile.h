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

G_BEGIN_DECLS

/**
 * SIT_MEDIA_FILE_EXTENSION_POINT_NAME:
 *
 * The default extension point name for media file.
 */
#define SIT_MEDIA_FILE_EXTENSION_POINT_NAME "sit-media-file"

#define SIT_TYPE_MEDIA_FILE             (sit_media_file_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_DERIVABLE_TYPE (SitMediaFile, sit_media_file, SIT, MEDIA_FILE, SitMediaStream)

struct _SitMediaFileClass
{
  SitMediaStreamClass parent_class;

  void                  (* open)                                (SitMediaFile *self);
  void                  (* close)                               (SitMediaFile *self);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

SIT_AVAILABLE_IN_ALL
SitMediaStream *        sit_media_file_new                      (void);
SIT_AVAILABLE_IN_ALL
SitMediaStream *        sit_media_file_new_for_filename         (const char     *filename);
SIT_AVAILABLE_IN_ALL
SitMediaStream *        sit_media_file_new_for_resource         (const char     *resource_path);
SIT_AVAILABLE_IN_ALL
SitMediaStream *        sit_media_file_new_for_file             (GFile          *file);
SIT_AVAILABLE_IN_ALL
SitMediaStream *        sit_media_file_new_for_input_stream     (GInputStream   *stream);

SIT_AVAILABLE_IN_ALL
void                    sit_media_file_clear                    (SitMediaFile   *self);

SIT_AVAILABLE_IN_ALL
void                    sit_media_file_set_filename             (SitMediaFile   *self,
                                                                 const char     *filename);
SIT_AVAILABLE_IN_ALL
void                    sit_media_file_set_resource             (SitMediaFile   *self,
                                                                 const char     *resource_path);
SIT_AVAILABLE_IN_ALL
void                    sit_media_file_set_file                 (SitMediaFile   *self,
                                                                 GFile          *file);
SIT_AVAILABLE_IN_ALL
GFile *                 sit_media_file_get_file                 (SitMediaFile   *self);
SIT_AVAILABLE_IN_ALL
void                    sit_media_file_set_input_stream         (SitMediaFile   *self,
                                                                 GInputStream   *stream);
SIT_AVAILABLE_IN_ALL
GInputStream *          sit_media_file_get_input_stream         (SitMediaFile   *self);


G_END_DECLS

