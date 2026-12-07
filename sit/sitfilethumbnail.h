/* sitfilethumbnail.h
 *
 * Copyright 2022 Georges Basile Stavracas Neto <georges.stavracas@gmail.com>
 *
 * This file is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2.1 of the
 * License, or (at your option) any later version.
 *
 * This file is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */


#pragma once

#include <gio/gio.h>

#include "sitfilesystemmodelprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_FILE_THUMBNAIL    (_sit_file_thumbnail_get_type ())
#define SIT_FILE_THUMBNAIL(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FILE_THUMBNAIL, SitFileThumbnail))
#define SIT_IS_FILE_THUMBNAIL(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FILE_THUMBNAIL))

typedef struct _SitFileThumbnail      SitFileThumbnail;

GType _sit_file_thumbnail_get_type (void) G_GNUC_CONST;

GFileInfo *_sit_file_thumbnail_get_info (SitFileThumbnail *self);
void _sit_file_thumbnail_set_info (SitFileThumbnail *self,
                                   GFileInfo        *info);

int _sit_file_thumbnail_get_icon_size (SitFileThumbnail *self);
void _sit_file_thumbnail_set_icon_size (SitFileThumbnail *self,
                                        int               icon_size);

G_END_DECLS


