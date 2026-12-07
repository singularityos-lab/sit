/*
 * Copyright (C) 2023 GNOME Foundation Inc.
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
 * Authors: Alice Mikhaylenko <alicem@gnome.org>
 */

#pragma once

#include "sit/css/sitcssvariablevalueprivate.h"

G_BEGIN_DECLS

typedef struct _SitCssVariableSet SitCssVariableSet;

struct _SitCssVariableSet
{
  int ref_count;

  GHashTable *variables;
  SitCssVariableSet *parent;
};

SitCssVariableSet *  sit_css_variable_set_new            (void);

SitCssVariableSet *  sit_css_variable_set_ref            (SitCssVariableSet   *self);
void                 sit_css_variable_set_unref          (SitCssVariableSet   *self);

SitCssVariableSet *  sit_css_variable_set_copy           (SitCssVariableSet   *self);

void                 sit_css_variable_set_set_parent     (SitCssVariableSet   *self,
                                                          SitCssVariableSet   *parent);

void                 sit_css_variable_set_add            (SitCssVariableSet   *self,
                                                          int                  id,
                                                          SitCssVariableValue *value);
void                 sit_css_variable_set_resolve_cycles (SitCssVariableSet   *self);

SitCssVariableValue *sit_css_variable_set_lookup         (SitCssVariableSet   *self,
                                                          int                  id,
                                                          SitCssVariableSet  **source);

GArray *             sit_css_variable_set_list_ids       (SitCssVariableSet   *self);

gboolean             sit_css_variable_set_equal          (SitCssVariableSet   *set1,
                                                          SitCssVariableSet   *set2);

G_END_DECLS
