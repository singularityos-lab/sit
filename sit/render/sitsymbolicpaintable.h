/*
 * Copyright © 2021 Benjamin Otte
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

#include <sit/display.h>

G_BEGIN_DECLS

/**
 * SitSymbolicColor:
 * @SIT_SYMBOLIC_COLOR_FOREGROUND: The default foreground color
 * @SIT_SYMBOLIC_COLOR_ERROR: Indication color for errors
 * @SIT_SYMBOLIC_COLOR_WARNING: Indication color for warnings
 * @SIT_SYMBOLIC_COLOR_SUCCESS: Indication color for success
 *
 * The indexes of colors passed to symbolic color rendering, such as
 * [vfunc@Sit.SymbolicPaintable.snapshot_symbolic].
 *
 * More values may be added over time.
 *
 * Since: 4.6
 */
/**
 * SIT_SYMBOLIC_COLOR_ACCENT:
 *
 * The system accent color.
 *
 * Since: 4.22
 */
typedef enum {
  SIT_SYMBOLIC_COLOR_FOREGROUND,
  SIT_SYMBOLIC_COLOR_ERROR,
  SIT_SYMBOLIC_COLOR_WARNING,
  SIT_SYMBOLIC_COLOR_SUCCESS,
  SIT_SYMBOLIC_COLOR_ACCENT,
} SitSymbolicColor;


#define SIT_TYPE_SYMBOLIC_PAINTABLE       (sit_symbolic_paintable_get_type ())

SIT_AVAILABLE_IN_4_6
G_DECLARE_INTERFACE (SitSymbolicPaintable, sit_symbolic_paintable, SIT, SYMBOLIC_PAINTABLE, SitPaintable)

/**
 * SitSymbolicPaintableInterface:
 * @snapshot_symbolic: Snapshot the paintable using the given colors.
 *   See `SitSymbolicPaintable::snapshot_symbolic()` for details.
 *   If this function is not implemented, [vfunc@Sit.Paintable.snapshot]
 *   will be called.
 * @snapshot_with_weight: Like @snapshot_symbolic, but additionally takes
 *   a font weight argument. Since: 4.22
 *
 * The list of virtual functions for the `SitSymbolicPaintable` interface.
 * No function must be implemented, default implementations exist for each one.
 */
struct _SitSymbolicPaintableInterface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/
  void                  (* snapshot_symbolic)                           (SitSymbolicPaintable   *paintable,
                                                                         SitSnapshotBase            *snapshot,
                                                                         double                  width,
                                                                         double                  height,
                                                                         const SitRGBA          *colors,
                                                                         gsize                   n_colors);

  void                  (* snapshot_with_weight)                        (SitSymbolicPaintable   *paintable,
                                                                         SitSnapshotBase            *snapshot,
                                                                         double                  width,
                                                                         double                  height,
                                                                         const SitRGBA          *colors,
                                                                         gsize                   n_colors,
                                                                         double                  weight);
};
SIT_AVAILABLE_IN_4_6
void                    sit_symbolic_paintable_snapshot_symbolic        (SitSymbolicPaintable   *paintable,
                                                                         SitSnapshotBase            *snapshot,
                                                                         double                  width,
                                                                         double                  height,
                                                                         const SitRGBA          *colors,
                                                                         gsize                   n_colors);

SIT_AVAILABLE_IN_4_22
void                    sit_symbolic_paintable_snapshot_with_weight     (SitSymbolicPaintable   *paintable,
                                                                         SitSnapshotBase            *snapshot,
                                                                         double                  width,
                                                                         double                  height,
                                                                         const SitRGBA          *colors,
                                                                         gsize                   n_colors,
                                                                         double                  weight);

G_END_DECLS


