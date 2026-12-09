/*
 * Copyright © 2022 Benjamin Otte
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

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_SECTION_MODEL       (sit_section_model_get_type ())

SIT_AVAILABLE_IN_4_12
G_DECLARE_INTERFACE (SitSectionModel, sit_section_model, SIT, SECTION_MODEL, GListModel)

/**
 * SitSectionModelInterface:
 * @get_section: Return the section that covers the given position. If
 *   the position is outside the number of items, returns a single range from
 *   n_items to G_MAXUINT
 *
 * The list of virtual functions for the `SitSectionModel` interface.
 * No function must be implemented, but unless `SitSectionModel::get_section()`
 * is implemented, the whole model will just be a single section.
 *
 * Since: 4.12
 */
struct _SitSectionModelInterface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/
  void                  (* get_section)                         (SitSectionModel      *self,
                                                                 guint                 position,
                                                                 guint                *out_start,
                                                                 guint                *out_end);
};

SIT_AVAILABLE_IN_4_12
void                    sit_section_model_get_section           (SitSectionModel      *self,
                                                                 guint                 position,
                                                                 guint                *out_start,
                                                                 guint                *out_end);

/* for implementations only */
SIT_AVAILABLE_IN_4_12
void                    sit_section_model_sections_changed      (SitSectionModel      *self,
                                                                 guint                 position,
                                                                 guint                 n_items);

G_END_DECLS

