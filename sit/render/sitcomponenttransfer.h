/*
 * Copyright © 2025 Red Hat, Inc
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif


#include <sit/render/sitrendertypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_COMPONENT_TRANSFER (sit_component_transfer_get_type ())

SIT_AVAILABLE_IN_4_20
GType                   sit_component_transfer_get_type         (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_4_20
SitComponentTransfer *  sit_component_transfer_new_identity     (void);
SIT_AVAILABLE_IN_4_20
SitComponentTransfer *  sit_component_transfer_new_levels       (float n);
SIT_AVAILABLE_IN_4_20
SitComponentTransfer *  sit_component_transfer_new_linear       (float m,
                                                                 float b);
SIT_AVAILABLE_IN_4_20
SitComponentTransfer *  sit_component_transfer_new_gamma        (float amp,
                                                                 float exp,
                                                                 float ofs);
SIT_AVAILABLE_IN_4_20
SitComponentTransfer *  sit_component_transfer_new_discrete     (guint  n,
                                                                 float *values);
SIT_AVAILABLE_IN_4_20
SitComponentTransfer *  sit_component_transfer_new_table        (guint  n,
                                                                 float *values);
SIT_AVAILABLE_IN_4_20
SitComponentTransfer *  sit_component_transfer_copy             (const SitComponentTransfer *other);
SIT_AVAILABLE_IN_4_20
void                    sit_component_transfer_free             (SitComponentTransfer *self);
SIT_AVAILABLE_IN_4_20
gboolean                sit_component_transfer_equal            (gconstpointer self,
                                                                 gconstpointer other);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitComponentTransfer, sit_component_transfer_free)

G_END_DECLS
