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

#include "sitcss.h"
#include "sitcsstokenizerprivate.h"

G_BEGIN_DECLS

typedef struct _SitCssVariableValueReference SitCssVariableValueReference;
typedef struct _SitCssVariableValue SitCssVariableValue;

struct _SitCssVariableValueReference
{
  char *name;
  gsize length;
  SitCssVariableValue *fallback;
};

struct _SitCssVariableValue
{
  int ref_count;

  GBytes *bytes;
  gsize offset;
  gsize end_offset;
  gsize length;

  SitCssVariableValueReference *references;
  gsize n_references;

  SitCssSection *section;
  gboolean is_invalid;
  gboolean is_animation_tainted;
};

SitCssVariableValue *sit_css_variable_value_new         (GBytes                       *bytes,
                                                         gsize                         offset,
                                                         gsize                         end_offset,
                                                         gsize                         length,
                                                         SitCssVariableValueReference *references,
                                                         gsize                         n_references);
SitCssVariableValue *sit_css_variable_value_new_initial (GBytes                       *bytes,
                                                         gsize                         offset,
                                                         gsize                         end_offset);
SitCssVariableValue *sit_css_variable_value_ref         (SitCssVariableValue          *self);
void                 sit_css_variable_value_unref       (SitCssVariableValue          *self);
void                 sit_css_variable_value_print       (SitCssVariableValue          *self,
                                                         GString                      *string);
char *               sit_css_variable_value_to_string   (SitCssVariableValue          *self);
gboolean             sit_css_variable_value_equal       (const SitCssVariableValue    *value1,
                                                         const SitCssVariableValue    *value2) G_GNUC_PURE;
SitCssVariableValue *sit_css_variable_value_transition  (SitCssVariableValue          *start,
                                                         SitCssVariableValue          *end,
                                                         double                        progress);
void                 sit_css_variable_value_set_section (SitCssVariableValue          *self,
                                                         SitCssSection                *section);
void                 sit_css_variable_value_taint       (SitCssVariableValue          *self);

G_END_DECLS
