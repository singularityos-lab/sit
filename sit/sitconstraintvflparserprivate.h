/* sitconstraintvflparserprivate.h: VFL constraint definition parser 
 *
 * Copyright 2017  Endless
 * Copyright 2019  GNOME Foundation
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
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
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "sitconstrainttypesprivate.h"

G_BEGIN_DECLS

typedef struct _SitConstraintVflParser       SitConstraintVflParser;

typedef struct {
  const char *view1;
  const char *attr1;
  SitConstraintRelation relation;
  const char *view2;
  const char *attr2;
  double constant;
  double multiplier;
  double strength;
} SitConstraintVfl;

SitConstraintVflParser *
sit_constraint_vfl_parser_new (void);

void
sit_constraint_vfl_parser_free (SitConstraintVflParser *parser);

void
sit_constraint_vfl_parser_set_default_spacing (SitConstraintVflParser *parser,
                                               int hspacing,
                                               int vspacing);

void
sit_constraint_vfl_parser_set_metrics (SitConstraintVflParser *parser,
                                       GHashTable *metrics);

void
sit_constraint_vfl_parser_set_views (SitConstraintVflParser *parser,
                                     GHashTable *views);

gboolean
sit_constraint_vfl_parser_parse_line (SitConstraintVflParser *parser,
                                      const char *line,
                                      gssize len,
                                      GError **error);

int
sit_constraint_vfl_parser_get_error_offset (SitConstraintVflParser *parser);

int
sit_constraint_vfl_parser_get_error_range (SitConstraintVflParser *parser);

SitConstraintVfl *
sit_constraint_vfl_parser_get_constraints (SitConstraintVflParser *parser,
                                           int *n_constraints);

G_END_DECLS
