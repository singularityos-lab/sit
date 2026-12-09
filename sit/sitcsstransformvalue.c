/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitcsstransformvalueprivate.h"

#include <math.h>
#include <string.h>

#include "sitcssnumbervalueprivate.h"
#include "sittransform.h"

typedef union _SitCssTransform SitCssTransform;

typedef enum {
  SIT_CSS_TRANSFORM_NONE,
  SIT_CSS_TRANSFORM_MATRIX,
  SIT_CSS_TRANSFORM_TRANSLATE,
  SIT_CSS_TRANSFORM_ROTATE,
  SIT_CSS_TRANSFORM_SCALE,
  SIT_CSS_TRANSFORM_SKEW,
  SIT_CSS_TRANSFORM_SKEW_X,
  SIT_CSS_TRANSFORM_SKEW_Y,
  SIT_CSS_TRANSFORM_PERSPECTIVE
} SitCssTransformType;

union _SitCssTransform {
  SitCssTransformType type;
  struct {
    SitCssTransformType type;
    graphene_matrix_t   matrix;
  }                   matrix;
  struct {
    SitCssTransformType type;
    SitCssValue        *x;
    SitCssValue        *y;
    SitCssValue        *z;
  }                   translate, scale;
  struct {
    SitCssTransformType type;
    SitCssValue        *x;
    SitCssValue        *y;
  }                   skew;
  struct {
    SitCssTransformType type;
    SitCssValue        *x;
    SitCssValue        *y;
    SitCssValue        *z;
    SitCssValue        *angle;
  }                   rotate;
  struct {
    SitCssTransformType type;
    SitCssValue        *skew;
  }                   skew_x, skew_y;
  struct {
    SitCssTransformType type;
    SitCssValue        *depth;
  }                   perspective;
};

struct _SitCssValue {
  SIT_CSS_VALUE_BASE
  guint             n_transforms;
  SitCssTransform   transforms[1];
};

static SitCssValue *    sit_css_transform_value_alloc           (guint                  n_values);
static gboolean         sit_css_transform_value_is_none         (const SitCssValue     *value);

static void
sit_css_transform_clear (SitCssTransform *transform)
{
  switch (transform->type)
    {
    case SIT_CSS_TRANSFORM_MATRIX:
      break;
    case SIT_CSS_TRANSFORM_TRANSLATE:
      sit_css_value_unref (transform->translate.x);
      sit_css_value_unref (transform->translate.y);
      sit_css_value_unref (transform->translate.z);
      break;
    case SIT_CSS_TRANSFORM_ROTATE:
      sit_css_value_unref (transform->rotate.x);
      sit_css_value_unref (transform->rotate.y);
      sit_css_value_unref (transform->rotate.z);
      sit_css_value_unref (transform->rotate.angle);
      break;
    case SIT_CSS_TRANSFORM_SCALE:
      sit_css_value_unref (transform->scale.x);
      sit_css_value_unref (transform->scale.y);
      sit_css_value_unref (transform->scale.z);
      break;
    case SIT_CSS_TRANSFORM_SKEW:
      sit_css_value_unref (transform->skew.x);
      sit_css_value_unref (transform->skew.y);
      break;
    case SIT_CSS_TRANSFORM_SKEW_X:
      sit_css_value_unref (transform->skew_x.skew);
      break;
    case SIT_CSS_TRANSFORM_SKEW_Y:
      sit_css_value_unref (transform->skew_y.skew);
      break;
    case SIT_CSS_TRANSFORM_PERSPECTIVE:
      sit_css_value_unref (transform->perspective.depth);
      break;
    case SIT_CSS_TRANSFORM_NONE:
    default:
      g_assert_not_reached ();
      break;
    }
}

static gboolean
sit_css_transform_init_identity (SitCssTransform     *transform,
                                 SitCssTransformType  type)
{
  switch (type)
    {
    case SIT_CSS_TRANSFORM_MATRIX:
      graphene_matrix_init_identity (&transform->matrix.matrix);
      break;
    case SIT_CSS_TRANSFORM_TRANSLATE:
      transform->translate.x = sit_css_number_value_new (0, SIT_CSS_PX);
      transform->translate.y = sit_css_number_value_new (0, SIT_CSS_PX);
      transform->translate.z = sit_css_number_value_new (0, SIT_CSS_PX);
      break;
    case SIT_CSS_TRANSFORM_ROTATE:
      transform->rotate.x = sit_css_number_value_new (0, SIT_CSS_NUMBER);
      transform->rotate.y = sit_css_number_value_new (0, SIT_CSS_NUMBER);
      transform->rotate.z = sit_css_number_value_new (1, SIT_CSS_NUMBER);
      transform->rotate.angle = sit_css_number_value_new (0, SIT_CSS_DEG);
      break;
    case SIT_CSS_TRANSFORM_SCALE:
      transform->scale.x = sit_css_number_value_new (1, SIT_CSS_NUMBER);
      transform->scale.y = sit_css_number_value_new (1, SIT_CSS_NUMBER);
      transform->scale.z = sit_css_number_value_new (1, SIT_CSS_NUMBER);
      break;
    case SIT_CSS_TRANSFORM_SKEW:
      transform->skew.x = sit_css_number_value_new (0, SIT_CSS_DEG);
      transform->skew.y = sit_css_number_value_new (0, SIT_CSS_DEG);
      break;
    case SIT_CSS_TRANSFORM_SKEW_X:
      transform->skew_x.skew = sit_css_number_value_new (0, SIT_CSS_DEG);
      break;
    case SIT_CSS_TRANSFORM_SKEW_Y:
      transform->skew_y.skew = sit_css_number_value_new (0, SIT_CSS_DEG);
      break;
    case SIT_CSS_TRANSFORM_PERSPECTIVE:
      return FALSE;

    case SIT_CSS_TRANSFORM_NONE:
    default:
      g_assert_not_reached ();
      return FALSE;
    }

  transform->type = type;

  return TRUE;
}

static SitTransform *
sit_css_transform_apply (const SitCssTransform   *transform,
                         SitTransform            *next)
{
  graphene_matrix_t skew;

  switch (transform->type)
    {
    case SIT_CSS_TRANSFORM_MATRIX:
      return sit_transform_matrix (next, &transform->matrix.matrix);

    case SIT_CSS_TRANSFORM_TRANSLATE:
      return sit_transform_translate_3d (next,
                                         &GRAPHENE_POINT3D_INIT (
                                             sit_css_number_value_get (transform->translate.x, 100),
                                             sit_css_number_value_get (transform->translate.y, 100),
                                             sit_css_number_value_get (transform->translate.z, 100)
                                         ));

    case SIT_CSS_TRANSFORM_ROTATE:
      {
        graphene_vec3_t axis;

        graphene_vec3_init (&axis,
                            sit_css_number_value_get (transform->rotate.x, 1),
                            sit_css_number_value_get (transform->rotate.y, 1),
                            sit_css_number_value_get (transform->rotate.z, 1));
        return sit_transform_rotate_3d (next,
                                        sit_css_number_value_get (transform->rotate.angle, 100),
                                        &axis);
      }

    case SIT_CSS_TRANSFORM_SCALE:
      return sit_transform_scale_3d (next,
                                     sit_css_number_value_get (transform->scale.x, 1),
                                     sit_css_number_value_get (transform->scale.y, 1),
                                     sit_css_number_value_get (transform->scale.z, 1));

    case SIT_CSS_TRANSFORM_SKEW:
      graphene_matrix_init_skew (&skew,
                                 sit_css_number_value_get (transform->skew.x, 100) / 180.0f * G_PI,
                                 sit_css_number_value_get (transform->skew.y, 100) / 180.0f * G_PI);
      return sit_transform_matrix (next, &skew);

    case SIT_CSS_TRANSFORM_SKEW_X:
      graphene_matrix_init_skew (&skew,
                                 sit_css_number_value_get (transform->skew_x.skew, 100) / 180.0f * G_PI,
                                 0);
      return sit_transform_matrix (next, &skew);

    case SIT_CSS_TRANSFORM_SKEW_Y:
      graphene_matrix_init_skew (&skew,
                                 0,
                                 sit_css_number_value_get (transform->skew_y.skew, 100) / 180.0f * G_PI);
      return sit_transform_matrix (next, &skew);

    case SIT_CSS_TRANSFORM_PERSPECTIVE:
      return sit_transform_perspective (next,
                                        sit_css_number_value_get (transform->perspective.depth, 100));

    case SIT_CSS_TRANSFORM_NONE:
    default:
      g_assert_not_reached ();
      break;
    }

  return NULL;
}

/* NB: The returned matrix may be invalid */
static SitTransform *
sit_css_transform_value_compute_transform (const SitCssValue *value)
{
  SitTransform *transform;
  guint i;

  transform = NULL;

  for (i = 0; i < value->n_transforms; i++)
    {
      transform = sit_css_transform_apply (&value->transforms[i], transform);
    }

  return transform;
}

static void
sit_css_value_transform_free (SitCssValue *value)
{
  guint i;

  for (i = 0; i < value->n_transforms; i++)
    sit_css_transform_clear (&value->transforms[i]);

  g_free (value);
}

/* returns TRUE if dest == src */
static gboolean
sit_css_transform_compute (SitCssTransform      *dest,
                           SitCssTransform      *src,
                           guint                 property_id,
                           SitCssComputeContext *context)
{
  dest->type = src->type;

  switch (src->type)
    {
    case SIT_CSS_TRANSFORM_MATRIX:
      memcpy (dest, src, sizeof (SitCssTransform));
      return TRUE;
    case SIT_CSS_TRANSFORM_TRANSLATE:
      dest->translate.x = sit_css_value_compute (src->translate.x, property_id, context);
      dest->translate.y = sit_css_value_compute (src->translate.y, property_id, context);
      dest->translate.z = sit_css_value_compute (src->translate.z, property_id, context);
      return dest->translate.x == src->translate.x
          && dest->translate.y == src->translate.y
          && dest->translate.z == src->translate.z;
    case SIT_CSS_TRANSFORM_ROTATE:
      dest->rotate.x = sit_css_value_compute (src->rotate.x, property_id, context);
      dest->rotate.y = sit_css_value_compute (src->rotate.y, property_id, context);
      dest->rotate.z = sit_css_value_compute (src->rotate.z, property_id, context);
      dest->rotate.angle = sit_css_value_compute (src->rotate.angle, property_id, context);
      return dest->rotate.x == src->rotate.x
          && dest->rotate.y == src->rotate.y
          && dest->rotate.z == src->rotate.z
          && dest->rotate.angle == src->rotate.angle;
    case SIT_CSS_TRANSFORM_SCALE:
      dest->scale.x = sit_css_value_compute (src->scale.x, property_id, context);
      dest->scale.y = sit_css_value_compute (src->scale.y, property_id, context);
      dest->scale.z = sit_css_value_compute (src->scale.z, property_id, context);
      return dest->scale.x == src->scale.x
          && dest->scale.y == src->scale.y
          && dest->scale.z == src->scale.z;
    case SIT_CSS_TRANSFORM_SKEW:
      dest->skew.x = sit_css_value_compute (src->skew.x, property_id, context);
      dest->skew.y = sit_css_value_compute (src->skew.y, property_id, context);
      return dest->skew.x == src->skew.x
          && dest->skew.y == src->skew.y;
    case SIT_CSS_TRANSFORM_SKEW_X:
      dest->skew_x.skew = sit_css_value_compute (src->skew_x.skew, property_id, context);
      return dest->skew_x.skew == src->skew_x.skew;
    case SIT_CSS_TRANSFORM_SKEW_Y:
      dest->skew_y.skew = sit_css_value_compute (src->skew_y.skew, property_id, context);
      return dest->skew_y.skew == src->skew_y.skew;
    case SIT_CSS_TRANSFORM_PERSPECTIVE:
      dest->perspective.depth = sit_css_value_compute (src->perspective.depth, property_id, context);
      return dest->perspective.depth == src->perspective.depth;
    case SIT_CSS_TRANSFORM_NONE:
    default:
      g_assert_not_reached ();
      return FALSE;
    }
}

static SitCssValue *
sit_css_value_transform_compute (SitCssValue          *value,
                                 guint                 property_id,
                                 SitCssComputeContext *context)
{
  SitCssValue *result;
  gboolean changes;
  guint i;

  /* Special case the 99% case of "none" */
  if (sit_css_transform_value_is_none (value))
    return sit_css_value_ref (value);

  changes = FALSE;
  result = sit_css_transform_value_alloc (value->n_transforms);

  for (i = 0; i < value->n_transforms; i++)
    {
      changes |= !sit_css_transform_compute (&result->transforms[i],
                                             &value->transforms[i],
                                             property_id,
                                             context);
    }

  if (!changes)
    {
      sit_css_value_unref (result);
      result = sit_css_value_ref (value);
    }

  return result;
}

static gboolean
sit_css_transform_equal (const SitCssTransform *transform1,
                         const SitCssTransform *transform2)
{
  if (transform1->type != transform2->type)
    return FALSE;

  switch (transform1->type)
    {
    case SIT_CSS_TRANSFORM_MATRIX:
      {
        guint i, j;

        for (i = 0; i < 4; i++)
          for (j = 0; j < 4; j++)
            {
              if (graphene_matrix_get_value (&transform1->matrix.matrix, i, j)
                  != graphene_matrix_get_value (&transform2->matrix.matrix, i, j))
                return FALSE;
            }
        return TRUE;
      }
    case SIT_CSS_TRANSFORM_TRANSLATE:
      return sit_css_value_equal (transform1->translate.x, transform2->translate.x)
          && sit_css_value_equal (transform1->translate.y, transform2->translate.y)
          && sit_css_value_equal (transform1->translate.z, transform2->translate.z);
    case SIT_CSS_TRANSFORM_ROTATE:
      return sit_css_value_equal (transform1->rotate.x, transform2->rotate.x)
          && sit_css_value_equal (transform1->rotate.y, transform2->rotate.y)
          && sit_css_value_equal (transform1->rotate.z, transform2->rotate.z)
          && sit_css_value_equal (transform1->rotate.angle, transform2->rotate.angle);
    case SIT_CSS_TRANSFORM_SCALE:
      return sit_css_value_equal (transform1->scale.x, transform2->scale.x)
          && sit_css_value_equal (transform1->scale.y, transform2->scale.y)
          && sit_css_value_equal (transform1->scale.z, transform2->scale.z);
    case SIT_CSS_TRANSFORM_SKEW:
      return sit_css_value_equal (transform1->skew.x, transform2->skew.x)
          && sit_css_value_equal (transform1->skew.y, transform2->skew.y);
    case SIT_CSS_TRANSFORM_SKEW_X:
      return sit_css_value_equal (transform1->skew_x.skew, transform2->skew_x.skew);
    case SIT_CSS_TRANSFORM_SKEW_Y:
      return sit_css_value_equal (transform1->skew_y.skew, transform2->skew_y.skew);
    case SIT_CSS_TRANSFORM_PERSPECTIVE:
      return sit_css_value_equal (transform1->perspective.depth, transform2->perspective.depth);
    case SIT_CSS_TRANSFORM_NONE:
    default:
      g_assert_not_reached ();
      return FALSE;
    }
}

static gboolean
sit_css_value_transform_equal (const SitCssValue *value1,
                               const SitCssValue *value2)
{
  const SitCssValue *larger;
  guint i, n;

  n = MIN (value1->n_transforms, value2->n_transforms);
  for (i = 0; i < n; i++)
    {
      if (!sit_css_transform_equal (&value1->transforms[i], &value2->transforms[i]))
        return FALSE;
    }

  larger = value1->n_transforms > value2->n_transforms ? value1 : value2;

  for (; i < larger->n_transforms; i++)
    {
      SitCssTransform transform;

      if (!sit_css_transform_init_identity (&transform, larger->transforms[i].type))
        return FALSE;

      if (!sit_css_transform_equal (&larger->transforms[i], &transform))
        {
          sit_css_transform_clear (&transform);
          return FALSE;
        }

      sit_css_transform_clear (&transform);
    }

  return TRUE;
}

static void
sit_css_transform_transition_default (SitCssTransform       *result,
                                      const SitCssTransform *start,
                                      const SitCssTransform *end,
                                      guint                  property_id,
                                      double                 progress)
{
  graphene_matrix_t start_mat, end_mat;
  SitTransform *trans;

  result->type = SIT_CSS_TRANSFORM_MATRIX;

  if (start)
    trans = sit_css_transform_apply (start, NULL);
  else
    trans = NULL;
  sit_transform_to_matrix (trans, &start_mat);
  sit_transform_unref (trans);

  if (end)
    trans = sit_css_transform_apply (end, NULL);
  else
    trans = NULL;
  sit_transform_to_matrix (trans, &end_mat);
  sit_transform_unref (trans);

  graphene_matrix_interpolate (&start_mat,
                               &end_mat,
                               progress,
                               &result->matrix.matrix);
}

static void
sit_css_transform_transition (SitCssTransform       *result,
                              const SitCssTransform *start,
                              const SitCssTransform *end,
                              guint                  property_id,
                              double                 progress)
{
  result->type = start->type;

  switch (start->type)
    {
    case SIT_CSS_TRANSFORM_MATRIX:
      graphene_matrix_interpolate (&start->matrix.matrix,
                                   &end->matrix.matrix,
                                   progress,
                                   &result->matrix.matrix);
      break;
    case SIT_CSS_TRANSFORM_TRANSLATE:
      result->translate.x = sit_css_value_transition (start->translate.x, end->translate.x, property_id, progress);
      result->translate.y = sit_css_value_transition (start->translate.y, end->translate.y, property_id, progress);
      result->translate.z = sit_css_value_transition (start->translate.z, end->translate.z, property_id, progress);
      break;
    case SIT_CSS_TRANSFORM_ROTATE:
      result->rotate.x = sit_css_value_transition (start->rotate.x, end->rotate.x, property_id, progress);
      result->rotate.y = sit_css_value_transition (start->rotate.y, end->rotate.y, property_id, progress);
      result->rotate.z = sit_css_value_transition (start->rotate.z, end->rotate.z, property_id, progress);
      result->rotate.angle = sit_css_value_transition (start->rotate.angle, end->rotate.angle, property_id, progress);
      break;
    case SIT_CSS_TRANSFORM_SCALE:
      result->scale.x = sit_css_value_transition (start->scale.x, end->scale.x, property_id, progress);
      result->scale.y = sit_css_value_transition (start->scale.y, end->scale.y, property_id, progress);
      result->scale.z = sit_css_value_transition (start->scale.z, end->scale.z, property_id, progress);
      break;
    case SIT_CSS_TRANSFORM_SKEW:
      result->skew.x = sit_css_value_transition (start->skew.x, end->skew.x, property_id, progress);
      result->skew.y = sit_css_value_transition (start->skew.y, end->skew.y, property_id, progress);
      break;
    case SIT_CSS_TRANSFORM_SKEW_X:
      result->skew_x.skew = sit_css_value_transition (start->skew_x.skew, end->skew_x.skew, property_id, progress);
      break;
    case SIT_CSS_TRANSFORM_SKEW_Y:
      result->skew_y.skew = sit_css_value_transition (start->skew_y.skew, end->skew_y.skew, property_id, progress);
      break;
    case SIT_CSS_TRANSFORM_PERSPECTIVE:
      sit_css_transform_transition_default (result, start, end, property_id, progress);
      break;
    case SIT_CSS_TRANSFORM_NONE:
    default:
      g_assert_not_reached ();
      break;
    }
}

static SitCssValue *
sit_css_value_transform_transition (SitCssValue *start,
                                    SitCssValue *end,
                                    guint        property_id,
                                    double       progress)
{
  SitCssValue *result;
  guint i, n;

  if (sit_css_transform_value_is_none (start))
    {
      if (sit_css_transform_value_is_none (end))
        return sit_css_value_ref (start);

      n = 0;
    }
  else if (sit_css_transform_value_is_none (end))
    {
      n = 0;
    }
  else
    {
      n = MIN (start->n_transforms, end->n_transforms);
    }

  /* Check transforms are compatible. If not, transition between
   * their result matrices.
   */
  for (i = 0; i < n; i++)
    {
      if (start->transforms[i].type != end->transforms[i].type)
        {
          SitTransform *transform;
          graphene_matrix_t start_matrix, end_matrix;

          transform = sit_css_transform_value_compute_transform (start);
          sit_transform_to_matrix (transform, &start_matrix);
          sit_transform_unref (transform);

          transform = sit_css_transform_value_compute_transform (end);
          sit_transform_to_matrix (transform, &end_matrix);
          sit_transform_unref (transform);

          result = sit_css_transform_value_alloc (1);
          result->transforms[0].type = SIT_CSS_TRANSFORM_MATRIX;
          graphene_matrix_interpolate (&start_matrix, &end_matrix, progress, &result->transforms[0].matrix.matrix);

          return result;
        }
    }

  result = sit_css_transform_value_alloc (MAX (start->n_transforms, end->n_transforms));

  for (i = 0; i < n; i++)
    {
      sit_css_transform_transition (&result->transforms[i],
                                    &start->transforms[i],
                                    &end->transforms[i],
                                    property_id,
                                    progress);
    }

  for (; i < start->n_transforms; i++)
    {
      SitCssTransform transform;

      if (sit_css_transform_init_identity (&transform, start->transforms[i].type))
        {
          sit_css_transform_transition (&result->transforms[i],
                                        &start->transforms[i],
                                        &transform,
                                        property_id,
                                        progress);
          sit_css_transform_clear (&transform);
        }
      else
        {
          sit_css_transform_transition_default (&result->transforms[i],
                                                &start->transforms[i],
                                                NULL,
                                                property_id,
                                                progress);
        }
    }
  for (; i < end->n_transforms; i++)
    {
      SitCssTransform transform;

      if (sit_css_transform_init_identity (&transform, end->transforms[i].type))
        {
          sit_css_transform_transition (&result->transforms[i],
                                        &transform,
                                        &end->transforms[i],
                                        property_id,
                                        progress);
          sit_css_transform_clear (&transform);
        }
      else
        {
          sit_css_transform_transition_default (&result->transforms[i],
                                                NULL,
                                                &end->transforms[i],
                                                property_id,
                                                progress);
        }
    }

  g_assert (i == MAX (start->n_transforms, end->n_transforms));

  return result;
}

static void
sit_css_transform_print (const SitCssTransform *transform,
                         GString               *string)
{
  char buf[G_ASCII_DTOSTR_BUF_SIZE];

  switch (transform->type)
    {
    case SIT_CSS_TRANSFORM_MATRIX:
      if (graphene_matrix_is_2d (&transform->matrix.matrix))
        {
          g_string_append (string, "matrix(");
          g_ascii_dtostr (buf, sizeof (buf), graphene_matrix_get_value (&transform->matrix.matrix, 0, 0));
          g_string_append (string, buf);
          g_string_append (string, ", ");
          g_ascii_dtostr (buf, sizeof (buf), graphene_matrix_get_value (&transform->matrix.matrix, 0, 1));
          g_string_append (string, buf);
          g_string_append (string, ", ");
          g_ascii_dtostr (buf, sizeof (buf), graphene_matrix_get_value (&transform->matrix.matrix, 0, 2));
          g_string_append (string, buf);
          g_string_append (string, ", ");
          g_ascii_dtostr (buf, sizeof (buf), graphene_matrix_get_value (&transform->matrix.matrix, 1, 0));
          g_string_append (string, buf);
          g_string_append (string, ", ");
          g_ascii_dtostr (buf, sizeof (buf), graphene_matrix_get_value (&transform->matrix.matrix, 1, 1));
          g_string_append (string, buf);
          g_string_append (string, ", ");
          g_ascii_dtostr (buf, sizeof (buf), graphene_matrix_get_value (&transform->matrix.matrix, 1, 2));
          g_string_append (string, buf);
          g_string_append (string, ")");
        }
      else
        {
          guint i;

          g_string_append (string, "matrix3d(");
          for (i = 0; i < 16; i++)
            {
              g_ascii_dtostr (buf, sizeof (buf), graphene_matrix_get_value (&transform->matrix.matrix, i / 4, i % 4));
              g_string_append (string, buf);
              if (i < 15)
                g_string_append (string, ", ");
            }
          g_string_append (string, ")");
        }
      break;
    case SIT_CSS_TRANSFORM_TRANSLATE:
      g_string_append (string, "translate3d(");
      sit_css_value_print (transform->translate.x, string);
      g_string_append (string, ", ");
      sit_css_value_print (transform->translate.y, string);
      g_string_append (string, ", ");
      sit_css_value_print (transform->translate.z, string);
      g_string_append (string, ")");
      break;
    case SIT_CSS_TRANSFORM_ROTATE:
      g_string_append (string, "rotate3d(");
      sit_css_value_print (transform->rotate.x, string);
      g_string_append (string, ", ");
      sit_css_value_print (transform->rotate.y, string);
      g_string_append (string, ", ");
      sit_css_value_print (transform->rotate.z, string);
      g_string_append (string, ", ");
      sit_css_value_print (transform->rotate.angle, string);
      g_string_append (string, ")");
      break;
    case SIT_CSS_TRANSFORM_SCALE:
      if (sit_css_number_value_get (transform->scale.z, 100) == 1)
        {
          g_string_append (string, "scale(");
          sit_css_value_print (transform->scale.x, string);
          if (!sit_css_value_equal (transform->scale.x, transform->scale.y))
            {
              g_string_append (string, ", ");
              sit_css_value_print (transform->scale.y, string);
            }
          g_string_append (string, ")");
        }
      else
        {
          g_string_append (string, "scale3d(");
          sit_css_value_print (transform->scale.x, string);
          g_string_append (string, ", ");
          sit_css_value_print (transform->scale.y, string);
          g_string_append (string, ", ");
          sit_css_value_print (transform->scale.z, string);
          g_string_append (string, ")");
        }
      break;
    case SIT_CSS_TRANSFORM_SKEW:
      g_string_append (string, "skew(");
      sit_css_value_print (transform->skew.x, string);
      g_string_append (string, ", ");
      sit_css_value_print (transform->skew.y, string);
      g_string_append (string, ")");
      break;
    case SIT_CSS_TRANSFORM_SKEW_X:
      g_string_append (string, "skewX(");
      sit_css_value_print (transform->skew_x.skew, string);
      g_string_append (string, ")");
      break;
    case SIT_CSS_TRANSFORM_SKEW_Y:
      g_string_append (string, "skewY(");
      sit_css_value_print (transform->skew_y.skew, string);
      g_string_append (string, ")");
      break;
    case SIT_CSS_TRANSFORM_PERSPECTIVE:
      g_string_append (string, "perspective(");
      sit_css_value_print (transform->perspective.depth, string);
      g_string_append (string, ")");
      break;
    case SIT_CSS_TRANSFORM_NONE:
    default:
      g_assert_not_reached ();
      break;
    }
}

static void
sit_css_value_transform_print (const SitCssValue *value,
                               GString           *string)
{
  guint i;

  if (sit_css_transform_value_is_none (value))
    {
      g_string_append (string, "none");
      return;
    }

  for (i = 0; i < value->n_transforms; i++)
    {
      if (i > 0)
        g_string_append_c (string, ' ');

      sit_css_transform_print (&value->transforms[i], string);
    }
}

static const SitCssValueClass SIT_CSS_VALUE_TRANSFORM = {
  "SitCssTransformValue",
  sit_css_value_transform_free,
  sit_css_value_transform_compute,
  NULL,
  sit_css_value_transform_equal,
  sit_css_value_transform_transition,
  NULL,
  NULL,
  sit_css_value_transform_print
};

static SitCssValue transform_none_singleton = { &SIT_CSS_VALUE_TRANSFORM, 1, 1, 0, 0, 0, {  { SIT_CSS_TRANSFORM_NONE } } };

static SitCssValue *
sit_css_transform_value_alloc (guint n_transforms)
{
  SitCssValue *result;
           
  g_return_val_if_fail (n_transforms > 0, NULL);
         
  result = sit_css_value_alloc (&SIT_CSS_VALUE_TRANSFORM, sizeof (SitCssValue) + sizeof (SitCssTransform) * (n_transforms - 1));
  result->n_transforms = n_transforms;
            
  return result;
}

SitCssValue *
_sit_css_transform_value_new_none (void)
{
  return sit_css_value_ref (&transform_none_singleton);
}

static gboolean
sit_css_transform_value_is_none (const SitCssValue *value)
{
  return value->n_transforms == 0;
}

static guint
sit_css_transform_parse_float (SitCssParser *parser,
                               guint         n,
                               gpointer      data)
{
  float *f = data;
  double d;

  if (!sit_css_parser_consume_number (parser, &d))
    return 0;

  f[n] = d;
  return 1;
}

static guint
sit_css_transform_parse_length (SitCssParser *parser,
                                guint         n,
                                gpointer      data)
{
  SitCssValue **values = data;

  values[n] = sit_css_number_value_parse (parser, SIT_CSS_PARSE_LENGTH);
  if (values[n] == NULL)
    return 0;

  return 1;
}

static guint
sit_css_transform_parse_angle (SitCssParser *parser,
                               guint         n,
                               gpointer      data)
{
  SitCssValue **values = data;

  values[n] = sit_css_number_value_parse (parser, SIT_CSS_PARSE_ANGLE);
  if (values[n] == NULL)
    return 0;

  return 1;
}

static guint
sit_css_transform_parse_number (SitCssParser *parser,
                                guint         n,
                                gpointer      data)
{
  SitCssValue **values = data;

  values[n] = sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER);
  if (values[n] == NULL)
    return 0;

  return 1;
}

static guint
sit_css_transform_parse_rotate3d (SitCssParser *parser,
                                  guint         n,
                                  gpointer      data)
{
  SitCssTransform *transform = data;

  switch (n)
  {
    case 0:
      transform->rotate.x = sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER);
      if (transform->rotate.x == NULL)
        return 0;
      break;

    case 1:
      transform->rotate.y = sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER);
      if (transform->rotate.y == NULL)
        return 0;
      break;

    case 2:
      transform->rotate.z = sit_css_number_value_parse (parser, SIT_CSS_PARSE_NUMBER);
      if (transform->rotate.z == NULL)
        return 0;
      break;

    case 3:
      transform->rotate.angle = sit_css_number_value_parse (parser, SIT_CSS_PARSE_ANGLE);
      if (transform->rotate.angle == NULL)
        return 0;
      break;

    default:
      g_assert_not_reached();
      return 0;
  }

  return 1;
}

SitCssValue *
_sit_css_transform_value_parse (SitCssParser *parser)
{
  SitCssValue *value;
  GArray *array;
  guint i;
  gboolean computed = TRUE;

  if (sit_css_parser_try_ident (parser, "none"))
    return _sit_css_transform_value_new_none ();

  array = g_array_new (FALSE, FALSE, sizeof (SitCssTransform));

  while (TRUE)
    {
      SitCssTransform transform;

      memset (&transform, 0, sizeof (SitCssTransform));

      if (sit_css_parser_has_function (parser, "matrix"))
        {
          float f[6];

          if (!sit_css_parser_consume_function (parser, 6, 6, sit_css_transform_parse_float, f))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_MATRIX;
          graphene_matrix_init_from_2d (&transform.matrix.matrix, f[0], f[1], f[2], f[3], f[4], f[5]);
        }
      else if (sit_css_parser_has_function (parser, "matrix3d"))
        {
          float f[16];

          if (!sit_css_parser_consume_function (parser, 16, 16, sit_css_transform_parse_float, f))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_MATRIX;
          graphene_matrix_init_from_float (&transform.matrix.matrix, f);
        }
      else if (sit_css_parser_has_function (parser, "perspective"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_length, &transform.perspective.depth))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_PERSPECTIVE;
          computed = computed && sit_css_value_is_computed (transform.perspective.depth);
        }
      else if (sit_css_parser_has_function (parser, "rotate") ||
               sit_css_parser_has_function (parser, "rotateZ"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_angle, &transform.rotate.angle))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_ROTATE;
          transform.rotate.x = sit_css_number_value_new (0, SIT_CSS_NUMBER);
          transform.rotate.y = sit_css_number_value_new (0, SIT_CSS_NUMBER);
          transform.rotate.z = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          computed = computed && sit_css_value_is_computed (transform.rotate.angle);
        }
      else if (sit_css_parser_has_function (parser, "rotate3d"))
        {
          if (!sit_css_parser_consume_function (parser, 4, 4, sit_css_transform_parse_rotate3d, &transform))
            {
              g_clear_pointer (&transform.rotate.x, sit_css_value_unref);
              g_clear_pointer (&transform.rotate.y, sit_css_value_unref);
              g_clear_pointer (&transform.rotate.z, sit_css_value_unref);
              g_clear_pointer (&transform.rotate.angle, sit_css_value_unref);
              goto fail;
            }

          transform.type = SIT_CSS_TRANSFORM_ROTATE;
          computed = computed && sit_css_value_is_computed (transform.rotate.angle) &&
                                 sit_css_value_is_computed (transform.rotate.x) &&
                                 sit_css_value_is_computed (transform.rotate.y) &&
                                 sit_css_value_is_computed (transform.rotate.z);
        }
      else if (sit_css_parser_has_function (parser, "rotateX"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_angle, &transform.rotate.angle))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_ROTATE;
          transform.rotate.x = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          transform.rotate.y = sit_css_number_value_new (0, SIT_CSS_NUMBER);
          transform.rotate.z = sit_css_number_value_new (0, SIT_CSS_NUMBER);
          computed = computed && sit_css_value_is_computed (transform.rotate.angle);
        }
      else if (sit_css_parser_has_function (parser, "rotateY"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_angle, &transform.rotate.angle))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_ROTATE;
          transform.rotate.x = sit_css_number_value_new (0, SIT_CSS_NUMBER);
          transform.rotate.y = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          transform.rotate.z = sit_css_number_value_new (0, SIT_CSS_NUMBER);
          computed = computed && sit_css_value_is_computed (transform.rotate.angle);
        }
      else if (sit_css_parser_has_function (parser, "scale"))
        {
          SitCssValue *values[2] = { NULL, NULL };

          if (!sit_css_parser_consume_function (parser, 1, 2, sit_css_transform_parse_number, values))
            {
              g_clear_pointer (&values[0], sit_css_value_unref);
              g_clear_pointer (&values[1], sit_css_value_unref);
              goto fail;
            }

          transform.type = SIT_CSS_TRANSFORM_SCALE;
          transform.scale.x = values[0];
          if (values[1])
            transform.scale.y = values[1];
          else
            transform.scale.y = sit_css_value_ref (values[0]);
          transform.scale.z = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          computed = computed && sit_css_value_is_computed (transform.scale.x) &&
                                 sit_css_value_is_computed (transform.scale.y);
        }
      else if (sit_css_parser_has_function (parser, "scale3d"))
        {
          SitCssValue *values[3] = { NULL, NULL };

          if (!sit_css_parser_consume_function (parser, 3, 3, sit_css_transform_parse_number, values))
            {
              g_clear_pointer (&values[0], sit_css_value_unref);
              g_clear_pointer (&values[1], sit_css_value_unref);
              g_clear_pointer (&values[2], sit_css_value_unref);
              goto fail;
            }

          transform.type = SIT_CSS_TRANSFORM_SCALE;
          transform.scale.x = values[0];
          transform.scale.y = values[1];
          transform.scale.z = values[2];
          computed = computed && sit_css_value_is_computed (transform.scale.x) &&
                                 sit_css_value_is_computed (transform.scale.y) &&
                                 sit_css_value_is_computed (transform.scale.z);
        }
      else if (sit_css_parser_has_function (parser, "scaleX"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_number, &transform.scale.x))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_SCALE;
          transform.scale.y = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          transform.scale.z = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          computed = computed && sit_css_value_is_computed (transform.scale.x);
        }
      else if (sit_css_parser_has_function (parser, "scaleY"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_number, &transform.scale.y))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_SCALE;
          transform.scale.x = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          transform.scale.z = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          computed = computed && sit_css_value_is_computed (transform.scale.y);
        }
      else if (sit_css_parser_has_function (parser, "scaleZ"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_number, &transform.scale.z))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_SCALE;
          transform.scale.x = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          transform.scale.y = sit_css_number_value_new (1, SIT_CSS_NUMBER);
          computed = computed && sit_css_value_is_computed (transform.scale.z);
        }
      else if (sit_css_parser_has_function (parser, "skew"))
        {
          SitCssValue *values[2] = { NULL, NULL };

          if (!sit_css_parser_consume_function (parser, 2, 2, sit_css_transform_parse_angle, values))
            {
              g_clear_pointer (&values[0], sit_css_value_unref);
              g_clear_pointer (&values[1], sit_css_value_unref);
              goto fail;
            }

          transform.type = SIT_CSS_TRANSFORM_SKEW;
          transform.skew.x = values[0];
          transform.skew.y = values[1];
          computed = computed && sit_css_value_is_computed (transform.skew.x) &&
                                 sit_css_value_is_computed (transform.skew.y);
        }
      else if (sit_css_parser_has_function (parser, "skewX"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_angle, &transform.skew_x.skew))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_SKEW_X;
          computed = computed && sit_css_value_is_computed (transform.skew_x.skew);
        }
      else if (sit_css_parser_has_function (parser, "skewY"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_angle, &transform.skew_y.skew))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_SKEW_Y;
          computed = computed && sit_css_value_is_computed (transform.skew_y.skew);
        }
      else if (sit_css_parser_has_function (parser, "translate"))
        {
          SitCssValue *values[2] = { NULL, NULL };

          if (!sit_css_parser_consume_function (parser, 1, 2, sit_css_transform_parse_length, values))
            {
              g_clear_pointer (&values[0], sit_css_value_unref);
              g_clear_pointer (&values[1], sit_css_value_unref);
              goto fail;
            }

          transform.type = SIT_CSS_TRANSFORM_TRANSLATE;
          transform.translate.x = values[0];
          if (values[1])
            transform.translate.y = values[1];
          else
            transform.translate.y = sit_css_number_value_new (0, SIT_CSS_PX);
          transform.translate.z = sit_css_number_value_new (0, SIT_CSS_PX);
          computed = computed && sit_css_value_is_computed (transform.translate.x) &&
                                 sit_css_value_is_computed (transform.translate.y);
        }
      else if (sit_css_parser_has_function (parser, "translate3d"))
        {
          SitCssValue *values[3] = { NULL, NULL };

          if (!sit_css_parser_consume_function (parser, 3, 3, sit_css_transform_parse_length, values))
            {
              g_clear_pointer (&values[0], sit_css_value_unref);
              g_clear_pointer (&values[1], sit_css_value_unref);
              g_clear_pointer (&values[2], sit_css_value_unref);
              goto fail;
            }

          transform.type = SIT_CSS_TRANSFORM_TRANSLATE;
          transform.translate.x = values[0];
          transform.translate.y = values[1];
          transform.translate.z = values[2];
          computed = computed && sit_css_value_is_computed (transform.translate.x) &&
                                 sit_css_value_is_computed (transform.translate.y) &&
                                 sit_css_value_is_computed (transform.translate.z);
        }
      else if (sit_css_parser_has_function (parser, "translateX"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_length, &transform.translate.x))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_TRANSLATE;
          transform.translate.y = sit_css_number_value_new (0, SIT_CSS_PX);
          transform.translate.z = sit_css_number_value_new (0, SIT_CSS_PX);
          computed = computed && sit_css_value_is_computed (transform.translate.x);
        }
      else if (sit_css_parser_has_function (parser, "translateY"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_length, &transform.translate.y))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_TRANSLATE;
          transform.translate.x = sit_css_number_value_new (0, SIT_CSS_PX);
          transform.translate.z = sit_css_number_value_new (0, SIT_CSS_PX);
          computed = computed && sit_css_value_is_computed (transform.translate.y);
        }
      else if (sit_css_parser_has_function (parser, "translateZ"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_css_transform_parse_length, &transform.translate.z))
            goto fail;

          transform.type = SIT_CSS_TRANSFORM_TRANSLATE;
          transform.translate.x = sit_css_number_value_new (0, SIT_CSS_PX);
          transform.translate.y = sit_css_number_value_new (0, SIT_CSS_PX);
          computed = computed && sit_css_value_is_computed (transform.translate.z);
        }
      else
        {
          break;
        }

      g_array_append_val (array, transform);
    }

  if (array->len == 0)
    {
      sit_css_parser_error_syntax (parser, "Expected a transform");
      goto fail;
    }

  value = sit_css_transform_value_alloc (array->len);
  value->is_computed = computed;
  memcpy (value->transforms, array->data, sizeof (SitCssTransform) * array->len);

  g_array_free (array, TRUE);

  return value;

fail:
  for (i = 0; i < array->len; i++)
    {
      sit_css_transform_clear (&g_array_index (array, SitCssTransform, i));
    }
  g_array_free (array, TRUE);
  return NULL;
}

SitTransform *
sit_css_transform_value_get_transform (const SitCssValue *transform)
{
  g_return_val_if_fail (transform->class == &SIT_CSS_VALUE_TRANSFORM, FALSE);

  if (transform->n_transforms == 0)
    return NULL;

  return sit_css_transform_value_compute_transform (transform);
}

