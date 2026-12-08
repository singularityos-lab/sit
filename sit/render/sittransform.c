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


/**
 * SitTransform: (ref-func sit_transform_ref) (unref-func sit_transform_unref)
 *
 * Describes a 3D transform.
 *
 * Unlike `graphene_matrix_t`, `SitTransform` retains the steps in how
 * a transform was constructed, and allows inspecting them. It is modeled
 * after the way CSS describes transforms.
 *
 * `SitTransform` objects are immutable and cannot be changed after creation.
 * This means code can safely expose them as properties of objects without
 * having to worry about others changing them.
 */

#include "config.h"

#include "sittransformprivate.h"

#include "sitrectprivate.h"

/* {{{ Boilerplate */

struct _SitTransformClass
{
  gsize struct_size;
  const char *type_name;

  void                  (* finalize)            (SitTransform           *transform);
  void                  (* to_matrix)           (SitTransform           *transform,
                                                 graphene_matrix_t      *out_matrix);
  void                  (* apply_2d)            (SitTransform           *transform,
                                                 float                  *out_xx,
                                                 float                  *out_yx,
                                                 float                  *out_xy,
                                                 float                  *out_yy,
                                                 float                  *out_dx,
                                                 float                  *out_dy);
  void                  (* apply_dihedral)      (SitTransform           *transform,
                                                 SitDihedral            *dihedral,
                                                 float                  *out_scale_x,
                                                 float                  *out_scale_y,
                                                 float                  *out_dx,
                                                 float                  *out_dy);
  void                  (* apply_affine)        (SitTransform           *transform,
                                                 float                  *out_scale_x,
                                                 float                  *out_scale_y,
                                                 float                  *out_dx,
                                                 float                  *out_dy);
  void                  (* apply_translate)     (SitTransform           *transform,
                                                 float                  *out_dx,
                                                 float                  *out_dy);
  void                  (* print)               (SitTransform           *transform,
                                                 GString                *string);
  SitTransform *        (* apply)               (SitTransform           *transform,
                                                 SitTransform           *apply_to);
  SitTransform *        (* invert)              (SitTransform           *transform,
                                                 SitTransform           *next);
  /* both matrices have the same type */
  gboolean              (* equal)               (SitTransform           *first_transform,
                                                 SitTransform           *second_transform);
};

G_DEFINE_BOXED_TYPE (SitTransform, sit_transform,
                     sit_transform_ref,
                     sit_transform_unref)

static gboolean
sit_transform_is_identity (SitTransform *self);
static SitTransform *
sit_transform_matrix_with_category (SitTransform             *next,
                                    const graphene_matrix_t  *matrix,
                                    SitFineTransformCategory  category);

static inline gboolean
sit_transform_has_class (SitTransform            *self,
                         const SitTransformClass *transform_class)
{
  return self != NULL && self->transform_class == transform_class;
}

/*< private >
 * sit_transform_alloc:
 * @transform_class: class structure for this self
 * @category: The category of this transform. Will be used to initialize
 *   the result's category together with &next's category
 * @next: (transfer full) (nullable): Next transform to multiply with
 *
 * Returns: (transfer full): the newly created `SitTransform`
 */
static gpointer
sit_transform_alloc (const SitTransformClass   *transform_class,
                     SitFineTransformCategory   category,
                     SitTransform              *next)
{
  SitTransform *self;

  g_return_val_if_fail (transform_class != NULL, NULL);

  self = g_atomic_rc_box_alloc0 (transform_class->struct_size);

  self->transform_class = transform_class;
  self->category = next ? MIN (category, next->category) : category;
  if (sit_transform_is_identity (next))
    sit_transform_unref (next);
  else
    self->next = next;

  return self;
}

static void
sit_transform_finalize (SitTransform *self)
{
  self->transform_class->finalize (self);

  sit_transform_unref (self->next);
}

/* }}} */
/* {{{ IDENTITY */

static void
sit_identity_transform_finalize (SitTransform *transform)
{
}

static void
sit_identity_transform_to_matrix (SitTransform      *transform,
                                  graphene_matrix_t *out_matrix)
{
  graphene_matrix_init_identity (out_matrix);
}

static void
sit_identity_transform_apply_2d (SitTransform *transform,
                                 float        *out_xx,
                                 float        *out_yx,
                                 float        *out_xy,
                                 float        *out_yy,
                                 float        *out_dx,
                                 float        *out_dy)
{
}

static void
sit_identity_transform_apply_dihedral (SitTransform *transform,
                                       SitDihedral  *dihedral,
                                       float        *out_scale_x,
                                       float        *out_scale_y,
                                       float        *out_dx,
                                       float        *out_dy)
{
}

static void
sit_identity_transform_apply_affine (SitTransform *transform,
                                     float        *out_scale_x,
                                     float        *out_scale_y,
                                     float        *out_dx,
                                     float        *out_dy)
{
}

static void
sit_identity_transform_apply_translate (SitTransform *transform,
                                        float        *out_dx,
                                        float        *out_dy)
{
}

static void
sit_identity_transform_print (SitTransform *transform,
                              GString      *string)
{
  g_string_append (string, "none");
}

static SitTransform *
sit_identity_transform_apply (SitTransform *transform,
                              SitTransform *apply_to)
{
  /* We do the following to make sure inverting a non-NULL transform
   * will return a non-NULL transform.
   */
  if (apply_to)
    return apply_to;
  else
    return sit_transform_new ();
}

static SitTransform *
sit_identity_transform_invert (SitTransform *transform,
                               SitTransform *next)
{
  /* We do the following to make sure inverting a non-NULL transform
   * will return a non-NULL transform.
   */
  if (next)
    return next;
  else
    return sit_transform_new ();
}

static gboolean
sit_identity_transform_equal (SitTransform *first_transform,
                              SitTransform *second_transform)
{
  return TRUE;
}

static const SitTransformClass SIT_IDENTITY_TRANSFORM_CLASS =
{
  sizeof (SitTransform),
  "SitIdentityTransform",
  sit_identity_transform_finalize,
  sit_identity_transform_to_matrix,
  sit_identity_transform_apply_2d,
  sit_identity_transform_apply_dihedral,
  sit_identity_transform_apply_affine,
  sit_identity_transform_apply_translate,
  sit_identity_transform_print,
  sit_identity_transform_apply,
  sit_identity_transform_invert,
  sit_identity_transform_equal,
};

/*<private>
 * sit_transform_is_identity:
 * @transform: (nullable): A transform
 *
 * Checks if the transform is a representation of the identity
 * transform.
 *
 * This is different from a transform like `scale(2) scale(0.5)`
 * which just results in an identity transform when simplified.
 *
 * Returns: %TRUE  if this transform is a representation of
 *   the identity transform
 **/
static gboolean
sit_transform_is_identity (SitTransform *self)
{
  return self == NULL ||
         (self->transform_class == &SIT_IDENTITY_TRANSFORM_CLASS && sit_transform_is_identity (self->next));
}

/* }}} */
/* {{{ MATRIX */

typedef struct _SitMatrixTransform SitMatrixTransform;

struct _SitMatrixTransform
{
  SitTransform parent;

  graphene_matrix_t matrix;
};

static void
sit_matrix_transform_finalize (SitTransform *self)
{
}

static void
sit_matrix_transform_to_matrix (SitTransform      *transform,
                                graphene_matrix_t *out_matrix)
{
  SitMatrixTransform *self = (SitMatrixTransform *) transform;

  graphene_matrix_init_from_matrix (out_matrix, &self->matrix);
}

static void
sit_matrix_transform_apply_2d (SitTransform *transform,
                               float        *out_xx,
                               float        *out_yx,
                               float        *out_xy,
                               float        *out_yy,
                               float        *out_dx,
                               float        *out_dy)
{
  SitMatrixTransform *self = (SitMatrixTransform *) transform;
  graphene_matrix_t mat;

  graphene_matrix_init_from_2d (&mat,
                                *out_xx, *out_yx,
                                *out_xy, *out_yy,
                                *out_dx, *out_dy);
  graphene_matrix_multiply (&self->matrix, &mat, &mat);

  /* not using graphene_matrix_to_2d() because it may
   * fail the is_2d() check due to improper rounding */
  *out_xx = graphene_matrix_get_value (&mat, 0, 0);
  *out_yx = graphene_matrix_get_value (&mat, 0, 1);
  *out_xy = graphene_matrix_get_value (&mat, 1, 0);
  *out_yy = graphene_matrix_get_value (&mat, 1, 1);
  *out_dx = graphene_matrix_get_value (&mat, 3, 0);
  *out_dy = graphene_matrix_get_value (&mat, 3, 1);
}

static void
sit_matrix_transform_apply_dihedral (SitTransform *transform,
                                     SitDihedral  *out_dihedral,
                                     float        *out_scale_x,
                                     float        *out_scale_y,
                                     float        *out_dx,
                                     float        *out_dy)
{
  SitMatrixTransform *self = (SitMatrixTransform *) transform;

  switch (transform->category)
  {
    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
    default:
      g_assert_not_reached ();
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
      *out_dx += *out_scale_x * graphene_matrix_get_x_translation (&self->matrix);
      *out_dy += *out_scale_y * graphene_matrix_get_y_translation (&self->matrix);
      *out_scale_x *= graphene_matrix_get_x_scale (&self->matrix);
      *out_scale_y *= graphene_matrix_get_y_scale (&self->matrix);
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      *out_dx += *out_scale_x * graphene_matrix_get_x_translation (&self->matrix);
      *out_dy += *out_scale_y * graphene_matrix_get_y_translation (&self->matrix);
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
      break;
  }
}

static void
sit_matrix_transform_apply_affine (SitTransform *transform,
                                   float        *out_scale_x,
                                   float        *out_scale_y,
                                   float        *out_dx,
                                   float        *out_dy)
{
  SitMatrixTransform *self = (SitMatrixTransform *) transform;

  switch (transform->category)
  {
    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
    default:
      g_assert_not_reached ();
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
      *out_dx += *out_scale_x * graphene_matrix_get_x_translation (&self->matrix);
      *out_dy += *out_scale_y * graphene_matrix_get_y_translation (&self->matrix);
      *out_scale_x *= graphene_matrix_get_x_scale (&self->matrix);
      *out_scale_y *= graphene_matrix_get_y_scale (&self->matrix);
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      *out_dx += *out_scale_x * graphene_matrix_get_x_translation (&self->matrix);
      *out_dy += *out_scale_y * graphene_matrix_get_y_translation (&self->matrix);
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
      break;
  }
}

static void
sit_matrix_transform_apply_translate (SitTransform *transform,
                                      float        *out_dx,
                                      float        *out_dy)
{
  SitMatrixTransform *self = (SitMatrixTransform *) transform;

  switch (transform->category)
  {
    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
    default:
      g_assert_not_reached ();
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      *out_dx += graphene_matrix_get_x_translation (&self->matrix);
      *out_dy += graphene_matrix_get_y_translation (&self->matrix);
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
      break;
  }
}

static void
string_append_double (GString *string,
                      double   d)
{
  char buf[G_ASCII_DTOSTR_BUF_SIZE];

  g_ascii_formatd (buf, G_ASCII_DTOSTR_BUF_SIZE, "%g", d);
  g_string_append (string, buf);
}

static void
sit_matrix_transform_print (SitTransform *transform,
                            GString      *string)
{
  SitMatrixTransform *self = (SitMatrixTransform *) transform;
  guint i;
  float f[16];

  if (transform->category >= SIT_FINE_TRANSFORM_CATEGORY_2D)
    {
      g_string_append (string, "matrix(");
      graphene_matrix_to_float (&self->matrix, f);
      string_append_double (string, f[0]);
      g_string_append (string, ", ");
      string_append_double (string, f[1]);
      g_string_append (string, ", ");
      string_append_double (string, f[4]);
      g_string_append (string, ", ");
      string_append_double (string, f[5]);
      g_string_append (string, ", ");
      string_append_double (string, f[12]);
      g_string_append (string, ", ");
      string_append_double (string, f[13]);
      g_string_append (string, ")");
    }
  else
    {
      g_string_append (string, "matrix3d(");
      graphene_matrix_to_float (&self->matrix, f);
      for (i = 0; i < 16; i++)
        {
          if (i > 0)
            g_string_append (string, ", ");
          string_append_double (string, f[i]);
        }
      g_string_append (string, ")");
    }
}

static SitTransform *
sit_matrix_transform_apply (SitTransform *transform,
                            SitTransform *apply_to)
{
  SitMatrixTransform *self = (SitMatrixTransform *) transform;

  return sit_transform_matrix_with_category (apply_to,
                                             &self->matrix,
                                             transform->category);
}

static SitTransform *
sit_matrix_transform_invert (SitTransform *transform,
                             SitTransform *next)
{
  SitMatrixTransform *self = (SitMatrixTransform *) transform;
  graphene_matrix_t inverse;

  if (!graphene_matrix_inverse (&self->matrix, &inverse))
    {
      sit_transform_unref (next);
      return NULL;
    }

  return sit_transform_matrix_with_category (next,
                                             &inverse,
                                             transform->category);
}

static gboolean
sit_matrix_transform_equal (SitTransform *first_transform,
                            SitTransform *second_transform)
{
  SitMatrixTransform *first = (SitMatrixTransform *) first_transform;
  SitMatrixTransform *second = (SitMatrixTransform *) second_transform;

  if (graphene_matrix_equal_fast (&first->matrix, &second->matrix))
    return TRUE;

  return graphene_matrix_near (&first->matrix, &second->matrix, FLT_MIN);
}

static const SitTransformClass SIT_TRANSFORM_TRANSFORM_CLASS =
{
  sizeof (SitMatrixTransform),
  "SitMatrixTransform",
  sit_matrix_transform_finalize,
  sit_matrix_transform_to_matrix,
  sit_matrix_transform_apply_2d,
  sit_matrix_transform_apply_dihedral,
  sit_matrix_transform_apply_affine,
  sit_matrix_transform_apply_translate,
  sit_matrix_transform_print,
  sit_matrix_transform_apply,
  sit_matrix_transform_invert,
  sit_matrix_transform_equal,
};

static SitTransform *
sit_transform_matrix_with_category (SitTransform             *next,
                                    const graphene_matrix_t  *matrix,
                                    SitFineTransformCategory  category)
{
  SitMatrixTransform *result = sit_transform_alloc (&SIT_TRANSFORM_TRANSFORM_CLASS, category, next);

  /* We can't deal with these yet - also because lots of code gets transposing wrong */
  g_assert (category != SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL);

  graphene_matrix_init_from_matrix (&result->matrix, matrix);

  return &result->parent;
}

/**
 * sit_transform_matrix:
 * @next: (nullable) (transfer full): the next transform
 * @matrix: the matrix to multiply @next with
 *
 * Multiplies @next with the given @matrix.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: The new transform
 **/
SitTransform *
sit_transform_matrix (SitTransform            *next,
                      const graphene_matrix_t *matrix)
{
  return sit_transform_matrix_with_category (next, matrix, SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN);
}

/**
 * sit_transform_matrix_2d:
 * @next: (nullable) (transfer full): the next transform
 * @xx: the xx member
 * @yx: the yx member
 * @xy: the xy member
 * @yy: the yy member
 * @dx: the x0 member
 * @dy: the y0 member
 *
 * Multiplies @next with the matrix [ xx yx x0; xy yy y0; 0 0 1 ].
 *
 * The result of calling [method@Sit.Transform.to_2d] on the returned
 * [struct@Sit.Transform] should match the input passed to this
 * function.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 *
 * Since: 4.20
 */
SitTransform *
sit_transform_matrix_2d (SitTransform *next,
                         float         xx,
                         float         yx,
                         float         xy,
                         float         yy,
                         float         dx,
                         float         dy)
{
  // fast-path
  if (yx == 0.f && xy == 0.f) {
    graphene_point_t offset;
    graphene_point_init (&offset, dx, dy);
    return sit_transform_scale (sit_transform_translate (next, &offset), xx, yy);
  } else {
    graphene_matrix_t matrix;
    graphene_matrix_init_from_2d (&matrix, xx, yx, xy, yy, dx, dy);
    return sit_transform_matrix_with_category (next, &matrix, SIT_FINE_TRANSFORM_CATEGORY_2D);
  }
}

/* }}} */
/* {{{ TRANSLATE */

typedef struct _SitTranslateTransform SitTranslateTransform;

struct _SitTranslateTransform
{
  SitTransform parent;

  graphene_point3d_t point;
};

static void
sit_translate_transform_finalize (SitTransform *self)
{
}

static void
sit_translate_transform_to_matrix (SitTransform      *transform,
                                   graphene_matrix_t *out_matrix)
{
  SitTranslateTransform *self = (SitTranslateTransform *) transform;

  graphene_matrix_init_translate (out_matrix, &self->point);
}

static void
sit_translate_transform_apply_2d (SitTransform *transform,
                                  float        *out_xx,
                                  float        *out_yx,
                                  float        *out_xy,
                                  float        *out_yy,
                                  float        *out_dx,
                                  float        *out_dy)
{
  SitTranslateTransform *self = (SitTranslateTransform *) transform;

  g_assert (self->point.z == 0.0);

  *out_dx += *out_xx * self->point.x + *out_xy * self->point.y;
  *out_dy += *out_yx * self->point.x + *out_yy * self->point.y;
}

static void
sit_translate_transform_apply_dihedral (SitTransform *transform,
                                        SitDihedral  *out_dihedral,
                                        float        *out_scale_x,
                                        float        *out_scale_y,
                                        float        *out_dx,
                                        float        *out_dy)
{
  SitTranslateTransform *self = (SitTranslateTransform *) transform;
  float xx, xy, yx, yy;

  g_assert (self->point.z == 0.0);

  sit_dihedral_get_mat2 (*out_dihedral, &xx, &xy, &yx, &yy);

  *out_dx += *out_scale_x * (xx * self->point.x + xy * self->point.y);
  *out_dy += *out_scale_y * (yx * self->point.x + yy * self->point.y);
}

static void
sit_translate_transform_apply_affine (SitTransform *transform,
                                      float        *out_scale_x,
                                      float        *out_scale_y,
                                      float        *out_dx,
                                      float        *out_dy)
{
  SitTranslateTransform *self = (SitTranslateTransform *) transform;

  g_assert (self->point.z == 0.0);

  *out_dx += *out_scale_x * self->point.x;
  *out_dy += *out_scale_y * self->point.y;
}

static void
sit_translate_transform_apply_translate (SitTransform *transform,
                                         float        *out_dx,
                                         float        *out_dy)
{
  SitTranslateTransform *self = (SitTranslateTransform *) transform;

  g_assert (self->point.z == 0.0);

  *out_dx += self->point.x;
  *out_dy += self->point.y;
}

static SitTransform *
sit_translate_transform_apply (SitTransform *transform,
                               SitTransform *apply_to)
{
  SitTranslateTransform *self = (SitTranslateTransform *) transform;

  return sit_transform_translate_3d (apply_to, &self->point);
}

static SitTransform *
sit_translate_transform_invert (SitTransform *transform,
                                SitTransform *next)
{
  SitTranslateTransform *self = (SitTranslateTransform *) transform;

  return sit_transform_translate_3d (next, &GRAPHENE_POINT3D_INIT (-self->point.x, -self->point.y, -self->point.z));
}

static gboolean
sit_translate_transform_equal (SitTransform *first_transform,
                               SitTransform *second_transform)
{
  SitTranslateTransform *first = (SitTranslateTransform *) first_transform;
  SitTranslateTransform *second = (SitTranslateTransform *) second_transform;

  return first->point.x == second->point.x &&
         first->point.y == second->point.y &&
         first->point.z == second->point.z;
}

static void
sit_translate_transform_print (SitTransform *transform,
                               GString      *string)
{
  SitTranslateTransform *self = (SitTranslateTransform *) transform;

  if (self->point.z == 0)
    g_string_append (string, "translate(");
  else
    g_string_append (string, "translate3d(");

  string_append_double (string, self->point.x);
  g_string_append (string, ", ");
  string_append_double (string, self->point.y);
  if (self->point.z != 0)
    {
      g_string_append (string, ", ");
      string_append_double (string, self->point.z);
    }
  g_string_append (string, ")");
}

static const SitTransformClass SIT_TRANSLATE_TRANSFORM_CLASS =
{
  sizeof (SitTranslateTransform),
  "SitTranslateTransform",
  sit_translate_transform_finalize,
  sit_translate_transform_to_matrix,
  sit_translate_transform_apply_2d,
  sit_translate_transform_apply_dihedral,
  sit_translate_transform_apply_affine,
  sit_translate_transform_apply_translate,
  sit_translate_transform_print,
  sit_translate_transform_apply,
  sit_translate_transform_invert,
  sit_translate_transform_equal,
};

/**
 * sit_transform_translate:
 * @next: (nullable) (transfer full): the next transform
 * @point: the point to translate the transform by
 *
 * Translates @next in 2-dimensional space by @point.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 **/
SitTransform *
sit_transform_translate (SitTransform           *next,
                         const graphene_point_t *point)
{
  graphene_point3d_t point3d;

  graphene_point3d_init (&point3d, point->x, point->y, 0);

  return sit_transform_translate_3d (next, &point3d);
}

/**
 * sit_transform_translate_3d:
 * @next: (nullable) (transfer full): the next transform
 * @point: the point to translate the transform by
 *
 * Translates @next by @point.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 **/
SitTransform *
sit_transform_translate_3d (SitTransform             *next,
                            const graphene_point3d_t *point)
{
  SitTranslateTransform *result;

  if (graphene_point3d_near (point, graphene_point3d_zero (), FLT_MIN))
    return next;

  if (sit_transform_has_class (next, &SIT_TRANSLATE_TRANSFORM_CLASS))
    {
      SitTranslateTransform *t = (SitTranslateTransform *) next;
      SitTransform *r = sit_transform_translate_3d (sit_transform_ref (next->next),
                                                    &GRAPHENE_POINT3D_INIT(t->point.x + point->x,
                                                                           t->point.y + point->y,
                                                                           t->point.z + point->z));
      sit_transform_unref (next);
      return r;
    }

  result = sit_transform_alloc (&SIT_TRANSLATE_TRANSFORM_CLASS,
                                point->z == 0.0 ? SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE
                                                : SIT_FINE_TRANSFORM_CATEGORY_3D,
                                next);

  graphene_point3d_init_from_point (&result->point, point);

  return &result->parent;
}

/* }}} */
/* {{{ ROTATE */

typedef struct _SitRotateTransform SitRotateTransform;

struct _SitRotateTransform
{
  SitTransform parent;

  float angle;
};

static void
sit_rotate_transform_finalize (SitTransform *self)
{
}

static inline void
_sincos (float  deg,
         float *out_s,
         float *out_c)
{
  if (deg == 90.0)
    {
      *out_c = 0.0;
      *out_s = 1.0;
    }
  else if (deg == 180.0)
    {
      *out_c = -1.0;
      *out_s = 0.0;
    }
  else if (deg == 270.0)
    {
      *out_c = 0.0;
      *out_s = -1.0;
    }
  else if (deg == 0.0)
    {
      *out_c = 1.0;
      *out_s = 0.0;
    }
  else
    {
      float angle = deg * M_PI / 180.0;

#ifdef HAVE_SINCOSF
      sincosf (angle, out_s, out_c);
#else
      *out_s = sinf (angle);
      *out_c = cosf (angle);
#endif

    }
}

static void
sit_rotate_transform_to_matrix (SitTransform      *transform,
                                graphene_matrix_t *out_matrix)
{
  SitRotateTransform *self = (SitRotateTransform *) transform;
  float c, s;

  _sincos (self->angle, &s, &c);

  graphene_matrix_init_from_2d (out_matrix,
                                c, s,
                                -s, c,
                                0, 0);
}

static void
sit_rotate_transform_apply_2d (SitTransform *transform,
                               float        *out_xx,
                               float        *out_yx,
                               float        *out_xy,
                               float        *out_yy,
                               float        *out_dx,
                               float        *out_dy)
{
  SitRotateTransform *self = (SitRotateTransform *) transform;
  float s, c, xx, xy, yx, yy;

  _sincos (self->angle, &s, &c);

  xx =  c * *out_xx + s * *out_xy;
  yx =  c * *out_yx + s * *out_yy;
  xy = -s * *out_xx + c * *out_xy;
  yy = -s * *out_yx + c * *out_yy;

  *out_xx = xx;
  *out_yx = yx;
  *out_xy = xy;
  *out_yy = yy;
}

static void
sit_rotate_transform_apply_dihedral (SitTransform *transform,
                                     SitDihedral  *out_dihedral,
                                     float        *out_scale_x,
                                     float        *out_scale_y,
                                     float        *out_dx,
                                     float        *out_dy)
{
  SitRotateTransform *self = (SitRotateTransform *) transform;
  SitDihedral dihedral;

  dihedral = (int) self->angle / 90;
  g_assert (dihedral >= SIT_DIHEDRAL_NORMAL && dihedral < SIT_DIHEDRAL_FLIPPED);

  *out_dihedral = sit_dihedral_combine (dihedral, *out_dihedral);
}

static SitTransform *
sit_rotate_transform_apply (SitTransform *transform,
                            SitTransform *apply_to)
{
  SitRotateTransform *self = (SitRotateTransform *) transform;

  return sit_transform_rotate (apply_to, self->angle);
}

static SitTransform *
sit_rotate_transform_invert (SitTransform *transform,
                             SitTransform *next)
{
  SitRotateTransform *self = (SitRotateTransform *) transform;

  return sit_transform_rotate (next, - self->angle);
}

static gboolean
sit_rotate_transform_equal (SitTransform *first_transform,
                            SitTransform *second_transform)
{
  SitRotateTransform *first = (SitRotateTransform *) first_transform;
  SitRotateTransform *second = (SitRotateTransform *) second_transform;

  return first->angle == second->angle;
}

static void
sit_rotate_transform_print (SitTransform *transform,
                            GString      *string)
{
  SitRotateTransform *self = (SitRotateTransform *) transform;

  g_string_append (string, "rotate(");
  string_append_double (string, self->angle);
  g_string_append (string, ")");
}

static const SitTransformClass SIT_ROTATE_TRANSFORM_CLASS =
{
  sizeof (SitRotateTransform),
  "SitRotateTransform",
  sit_rotate_transform_finalize,
  sit_rotate_transform_to_matrix,
  sit_rotate_transform_apply_2d,
  sit_rotate_transform_apply_dihedral,
  NULL,
  NULL,
  sit_rotate_transform_print,
  sit_rotate_transform_apply,
  sit_rotate_transform_invert,
  sit_rotate_transform_equal,
};

static inline float
normalize_angle (float angle)
{

  if (angle >= 0 && angle < 360)
    return angle;

  angle = fmodf (angle, 360);
  if (angle < 0)
    angle += 360;

  /* Due to precision issues we may end up with a result that is just
   * past the allowed range when rounded. For example, something like
   * -epsilon + 360 when rounded to a float may end up with 360.
   * So, we handle these cases by returning the exact value 0.
   */

  if (angle >= 360)
    angle = 0;

  g_assert (angle < 360.0);
  g_assert (angle >= 0.0);

  return angle;
}

/**
 * sit_transform_rotate:
 * @next: (nullable) (transfer full): the next transform
 * @angle: the rotation angle, in degrees (clockwise)
 *
 * Rotates @next by an angle around the Z axis.
 *
 * The rotation happens around the origin point of (0, 0).
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 */
SitTransform *
sit_transform_rotate (SitTransform *next,
                      float         angle)
{
  SitRotateTransform *result;

  angle = normalize_angle (angle);
  if (angle == 0.0f)
    return next;

  if (sit_transform_has_class (next, &SIT_ROTATE_TRANSFORM_CLASS))
    {
      SitTransform *r  = sit_transform_rotate (sit_transform_ref (next->next),
                                               ((SitRotateTransform *) next)->angle + angle);
      sit_transform_unref (next);
      return r;
    }

  result = sit_transform_alloc (&SIT_ROTATE_TRANSFORM_CLASS,
                                fmodf (angle, 90.0) ? SIT_FINE_TRANSFORM_CATEGORY_2D
                                                    : SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL,
                                next);

  result->angle = angle;

  return &result->parent;
}

/* }}} */
/* {{{ ROTATE 3D */

typedef struct _SitRotate3dTransform SitRotate3dTransform;

struct _SitRotate3dTransform
{
  SitTransform parent;

  float angle;
  graphene_vec3_t axis;
};

static void
sit_rotate3d_transform_finalize (SitTransform *self)
{
}

static void
sit_rotate3d_transform_to_matrix (SitTransform      *transform,
                                  graphene_matrix_t *out_matrix)
{
  SitRotate3dTransform *self = (SitRotate3dTransform *) transform;

  graphene_matrix_init_rotate (out_matrix, self->angle, &self->axis);
}

static SitTransform *
sit_rotate3d_transform_apply (SitTransform *transform,
                              SitTransform *apply_to)
{
  SitRotate3dTransform *self = (SitRotate3dTransform *) transform;

  return sit_transform_rotate_3d (apply_to, self->angle, &self->axis);
}

static SitTransform *
sit_rotate3d_transform_invert (SitTransform *transform,
                               SitTransform *next)
{
  SitRotate3dTransform *self = (SitRotate3dTransform *) transform;

  return sit_transform_rotate_3d (next, - self->angle, &self->axis);
}

static bool
vec3_near (const graphene_vec3_t *v1,
           const graphene_vec3_t *v2,
           float                  epsilon_sq)
{
  graphene_vec3_t d;

  graphene_vec3_subtract (v1, v2, &d);

  return graphene_vec3_dot (&d, &d) < epsilon_sq;
}

static gboolean
sit_rotate3d_transform_equal (SitTransform *first_transform,
                              SitTransform *second_transform)
{
  SitRotate3dTransform *first = (SitRotate3dTransform *) first_transform;
  SitRotate3dTransform *second = (SitRotate3dTransform *) second_transform;

  return first->angle == second->angle &&
         vec3_near (&first->axis, &second->axis, FLT_MIN);
}

static void
sit_rotate3d_transform_print (SitTransform *transform,
                            GString      *string)
{
  SitRotate3dTransform *self = (SitRotate3dTransform *) transform;
  float f[3];
  guint i;

  g_string_append (string, "rotate3d(");
  graphene_vec3_to_float (&self->axis, f);
  for (i = 0; i < 3; i++)
    {
      string_append_double (string, f[i]);
      g_string_append (string, ", ");
    }
  string_append_double (string, self->angle);
  g_string_append (string, ")");
}

static const SitTransformClass SIT_ROTATE3D_TRANSFORM_CLASS =
{
  sizeof (SitRotate3dTransform),
  "SitRotate3dTransform",
  sit_rotate3d_transform_finalize,
  sit_rotate3d_transform_to_matrix,
  NULL,
  NULL,
  NULL,
  NULL,
  sit_rotate3d_transform_print,
  sit_rotate3d_transform_apply,
  sit_rotate3d_transform_invert,
  sit_rotate3d_transform_equal,
};

/**
 * sit_transform_rotate_3d:
 * @next: (nullable) (transfer full): the next transform
 * @angle: the rotation angle, in degrees (clockwise)
 * @axis: The rotation axis
 *
 * Rotates @next @angle degrees around @axis.
 *
 * For a rotation in 2D space, use [method@Sit.Transform.rotate]
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 */
SitTransform *
sit_transform_rotate_3d (SitTransform          *next,
                         float                  angle,
                         const graphene_vec3_t *axis)
{
  SitRotate3dTransform *result;

  angle = normalize_angle (angle);
  if (angle == 0.0f)
    return next;

  if (graphene_vec3_get_x (axis) == 0.0 && graphene_vec3_get_y (axis) == 0.0)
    return sit_transform_rotate (next, angle);

  result = sit_transform_alloc (&SIT_ROTATE3D_TRANSFORM_CLASS,
                                SIT_FINE_TRANSFORM_CATEGORY_3D,
                                next);

  result->angle = angle;
  graphene_vec3_init_from_vec3 (&result->axis, axis);

  return &result->parent;
}

/* }}} */
/* {{{ SKEW */

typedef struct _SitSkewTransform SitSkewTransform;

struct _SitSkewTransform
{
  SitTransform parent;

  float skew_x;
  float skew_y;
};

static void
sit_skew_transform_finalize (SitTransform *self)
{
}

#define DEG_TO_RAD(x) ((x) / 180.f * G_PI)
#define RAD_TO_DEG(x) ((x) * 180.f / G_PI)

static void
sit_skew_transform_to_matrix (SitTransform      *transform,
                              graphene_matrix_t *out_matrix)
{
  SitSkewTransform *self = (SitSkewTransform *) transform;

  graphene_matrix_init_skew (out_matrix,
                             DEG_TO_RAD (self->skew_x),
                             DEG_TO_RAD (self->skew_y));
}

static void
sit_skew_transform_apply_2d (SitTransform *transform,
                             float        *out_xx,
                             float        *out_yx,
                             float        *out_xy,
                             float        *out_yy,
                             float        *out_dx,
                             float        *out_dy)
{
  graphene_matrix_t sm, mat;

  sit_skew_transform_to_matrix (transform, &sm);
  graphene_matrix_init_from_2d (&mat, *out_xx, *out_yx,
                                      *out_xy, *out_yy,
                                      *out_dx, *out_dy);

  graphene_matrix_multiply (&sm, &mat, &mat);

  *out_xx = graphene_matrix_get_value (&mat, 0, 0);
  *out_yx = graphene_matrix_get_value (&mat, 0, 1);
  *out_xy = graphene_matrix_get_value (&mat, 1, 0);
  *out_yy = graphene_matrix_get_value (&mat, 1, 1);
  *out_dx = graphene_matrix_get_value (&mat, 3, 0);
  *out_dy = graphene_matrix_get_value (&mat, 3, 1);
}

static SitTransform *
sit_skew_transform_apply (SitTransform *transform,
                          SitTransform *apply_to)
{
  SitSkewTransform *self = (SitSkewTransform *) transform;

  return sit_transform_skew (apply_to, self->skew_x, self->skew_y);
}

static void
sit_skew_transform_print (SitTransform *transform,
                          GString      *string)
{
  SitSkewTransform *self = (SitSkewTransform *) transform;

  if (self->skew_y == 0)
    {
      g_string_append (string, "skewX(");
      string_append_double (string, self->skew_x);
      g_string_append (string, ")");
    }
  else if (self->skew_x == 0)
    {
      g_string_append (string, "skewY(");
      string_append_double (string, self->skew_y);
      g_string_append (string, ")");
    }
  else
    {
      g_string_append (string, "skew(");
      string_append_double (string, self->skew_x);
      g_string_append (string, ", ");
      string_append_double (string, self->skew_y);
      g_string_append (string, ")");
    }
}

static SitTransform *
sit_skew_transform_invert (SitTransform *transform,
                           SitTransform *next)
{
  SitSkewTransform *self = (SitSkewTransform *) transform;
  float tx, ty, d;
  graphene_matrix_t matrix;

  tx = tanf (DEG_TO_RAD (self->skew_x));
  ty = tanf (DEG_TO_RAD (self->skew_y));

  d = 1 - tx * ty;
  if (isnormal (d))
    {
      graphene_matrix_init_from_2d (&matrix,
                                       1 / d, - ty / d,
                                    - tx / d,    1 / d,
                                           0,        0);
      return sit_transform_matrix_with_category (next,
                                                 &matrix,
                                                 SIT_FINE_TRANSFORM_CATEGORY_2D);
    }
  else
    return NULL;
}

static gboolean
sit_skew_transform_equal (SitTransform *first_transform,
                          SitTransform *second_transform)
{
  SitSkewTransform *first = (SitSkewTransform *) first_transform;
  SitSkewTransform *second = (SitSkewTransform *) second_transform;

  return first->skew_x == second->skew_x &&
         first->skew_y == second->skew_y;
}

static const SitTransformClass SIT_SKEW_TRANSFORM_CLASS =
{
  sizeof (SitSkewTransform),
  "SitSkewTransform",
  sit_skew_transform_finalize,
  sit_skew_transform_to_matrix,
  sit_skew_transform_apply_2d,
  NULL,
  NULL,
  NULL,
  sit_skew_transform_print,
  sit_skew_transform_apply,
  sit_skew_transform_invert,
  sit_skew_transform_equal,
};

/**
 * sit_transform_skew:
 * @next: (nullable) (transfer full): the next transform
 * @skew_x: skew factor, in degrees, on the X axis
 * @skew_y: skew factor, in degrees, on the Y axis
 *
 * Applies a skew transform.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 *
 * Since: 4.6
 */
SitTransform *
sit_transform_skew (SitTransform *next,
                    float         skew_x,
                    float         skew_y)
{
  SitSkewTransform *result;

  if (skew_x == 0 && skew_y == 0)
    return next;

  result = sit_transform_alloc (&SIT_SKEW_TRANSFORM_CLASS,
                                SIT_FINE_TRANSFORM_CATEGORY_2D,
                                next);

  result->skew_x = skew_x;
  result->skew_y = skew_y;

  return &result->parent;
}
/* }}} */
/*  {{{ SCALE */
typedef struct _SitScaleTransform SitScaleTransform;

struct _SitScaleTransform
{
  SitTransform parent;

  float factor_x;
  float factor_y;
  float factor_z;
};

static void
sit_scale_transform_finalize (SitTransform *self)
{
}

static void
sit_scale_transform_to_matrix (SitTransform      *transform,
                               graphene_matrix_t *out_matrix)
{
  SitScaleTransform *self = (SitScaleTransform *) transform;

  graphene_matrix_init_scale (out_matrix, self->factor_x, self->factor_y, self->factor_z);
}

static void
sit_scale_transform_apply_2d (SitTransform *transform,
                              float        *out_xx,
                              float        *out_yx,
                              float        *out_xy,
                              float        *out_yy,
                              float        *out_dx,
                              float        *out_dy)
{
  SitScaleTransform *self = (SitScaleTransform *) transform;

  g_assert (self->factor_z == 1.0);

  *out_xx *= self->factor_x;
  *out_yx *= self->factor_x;
  *out_xy *= self->factor_y;
  *out_yy *= self->factor_y;
}

static void
sit_scale_transform_apply_dihedral (SitTransform *transform,
                                    SitDihedral  *out_dihedral,
                                    float        *out_scale_x,
                                    float        *out_scale_y,
                                    float        *out_dx,
                                    float        *out_dy)
{
  SitScaleTransform *self = (SitScaleTransform *) transform;
  SitDihedral dihedral;
  float scale_x, scale_y;

  g_assert (self->factor_z == 1.0);

  if (sit_dihedral_swaps_xy (*out_dihedral))
    {
      scale_x = fabs (self->factor_y);
      scale_y = fabs (self->factor_x);
    }
  else
    {
      scale_x = fabs (self->factor_x);
      scale_y = fabs (self->factor_y);
    }

  if (self->factor_x >= 0)
    {
      if (self->factor_y >= 0)
        dihedral = SIT_DIHEDRAL_NORMAL;
      else
        dihedral = SIT_DIHEDRAL_FLIPPED_180;
    }
  else
    {
      if (self->factor_y >= 0)
        dihedral = SIT_DIHEDRAL_FLIPPED;
      else
        dihedral = SIT_DIHEDRAL_180;
    }

  *out_dihedral = sit_dihedral_combine (dihedral, *out_dihedral);
  *out_scale_x *= scale_x;
  *out_scale_y *= scale_y;
}

static void
sit_scale_transform_apply_affine (SitTransform *transform,
                                  float        *out_scale_x,
                                  float        *out_scale_y,
                                  float        *out_dx,
                                  float        *out_dy)
{
  SitScaleTransform *self = (SitScaleTransform *) transform;

  g_assert (self->factor_z == 1.0);

  *out_scale_x *= self->factor_x;
  *out_scale_y *= self->factor_y;
}

static SitTransform *
sit_scale_transform_apply (SitTransform *transform,
                           SitTransform *apply_to)
{
  SitScaleTransform *self = (SitScaleTransform *) transform;

  return sit_transform_scale_3d (apply_to, self->factor_x, self->factor_y, self->factor_z);
}

static SitTransform *
sit_scale_transform_invert (SitTransform *transform,
                            SitTransform *next)
{
  SitScaleTransform *self = (SitScaleTransform *) transform;
  float xinv = 1.f / self->factor_x;
  float yinv = 1.f / self->factor_y;
  float zinv = 1.f / self->factor_z;

  if (isnormal (xinv) && isnormal (yinv) && isnormal (zinv))
    return sit_transform_scale_3d (next, xinv, yinv, zinv);
  else
    return NULL;
}

static gboolean
sit_scale_transform_equal (SitTransform *first_transform,
                           SitTransform *second_transform)
{
  SitScaleTransform *first = (SitScaleTransform *) first_transform;
  SitScaleTransform *second = (SitScaleTransform *) second_transform;

  return first->factor_x == second->factor_x &&
         first->factor_y == second->factor_y &&
         first->factor_z == second->factor_z;
}

static void
sit_scale_transform_print (SitTransform *transform,
                           GString      *string)
{
  SitScaleTransform *self = (SitScaleTransform *) transform;

  if (self->factor_z == 1.0)
    {
      g_string_append (string, "scale(");
      string_append_double (string, self->factor_x);
      if (self->factor_x != self->factor_y)
        {
          g_string_append (string, ", ");
          string_append_double (string, self->factor_y);
        }
      g_string_append (string, ")");
    }
  else
    {
      g_string_append (string, "scale3d(");
      string_append_double (string, self->factor_x);
      g_string_append (string, ", ");
      string_append_double (string, self->factor_y);
      g_string_append (string, ", ");
      string_append_double (string, self->factor_z);
      g_string_append (string, ")");
    }
}

static const SitTransformClass SIT_SCALE_TRANSFORM_CLASS =
{
  sizeof (SitScaleTransform),
  "SitScaleTransform",
  sit_scale_transform_finalize,
  sit_scale_transform_to_matrix,
  sit_scale_transform_apply_2d,
  sit_scale_transform_apply_dihedral,
  sit_scale_transform_apply_affine,
  NULL,
  sit_scale_transform_print,
  sit_scale_transform_apply,
  sit_scale_transform_invert,
  sit_scale_transform_equal,
};

/**
 * sit_transform_scale:
 * @next: (nullable) (transfer full): the next transform
 * @factor_x: scaling factor on the X axis
 * @factor_y: scaling factor on the Y axis
 *
 * Scales @next in 2-dimensional space by the given factors.
 *
 * Use [method@Sit.Transform.scale_3d] to scale in all 3 dimensions.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 **/
SitTransform *
sit_transform_scale (SitTransform *next,
                     float         factor_x,
                     float         factor_y)
{
  return sit_transform_scale_3d (next, factor_x, factor_y, 1.0);
}

/**
 * sit_transform_scale_3d:
 * @next: (nullable) (transfer full): the next transform
 * @factor_x: scaling factor on the X axis
 * @factor_y: scaling factor on the Y axis
 * @factor_z: scaling factor on the Z axis
 *
 * Scales @next by the given factors.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 **/
SitTransform *
sit_transform_scale_3d (SitTransform *next,
                        float         factor_x,
                        float         factor_y,
                        float         factor_z)
{
  SitScaleTransform *result;
  SitFineTransformCategory category;

  if (factor_x == 1 && factor_y == 1 && factor_z == 1)
    return next;

  if (sit_transform_has_class (next, &SIT_SCALE_TRANSFORM_CLASS))
    {
      SitScaleTransform *scale = (SitScaleTransform *) next;
      SitTransform *r = sit_transform_scale_3d (sit_transform_ref (next->next),
                                                scale->factor_x * factor_x,
                                                scale->factor_y * factor_y,
                                                scale->factor_z * factor_z);
      sit_transform_unref (next);
      return r;
    }

  if (factor_z != 1.0f)
    category = SIT_FINE_TRANSFORM_CATEGORY_3D;
  else if (factor_x < 0.0f || factor_y < 0.0f)
    category = SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE;
  else
    category = SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE;

  result = sit_transform_alloc (&SIT_SCALE_TRANSFORM_CLASS,
                                category,
                                next);

  result->factor_x = factor_x;
  result->factor_y = factor_y;
  result->factor_z = factor_z;

  return &result->parent;
}

/* }}} */
/* {{{ PERSPECTIVE */

typedef struct _SitPerspectiveTransform SitPerspectiveTransform;

struct _SitPerspectiveTransform
{
  SitTransform parent;

  float depth;
};

static void
sit_perspective_transform_finalize (SitTransform *self)
{
}

static void
sit_perspective_transform_to_matrix (SitTransform      *transform,
                                     graphene_matrix_t *out_matrix)
{
  SitPerspectiveTransform *self = (SitPerspectiveTransform *) transform;
  float f[16] = { 1.f, 0.f, 0.f,  0.f,
                  0.f, 1.f, 0.f,  0.f,
                  0.f, 0.f, 1.f, self->depth ? -1.f / self->depth : 0.f,
                  0.f, 0.f, 0.f,  1.f };

  graphene_matrix_init_from_float (out_matrix, f);
}


static SitTransform *
sit_perspective_transform_apply (SitTransform *transform,
                                 SitTransform *apply_to)
{
  SitPerspectiveTransform *self = (SitPerspectiveTransform *) transform;

  return sit_transform_perspective (apply_to, self->depth);
}

static SitTransform *
sit_perspective_transform_invert (SitTransform *transform,
                                  SitTransform *next)
{
  SitPerspectiveTransform *self = (SitPerspectiveTransform *) transform;

  return sit_transform_perspective (next, - self->depth);
}

static gboolean
sit_perspective_transform_equal (SitTransform *first_transform,
                                 SitTransform *second_transform)
{
  SitPerspectiveTransform *first = (SitPerspectiveTransform *) first_transform;
  SitPerspectiveTransform *second = (SitPerspectiveTransform *) second_transform;

  return first->depth == second->depth;
}

static void
sit_perspective_transform_print (SitTransform *transform,
                                 GString      *string)
{
  SitPerspectiveTransform *self = (SitPerspectiveTransform *) transform;

  g_string_append (string, "perspective(");
  string_append_double (string, self->depth);
  g_string_append (string, ")");
}

static const SitTransformClass SIT_PERSPECTIVE_TRANSFORM_CLASS =
{
  sizeof (SitPerspectiveTransform),
  "SitPerspectiveTransform",
  sit_perspective_transform_finalize,
  sit_perspective_transform_to_matrix,
  NULL,
  NULL,
  NULL,
  NULL,
  sit_perspective_transform_print,
  sit_perspective_transform_apply,
  sit_perspective_transform_invert,
  sit_perspective_transform_equal,
};

/**
 * sit_transform_perspective:
 * @next: (nullable) (transfer full): the next transform
 * @depth: distance of the z=0 plane. Lower values give a more
 *   flattened pyramid and therefore a more pronounced
 *   perspective effect.
 *
 * Applies a perspective projection transform.
 *
 * This transform scales points in X and Y based on their Z value,
 * scaling points with positive Z values away from the origin, and
 * those with negative Z values towards the origin. Points
 * on the z=0 plane are unchanged.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: The new transform
 */
SitTransform *
sit_transform_perspective (SitTransform *next,
                           float         depth)
{
  SitPerspectiveTransform *result;

  if (sit_transform_has_class (next, &SIT_PERSPECTIVE_TRANSFORM_CLASS))
    {
      SitTransform *r = sit_transform_perspective (sit_transform_ref (next->next),
                                                   ((SitPerspectiveTransform *) next)->depth + depth);
      sit_transform_unref (next);
      return r;
    }

  result = sit_transform_alloc (&SIT_PERSPECTIVE_TRANSFORM_CLASS,
                                SIT_FINE_TRANSFORM_CATEGORY_ANY,
                                next);

  result->depth = depth;

  return &result->parent;
}

/* }}} */
/* {{{ PUBLIC API */

/**
 * sit_transform_ref:
 * @self: (nullable): a transform
 *
 * Acquires a reference on the given transform.
 *
 * Returns: (nullable) (transfer none): the transform with an additional reference
 */
SitTransform *
sit_transform_ref (SitTransform *self)
{
  if (self == NULL)
    return NULL;

  return g_atomic_rc_box_acquire (self);
}

/**
 * sit_transform_unref:
 * @self: (nullable): a transform
 *
 * Releases a reference on the given transform.
 *
 * If the reference was the last, the resources associated to the @self are
 * freed.
 */
void
sit_transform_unref (SitTransform *self)
{
  if (self == NULL)
    return;

  g_atomic_rc_box_release_full (self, (GDestroyNotify) sit_transform_finalize);
}

/**
 * sit_transform_print:
 * @self: (nullable): a transform
 * @string:  The string to print into
 *
 * Converts the transform into a human-readable representation.
 *
 * The result of this function can later be parsed with
 * [func@Sit.Transform.parse].
 */
void
sit_transform_print (SitTransform *self,
                     GString      *string)
{
  g_return_if_fail (string != NULL);

  if (self == NULL)
    {
      g_string_append (string, "none");
      return;
    }

  if (self->next != NULL)
    {
      sit_transform_print (self->next, string);
      g_string_append (string, " ");
    }

  self->transform_class->print (self, string);
}

/**
 * sit_transform_to_string:
 * @self: (nullable): a transform
 *
 * Converts the transform into a human-readable string.
 *
 * The resulting string can be parsed with [func@Sit.Transform.parse].
 *
 * This is a wrapper around [method@Sit.Transform.print].
 *
 * Returns: A new string for @self
 */
char *
sit_transform_to_string (SitTransform *self)
{
  GString *string;

  string = g_string_new ("");

  sit_transform_print (self, string);

  return g_string_free (string, FALSE);
}

/**
 * sit_transform_to_matrix:
 * @self: (nullable): a transform
 * @out_matrix: (out caller-allocates): return location for the matrix
 *
 * Computes the 4x4 matrix for the transform.
 *
 * The previous value of @out_matrix will be ignored.
 */
void
sit_transform_to_matrix (SitTransform      *self,
                         graphene_matrix_t *out_matrix)
{
  graphene_matrix_t m;

  if (self == NULL)
    {
      graphene_matrix_init_identity (out_matrix);
      return;
    }

  sit_transform_to_matrix (self->next, out_matrix);
  self->transform_class->to_matrix (self, &m);
  graphene_matrix_multiply (&m, out_matrix, out_matrix);
}

/**
 * sit_transform_to_2d:
 * @self: a 2D transform
 * @out_xx: (out): return location for the xx member
 * @out_yx: (out): return location for the yx member
 * @out_xy: (out): return location for the xy member
 * @out_yy: (out): return location for the yy member
 * @out_dx: (out): return location for the x0 member
 * @out_dy: (out): return location for the y0 member
 *
 * Converts a transform to a 2D transformation matrix.
 *
 * @self must be a 2D transformation. If you are not
 * sure, use
 *
 *     sit_transform_get_category() >= SIT_TRANSFORM_CATEGORY_2D
 *
 * to check.
 *
 * The returned values are a subset of the full 4x4 matrix that
 * is computed by [method@Sit.Transform.to_matrix] and have the
 * following layout:
 *
 * ```
 *   | xx yx |   |  a  b  0 |
 *   | xy yy | = |  c  d  0 |
 *   | dx dy |   | tx ty  1 |
 * ```
 *
 * This function can be used to convert between a `SitTransform`
 * and a matrix type from other 2D drawing libraries, in particular
 * Cairo.
 */
void
sit_transform_to_2d (SitTransform *self,
                     float        *out_xx,
                     float        *out_yx,
                     float        *out_xy,
                     float        *out_yy,
                     float        *out_dx,
                     float        *out_dy)
{
  *out_xx = 1.0f;
  *out_yx = 0.0f;
  *out_xy = 0.0f;
  *out_yy = 1.0f;
  *out_dx = 0.0f;
  *out_dy = 0.0f;

  if (self == NULL)
    return;

  if (G_UNLIKELY (self->category < SIT_FINE_TRANSFORM_CATEGORY_2D))
    {
      char *s = sit_transform_to_string (self);
      g_warning ("Given transform \"%s\" is not a 2D transform.", s);
      g_free (s);
      return;
    }

  sit_transform_to_2d (self->next,
                       out_xx, out_yx,
                       out_xy, out_yy,
                       out_dx, out_dy);

  self->transform_class->apply_2d (self,
                                   out_xx, out_yx,
                                   out_xy, out_yy,
                                   out_dx, out_dy);
}

/**
 * sit_transform_to_2d_components:
 * @self: a transform
 * @out_skew_x: (out): return location for the skew factor
 *   in the  x direction
 * @out_skew_y: (out): return location for the skew factor
 *   in the  y direction
 * @out_scale_x: (out): return location for the scale
 *   factor in the x direction
 * @out_scale_y: (out): return location for the scale
 *   factor in the y direction
 * @out_angle: (out): return location for the rotation angle
 * @out_dx: (out): return location for the translation
 *   in the x direction
 * @out_dy: (out): return location for the translation
 *   in the y direction
 *
 * Converts a transform to 2D transformation factors.
 *
 * To recreate an equivalent transform from the factors returned
 * by this function, use
 *
 *     sit_transform_skew (
 *         sit_transform_scale (
 *             sit_transform_rotate (
 *                 sit_transform_translate (NULL, &GRAPHENE_POINT_INIT (dx, dy)),
 *                 angle),
 *             scale_x, scale_y),
 *         skew_x, skew_y)
 *
 * @self must be a 2D transformation. If you are not sure, use
 *
 *     sit_transform_get_category() >= SIT_TRANSFORM_CATEGORY_2D
 *
 * to check.
 *
 * Since: 4.6
 */
void
sit_transform_to_2d_components (SitTransform *self,
                                float        *out_skew_x,
                                float        *out_skew_y,
                                float        *out_scale_x,
                                float        *out_scale_y,
                                float        *out_angle,
                                float        *out_dx,
                                float        *out_dy)
{
  float a, b, c, d, e, f;

  sit_transform_to_2d (self, &a, &b, &c, &d, &e, &f);

  *out_dx = e;
  *out_dy = f;

#define sign(f) ((f) < 0 ? -1 : 1)

  if (a != 0 || b != 0)
    {
      float det = a * d - b * c;
      float r = sqrtf (a*a + b*b);

      *out_angle = RAD_TO_DEG (sign (b) * acosf (a / r));
      *out_scale_x = r;
      *out_scale_y = det / r;
      *out_skew_x = RAD_TO_DEG (atanf ((a*c + b*d) / (r*r)));
      *out_skew_y = 0;
    }
  else if (c != 0 || d != 0)
    {
      float det = a * d - b * c;
      float s = sqrtf (c*c + d*d);

      *out_angle = RAD_TO_DEG (G_PI/2 - sign (d) * acosf (-c / s));
      *out_scale_x = det / s;
      *out_scale_y = s;
      *out_skew_x = 0;
      *out_skew_y = RAD_TO_DEG (atanf ((a*c + b*d) / (s*s)));
    }
  else
    {
      *out_angle = 0;
      *out_scale_x = 0;
      *out_scale_y = 0;
      *out_skew_x = 0;
      *out_skew_y = 0;
    }
}

/**
 * sit_transform_to_affine:
 * @self: a transform
 * @out_scale_x: (out): return location for the scale
 *   factor in the x direction
 * @out_scale_y: (out): return location for the scale
 *   factor in the y direction
 * @out_dx: (out): return location for the translation
 *   in the x direction
 * @out_dy: (out): return location for the translation
 *   in the y direction
 *
 * Converts a transform to 2D affine transformation factors.
 *
 * To recreate an equivalent transform from the factors returned
 * by this function, use
 *
 *     sit_transform_scale (
 *         sit_transform_translate (
 *             NULL,
 *             &GRAPHENE_POINT_T (dx, dy)),
 *         sx, sy)
 *
 * @self must be a 2D affine transformation. If you are not
 * sure, use
 *
 *     sit_transform_get_category() >= SIT_TRANSFORM_CATEGORY_2D_AFFINE
 *
 * to check.
 */
void
sit_transform_to_affine (SitTransform *self,
                         float        *out_scale_x,
                         float        *out_scale_y,
                         float        *out_dx,
                         float        *out_dy)
{
  *out_scale_x = 1.0f;
  *out_scale_y = 1.0f;
  *out_dx = 0.0f;
  *out_dy = 0.0f;

  if (self == NULL)
    return;

  if (G_UNLIKELY (self->category < SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE))
    {
      char *s = sit_transform_to_string (self);
      g_warning ("Given transform \"%s\" is not an affine 2D transform.", s);
      g_free (s);
      return;
    }

  sit_transform_to_affine (self->next,
                           out_scale_x, out_scale_y,
                           out_dx, out_dy);

  self->transform_class->apply_affine (self,
                                       out_scale_x, out_scale_y,
                                       out_dx, out_dy);
}

/*<private>
 * sit_transform_to_dihedral:
 * @self: a transform
 * @out_dihedral: (out): return location for the dihedral transform
 * @out_scale_x: (out): return location for the scale
 *   factor in the x direction
 * @out_scale_y: (out): return location for the scale
 *   factor in the y direction
 * @out_dx: (out): return location for the translation
 *   in the x direction
 * @out_dy: (out): return location for the translation
 *   in the y direction
 *
 * Converts a transform to 2D dihedral transformation factors.
 *
 * To recreate an equivalent transform from the factors returned
 * by this function, use
 *
 *     sit_transform_dihedral (
 *         sit_transform_scale (
 *             sit_transform_translate (
 *                 NULL,
 *                 &GRAPHENE_POINT_T (dx, dy)),
 *             sx, sy),
 *         dihedral)
 *
 * @self must be a 2D dihedral transformation. If you are not
 * sure, use
 *
 *     sit_transform_get_fine_category() >= SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL
 *
 * to check.
 */
void
sit_transform_to_dihedral (SitTransform *self,
                           SitDihedral  *out_dihedral,
                           float        *out_scale_x,
                           float        *out_scale_y,
                           float        *out_dx,
                           float        *out_dy)
{
  if (self == NULL)
    {
      *out_dihedral = SIT_DIHEDRAL_NORMAL;
      *out_scale_x = 1.0f;
      *out_scale_y = 1.0f;
      *out_dx = 0.0f;
      *out_dy = 0.0f;
      return;
    }

  g_assert (self->category >= SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL);

  sit_transform_to_dihedral (self->next,
                             out_dihedral,
                             out_scale_x, out_scale_y,
                             out_dx, out_dy);

  self->transform_class->apply_dihedral (self,
                                         out_dihedral,
                                         out_scale_x, out_scale_y,
                                         out_dx, out_dy);
}

/*< private >
 * sit_transform_dihedral:
 * @next: (nullable) (transfer full): the next transform
 * @dihedral: dihedral tansform to apply
 *
 * Applies a dihedral transform to @next.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 **/
SitTransform *
sit_transform_dihedral (SitTransform *next,
                        SitDihedral   dihedral)
{
  int rotate = dihedral & 3;
  int flip = dihedral & 4;

  if (flip)
    next = sit_transform_scale (next, -1.0, 1.0);

  if (rotate)
    next = sit_transform_rotate (next, rotate * 90.0f);

  return next;
}

/**
 * sit_transform_to_translate:
 * @self: a transform
 * @out_dx: (out): return location for the translation
 *   in the x direction
 * @out_dy: (out): return location for the translation
 *   in the y direction
 *
 * Converts a transform to a translation operation.
 *
 * @self must be a 2D transformation. If you are not
 * sure, use
 *
 *     sit_transform_get_category() >= SIT_TRANSFORM_CATEGORY_2D_TRANSLATE
 *
 * to check.
 */
void
sit_transform_to_translate (SitTransform *self,
                            float        *out_dx,
                            float        *out_dy)
{
  *out_dx = 0.0f;
  *out_dy = 0.0f;

  if (self == NULL)
    return;

  if (G_UNLIKELY (self->category < SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE))
    {
      char *s = sit_transform_to_string (self);
      g_warning ("Given transform \"%s\" is not an affine 2D translation.", s);
      g_free (s);

      return;
    }

  sit_transform_to_translate (self->next, out_dx, out_dy);

  self->transform_class->apply_translate (self, out_dx, out_dy);
}

/**
 * sit_transform_transform:
 * @next: (nullable) (transfer full): transform to apply @other to
 * @other: (nullable):  transform to apply
 *
 * Applies all the operations from @other to @next.
 *
 * This function consumes @next. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The new transform
 */
SitTransform *
sit_transform_transform (SitTransform *next,
                         SitTransform *other)
{
  if (other == NULL)
    return next;

  if (next == NULL)
    return sit_transform_ref (other);

  if (sit_transform_is_identity (next))
    {
      /* ref before unref to avoid catastrophe when other == next */
      other = sit_transform_ref (other);
      sit_transform_unref (next);
      return other;
    }

  next = sit_transform_transform (next, other->next);
  return other->transform_class->apply (other, next);
}

/**
 * sit_transform_invert:
 * @self: (nullable) (transfer full): transform to invert
 *
 * Inverts the given transform.
 *
 * If @self is not invertible, `NULL` is returned.
 * Note that inverting `NULL` also returns `NULL`, which is
 * the correct inverse of `NULL`. If you need to differentiate
 * between those cases, you should check @self is not `NULL`
 * before calling this function.
 *
 * This function consumes @self. Use [method@Sit.Transform.ref] first
 * if you want to keep it around.
 *
 * Returns: (nullable): The inverted transform
 */
SitTransform *
sit_transform_invert (SitTransform *self)
{
  SitTransform *result = NULL;
  SitTransform *cur;

  for (cur = self; cur; cur = cur->next)
    {
      result = cur->transform_class->invert (cur, result);
      if (result == NULL)
        break;
    }

  sit_transform_unref (self);

  return result;
}

/**
 * sit_transform_equal:
 * @first: (nullable): the first transform
 * @second: (nullable): the second transform
 *
 * Checks two transforms for equality.
 *
 * Returns: true if the two transforms perform the same operation
 */
gboolean
sit_transform_equal (SitTransform *first,
                     SitTransform *second)
{
  if (first == second)
    return TRUE;

  if (first == NULL)
    return sit_transform_is_identity (second);

  if (second == NULL)
    return sit_transform_is_identity (first);

  if (first->transform_class != second->transform_class)
    return FALSE;

  if (!sit_transform_equal (first->next, second->next))
    return FALSE;

  return first->transform_class->equal (first, second);
}

/**
 * sit_transform_get_category:
 * @self: (nullable): a transform
 *
 * Returns the category this transform belongs to.
 *
 * Returns: The category of the transform
 **/
SitTransformCategory
sit_transform_get_category (SitTransform *self)
{
  if (self == NULL)
    return SIT_TRANSFORM_CATEGORY_IDENTITY;

  switch (self->category)
    {
      case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
        return SIT_TRANSFORM_CATEGORY_UNKNOWN;

      case SIT_FINE_TRANSFORM_CATEGORY_ANY:
        return SIT_TRANSFORM_CATEGORY_ANY;

      case SIT_FINE_TRANSFORM_CATEGORY_3D:
        return SIT_TRANSFORM_CATEGORY_3D;

      case SIT_FINE_TRANSFORM_CATEGORY_2D:
      case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
        return SIT_TRANSFORM_CATEGORY_2D;

      case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
      case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
        return SIT_TRANSFORM_CATEGORY_2D_AFFINE;

      case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
        return SIT_TRANSFORM_CATEGORY_2D_TRANSLATE;

      case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
        return SIT_TRANSFORM_CATEGORY_IDENTITY;

      default:
        g_return_val_if_reached (SIT_TRANSFORM_CATEGORY_UNKNOWN);
    }
}

/**
 * sit_transform_new: (constructor):
 *
 * Creates a new identity transform.
 *
 * This function is meant to be used by language
 * bindings. For C code, this is equivalent to using `NULL`.
 *
 * Returns: A new identity transform
 */
SitTransform *
sit_transform_new (void)
{
  return sit_transform_alloc (&SIT_IDENTITY_TRANSFORM_CLASS, SIT_FINE_TRANSFORM_CATEGORY_IDENTITY, NULL);
}

/**
 * sit_transform_transform_bounds:
 * @self: a transform
 * @rect: the rectangle to transform
 * @out_rect: (out caller-allocates): return location for the bounds
 *   of the transformed rectangle
 *
 * Transforms a rectangle using the given transform.
 *
 * The result is the bounding box containing the coplanar quad.
 *
 * The input and output rect may point to the same rectangle.
 */
void
sit_transform_transform_bounds (SitTransform          *self,
                                const graphene_rect_t *rect,
                                graphene_rect_t       *out_rect)
{
  switch (sit_transform_get_fine_category (self))
    {
    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
      graphene_rect_init_from_rect (out_rect, rect);
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      {
        float dx, dy;

        sit_transform_to_translate (self, &dx, &dy);
        graphene_rect_init (out_rect,
                            rect->origin.x + dx,
                            rect->origin.y + dy,
                            rect->size.width,
                            rect->size.height);
      }
    break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
      {
        float dx, dy, scale_x, scale_y;

        sit_transform_to_affine (self, &scale_x, &scale_y, &dx, &dy);

        graphene_rect_init (out_rect,
                            (rect->origin.x * scale_x) + dx,
                            (rect->origin.y * scale_y) + dy,
                            rect->size.width * scale_x,
                            rect->size.height * scale_y);
      }
    break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
      {
        SitDihedral dihedral;
        float dx, dy, scale_x, scale_y;

        sit_transform_to_dihedral (self, &dihedral, &scale_x, &scale_y, &dx, &dy);

        sit_rect_dihedral (rect, dihedral, out_rect);
        graphene_rect_init (out_rect,
                            (out_rect->origin.x * scale_x) + dx,
                            (out_rect->origin.y * scale_y) + dy,
                            out_rect->size.width * scale_x,
                            out_rect->size.height * scale_y);
      }
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D:
    default:
      {
        graphene_matrix_t mat;

        sit_transform_to_matrix (self, &mat);
        sit_matrix_transform_bounds (&mat, rect, out_rect);
      }
      break;
    }
}

/**
 * sit_transform_transform_point:
 * @self: a transform
 * @point: the point to transform
 * @out_point: (out caller-allocates): return location for
 *   the transformed point
 *
 * Transforms a point using the given transform.
 */
void
sit_transform_transform_point (SitTransform           *self,
                               const graphene_point_t *point,
                               graphene_point_t       *out_point)
{
  switch (sit_transform_get_fine_category (self))
    {
    case SIT_FINE_TRANSFORM_CATEGORY_IDENTITY:
      *out_point = *point;
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_TRANSLATE:
      {
        float dx, dy;

        sit_transform_to_translate (self, &dx, &dy);
        out_point->x = point->x + dx;
        out_point->y = point->y + dy;
      }
    break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_AFFINE:
    case SIT_FINE_TRANSFORM_CATEGORY_2D_NEGATIVE_AFFINE:
      {
        float dx, dy, scale_x, scale_y;

        sit_transform_to_affine (self, &scale_x, &scale_y, &dx, &dy);

        out_point->x = (point->x * scale_x) + dx;
        out_point->y = (point->y * scale_y) + dy;
      }
    break;

    case SIT_FINE_TRANSFORM_CATEGORY_2D_DIHEDRAL:
      {
        SitDihedral dihedral;
        float xx, xy, yx, yy, dx, dy, scale_x, scale_y;

        sit_transform_to_dihedral (self, &dihedral, &scale_x, &scale_y, &dx, &dy);
        sit_dihedral_get_mat2 (dihedral, &xx, &xy, &yx, &yy);

        *out_point = GRAPHENE_POINT_INIT ((xx * point->x + xy * point->y) * scale_x + dx,
                                          (yx * point->x + yy * point->y) * scale_y + dy);
      }
      break;

    case SIT_FINE_TRANSFORM_CATEGORY_UNKNOWN:
    case SIT_FINE_TRANSFORM_CATEGORY_ANY:
    case SIT_FINE_TRANSFORM_CATEGORY_3D:
    case SIT_FINE_TRANSFORM_CATEGORY_2D:
    default:
      {
        graphene_matrix_t mat;

        sit_transform_to_matrix (self, &mat);
        sit_matrix_transform_point (&mat, point, out_point);
      }
      break;
    }
}

static guint
sit_transform_parse_float (SitCssParser *parser,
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
sit_transform_parse_scale (SitCssParser *parser,
                           guint         n,
                           gpointer      data)
{
  float *f = data;
  double d;

  if (!sit_css_parser_consume_number (parser, &d))
    return 0;

  f[n] = d;
  f[1] = d;
  return 1;
}

gboolean
sit_transform_parser_parse (SitCssParser  *parser,
                            SitTransform **out_transform)
{
  const SitCssToken *token;
  SitTransform *transform = NULL;
  float f[16] = { 0, };
  gboolean parsed_something = FALSE;

  token = sit_css_parser_get_token (parser);
  if (sit_css_token_is_ident (token, "none"))
    {
      sit_css_parser_consume_token (parser);
      *out_transform = NULL;
      return TRUE;
    }

  while (TRUE)
    {
      if (sit_css_token_is_function (token, "matrix"))
        {
          graphene_matrix_t matrix;
          if (!sit_css_parser_consume_function (parser, 6, 6, sit_transform_parse_float, f))
            goto fail;

          graphene_matrix_init_from_2d (&matrix, f[0], f[1], f[2], f[3], f[4], f[5]);
          transform = sit_transform_matrix_with_category (transform,
                                                          &matrix,
                                                          SIT_FINE_TRANSFORM_CATEGORY_2D);
        }
      else if (sit_css_token_is_function (token, "matrix3d"))
        {
          graphene_matrix_t matrix;
          if (!sit_css_parser_consume_function (parser, 16, 16, sit_transform_parse_float, f))
            goto fail;

          graphene_matrix_init_from_float (&matrix, f);
          transform = sit_transform_matrix (transform, &matrix);
        }
      else if (sit_css_token_is_function (token, "perspective"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_perspective (transform, f[0]);
        }
      else if (sit_css_token_is_function (token, "rotate") ||
               sit_css_token_is_function (token, "rotateZ"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_rotate (transform, f[0]);
        }
      else if (sit_css_token_is_function (token, "rotate3d"))
        {
          graphene_vec3_t axis;

          if (!sit_css_parser_consume_function (parser, 4, 4, sit_transform_parse_float, f))
            goto fail;

          graphene_vec3_init (&axis, f[0], f[1], f[2]);
          transform = sit_transform_rotate_3d (transform, f[3], &axis);
        }
      else if (sit_css_token_is_function (token, "rotateX"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_rotate_3d (transform, f[0], graphene_vec3_x_axis ());
        }
      else if (sit_css_token_is_function (token, "rotateY"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_rotate_3d (transform, f[0], graphene_vec3_y_axis ());
        }
      else if (sit_css_token_is_function (token, "scale"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 2, sit_transform_parse_scale, f))
            goto fail;

          transform = sit_transform_scale (transform, f[0], f[1]);
        }
      else if (sit_css_token_is_function (token, "scale3d"))
        {
          if (!sit_css_parser_consume_function (parser, 3, 3, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_scale_3d (transform, f[0], f[1], f[2]);
        }
      else if (sit_css_token_is_function (token, "scaleX"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_scale (transform, f[0], 1.f);
        }
      else if (sit_css_token_is_function (token, "scaleY"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_scale (transform, 1.f, f[0]);
        }
      else if (sit_css_token_is_function (token, "scaleZ"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_scale_3d (transform, 1.f, 1.f, f[0]);
        }
      else if (sit_css_token_is_function (token, "translate"))
        {
          f[1] = 0.f;
          if (!sit_css_parser_consume_function (parser, 1, 2, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (f[0], f[1]));
        }
      else if (sit_css_token_is_function (token, "translate3d"))
        {
          if (!sit_css_parser_consume_function (parser, 3, 3, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_translate_3d (transform, &GRAPHENE_POINT3D_INIT (f[0], f[1], f[2]));
        }
      else if (sit_css_token_is_function (token, "translateX"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (f[0], 0.f));
        }
      else if (sit_css_token_is_function (token, "translateY"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (0.f, f[0]));
        }
      else if (sit_css_token_is_function (token, "translateZ"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_translate_3d (transform, &GRAPHENE_POINT3D_INIT (0.f, 0.f, f[0]));
        }
      else if (sit_css_token_is_function (token, "skew"))
        {
          if (!sit_css_parser_consume_function (parser, 2, 2, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_skew (transform, f[0], f[1]);
        }
      else if (sit_css_token_is_function (token, "skewX"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_skew (transform, f[0], 0);
        }
      else if (sit_css_token_is_function (token, "skewY"))
        {
          if (!sit_css_parser_consume_function (parser, 1, 1, sit_transform_parse_float, f))
            goto fail;

          transform = sit_transform_skew (transform, 0, f[0]);
        }
      else
        {
          break;
        }

      parsed_something = TRUE;
      token = sit_css_parser_get_token (parser);
    }

  if (!parsed_something)
    {
      sit_css_parser_error_syntax (parser, "Expected a transform");
      goto fail;
    }

  *out_transform = transform;
  return TRUE;

fail:
  sit_transform_unref (transform);
  *out_transform = NULL;
  return FALSE;
}

/**
 * sit_transform_parse:
 * @string: the string to parse
 * @out_transform: (out): return location for the transform
 *
 * Parses a given into a transform.
 *
 * Strings printed via [method@Sit.Transform.to_string]
 * can be read in again successfully using this function.
 *
 * If @string does not describe a valid transform, false
 * is returned and `NULL` is put in @out_transform.
 *
 * Returns: true if @string described a valid transform
 */
gboolean
sit_transform_parse (const char    *string,
                     SitTransform **out_transform)
{
  SitCssParser *parser;
  GBytes *bytes;
  gboolean result;

  g_return_val_if_fail (string != NULL, FALSE);
  g_return_val_if_fail (out_transform != NULL, FALSE);

  bytes = g_bytes_new_static (string, strlen (string));
  parser = sit_css_parser_new_for_bytes (bytes, NULL, NULL, NULL, NULL);

  result = sit_transform_parser_parse (parser, out_transform);

  if (result && !sit_css_parser_has_token (parser, SIT_CSS_TOKEN_EOF))
    {
      g_clear_pointer (out_transform, sit_transform_unref);
      result = FALSE;
    }
  sit_css_parser_unref (parser);
  g_bytes_unref (bytes);

  return result;
}

/* Some of the graphene_matrix_transform apis yield unexpected
 * results with projective matrices, since they silently drop
 * the w component, so we provide working alternatives here.
 */
void
sit_matrix_transform_point (const graphene_matrix_t *m,
                            const graphene_point_t  *p,
                            graphene_point_t        *res)
{
  graphene_vec4_t vec4;
  float w;

  graphene_vec4_init (&vec4, p->x, p->y, 0.0f, 1.0f);
  graphene_matrix_transform_vec4 (m, &vec4, &vec4);

  w = graphene_vec4_get_w (&vec4);
  res->x = graphene_vec4_get_x (&vec4) / w;
  res->y = graphene_vec4_get_y (&vec4) / w;
}

void
sit_matrix_transform_point3d (const graphene_matrix_t  *m,
                              const graphene_point3d_t *p,
                              graphene_point3d_t       *res)
{
  graphene_vec4_t vec4;
  float w;

  graphene_vec4_init (&vec4, p->x, p->y, 0.0f, 1.0f);
  graphene_matrix_transform_vec4 (m, &vec4, &vec4);

  w = graphene_vec4_get_w (&vec4);
  res->x = graphene_vec4_get_x (&vec4) / w;
  res->y = graphene_vec4_get_y (&vec4) / w;
  res->z = graphene_vec4_get_z (&vec4) / w;
}

void
sit_matrix_transform_rect (const graphene_matrix_t *m,
                           const graphene_rect_t   *r,
                           graphene_quad_t         *res)
{
  graphene_point_t ret[4];
  graphene_rect_t rr;

  graphene_rect_normalize_r (r, &rr);

#define TRANSFORM_POINT(matrix, rect, corner, out_p)   do {\
  graphene_vec4_t __s; \
  graphene_point_t __p; \
  float w; \
  graphene_rect_get_ ## corner (rect, &__p); \
  graphene_vec4_init (&__s, __p.x, __p.y, 0.f, 1.f); \
  graphene_matrix_transform_vec4 (matrix, &__s, &__s); \
  w = graphene_vec4_get_w (&__s); \
  out_p.x = graphene_vec4_get_x (&__s) / w; \
  out_p.y = graphene_vec4_get_y (&__s) / w;           } while (0)

  TRANSFORM_POINT (m, &rr, top_left, ret[0]);
  TRANSFORM_POINT (m, &rr, top_right, ret[1]);
  TRANSFORM_POINT (m, &rr, bottom_right, ret[2]);
  TRANSFORM_POINT (m, &rr, bottom_left, ret[3]);

#undef TRANSFORM_POINT

  graphene_quad_init (res, &ret[0], &ret[1], &ret[2], &ret[3]);
}
void
sit_matrix_transform_bounds (const graphene_matrix_t *m,
                             const graphene_rect_t   *r,
                             graphene_rect_t         *res)
{
  graphene_quad_t q;

  sit_matrix_transform_rect (m, r, &q);
  graphene_quad_bounds (&q, res);
}

/* }}} */

/* vim:set foldmethod=marker: */
