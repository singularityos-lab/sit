/*
 * Copyright © 2019 Benjamin Otte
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

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_EXPRESSION (sit_expression_get_type ())
#define SIT_TYPE_EXPRESSION_WATCH (sit_expression_watch_get_type())

#define SIT_IS_EXPRESSION(obj)  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_EXPRESSION))
#define SIT_EXPRESSION(obj)     (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_EXPRESSION, SitExpression))

typedef struct _SitExpression SitExpression;
typedef struct _SitExpressionWatch SitExpressionWatch;

/**
 * SitExpressionNotify:
 * @user_data: data passed to sit_expression_watch()
 *
 * Callback called by sit_expression_watch() when the
 * expression value changes.
 */
typedef void            (* SitExpressionNotify)                 (gpointer                        user_data);

SIT_AVAILABLE_IN_ALL
GType                   sit_expression_get_type                 (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitExpression *         sit_expression_ref                      (SitExpression                  *self);
SIT_AVAILABLE_IN_ALL
void                    sit_expression_unref                    (SitExpression                  *self);
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitExpression, sit_expression_unref)

SIT_AVAILABLE_IN_ALL
GType                   sit_expression_get_value_type           (SitExpression                  *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_expression_is_static                (SitExpression                  *self);
SIT_AVAILABLE_IN_ALL
gboolean                sit_expression_evaluate                 (SitExpression                  *self,
                                                                 gpointer                        this_,
                                                                 GValue                         *value);
SIT_AVAILABLE_IN_ALL
SitExpressionWatch *    sit_expression_watch                    (SitExpression                  *self,
                                                                 gpointer                        this_,
                                                                 SitExpressionNotify             notify,
                                                                 gpointer                        user_data,
                                                                 GDestroyNotify                  user_destroy);
SIT_AVAILABLE_IN_ALL
SitExpressionWatch *    sit_expression_bind                     (SitExpression                  *self,
                                                                 gpointer                        target,
                                                                 const char *                    property,
                                                                 gpointer                        this_);

SIT_AVAILABLE_IN_4_2
GType                   sit_expression_watch_get_type           (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitExpressionWatch *    sit_expression_watch_ref                (SitExpressionWatch             *watch);
SIT_AVAILABLE_IN_ALL
void                    sit_expression_watch_unref              (SitExpressionWatch             *watch);
SIT_AVAILABLE_IN_ALL
gboolean                sit_expression_watch_evaluate           (SitExpressionWatch             *watch,
                                                                 GValue                         *value);
SIT_AVAILABLE_IN_ALL
void                    sit_expression_watch_unwatch            (SitExpressionWatch             *watch);

#define SIT_TYPE_PROPERTY_EXPRESSION (sit_property_expression_get_type())
typedef struct _SitPropertyExpression   SitPropertyExpression;

SIT_AVAILABLE_IN_ALL
GType                   sit_property_expression_get_type        (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitExpression *         sit_property_expression_new             (GType                           this_type,
                                                                 SitExpression                  *expression,
                                                                 const char                     *property_name);
SIT_AVAILABLE_IN_ALL
SitExpression *         sit_property_expression_new_for_pspec   (SitExpression                  *expression,
                                                                 GParamSpec                     *pspec);

SIT_AVAILABLE_IN_ALL
SitExpression *         sit_property_expression_get_expression  (SitExpression                  *expression);
SIT_AVAILABLE_IN_ALL
GParamSpec *            sit_property_expression_get_pspec       (SitExpression                  *expression);

#define SIT_TYPE_CONSTANT_EXPRESSION (sit_constant_expression_get_type())
typedef struct _SitConstantExpression   SitConstantExpression;

SIT_AVAILABLE_IN_ALL
GType                   sit_constant_expression_get_type        (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitExpression *         sit_constant_expression_new             (GType                           value_type,
                                                                 ...);
SIT_AVAILABLE_IN_ALL
SitExpression *         sit_constant_expression_new_for_value   (const GValue                   *value);

SIT_AVAILABLE_IN_ALL
const GValue *          sit_constant_expression_get_value       (SitExpression                  *expression);

#define SIT_TYPE_OBJECT_EXPRESSION (sit_object_expression_get_type())
typedef struct _SitObjectExpression     SitObjectExpression;

SIT_AVAILABLE_IN_ALL
GType                   sit_object_expression_get_type          (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitExpression *         sit_object_expression_new               (GObject                        *object);

SIT_AVAILABLE_IN_ALL
GObject *               sit_object_expression_get_object        (SitExpression                  *expression);

#define SIT_TYPE_CLOSURE_EXPRESSION (sit_closure_expression_get_type())
typedef struct _SitClosureExpression    SitClosureExpression;

SIT_AVAILABLE_IN_ALL
GType                   sit_closure_expression_get_type         (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitExpression *         sit_closure_expression_new              (GType                           value_type,
                                                                 GClosure                       *closure,
                                                                 guint                           n_params,
                                                                 SitExpression                 **params);

#define SIT_TYPE_CCLOSURE_EXPRESSION (sit_cclosure_expression_get_type())
typedef struct _SitCClosureExpression   SitCClosureExpression;

SIT_AVAILABLE_IN_ALL
GType                   sit_cclosure_expression_get_type        (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitExpression *         sit_cclosure_expression_new             (GType                           value_type,
                                                                 GClosureMarshal                 marshal,
                                                                 guint                           n_params,
                                                                 SitExpression                 **params,
                                                                 GCallback                       callback_func,
                                                                 gpointer                        user_data,
                                                                 GClosureNotify                  user_destroy);

#define SIT_TYPE_TRY_EXPRESSION (sit_try_expression_get_type())
typedef struct _SitTryExpression   SitTryExpression;

SIT_AVAILABLE_IN_4_22
GType                   sit_try_expression_get_type             (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_4_22
SitExpression *         sit_try_expression_new                  (guint                           n_expressions,
                                                                 SitExpression                 **expressions);

/* GObject integration, so we can use SitBuilder */

/**
 * SIT_VALUE_HOLDS_EXPRESSION:
 * @value: a `GValue`
 *
 * Evaluates to true if @value was initialized with `SIT_TYPE_EXPRESSION`
 */
#define SIT_VALUE_HOLDS_EXPRESSION(value)       (G_VALUE_HOLDS ((value), SIT_TYPE_EXPRESSION))

SIT_AVAILABLE_IN_ALL
void            sit_value_set_expression        (GValue        *value,
                                                 SitExpression *expression);
SIT_AVAILABLE_IN_ALL
void            sit_value_take_expression       (GValue        *value,
                                                 SitExpression *expression);
SIT_AVAILABLE_IN_ALL
SitExpression * sit_value_get_expression        (const GValue  *value);
SIT_AVAILABLE_IN_ALL
SitExpression * sit_value_dup_expression        (const GValue  *value);

#define SIT_TYPE_PARAM_SPEC_EXPRESSION (sit_param_expression_get_type())
#define SIT_PARAM_SPEC_EXPRESSION(obj)          (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PARAM_SPEC_EXPRESSION, SitParamSpecExpression))
#define SIT_IS_PARAM_SPEC_EXPRESSION(obj)       (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PARAM_SPEC_EXPRESSION))

/**
 * SitParamSpecExpression:
 *
 * A `GParamSpec` for properties holding a `SitExpression`.
 */
typedef struct {
  /*< private >*/
  GParamSpec parent_instance;
} SitParamSpecExpression;

SIT_AVAILABLE_IN_ALL
GType           sit_param_expression_get_type   (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
GParamSpec *    sit_param_spec_expression       (const char    *name,
                                                 const char    *nick,
                                                 const char    *blurb,
                                                 GParamFlags    flags);

G_END_DECLS

