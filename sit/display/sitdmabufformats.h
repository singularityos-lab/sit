/* sitdmabufformats.h
 *
 * Copyright 2023 Red Hat, Inc.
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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_DMABUF_FORMATS (sit_dmabuf_formats_get_type ())

SIT_AVAILABLE_IN_4_14
GType              sit_dmabuf_formats_get_type        (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_4_14
SitDmabufFormats * sit_dmabuf_formats_ref             (SitDmabufFormats *formats);

SIT_AVAILABLE_IN_4_14
void               sit_dmabuf_formats_unref           (SitDmabufFormats *formats);

SIT_AVAILABLE_IN_4_14
gsize              sit_dmabuf_formats_get_n_formats   (SitDmabufFormats *formats) G_GNUC_PURE;

SIT_AVAILABLE_IN_4_14
void               sit_dmabuf_formats_get_format      (SitDmabufFormats *formats,
                                                       gsize             idx,
                                                       guint32          *fourcc,
                                                       guint64          *modifier);

SIT_AVAILABLE_IN_4_14
gboolean           sit_dmabuf_formats_contains        (SitDmabufFormats *formats,
                                                       guint32           fourcc,
                                                       guint64           modifier) G_GNUC_PURE;

SIT_AVAILABLE_IN_4_14
gboolean           sit_dmabuf_formats_equal           (const SitDmabufFormats *formats1,
                                                       const SitDmabufFormats *formats2);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (SitDmabufFormats, sit_dmabuf_formats_unref)

G_END_DECLS
