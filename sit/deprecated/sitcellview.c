/* gtkellview.c
 * Copyright (C) 2002, 2003  Kristian Rietveld <kris@gtk.org>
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

#include "config.h"

#include "sitcellview.h"

#include "sitbuildable.h"
#include "sitcelllayout.h"
#include "sitcellareabox.h"
#include "sitcellrendererpixbuf.h"
#include "sitcellrenderertext.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"

#include <gobject/gmarshal.h>

#include <string.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitCellView:
 *
 * A widget displaying a single row of a SitTreeModel
 *
 * A `SitCellView` displays a single row of a `SitTreeModel` using a `SitCellArea`
 * and `SitCellAreaContext`. A `SitCellAreaContext` can be provided to the
 * `SitCellView` at construction time in order to keep the cellview in context
 * of a group of cell views, this ensures that the renderers displayed will
 * be properly aligned with each other (like the aligned cells in the menus
 * of `SitComboBox`).
 *
 * `SitCellView` is `SitOrientable` in order to decide in which orientation
 * the underlying `SitCellAreaContext` should be allocated. Taking the `SitComboBox`
 * menu as an example, cellviews should be oriented horizontally if the menus are
 * listed top-to-bottom and thus all share the same width but may have separate
 * individual heights (left-to-right menus should be allocated vertically since
 * they all share the same height but may have variable widths).
 *
 * ## CSS nodes
 *
 * SitCellView has a single CSS node with name cellview.
 *
 * Deprecated: 4.10: List views use widgets to display their contents.
 *   You can use [class@Sit.Box] instead
 */

static void        sit_cell_view_constructed              (GObject          *object);
static void        sit_cell_view_get_property             (GObject          *object,
                                                           guint             param_id,
                                                           GValue           *value,
                                                           GParamSpec       *pspec);
static void        sit_cell_view_set_property             (GObject          *object,
                                                           guint             param_id,
                                                           const GValue     *value,
                                                           GParamSpec       *pspec);
static void        sit_cell_view_finalize                 (GObject          *object);
static void        sit_cell_view_dispose                  (GObject          *object);
static void        sit_cell_view_size_allocate            (SitWidget        *widget,
                                                           int               width,
                                                           int               height,
                                                           int               baseline);
static void        sit_cell_view_snapshot                 (SitWidget        *widget,
                                                           SitSnapshot      *snapshot);
static void        sit_cell_view_set_value                (SitCellView     *cell_view,
                                                           SitCellRenderer *renderer,
                                                           const char      *property,
                                                           GValue          *value);
static void        sit_cell_view_set_cell_data            (SitCellView      *cell_view);

/* celllayout */
static void        sit_cell_view_cell_layout_init         (SitCellLayoutIface *iface);
static SitCellArea *sit_cell_view_cell_layout_get_area         (SitCellLayout         *layout);


/* buildable */
static void        sit_cell_view_buildable_init             (SitBuildableIface  *iface);
static gboolean    sit_cell_view_buildable_custom_tag_start (SitBuildable       *buildable,
                                                             SitBuilder         *builder,
                                                             GObject            *child,
                                                             const char         *tagname,
                                                             SitBuildableParser *parser,
                                                             gpointer           *data);
static void        sit_cell_view_buildable_custom_tag_end   (SitBuildable       *buildable,
                                                             SitBuilder         *builder,
                                                             GObject            *child,
                                                             const char         *tagname,
                                                             gpointer            data);

static SitSizeRequestMode sit_cell_view_get_request_mode       (SitWidget             *widget);
static void sit_cell_view_measure (SitWidget      *widget,
                                   SitOrientation  orientation,
                                   int             for_size,
                                   int            *minimum,
                                   int            *natural,
                                   int            *minimum_baseline,
                                   int            *natural_baseline);
static void       context_size_changed_cb                      (SitCellAreaContext   *context,
								GParamSpec           *pspec,
								SitWidget            *view);
static void       row_changed_cb                               (SitTreeModel         *model,
								SitTreePath          *path,
								SitTreeIter          *iter,
								SitCellView          *view);

typedef struct _SitCellViewClass        SitCellViewClass;
typedef struct _SitCellViewPrivate      SitCellViewPrivate;

struct _SitCellView
{
  SitWidget parent_instance;
};

struct _SitCellViewClass
{
  SitWidgetClass parent_class;
};

struct _SitCellViewPrivate
{
  SitTreeModel        *model;
  SitTreeRowReference *displayed_row;

  SitCellArea         *area;
  SitCellAreaContext  *context;

  gulong               size_changed_id;
  gulong               row_changed_id;

  SitOrientation       orientation;

  guint                draw_sensitive : 1;
  guint                fit_model      : 1;
};

static SitBuildableIface *parent_buildable_iface;

enum
{
  PROP_0,
  PROP_ORIENTATION,
  PROP_MODEL,
  PROP_CELL_AREA,
  PROP_CELL_AREA_CONTEXT,
  PROP_DRAW_SENSITIVE,
  PROP_FIT_MODEL
};

G_DEFINE_TYPE_WITH_CODE (SitCellView, sit_cell_view, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitCellView)
			 G_IMPLEMENT_INTERFACE (SIT_TYPE_CELL_LAYOUT,
						sit_cell_view_cell_layout_init)
			 G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
						sit_cell_view_buildable_init)
			 G_IMPLEMENT_INTERFACE (SIT_TYPE_ORIENTABLE, NULL))

static void
sit_cell_view_class_init (SitCellViewClass *klass)
{
  GObjectClass   *gobject_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  gobject_class->constructed = sit_cell_view_constructed;
  gobject_class->get_property = sit_cell_view_get_property;
  gobject_class->set_property = sit_cell_view_set_property;
  gobject_class->finalize = sit_cell_view_finalize;
  gobject_class->dispose = sit_cell_view_dispose;

  widget_class->snapshot                       = sit_cell_view_snapshot;
  widget_class->size_allocate                  = sit_cell_view_size_allocate;
  widget_class->get_request_mode               = sit_cell_view_get_request_mode;
  widget_class->measure                        = sit_cell_view_measure;

  /* properties */
  g_object_class_override_property (gobject_class, PROP_ORIENTATION, "orientation");

  /**
   * SitCellView:model:
   *
   * The model for cell view
   *
   * since 2.10
   */
  g_object_class_install_property (gobject_class,
				   PROP_MODEL,
				   g_param_spec_object  ("model", NULL, NULL,
							 SIT_TYPE_TREE_MODEL,
							 SIT_PARAM_READWRITE));


  /**
   * SitCellView:cell-area:
   *
   * The `SitCellArea` rendering cells
   *
   * If no area is specified when creating the cell view with sit_cell_view_new_with_context()
   * a horizontally oriented `SitCellArea`Box will be used.
   *
   * since 3.0
   */
   g_object_class_install_property (gobject_class,
                                    PROP_CELL_AREA,
                                    g_param_spec_object ("cell-area", NULL, NULL,
							 SIT_TYPE_CELL_AREA,
							 SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));

  /**
   * SitCellView:cell-area-context:
   *
   * The `SitCellAreaContext` used to compute the geometry of the cell view.
   *
   * A group of cell views can be assigned the same context in order to
   * ensure the sizes and cell alignments match across all the views with
   * the same context.
   *
   * `SitComboBox` menus uses this to assign the same context to all cell views
   * in the menu items for a single menu (each submenu creates its own
   * context since the size of each submenu does not depend on parent
   * or sibling menus).
   *
   * since 3.0
   */
   g_object_class_install_property (gobject_class,
                                    PROP_CELL_AREA_CONTEXT,
                                    g_param_spec_object ("cell-area-context", NULL, NULL,
							 SIT_TYPE_CELL_AREA_CONTEXT,
							 SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));

  /**
   * SitCellView:draw-sensitive:
   *
   * Whether all cells should be draw as sensitive for this view regardless
   * of the actual cell properties (used to make menus with submenus appear
   * sensitive when the items in submenus might be insensitive).
   *
   * since 3.0
   */
   g_object_class_install_property (gobject_class,
                                    PROP_DRAW_SENSITIVE,
                                    g_param_spec_boolean ("draw-sensitive", NULL, NULL,
							  FALSE,
							  SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitCellView:fit-model:
   *
   * Whether the view should request enough space to always fit
   * the size of every row in the model (used by the combo box to
   * ensure the combo box size doesn't change when different items
   * are selected).
   *
   * since 3.0
   */
   g_object_class_install_property (gobject_class,
                                    PROP_FIT_MODEL,
                                    g_param_spec_boolean ("fit-model", NULL, NULL,
							  FALSE,
							  SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  sit_widget_class_set_css_name (widget_class, I_("cellview"));
}

static void
sit_cell_view_buildable_add_child (SitBuildable *buildable,
                                   SitBuilder   *builder,
                                   GObject      *child,
                                   const char   *type)
{
  if (SIT_IS_CELL_RENDERER (child))
    _sit_cell_layout_buildable_add_child (buildable, builder, child, type);
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_cell_view_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);
  iface->add_child = sit_cell_view_buildable_add_child;
  iface->custom_tag_start = sit_cell_view_buildable_custom_tag_start;
  iface->custom_tag_end = sit_cell_view_buildable_custom_tag_end;
}

static void
sit_cell_view_cell_layout_init (SitCellLayoutIface *iface)
{
  iface->get_area = sit_cell_view_cell_layout_get_area;
}

static void
sit_cell_view_constructed (GObject *object)
{
  SitCellView *view = SIT_CELL_VIEW (object);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (view);

  G_OBJECT_CLASS (sit_cell_view_parent_class)->constructed (object);

  if (!priv->area)
    {
      priv->area = sit_cell_area_box_new ();
      g_object_ref_sink (priv->area);
    }

  if (!priv->context)
    priv->context = sit_cell_area_create_context (priv->area);

  priv->size_changed_id =
    g_signal_connect (priv->context, "notify",
		      G_CALLBACK (context_size_changed_cb), view);
}

static void
sit_cell_view_get_property (GObject    *object,
                            guint       param_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitCellView *view = SIT_CELL_VIEW (object);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (view);

  switch (param_id)
    {
    case PROP_ORIENTATION:
      g_value_set_enum (value, priv->orientation);
      break;
    case PROP_MODEL:
      g_value_set_object (value, priv->model);
      break;
    case PROP_CELL_AREA:
      g_value_set_object (value, priv->area);
      break;
    case PROP_CELL_AREA_CONTEXT:
      g_value_set_object (value, priv->context);
      break;
    case PROP_DRAW_SENSITIVE:
      g_value_set_boolean (value, priv->draw_sensitive);
      break;
    case PROP_FIT_MODEL:
      g_value_set_boolean (value, priv->fit_model);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
sit_cell_view_set_property (GObject      *object,
                            guint         param_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  SitCellView *view = SIT_CELL_VIEW (object);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (view);
  SitCellArea *area;
  SitCellAreaContext *context;

  switch (param_id)
    {
    case PROP_ORIENTATION:
      if (priv->orientation != g_value_get_enum (value))
        {
          priv->orientation = g_value_get_enum (value);
          if (priv->context)
            sit_cell_area_context_reset (priv->context);
          sit_widget_update_orientation (SIT_WIDGET (object), priv->orientation);
          g_object_notify_by_pspec (object, pspec);
        }
      break;
    case PROP_MODEL:
      sit_cell_view_set_model (view, g_value_get_object (value));
      break;
    case PROP_CELL_AREA:
      /* Construct-only, can only be assigned once */
      area = g_value_get_object (value);

      if (area)
        {
          if (priv->area != NULL)
            {
              g_warning ("cell-area has already been set, ignoring construct property");
              g_object_ref_sink (area);
              g_object_unref (area);
            }
          else
            priv->area = g_object_ref_sink (area);
        }
      break;
    case PROP_CELL_AREA_CONTEXT:
      /* Construct-only, can only be assigned once */
      context = g_value_get_object (value);

      if (context)
        {
          if (priv->context != NULL)
            {
              g_warning ("cell-area-context has already been set, ignoring construct property");
              g_object_ref_sink (context);
              g_object_unref (context);
            }
          else
            priv->context = g_object_ref (context);
        }
      break;

    case PROP_DRAW_SENSITIVE:
      sit_cell_view_set_draw_sensitive (view, g_value_get_boolean (value));
      break;

    case PROP_FIT_MODEL:
      sit_cell_view_set_fit_model (view, g_value_get_boolean (value));
      break;

    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
        break;
    }
}

static void
sit_cell_view_init (SitCellView *cellview)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);

  priv->orientation = SIT_ORIENTATION_HORIZONTAL;
}

static void
sit_cell_view_finalize (GObject *object)
{
  SitCellView *cellview = SIT_CELL_VIEW (object);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);

  if (priv->displayed_row)
    sit_tree_row_reference_free (priv->displayed_row);

  G_OBJECT_CLASS (sit_cell_view_parent_class)->finalize (object);
}

static void
sit_cell_view_dispose (GObject *object)
{
  SitCellView *cellview = SIT_CELL_VIEW (object);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);

  sit_cell_view_set_model (cellview, NULL);

  g_clear_object (&priv->area);

  if (priv->context)
    {
      g_signal_handler_disconnect (priv->context, priv->size_changed_id);

      g_object_unref (priv->context);
      priv->context = NULL;
      priv->size_changed_id = 0;
    }

  G_OBJECT_CLASS (sit_cell_view_parent_class)->dispose (object);
}

static void
sit_cell_view_size_allocate (SitWidget *widget,
                             int        width,
                             int        height,
                             int        baseline)
{
  SitCellView *cellview = SIT_CELL_VIEW (widget);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);
  int alloc_width, alloc_height;

  sit_cell_area_context_get_allocation (priv->context, &alloc_width, &alloc_height);

  /* The first cell view in context is responsible for allocating the context at
   * allocate time (or the cellview has its own context and is not grouped with
   * any other cell views)
   *
   * If the cellview is in "fit model" mode, we assume it's not in context and
   * needs to allocate every time.
   */
  if (priv->fit_model)
    sit_cell_area_context_allocate (priv->context, width, height);
  else if (alloc_width != width && priv->orientation == SIT_ORIENTATION_HORIZONTAL)
    sit_cell_area_context_allocate (priv->context, width, -1);
  else if (alloc_height != height && priv->orientation == SIT_ORIENTATION_VERTICAL)
    sit_cell_area_context_allocate (priv->context, -1, height);
}

static void
sit_cell_view_request_model (SitCellView        *cellview,
			     SitTreeIter        *parent,
			     SitOrientation      orientation,
			     int                 for_size,
			     int                *minimum_size,
			     int                *natural_size)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);
  SitTreeIter         iter;
  gboolean            valid;

  if (!priv->model)
    return;

  valid = sit_tree_model_iter_children (priv->model, &iter, parent);
  while (valid)
    {
      int min, nat;

      sit_cell_area_apply_attributes (priv->area, priv->model, &iter, FALSE, FALSE);

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
	{
	  if (for_size < 0)
	    sit_cell_area_get_preferred_width (priv->area, priv->context,
					       SIT_WIDGET (cellview), &min, &nat);
	  else
	    sit_cell_area_get_preferred_width_for_height (priv->area, priv->context,
							  SIT_WIDGET (cellview), for_size, &min, &nat);
	}
      else
	{
	  if (for_size < 0)
	    sit_cell_area_get_preferred_height (priv->area, priv->context,
						SIT_WIDGET (cellview), &min, &nat);
	  else
	    sit_cell_area_get_preferred_height_for_width (priv->area, priv->context,
							  SIT_WIDGET (cellview), for_size, &min, &nat);
	}

      *minimum_size = MAX (min, *minimum_size);
      *natural_size = MAX (nat, *natural_size);

      /* Recurse into children when they exist */
      sit_cell_view_request_model (cellview, &iter, orientation, for_size, minimum_size, natural_size);

      valid = sit_tree_model_iter_next (priv->model, &iter);
    }
}

static SitSizeRequestMode
sit_cell_view_get_request_mode (SitWidget *widget)
{
  SitCellView        *cellview = SIT_CELL_VIEW (widget);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);

  return sit_cell_area_get_request_mode (priv->area);
}

static void
sit_cell_view_measure (SitWidget      *widget,
                       SitOrientation  orientation,
                       int             for_size,
                       int            *minimum,
                       int            *natural,
                       int            *minimum_baseline,
                       int            *natural_baseline)
{
  SitCellView *cellview = SIT_CELL_VIEW (widget);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);

  g_signal_handler_block (priv->context, priv->size_changed_id);

  if (orientation == SIT_ORIENTATION_HORIZONTAL && for_size == -1)
    {
      if (priv->fit_model)
        {
          int min = 0, nat = 0;
          sit_cell_view_request_model (cellview, NULL, SIT_ORIENTATION_HORIZONTAL, -1, &min, &nat);
        }
      else
        {
          if (priv->displayed_row)
            sit_cell_view_set_cell_data (cellview);

          sit_cell_area_get_preferred_width (priv->area, priv->context, widget, NULL, NULL);
        }

      sit_cell_area_context_get_preferred_width (priv->context, minimum, natural);
    }
  else if (orientation == SIT_ORIENTATION_VERTICAL && for_size == -1)
    {
      if (priv->fit_model)
        {
          int min = 0, nat = 0;
          sit_cell_view_request_model (cellview, NULL, SIT_ORIENTATION_VERTICAL, -1, &min, &nat);
        }
      else
        {
          if (priv->displayed_row)
            sit_cell_view_set_cell_data (cellview);

          sit_cell_area_get_preferred_height (priv->area, priv->context, widget, NULL, NULL);
        }

      sit_cell_area_context_get_preferred_height (priv->context, minimum, natural);
    }
  else if (orientation == SIT_ORIENTATION_HORIZONTAL && for_size >= 0)
    {
      if (priv->fit_model)
        {
          int min = 0, nat = 0;
          sit_cell_view_request_model (cellview, NULL, SIT_ORIENTATION_HORIZONTAL, for_size, &min, &nat);

          *minimum = min;
          *natural = nat;
        }
      else
        {
          if (priv->displayed_row)
            sit_cell_view_set_cell_data (cellview);

          sit_cell_area_get_preferred_width_for_height (priv->area, priv->context, widget,
                                                        for_size, minimum, natural);
        }
    }
  else
   {
      if (priv->fit_model)
        {
          int min = 0, nat = 0;
          sit_cell_view_request_model (cellview, NULL, SIT_ORIENTATION_VERTICAL, for_size, &min, &nat);

          *minimum = min;
          *natural = nat;
        }
      else
        {
          if (priv->displayed_row)
            sit_cell_view_set_cell_data (cellview);

          sit_cell_area_get_preferred_height_for_width (priv->area, priv->context, widget,
                                                        for_size, minimum, natural);
        }
    }

  g_signal_handler_unblock (priv->context, priv->size_changed_id);
}

static void
sit_cell_view_snapshot (SitWidget   *widget,
                        SitSnapshot *snapshot)
{
  SitCellView *cellview = SIT_CELL_VIEW (widget);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);
  GdkRectangle area;
  SitCellRendererState state;

  /* render cells */
  area.x = 0;
  area.y = 0;
  area.width = sit_widget_get_width (widget);
  area.height = sit_widget_get_height (widget);

  /* set cell data (if available) */
  if (priv->displayed_row)
    sit_cell_view_set_cell_data (cellview);
  else if (priv->model)
    return;

  if (sit_widget_get_state_flags (widget) & SIT_STATE_FLAG_PRELIGHT)
    state = SIT_CELL_RENDERER_PRELIT;
  else
    state = 0;

  /* Render the cells */
  sit_cell_area_snapshot (priv->area, priv->context,
			  widget, snapshot, &area, &area, state, FALSE);


}

static void
sit_cell_view_set_cell_data (SitCellView *cell_view)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);
  SitTreeIter iter;
  SitTreePath *path;

  g_return_if_fail (priv->displayed_row != NULL);

  path = sit_tree_row_reference_get_path (priv->displayed_row);
  if (!path)
    return;

  sit_tree_model_get_iter (priv->model, &iter, path);
  sit_tree_path_free (path);

  sit_cell_area_apply_attributes (priv->area,
				  priv->model,
				  &iter, FALSE, FALSE);

  if (priv->draw_sensitive)
    {
      GList *l, *cells =
	sit_cell_layout_get_cells (SIT_CELL_LAYOUT (priv->area));

      for (l = cells; l; l = l->next)
	{
	  GObject *renderer = l->data;

	  g_object_set (renderer, "sensitive", TRUE, NULL);
	}
      g_list_free (cells);
    }
}

/* SitCellLayout implementation */
static SitCellArea *
sit_cell_view_cell_layout_get_area (SitCellLayout   *layout)
{
  SitCellView *cellview = SIT_CELL_VIEW (layout);
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cellview);

  if (G_UNLIKELY (!priv->area))
    {
      priv->area = sit_cell_area_box_new ();
      g_object_ref_sink (priv->area);
    }

  return priv->area;
}

/* SitBuildable implementation */
static gboolean
sit_cell_view_buildable_custom_tag_start (SitBuildable       *buildable,
                                          SitBuilder         *builder,
                                          GObject            *child,
                                          const char         *tagname,
                                          SitBuildableParser *parser,
                                          gpointer           *data)
{
  if (parent_buildable_iface->custom_tag_start &&
      parent_buildable_iface->custom_tag_start (buildable, builder, child,
						tagname, parser, data))
    return TRUE;

  return _sit_cell_layout_buildable_custom_tag_start (buildable, builder, child,
						      tagname, parser, data);
}

static void
sit_cell_view_buildable_custom_tag_end (SitBuildable *buildable,
					SitBuilder   *builder,
					GObject      *child,
					const char   *tagname,
					gpointer      data)
{
  if (_sit_cell_layout_buildable_custom_tag_end (buildable, builder, child, tagname,
						 data))
    return;
  else if (parent_buildable_iface->custom_tag_end)
    parent_buildable_iface->custom_tag_end (buildable, builder, child, tagname,
					    data);
}

static void
context_size_changed_cb (SitCellAreaContext  *context,
			 GParamSpec          *pspec,
			 SitWidget           *view)
{
  if (!strcmp (pspec->name, "minimum-width") ||
      !strcmp (pspec->name, "natural-width") ||
      !strcmp (pspec->name, "minimum-height") ||
      !strcmp (pspec->name, "natural-height"))
    sit_widget_queue_resize (view);
}

static void
row_changed_cb (SitTreeModel         *model,
		SitTreePath          *path,
		SitTreeIter          *iter,
		SitCellView          *view)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (view);
  SitTreePath *row_path;

  if (priv->displayed_row)
    {
      row_path = sit_tree_row_reference_get_path (priv->displayed_row);

      if (row_path)
	{
	  /* Resize everything in our context if our row changed */
	  if (sit_tree_path_compare (row_path, path) == 0)
	    sit_cell_area_context_reset (priv->context);

	  sit_tree_path_free (row_path);
	}
    }
}

/**
 * sit_cell_view_new:
 *
 * Creates a new `SitCellView` widget.
 *
 * Returns: A newly created `SitCellView` widget.
 *
 * Deprecated: 4.10
 */
SitWidget *
sit_cell_view_new (void)
{
  SitCellView *cellview;

  cellview = g_object_new (SIT_TYPE_CELL_VIEW, NULL);

  return SIT_WIDGET (cellview);
}


/**
 * sit_cell_view_new_with_context:
 * @area: the `SitCellArea` to layout cells
 * @context: the `SitCellAreaContext` in which to calculate cell geometry
 *
 * Creates a new `SitCellView` widget with a specific `SitCellArea`
 * to layout cells and a specific `SitCellAreaContext`.
 *
 * Specifying the same context for a handful of cells lets
 * the underlying area synchronize the geometry for those cells,
 * in this way alignments with cellviews for other rows are
 * possible.
 *
 * Returns: A newly created `SitCellView` widget.
 *
 * Deprecated: 4.10
 */
SitWidget *
sit_cell_view_new_with_context (SitCellArea        *area,
				SitCellAreaContext *context)
{
  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);
  g_return_val_if_fail (context == NULL || SIT_IS_CELL_AREA_CONTEXT (context), NULL);

  return (SitWidget *)g_object_new (SIT_TYPE_CELL_VIEW,
				    "cell-area", area,
				    "cell-area-context", context,
				    NULL);
}

/**
 * sit_cell_view_new_with_text:
 * @text: the text to display in the cell view
 *
 * Creates a new `SitCellView` widget, adds a `SitCellRendererText`
 * to it, and makes it show @text.
 *
 * Returns: A newly created `SitCellView` widget.
 *
 * Deprecated: 4.10
 */
SitWidget *
sit_cell_view_new_with_text (const char *text)
{
  SitCellView *cellview;
  SitCellRenderer *renderer;
  GValue value = G_VALUE_INIT;

  cellview = SIT_CELL_VIEW (sit_cell_view_new ());

  renderer = sit_cell_renderer_text_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (cellview),
			      renderer, TRUE);

  g_value_init (&value, G_TYPE_STRING);
  g_value_set_string (&value, text);
  sit_cell_view_set_value (cellview, renderer, "text", &value);
  g_value_unset (&value);

  return SIT_WIDGET (cellview);
}

/**
 * sit_cell_view_new_with_markup:
 * @markup: the text to display in the cell view
 *
 * Creates a new `SitCellView` widget, adds a `SitCellRendererText`
 * to it, and makes it show @markup. The text can be marked up with
 * the [Pango text markup language](https://docs.gtk.org/Pango/pango_markup.html).
 *
 * Returns: A newly created `SitCellView` widget.
 *
 * Deprecated: 4.10
 */
SitWidget *
sit_cell_view_new_with_markup (const char *markup)
{
  SitCellView *cellview;
  SitCellRenderer *renderer;
  GValue value = G_VALUE_INIT;

  cellview = SIT_CELL_VIEW (sit_cell_view_new ());

  renderer = sit_cell_renderer_text_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (cellview),
			      renderer, TRUE);

  g_value_init (&value, G_TYPE_STRING);
  g_value_set_string (&value, markup);
  sit_cell_view_set_value (cellview, renderer, "markup", &value);
  g_value_unset (&value);

  return SIT_WIDGET (cellview);
}

/**
 * sit_cell_view_new_with_texture:
 * @texture: the image to display in the cell view
 *
 * Creates a new `SitCellView` widget, adds a `SitCellRendererPixbuf`
 * to it, and makes it show @texture.
 *
 * Returns: A newly created `SitCellView` widget.
 *
 * Deprecated: 4.10
 */
SitWidget *
sit_cell_view_new_with_texture (GdkTexture *texture)
{
  SitCellView *cellview;
  SitCellRenderer *renderer;
  GValue value = G_VALUE_INIT;

  cellview = SIT_CELL_VIEW (sit_cell_view_new ());

  renderer = sit_cell_renderer_pixbuf_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (cellview),
			      renderer, TRUE);

  g_value_init (&value, GDK_TYPE_TEXTURE);
  g_value_set_object (&value, texture);
  sit_cell_view_set_value (cellview, renderer, "texture", &value);
  g_value_unset (&value);

  return SIT_WIDGET (cellview);
}

/**
 * sit_cell_view_set_value:
 * @cell_view: a `SitCellView` widget
 * @renderer: one of the renderers of @cell_view
 * @property: the name of the property of @renderer to set
 * @value: the new value to set the property to
 *
 * Sets a property of a cell renderer of @cell_view, and
 * makes sure the display of @cell_view is updated.
 *
 * Deprecated: 4.10
 */
static void
sit_cell_view_set_value (SitCellView     *cell_view,
                         SitCellRenderer *renderer,
                         const char      *property,
                         GValue          *value)
{
  g_object_set_property (G_OBJECT (renderer), property, value);

  /* force resize and redraw */
  sit_widget_queue_resize (SIT_WIDGET (cell_view));
  sit_widget_queue_draw (SIT_WIDGET (cell_view));
}

/**
 * sit_cell_view_set_model:
 * @cell_view: a `SitCellView`
 * @model: (nullable): a `SitTreeModel`
 *
 * Sets the model for @cell_view.  If @cell_view already has a model
 * set, it will remove it before setting the new model.  If @model is
 * %NULL, then it will unset the old model.
 *
 * Deprecated: 4.10
 */
void
sit_cell_view_set_model (SitCellView  *cell_view,
                         SitTreeModel *model)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);

  g_return_if_fail (SIT_IS_CELL_VIEW (cell_view));
  g_return_if_fail (model == NULL || SIT_IS_TREE_MODEL (model));

  if (priv->model)
    {
      g_signal_handler_disconnect (priv->model, priv->row_changed_id);
      priv->row_changed_id = 0;

      if (priv->displayed_row)
        sit_tree_row_reference_free (priv->displayed_row);
      priv->displayed_row = NULL;

      g_object_unref (priv->model);
    }

  priv->model = model;

  if (priv->model)
    {
      g_object_ref (priv->model);

      priv->row_changed_id =
	g_signal_connect (priv->model, "row-changed",
			  G_CALLBACK (row_changed_cb), cell_view);
    }
}

/**
 * sit_cell_view_get_model:
 * @cell_view: a `SitCellView`
 *
 * Returns the model for @cell_view. If no model is used %NULL is
 * returned.
 *
 * Returns: (nullable) (transfer none): a `SitTreeModel` used
 *
 * Deprecated: 4.10
 */
SitTreeModel *
sit_cell_view_get_model (SitCellView *cell_view)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);

  g_return_val_if_fail (SIT_IS_CELL_VIEW (cell_view), NULL);

  return priv->model;
}

/**
 * sit_cell_view_set_displayed_row:
 * @cell_view: a `SitCellView`
 * @path: (nullable): a `SitTreePath` or %NULL to unset.
 *
 * Sets the row of the model that is currently displayed
 * by the `SitCellView`. If the path is unset, then the
 * contents of the cellview “stick” at their last value;
 * this is not normally a desired result, but may be
 * a needed intermediate state if say, the model for
 * the `SitCellView` becomes temporarily empty.
 *
 * Deprecated: 4.10
 **/
void
sit_cell_view_set_displayed_row (SitCellView *cell_view,
                                 SitTreePath *path)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);

  g_return_if_fail (SIT_IS_CELL_VIEW (cell_view));
  g_return_if_fail (SIT_IS_TREE_MODEL (priv->model));

  if (priv->displayed_row)
    sit_tree_row_reference_free (priv->displayed_row);

  if (path)
    priv->displayed_row = sit_tree_row_reference_new (priv->model, path);
  else
    priv->displayed_row = NULL;

  /* force resize and redraw */
  sit_widget_queue_resize (SIT_WIDGET (cell_view));
  sit_widget_queue_draw (SIT_WIDGET (cell_view));
}

/**
 * sit_cell_view_get_displayed_row:
 * @cell_view: a `SitCellView`
 *
 * Returns a `SitTreePath` referring to the currently
 * displayed row. If no row is currently displayed,
 * %NULL is returned.
 *
 * Returns: (nullable) (transfer full): the currently displayed row
 *
 * Deprecated: 4.10
 */
SitTreePath *
sit_cell_view_get_displayed_row (SitCellView *cell_view)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);

  g_return_val_if_fail (SIT_IS_CELL_VIEW (cell_view), NULL);

  if (!priv->displayed_row)
    return NULL;

  return sit_tree_row_reference_get_path (priv->displayed_row);
}

/**
 * sit_cell_view_get_draw_sensitive:
 * @cell_view: a `SitCellView`
 *
 * Gets whether @cell_view is configured to draw all of its
 * cells in a sensitive state.
 *
 * Returns: whether @cell_view draws all of its
 * cells in a sensitive state
 *
 * Deprecated: 4.10
 */
gboolean
sit_cell_view_get_draw_sensitive (SitCellView     *cell_view)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);

  g_return_val_if_fail (SIT_IS_CELL_VIEW (cell_view), FALSE);

  return priv->draw_sensitive;
}

/**
 * sit_cell_view_set_draw_sensitive:
 * @cell_view: a `SitCellView`
 * @draw_sensitive: whether to draw all cells in a sensitive state.
 *
 * Sets whether @cell_view should draw all of its
 * cells in a sensitive state, this is used by `SitComboBox` menus
 * to ensure that rows with insensitive cells that contain
 * children appear sensitive in the parent menu item.
 *
 * Deprecated: 4.10
 */
void
sit_cell_view_set_draw_sensitive (SitCellView     *cell_view,
				  gboolean         draw_sensitive)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);

  g_return_if_fail (SIT_IS_CELL_VIEW (cell_view));

  if (priv->draw_sensitive != draw_sensitive)
    {
      priv->draw_sensitive = draw_sensitive;

      g_object_notify (G_OBJECT (cell_view), "draw-sensitive");
    }
}

/**
 * sit_cell_view_get_fit_model:
 * @cell_view: a `SitCellView`
 *
 * Gets whether @cell_view is configured to request space
 * to fit the entire `SitTreeModel`.
 *
 * Returns: whether @cell_view requests space to fit
 * the entire `SitTreeModel`.
 *
 * Deprecated: 4.10
 */
gboolean
sit_cell_view_get_fit_model (SitCellView     *cell_view)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);

  g_return_val_if_fail (SIT_IS_CELL_VIEW (cell_view), FALSE);

  return priv->fit_model;
}

/**
 * sit_cell_view_set_fit_model:
 * @cell_view: a `SitCellView`
 * @fit_model: whether @cell_view should request space for the whole model.
 *
 * Sets whether @cell_view should request space to fit the entire `SitTreeModel`.
 *
 * This is used by `SitComboBox` to ensure that the cell view displayed on
 * the combo box’s button always gets enough space and does not resize
 * when selection changes.
 *
 * Deprecated: 4.10
 */
void
sit_cell_view_set_fit_model (SitCellView *cell_view,
                             gboolean     fit_model)
{
  SitCellViewPrivate *priv = sit_cell_view_get_instance_private (cell_view);

  g_return_if_fail (SIT_IS_CELL_VIEW (cell_view));

  if (priv->fit_model != fit_model)
    {
      priv->fit_model = fit_model;

      sit_cell_area_context_reset (priv->context);

      g_object_notify (G_OBJECT (cell_view), "fit-model");
    }
}
