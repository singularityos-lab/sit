/*
 * Copyright © 2012 Red Hat Inc.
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
 * Authors: Alexander Larsson <alexl@gnome.org>
 */

#pragma once

#include <glib-object.h>

#include "sitcsstypesprivate.h"
#include "sitcssvariablesetprivate.h"
#include "sitstyleprovider.h"

G_BEGIN_DECLS

#define SIT_TYPE_CSS_VALUE           (sit_css_value_get_type ())

/* A SitCssValue is a refcounted immutable value type */

typedef struct _SitCssValue           SitCssValue;
typedef struct _SitCssValueClass      SitCssValueClass;

/* using define instead of struct here so compilers get the packing right */
#define SIT_CSS_VALUE_BASE \
  const SitCssValueClass *class; \
  int ref_count; \
  guint is_computed: 1; \
  guint contains_variables: 1; \
  guint contains_current_color: 1;

typedef struct {
  SitStyleProvider   *provider;
  SitCssStyle        *style;
  SitCssStyle        *parent_style;
  SitCssVariableSet  *variables;
  SitCssValue       **shorthands;
} SitCssComputeContext;

struct _SitCssValueClass {
  const char *type_name;
  void          (* free)                              (SitCssValue                *value);

  SitCssValue * (* compute)                           (SitCssValue                *value,
                                                       guint                       property_id,
                                                       SitCssComputeContext       *context);
  SitCssValue * (* resolve)                           (SitCssValue                *value,
                                                       SitCssComputeContext       *context,
                                                       SitCssValue                *current);
  gboolean      (* equal)                             (const SitCssValue          *value1,
                                                       const SitCssValue          *value2);
  SitCssValue * (* transition)                        (SitCssValue                *start,
                                                       SitCssValue                *end,
                                                       guint                       property_id,
                                                       double                      progress);
  gboolean      (* is_dynamic)                        (const SitCssValue          *value);
  SitCssValue * (* get_dynamic_value)                 (SitCssValue                *value,
                                                       gint64                      monotonic_time);
  void          (* print)                             (const SitCssValue          *value,
                                                       GString                    *string);
};

GType         sit_css_value_get_type                  (void) G_GNUC_CONST;

SitCssValue * sit_css_value_alloc                     (const SitCssValueClass     *klass,
                                                       gsize                       size);
#define sit_css_value_new(name, klass) ((name *) sit_css_value_alloc ((klass), sizeof (name)))

SitCssValue * (sit_css_value_ref)                     (SitCssValue                *value);
void          (sit_css_value_unref)                   (SitCssValue                *value);

SitCssValue * sit_css_value_compute                   (SitCssValue                *value,
                                                       guint                       property_id,
                                                       SitCssComputeContext       *context) G_GNUC_PURE;
SitCssValue *  sit_css_value_resolve                  (SitCssValue                *value,
                                                       SitCssComputeContext       *context,
                                                       SitCssValue                *current) G_GNUC_PURE;
gboolean      sit_css_value_equal                     (const SitCssValue          *value1,
                                                       const SitCssValue          *value2) G_GNUC_PURE;
gboolean      sit_css_value_equal0                    (const SitCssValue          *value1,
                                                       const SitCssValue          *value2) G_GNUC_PURE;
SitCssValue * sit_css_value_transition                (SitCssValue                *start,
                                                       SitCssValue                *end,
                                                       guint                       property_id,
                                                       double                      progress);
gboolean       sit_css_value_is_dynamic               (const SitCssValue          *value) G_GNUC_PURE;
SitCssValue *  sit_css_value_get_dynamic_value        (SitCssValue                *value,
                                                       gint64                      monotonic_time);

char *         sit_css_value_to_string                (const SitCssValue          *value);
void           sit_css_value_print                    (const SitCssValue          *value,
                                                       GString                    *string);

typedef struct { SIT_CSS_VALUE_BASE } SitCssValueBase;

static inline SitCssValue *
sit_css_value_ref_inline (SitCssValue *value)
{
  SitCssValueBase *value_base = (SitCssValueBase *) value;

  value_base->ref_count += 1;

  return value;
}

static inline void
sit_css_value_unref_inline (SitCssValue *value)
{
  SitCssValueBase *value_base = (SitCssValueBase *) value;

  if (value_base && value_base->ref_count > 1)
    {
      value_base->ref_count -= 1;
      return;
    }

  (sit_css_value_unref) (value);
}

#define sit_css_value_ref(value) sit_css_value_ref_inline (value)
#define sit_css_value_unref(value) sit_css_value_unref_inline (value)

static inline gboolean
sit_css_value_is_computed (const SitCssValue *value)
{
  SitCssValueBase *value_base = (SitCssValueBase *) value;

  return value_base->is_computed;
}

static inline gboolean
sit_css_value_contains_variables (const SitCssValue *value)
{
  SitCssValueBase *value_base = (SitCssValueBase *) value;

  return value_base->contains_variables;
}

static inline gboolean
sit_css_value_contains_current_color (const SitCssValue *value)
{
  SitCssValueBase *value_base = (SitCssValueBase *) value;

  return value_base->contains_current_color;
}

G_END_DECLS

