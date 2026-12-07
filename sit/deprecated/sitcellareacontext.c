/* sitcellareacontext.c
 *
 * Copyright (C) 2010 Openismus GmbH
 *
 * Authors:
 *      Tristan Van Berkom <tristanvb@openismus.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/**
 * SitCellAreaContext:
 *
 * Stores geometrical information for a series of rows in a SitCellArea
 *
 * The `SitCellAreaContext` object is created by a given `SitCellArea`
 * implementation via its `SitCellAreaClass.create_context()` virtual
 * method and is used to store cell sizes and alignments for a series of
 * `SitTreeModel` rows that are requested and rendered in the same context.
 *
 * `SitCellLayout` widgets can create any number of contexts in which to
 * request and render groups of data rows. However, it’s important that the
 * same context which was used to request sizes for a given `SitTreeModel`
 * row also be used for the same row when calling other `SitCellArea` APIs
 * such as sit_cell_area_render() and sit_cell_area_event().
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */

#include "config.h"
#include "sitmarshalers.h"
#include "sitcellareacontext.h"
#include "sitprivate.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/* GObjectClass */
static void sit_cell_area_context_dispose       (GObject            *object);
static void sit_cell_area_context_get_property  (GObject            *object,
                                                 guint               prop_id,
                                                 GValue             *value,
                                                 GParamSpec         *pspec);
static void sit_cell_area_context_set_property  (GObject            *object,
                                                 guint               prop_id,
                                                 const GValue       *value,
                                                 GParamSpec         *pspec);

/* SitCellAreaContextClass */
static void sit_cell_area_context_real_reset    (SitCellAreaContext *context);
static void sit_cell_area_context_real_allocate (SitCellAreaContext *context,
                                                 int                 width,
                                                 int                 height);

typedef struct _SitCellAreaContextPrivate SitCellAreaContextPrivate;
struct _SitCellAreaContextPrivate
{
  SitCellArea *cell_area;

  int          min_width;
  int          nat_width;
  int          min_height;
  int          nat_height;
  int          alloc_width;
  int          alloc_height;
};

enum {
  PROP_0,
  PROP_CELL_AREA,
  PROP_MIN_WIDTH,
  PROP_NAT_WIDTH,
  PROP_MIN_HEIGHT,
  PROP_NAT_HEIGHT
};

G_DEFINE_TYPE_WITH_PRIVATE (SitCellAreaContext, sit_cell_area_context, G_TYPE_OBJECT)

static void
sit_cell_area_context_init (SitCellAreaContext *context)
{
}

static void
sit_cell_area_context_class_init (SitCellAreaContextClass *class)
{
  GObjectClass     *object_class = G_OBJECT_CLASS (class);

  /* GObjectClass */
  object_class->dispose      = sit_cell_area_context_dispose;
  object_class->get_property = sit_cell_area_context_get_property;
  object_class->set_property = sit_cell_area_context_set_property;

  /* SitCellAreaContextClass */
  class->reset    = sit_cell_area_context_real_reset;
  class->allocate = sit_cell_area_context_real_allocate;

  /**
   * SitCellAreaContext:area:
   *
   * The `SitCellArea` this context was created by
   *
   * Deprecated: 4.10: This object will be removed in GTK 5
   */
  g_object_class_install_property (object_class,
                                   PROP_CELL_AREA,
                                   g_param_spec_object ("area", NULL, NULL,
                                                        SIT_TYPE_CELL_AREA,
                                                        SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));

  /**
   * SitCellAreaContext:minimum-width:
   *
   * The minimum width for the `SitCellArea` in this context
   * for all `SitTreeModel` rows that this context was requested
   * for using sit_cell_area_get_preferred_width().
   *
   * Deprecated: 4.10: This object will be removed in GTK 5
   */
  g_object_class_install_property (object_class,
                                   PROP_MIN_WIDTH,
                                   g_param_spec_int ("minimum-width", NULL, NULL,
                                                     -1, G_MAXINT, -1,
                                                     SIT_PARAM_READABLE));

  /**
   * SitCellAreaContext:natural-width:
   *
   * The natural width for the `SitCellArea` in this context
   * for all `SitTreeModel` rows that this context was requested
   * for using sit_cell_area_get_preferred_width().
   *
   * Deprecated: 4.10: This object will be removed in GTK 5
   */
  g_object_class_install_property (object_class,
                                   PROP_NAT_WIDTH,
                                   g_param_spec_int ("natural-width", NULL, NULL,
                                                     -1, G_MAXINT, -1,
                                                     SIT_PARAM_READABLE));

  /**
   * SitCellAreaContext:minimum-height:
   *
   * The minimum height for the `SitCellArea` in this context
   * for all `SitTreeModel` rows that this context was requested
   * for using sit_cell_area_get_preferred_height().
   *
   * Deprecated: 4.10: This object will be removed in GTK 5
   */
  g_object_class_install_property (object_class,
                                   PROP_MIN_HEIGHT,
                                   g_param_spec_int ("minimum-height", NULL, NULL,
                                                     -1, G_MAXINT, -1,
                                                     SIT_PARAM_READABLE));

  /**
   * SitCellAreaContext:natural-height:
   *
   * The natural height for the `SitCellArea` in this context
   * for all `SitTreeModel` rows that this context was requested
   * for using sit_cell_area_get_preferred_height().
   *
   * Deprecated: 4.10: This object will be removed in GTK 5
   */
  g_object_class_install_property (object_class,
                                   PROP_NAT_HEIGHT,
                                   g_param_spec_int ("natural-height", NULL, NULL,
                                                     -1, G_MAXINT, -1,
                                                     SIT_PARAM_READABLE));
}

/*************************************************************
 *                      GObjectClass                         *
 *************************************************************/
static void
sit_cell_area_context_dispose (GObject *object)
{
  SitCellAreaContext        *context = SIT_CELL_AREA_CONTEXT (object);
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  if (priv->cell_area)
    {
      g_object_unref (priv->cell_area);

      priv->cell_area = NULL;
    }

  G_OBJECT_CLASS (sit_cell_area_context_parent_class)->dispose (object);
}

static void
sit_cell_area_context_set_property (GObject      *object,
                                    guint         prop_id,
                                    const GValue *value,
                                    GParamSpec   *pspec)
{
  SitCellAreaContext        *context = SIT_CELL_AREA_CONTEXT (object);
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  switch (prop_id)
    {
    case PROP_CELL_AREA:
      priv->cell_area = g_value_dup_object (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_cell_area_context_get_property (GObject     *object,
                                    guint        prop_id,
                                    GValue      *value,
                                    GParamSpec  *pspec)
{
  SitCellAreaContext        *context = SIT_CELL_AREA_CONTEXT (object);
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  switch (prop_id)
    {
    case PROP_CELL_AREA:
      g_value_set_object (value, priv->cell_area);
      break;
    case PROP_MIN_WIDTH:
      g_value_set_int (value, priv->min_width);
      break;
    case PROP_NAT_WIDTH:
      g_value_set_int (value, priv->nat_width);
      break;
    case PROP_MIN_HEIGHT:
      g_value_set_int (value, priv->min_height);
      break;
    case PROP_NAT_HEIGHT:
      g_value_set_int (value, priv->nat_height);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

/*************************************************************
 *                    SitCellAreaContextClass                *
 *************************************************************/
static void
sit_cell_area_context_real_reset (SitCellAreaContext *context)
{
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  g_object_freeze_notify (G_OBJECT (context));

  if (priv->min_width != 0)
    {
      priv->min_width = 0;
      g_object_notify (G_OBJECT (context), "minimum-width");
    }

  if (priv->nat_width != 0)
    {
      priv->nat_width = 0;
      g_object_notify (G_OBJECT (context), "natural-width");
    }

  if (priv->min_height != 0)
    {
      priv->min_height = 0;
      g_object_notify (G_OBJECT (context), "minimum-height");
    }

  if (priv->nat_height != 0)
    {
      priv->nat_height = 0;
      g_object_notify (G_OBJECT (context), "natural-height");
    }

  priv->alloc_width  = 0;
  priv->alloc_height = 0;

  g_object_thaw_notify (G_OBJECT (context));
}

static void
sit_cell_area_context_real_allocate (SitCellAreaContext *context,
                                     int                 width,
                                     int                 height)
{
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  priv->alloc_width  = width;
  priv->alloc_height = height;
}

/*************************************************************
 *                            API                            *
 *************************************************************/
/**
 * sit_cell_area_context_get_area:
 * @context: a `SitCellAreaContext`
 *
 * Fetches the `SitCellArea` this @context was created by.
 *
 * This is generally unneeded by layouting widgets; however,
 * it is important for the context implementation itself to
 * fetch information about the area it is being used for.
 *
 * For instance at `SitCellAreaContextClass.allocate()` time
 * it’s important to know details about any cell spacing
 * that the `SitCellArea` is configured with in order to
 * compute a proper allocation.
 *
 * Returns: (transfer none): the `SitCellArea` this context was created by.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
SitCellArea *
sit_cell_area_context_get_area (SitCellAreaContext *context)
{
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  g_return_val_if_fail (SIT_IS_CELL_AREA_CONTEXT (context), NULL);

  return priv->cell_area;
}

/**
 * sit_cell_area_context_reset:
 * @context: a `SitCellAreaContext`
 *
 * Resets any previously cached request and allocation
 * data.
 *
 * When underlying `SitTreeModel` data changes its
 * important to reset the context if the content
 * size is allowed to shrink. If the content size
 * is only allowed to grow (this is usually an option
 * for views rendering large data stores as a measure
 * of optimization), then only the row that changed
 * or was inserted needs to be (re)requested with
 * sit_cell_area_get_preferred_width().
 *
 * When the new overall size of the context requires
 * that the allocated size changes (or whenever this
 * allocation changes at all), the variable row
 * sizes need to be re-requested for every row.
 *
 * For instance, if the rows are displayed all with
 * the same width from top to bottom then a change
 * in the allocated width necessitates a recalculation
 * of all the displayed row heights using
 * sit_cell_area_get_preferred_height_for_width().
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_reset (SitCellAreaContext *context)
{
  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  SIT_CELL_AREA_CONTEXT_GET_CLASS (context)->reset (context);
}

/**
 * sit_cell_area_context_allocate:
 * @context: a `SitCellAreaContext`
 * @width: the allocated width for all `SitTreeModel` rows rendered
 *   with @context, or -1
 * @height: the allocated height for all `SitTreeModel` rows rendered
 *   with @context, or -1
 *
 * Allocates a width and/or a height for all rows which are to be
 * rendered with @context.
 *
 * Usually allocation is performed only horizontally or sometimes
 * vertically since a group of rows are usually rendered side by
 * side vertically or horizontally and share either the same width
 * or the same height. Sometimes they are allocated in both horizontal
 * and vertical orientations producing a homogeneous effect of the
 * rows. This is generally the case for `SitTreeView` when
 * `SitTreeView:fixed-height-mode` is enabled.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_allocate (SitCellAreaContext *context,
                                int                 width,
                                int                 height)
{
  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  SIT_CELL_AREA_CONTEXT_GET_CLASS (context)->allocate (context, width, height);
}

/**
 * sit_cell_area_context_get_preferred_width:
 * @context: a `SitCellAreaContext`
 * @minimum_width: (out) (optional): location to store the minimum width
 * @natural_width: (out) (optional): location to store the natural width
 *
 * Gets the accumulative preferred width for all rows which have been
 * requested with this context.
 *
 * After sit_cell_area_context_reset() is called and/or before ever
 * requesting the size of a `SitCellArea`, the returned values are 0.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_get_preferred_width (SitCellAreaContext *context,
                                           int                *minimum_width,
                                           int                *natural_width)
{
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  if (minimum_width)
    *minimum_width = priv->min_width;

  if (natural_width)
    *natural_width = priv->nat_width;
}

/**
 * sit_cell_area_context_get_preferred_height:
 * @context: a `SitCellAreaContext`
 * @minimum_height: (out) (optional): location to store the minimum height
 * @natural_height: (out) (optional): location to store the natural height
 *
 * Gets the accumulative preferred height for all rows which have been
 * requested with this context.
 *
 * After sit_cell_area_context_reset() is called and/or before ever
 * requesting the size of a `SitCellArea`, the returned values are 0.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_get_preferred_height (SitCellAreaContext *context,
                                            int                *minimum_height,
                                            int                *natural_height)
{
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  if (minimum_height)
    *minimum_height = priv->min_height;

  if (natural_height)
    *natural_height = priv->nat_height;
}

/**
 * sit_cell_area_context_get_preferred_height_for_width:
 * @context: a `SitCellAreaContext`
 * @width: a proposed width for allocation
 * @minimum_height: (out) (optional): location to store the minimum height
 * @natural_height: (out) (optional): location to store the natural height
 *
 * Gets the accumulative preferred height for @width for all rows
 * which have been requested for the same said @width with this context.
 *
 * After sit_cell_area_context_reset() is called and/or before ever
 * requesting the size of a `SitCellArea`, the returned values are -1.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_get_preferred_height_for_width (SitCellAreaContext *context,
                                                      int                 width,
                                                      int                *minimum_height,
                                                      int                *natural_height)
{
  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  if (SIT_CELL_AREA_CONTEXT_GET_CLASS (context)->get_preferred_height_for_width)
    SIT_CELL_AREA_CONTEXT_GET_CLASS (context)->get_preferred_height_for_width (context,
                                                                               width,
                                                                               minimum_height,
                                                                               natural_height);
}

/**
 * sit_cell_area_context_get_preferred_width_for_height:
 * @context: a `SitCellAreaContext`
 * @height: a proposed height for allocation
 * @minimum_width: (out) (optional): location to store the minimum width
 * @natural_width: (out) (optional): location to store the natural width
 *
 * Gets the accumulative preferred width for @height for all rows which
 * have been requested for the same said @height with this context.
 *
 * After sit_cell_area_context_reset() is called and/or before ever
 * requesting the size of a `SitCellArea`, the returned values are -1.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_get_preferred_width_for_height (SitCellAreaContext *context,
                                                      int                 height,
                                                      int                *minimum_width,
                                                      int                *natural_width)
{
  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  if (SIT_CELL_AREA_CONTEXT_GET_CLASS (context)->get_preferred_width_for_height)
    SIT_CELL_AREA_CONTEXT_GET_CLASS (context)->get_preferred_width_for_height (context,
                                                                               height,
                                                                               minimum_width,
                                                                               natural_width);
}

/**
 * sit_cell_area_context_get_allocation:
 * @context: a `SitCellAreaContext`
 * @width: (out) (optional): location to store the allocated width
 * @height: (out) (optional): location to store the allocated height
 *
 * Fetches the current allocation size for @context.
 *
 * If the context was not allocated in width or height, or if the
 * context was recently reset with sit_cell_area_context_reset(),
 * the returned value will be -1.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_get_allocation (SitCellAreaContext *context,
                                      int                *width,
                                      int                *height)
{
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  if (width)
    *width = priv->alloc_width;

  if (height)
    *height = priv->alloc_height;
}

/**
 * sit_cell_area_context_push_preferred_width:
 * @context: a `SitCellAreaContext`
 * @minimum_width: the proposed new minimum width for @context
 * @natural_width: the proposed new natural width for @context
 *
 * Causes the minimum and/or natural width to grow if the new
 * proposed sizes exceed the current minimum and natural width.
 *
 * This is used by `SitCellAreaContext` implementations during
 * the request process over a series of `SitTreeModel` rows to
 * progressively push the requested width over a series of
 * sit_cell_area_get_preferred_width() requests.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_push_preferred_width (SitCellAreaContext *context,
                                            int                 minimum_width,
                                            int                 natural_width)
{
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  g_object_freeze_notify (G_OBJECT (context));

  if (minimum_width > priv->min_width)
    {
      priv->min_width = minimum_width;

      g_object_notify (G_OBJECT (context), "minimum-width");
    }

  if (natural_width > priv->nat_width)
    {
      priv->nat_width = natural_width;

      g_object_notify (G_OBJECT (context), "natural-width");
    }

  g_object_thaw_notify (G_OBJECT (context));
}

/**
 * sit_cell_area_context_push_preferred_height:
 * @context: a `SitCellAreaContext`
 * @minimum_height: the proposed new minimum height for @context
 * @natural_height: the proposed new natural height for @context
 *
 * Causes the minimum and/or natural height to grow if the new
 * proposed sizes exceed the current minimum and natural height.
 *
 * This is used by `SitCellAreaContext` implementations during
 * the request process over a series of `SitTreeModel` rows to
 * progressively push the requested height over a series of
 * sit_cell_area_get_preferred_height() requests.
 *
 * Deprecated: 4.10: This object will be removed in GTK 5
 */
void
sit_cell_area_context_push_preferred_height (SitCellAreaContext *context,
                                             int                 minimum_height,
                                             int                 natural_height)
{
  SitCellAreaContextPrivate *priv = sit_cell_area_context_get_instance_private (context);

  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));

  g_object_freeze_notify (G_OBJECT (context));

  if (minimum_height > priv->min_height)
    {
      priv->min_height = minimum_height;

      g_object_notify (G_OBJECT (context), "minimum-height");
    }

  if (natural_height > priv->nat_height)
    {
      priv->nat_height = natural_height;

      g_object_notify (G_OBJECT (context), "natural-height");
    }

  g_object_thaw_notify (G_OBJECT (context));
}
