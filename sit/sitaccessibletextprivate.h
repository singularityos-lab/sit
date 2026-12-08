/* sitaccessibletextprivate.h: Private definitions for SitAccessibleText
 *
 * SPDX-FileCopyrightText: 2023 Emmanuele Bassi
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "sitaccessibletext.h"

G_BEGIN_DECLS

GBytes *
sit_accessible_text_get_contents (SitAccessibleText *self,
                                  unsigned int       start,
                                  unsigned int       end);

GBytes *
sit_accessible_text_get_contents_at (SitAccessibleText            *self,
                                     unsigned int                  offset,
                                     SitAccessibleTextGranularity  granularity,
                                     unsigned int                 *start,
                                     unsigned int                 *end);

unsigned int
sit_accessible_text_get_character_count (SitAccessibleText *self);

unsigned int
sit_accessible_text_get_caret_position (SitAccessibleText *self);

gboolean
sit_accessible_text_get_selection (SitAccessibleText       *self,
                                   gsize                   *n_ranges,
                                   SitAccessibleTextRange **ranges);

gboolean
sit_accessible_text_get_attributes (SitAccessibleText        *self,
                                    unsigned int              offset,
                                    gsize                    *n_ranges,
                                    SitAccessibleTextRange  **ranges,
                                    char                   ***attribute_names,
                                    char                   ***attribute_values);

void
sit_accessible_text_get_default_attributes (SitAccessibleText   *self,
                                            char              ***attribute_names,
                                            char              ***attribute_values);

gboolean
sit_accessible_text_get_attributes_run (SitAccessibleText        *self,
                                        unsigned int              offset,
                                        gboolean                  include_defaults,
                                        gsize                    *n_attributes,
                                        char                   ***attribute_names,
                                        char                   ***attribute_values,
                                        int                      *start,
                                        int                      *end);

gboolean
sit_accessible_text_get_extents (SitAccessibleText *self,
                                 unsigned int       start,
                                 unsigned int       end,
                                 graphene_rect_t   *extents);

gboolean
sit_accessible_text_get_offset (SitAccessibleText      *self,
                                const graphene_point_t *point,
                                unsigned int           *offset);

gboolean
sit_accessible_text_set_caret_position (SitAccessibleText *self,
                                        unsigned int       offset);

gboolean
sit_accessible_text_set_selection (SitAccessibleText      *self,
                                   gsize                   i,
                                   SitAccessibleTextRange *range);

G_END_DECLS
