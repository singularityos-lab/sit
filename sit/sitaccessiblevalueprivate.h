/* sitaccessiblevalueprivate.h: Accessible value
 *
 * Copyright 2020  GNOME Foundation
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

#include <glib-object.h>

#include "sitaccessible.h"
#include "sitenums.h"

G_BEGIN_DECLS

#define SIT_TYPE_ACCESSIBLE_VALUE (sit_accessible_value_get_type())

#define SIT_ACCESSIBLE_VALUE_ERROR (sit_accessible_value_error_quark())

typedef struct _SitAccessibleValue      SitAccessibleValue;
typedef struct _SitAccessibleValueClass SitAccessibleValueClass;

typedef enum {
  SIT_ACCESSIBLE_VALUE_TYPE_UNDEFINED,
  SIT_ACCESSIBLE_VALUE_TYPE_BOOLEAN,
  SIT_ACCESSIBLE_VALUE_TYPE_TRISTATE,
  SIT_ACCESSIBLE_VALUE_TYPE_TOKEN,
  SIT_ACCESSIBLE_VALUE_TYPE_INTEGER,
  SIT_ACCESSIBLE_VALUE_TYPE_NUMBER,
  SIT_ACCESSIBLE_VALUE_TYPE_STRING,
  SIT_ACCESSIBLE_VALUE_TYPE_REFERENCE,
  SIT_ACCESSIBLE_VALUE_TYPE_REFERENCE_LIST
} SitAccessibleValueType;

struct _SitAccessibleValue
{
  const SitAccessibleValueClass *value_class;

  int ref_count;
};

#define SIT_ACCESSIBLE_VALUE_INIT(klass)        { .value_class = (klass), .ref_count = 1 }

struct _SitAccessibleValueClass
{
  SitAccessibleValueType type;
  const char *type_name;
  gsize instance_size;

  void (* init) (SitAccessibleValue *self);
  void (* finalize) (SitAccessibleValue *self);
  void (* print) (const SitAccessibleValue *self,
                  GString *string);
  gboolean (* equal) (const SitAccessibleValue *value_a,
                      const SitAccessibleValue *value_b);
};

#define SIT_IS_ACCESSIBLE_VALUE_TYPE(v,type) \
  ((v)->value_class->type == (type))

typedef enum {
  SIT_ACCESSIBLE_VALUE_ERROR_READ_ONLY,
  SIT_ACCESSIBLE_VALUE_ERROR_INVALID_VALUE,
  SIT_ACCESSIBLE_VALUE_ERROR_INVALID_RANGE,
  SIT_ACCESSIBLE_VALUE_ERROR_INVALID_TOKEN
} SitAccessibleValueError;

GType                   sit_accessible_value_get_type                   (void) G_GNUC_CONST;
GQuark                  sit_accessible_value_error_quark                (void);

SitAccessibleValue *    sit_accessible_value_alloc                      (const SitAccessibleValueClass *klass);
SitAccessibleValue *    sit_accessible_value_ref                        (SitAccessibleValue            *self);
void                    sit_accessible_value_unref                      (SitAccessibleValue            *self);
void                    sit_accessible_value_print                      (const SitAccessibleValue      *self,
                                                                         GString                       *buffer);
char *                  sit_accessible_value_to_string                  (const SitAccessibleValue      *self);
gboolean                sit_accessible_value_equal                      (const SitAccessibleValue      *value_a,
                                                                         const SitAccessibleValue      *value_b);

SitAccessibleValue *    sit_accessible_value_get_default_for_state      (SitAccessibleState             state);
SitAccessibleValue *    sit_accessible_value_collect_for_state          (SitAccessibleState             state,
                                                                         GError                       **error,
                                                                         va_list                       *args);
SitAccessibleValue *    sit_accessible_value_collect_for_state_value    (SitAccessibleState             state,
                                                                         const GValue                  *value,
                                                                         GError                       **error);
SitAccessibleValue *    sit_accessible_value_parse_for_state            (SitAccessibleState             state,
                                                                         const char                    *str,
                                                                         gsize                          len,
                                                                         GError                       **error);

SitAccessibleValue *    sit_accessible_value_get_default_for_property   (SitAccessibleProperty          property);
SitAccessibleValue *    sit_accessible_value_collect_for_property       (SitAccessibleProperty          property,
                                                                         GError                       **error,
                                                                         va_list                       *args);
SitAccessibleValue *    sit_accessible_value_collect_for_property_value (SitAccessibleProperty          property,
                                                                         const GValue                  *value,
                                                                         GError                       **error);
SitAccessibleValue *    sit_accessible_value_parse_for_property         (SitAccessibleProperty          property,
                                                                         const char                    *str,
                                                                         gsize                          len,
                                                                         GError                       **error);

SitAccessibleValue *    sit_accessible_value_get_default_for_relation   (SitAccessibleRelation          relation);
SitAccessibleValue *    sit_accessible_value_collect_for_relation       (SitAccessibleRelation          relation,
                                                                         GError                       **error,
                                                                         va_list                       *args);
SitAccessibleValue *    sit_accessible_value_collect_for_relation_value (SitAccessibleRelation          relation,
                                                                         const GValue                  *value,
                                                                         GError                       **error);
SitAccessibleValue *    sit_accessible_value_parse_for_relation         (SitAccessibleRelation          relation,
                                                                         const char                    *str,
                                                                         gsize                          len,
                                                                         GError                       **error);

/* Basic values */
SitAccessibleValue *            sit_undefined_accessible_value_new      (void);
int                             sit_undefined_accessible_value_get      (const SitAccessibleValue *value);

SitAccessibleValue *            sit_boolean_accessible_value_new        (gboolean                  value);
gboolean                        sit_boolean_accessible_value_get        (const SitAccessibleValue *value);

SitAccessibleValue *            sit_tristate_accessible_value_new       (SitAccessibleTristate     value);
SitAccessibleTristate           sit_tristate_accessible_value_get       (const SitAccessibleValue *value);

SitAccessibleValue *            sit_int_accessible_value_new            (int                       value);
int                             sit_int_accessible_value_get            (const SitAccessibleValue *value);

SitAccessibleValue *            sit_number_accessible_value_new         (double                    value);
double                          sit_number_accessible_value_get         (const SitAccessibleValue *value);

SitAccessibleValue *            sit_string_accessible_value_new         (const char               *value);
const char *                    sit_string_accessible_value_get         (const SitAccessibleValue *value);

SitAccessibleValue *            sit_reference_accessible_value_new      (SitAccessible            *value);
SitAccessible *                 sit_reference_accessible_value_get      (const SitAccessibleValue *value);

SitAccessibleValue *            sit_reference_list_accessible_value_new (GList                    *value);
GList *                         sit_reference_list_accessible_value_get (const SitAccessibleValue *value);
void                            sit_reference_list_accessible_value_append (SitAccessibleValue *value,
                                                                            SitAccessible      *reference);
void                            sit_reference_list_accessible_value_remove (SitAccessibleValue *value,
                                                                            SitAccessible      *reference);

/* Token values */
SitAccessibleValue *            sit_invalid_accessible_value_new        (SitAccessibleInvalidState value);
SitAccessibleInvalidState       sit_invalid_accessible_value_get        (const SitAccessibleValue *value);
SitAccessibleValue *            sit_invalid_accessible_value_parse      (const char               *str,
                                                                         gsize                     len,
                                                                         GError                  **error);
void                            sit_invalid_accessible_value_init_value (GValue                   *value);

SitAccessibleValue *            sit_autocomplete_accessible_value_new   (SitAccessibleAutocomplete value);
SitAccessibleAutocomplete       sit_autocomplete_accessible_value_get   (const SitAccessibleValue *value);
SitAccessibleValue *            sit_autocomplete_accessible_value_parse (const char               *str,
                                                                         gsize                     len,
                                                                         GError                  **error);
void                            sit_autocomplete_accessible_value_init_value (GValue              *value);

SitAccessibleValue *            sit_orientation_accessible_value_new    (SitOrientation            value);
SitOrientation                  sit_orientation_accessible_value_get    (const SitAccessibleValue *value);
SitAccessibleValue *            sit_orientation_accessible_value_parse  (const char               *str,
                                                                         gsize                     len,
                                                                         GError                  **error);
void                            sit_orientation_accessible_value_init_value (GValue               *value);

SitAccessibleValue *            sit_sort_accessible_value_new           (SitAccessibleSort         value);
SitAccessibleSort               sit_sort_accessible_value_get           (const SitAccessibleValue *value);
SitAccessibleValue *            sit_sort_accessible_value_parse         (const char               *str,
                                                                         gsize                     len,
                                                                         GError                  **error);
void                            sit_sort_accessible_value_init_value    (GValue                   *value);

G_END_DECLS
