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

#include "sit/render/sitrendersnapshot.h"
#include "sit/sittypes.h"

G_BEGIN_DECLS

#define SIT_TYPE_INSPECTOR_OVERLAY             (sit_inspector_overlay_get_type ())

G_DECLARE_DERIVABLE_TYPE (SitInspectorOverlay, sit_inspector_overlay, SIT, INSPECTOR_OVERLAY, GObject)

struct _SitInspectorOverlayClass
{
  GObjectClass parent_class;

  void                  (* snapshot)                            (SitInspectorOverlay    *self,
                                                                 SitSnapshot            *snapshot,
                                                                 SitRenderNode          *node,
                                                                 SitWidget              *widget);
  void                  (* queue_draw)                          (SitInspectorOverlay    *self);
};

void                    sit_inspector_overlay_snapshot          (SitInspectorOverlay    *self,
                                                                 SitSnapshot            *snapshot,
                                                                 SitRenderNode          *node,
                                                                 SitWidget              *widget);
void                    sit_inspector_overlay_queue_draw        (SitInspectorOverlay    *self);

G_END_DECLS

