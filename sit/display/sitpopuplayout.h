/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2020 Red Hat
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
 *
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

/**
 * SitAnchorHints:
 * @SIT_ANCHOR_FLIP_X: allow flipping anchors horizontally
 * @SIT_ANCHOR_FLIP_Y: allow flipping anchors vertically
 * @SIT_ANCHOR_SLIDE_X: allow sliding surface horizontally
 * @SIT_ANCHOR_SLIDE_Y: allow sliding surface vertically
 * @SIT_ANCHOR_RESIZE_X: allow resizing surface horizontally
 * @SIT_ANCHOR_RESIZE_Y: allow resizing surface vertically
 * @SIT_ANCHOR_FLIP: allow flipping anchors on both axes
 * @SIT_ANCHOR_SLIDE: allow sliding surface on both axes
 * @SIT_ANCHOR_RESIZE: allow resizing surface on both axes
 *
 * Positioning hints for aligning a surface relative to a rectangle.
 *
 * These hints determine how the surface should be positioned in the case that
 * the surface would fall off-screen if placed in its ideal position.
 *
 * For example, %SIT_ANCHOR_FLIP_X will replace %SIT_GRAVITY_NORTH_WEST with
 * %SIT_GRAVITY_NORTH_EAST and vice versa if the surface extends beyond the left
 * or right edges of the monitor.
 *
 * If %SIT_ANCHOR_SLIDE_X is set, the surface can be shifted horizontally to fit
 * on-screen. If %SIT_ANCHOR_RESIZE_X is set, the surface can be shrunken
 * horizontally to fit.
 *
 * In general, when multiple flags are set, flipping should take precedence over
 * sliding, which should take precedence over resizing.
 */
typedef enum
{
  SIT_ANCHOR_FLIP_X   = 1 << 0,
  SIT_ANCHOR_FLIP_Y   = 1 << 1,
  SIT_ANCHOR_SLIDE_X  = 1 << 2,
  SIT_ANCHOR_SLIDE_Y  = 1 << 3,
  SIT_ANCHOR_RESIZE_X = 1 << 4,
  SIT_ANCHOR_RESIZE_Y = 1 << 5,
  SIT_ANCHOR_FLIP     = SIT_ANCHOR_FLIP_X | SIT_ANCHOR_FLIP_Y,
  SIT_ANCHOR_SLIDE    = SIT_ANCHOR_SLIDE_X | SIT_ANCHOR_SLIDE_Y,
  SIT_ANCHOR_RESIZE   = SIT_ANCHOR_RESIZE_X | SIT_ANCHOR_RESIZE_Y,
} SitAnchorHints;

typedef struct _SitPopupLayout SitPopupLayout;

#define SIT_TYPE_POPUP_LAYOUT (sit_popup_layout_get_type ())

SIT_AVAILABLE_IN_ALL
GType                   sit_popup_layout_get_type               (void);

SIT_AVAILABLE_IN_ALL
SitPopupLayout *        sit_popup_layout_new                    (const SitRectangle     *anchor_rect,
                                                                 SitGravity              rect_anchor,
                                                                 SitGravity              surface_anchor);

SIT_AVAILABLE_IN_ALL
SitPopupLayout *        sit_popup_layout_ref                    (SitPopupLayout         *layout);

SIT_AVAILABLE_IN_ALL
void                    sit_popup_layout_unref                  (SitPopupLayout         *layout);

SIT_AVAILABLE_IN_ALL
SitPopupLayout *        sit_popup_layout_copy                   (SitPopupLayout         *layout);

SIT_AVAILABLE_IN_ALL
gboolean                sit_popup_layout_equal                  (SitPopupLayout         *layout,
                                                                 SitPopupLayout         *other);

SIT_AVAILABLE_IN_ALL
void                    sit_popup_layout_set_anchor_rect        (SitPopupLayout         *layout,
                                                                 const SitRectangle     *anchor_rect);

SIT_AVAILABLE_IN_ALL
const SitRectangle *    sit_popup_layout_get_anchor_rect        (SitPopupLayout         *layout);

SIT_AVAILABLE_IN_ALL
void                    sit_popup_layout_set_rect_anchor        (SitPopupLayout         *layout,
                                                                 SitGravity              anchor);

SIT_AVAILABLE_IN_ALL
SitGravity              sit_popup_layout_get_rect_anchor        (SitPopupLayout         *layout);

SIT_AVAILABLE_IN_ALL
void                    sit_popup_layout_set_surface_anchor     (SitPopupLayout         *layout,
                                                                 SitGravity              anchor);

SIT_AVAILABLE_IN_ALL
SitGravity              sit_popup_layout_get_surface_anchor     (SitPopupLayout         *layout);

SIT_AVAILABLE_IN_ALL
void                    sit_popup_layout_set_anchor_hints       (SitPopupLayout         *layout,
                                                                 SitAnchorHints          anchor_hints);

SIT_AVAILABLE_IN_ALL
SitAnchorHints          sit_popup_layout_get_anchor_hints       (SitPopupLayout         *layout);

SIT_AVAILABLE_IN_ALL
void                    sit_popup_layout_set_offset             (SitPopupLayout         *layout,
                                                                 int                     dx,
                                                                 int                     dy);

SIT_AVAILABLE_IN_ALL
void                    sit_popup_layout_get_offset             (SitPopupLayout         *layout,
                                                                 int                    *dx,
                                                                 int                    *dy);

SIT_AVAILABLE_IN_4_2
void                    sit_popup_layout_set_shadow_width       (SitPopupLayout     *layout,
                                                                 int                 left,
                                                                 int                 right,
                                                                 int                 top,
                                                                 int                 bottom);
SIT_AVAILABLE_IN_4_2
void                    sit_popup_layout_get_shadow_width       (SitPopupLayout     *layout,
                                                                 int                *left,
                                                                 int                *right,
                                                                 int                *top,
                                                                 int                *bottom);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPopupLayout, sit_popup_layout_unref)

G_END_DECLS

