/*
 * Copyright © 2014 Benjamin Otte <otte@gnome.org>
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
 */

#pragma once

#include "sitcountingbloomfilterprivate.h"
#include "sitcsstypesprivate.h"
#include "sitenums.h"

G_BEGIN_DECLS

SitCssNodeDeclaration * sit_css_node_declaration_new                    (void);
SitCssNodeDeclaration * sit_css_node_declaration_ref                    (SitCssNodeDeclaration         *decl);
void                    sit_css_node_declaration_unref                  (SitCssNodeDeclaration         *decl);

gboolean                sit_css_node_declaration_set_name               (SitCssNodeDeclaration        **decl,
                                                                         GQuark                         name);
GQuark                  sit_css_node_declaration_get_name               (const SitCssNodeDeclaration   *decl);
gboolean                sit_css_node_declaration_set_id                 (SitCssNodeDeclaration        **decl,
                                                                         GQuark                         id);
GQuark                  sit_css_node_declaration_get_id                 (const SitCssNodeDeclaration   *decl);
gboolean                sit_css_node_declaration_set_state              (SitCssNodeDeclaration        **decl,
                                                                         SitStateFlags                  flags);
SitStateFlags           sit_css_node_declaration_get_state              (const SitCssNodeDeclaration   *decl);

gboolean                sit_css_node_declaration_add_class              (SitCssNodeDeclaration        **decl,
                                                                         GQuark                         class_quark);
gboolean                sit_css_node_declaration_remove_class           (SitCssNodeDeclaration        **decl,
                                                                         GQuark                         class_quark);
gboolean                sit_css_node_declaration_clear_classes          (SitCssNodeDeclaration        **decl);
gboolean                sit_css_node_declaration_has_class              (const SitCssNodeDeclaration   *decl,
                                                                         GQuark                         class_quark);
const GQuark *          sit_css_node_declaration_get_classes            (const SitCssNodeDeclaration   *decl,
                                                                         guint                         *n_classes);

void                    sit_css_node_declaration_add_bloom_hashes       (const SitCssNodeDeclaration   *decl,
                                                                         SitCountingBloomFilter        *filter);
void                    sit_css_node_declaration_remove_bloom_hashes    (const SitCssNodeDeclaration   *decl,
                                                                         SitCountingBloomFilter        *filter);

guint                   sit_css_node_declaration_hash                   (gconstpointer                  elem);
gboolean                sit_css_node_declaration_equal                  (gconstpointer                  elem1,
                                                                         gconstpointer                  elem2);

void                    sit_css_node_declaration_print                  (const SitCssNodeDeclaration   *decl,
                                                                         GString                       *string);

char *                  sit_css_node_declaration_to_string              (const SitCssNodeDeclaration   *decl);

G_END_DECLS

