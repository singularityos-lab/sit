/* sitcellarea.c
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
 * SitCellArea:
 *
 * An abstract class for laying out `SitCellRenderer`s
 *
 * The `SitCellArea` is an abstract class for [iface@Sit.CellLayout]
 * widgets (also referred to as "layouting widgets") to interface with
 * an arbitrary number of [class@Sit.CellRenderer]s and interact with the user
 * for a given [iface@Sit.TreeModel] row.
 *
 * The cell area handles events, focus navigation, drawing and
 * size requests and allocations for a given row of data.
 *
 * Usually users dont have to interact with the `SitCellArea` directly
 * unless they are implementing a cell-layouting widget themselves.
 *
 * ## Requesting area sizes
 *
 * As outlined in
 * [SitWidget’s geometry management section](class.Widget.html#height-for-width-geometry-management),
 * SIT uses a height-for-width
 * geometry management system to compute the sizes of widgets and user
 * interfaces. `SitCellArea` uses the same semantics to calculate the
 * size of an area for an arbitrary number of `SitTreeModel` rows.
 *
 * When requesting the size of a cell area one needs to calculate
 * the size for a handful of rows, and this will be done differently by
 * different layouting widgets. For instance a [class@Sit.TreeViewColumn]
 * always lines up the areas from top to bottom while a [class@Sit.IconView]
 * on the other hand might enforce that all areas received the same
 * width and wrap the areas around, requesting height for more cell
 * areas when allocated less width.
 *
 * It’s also important for areas to maintain some cell
 * alignments with areas rendered for adjacent rows (cells can
 * appear “columnized” inside an area even when the size of
 * cells are different in each row). For this reason the `SitCellArea`
 * uses a [class@Sit.CellAreaContext] object to store the alignments
 * and sizes along the way (as well as the overall largest minimum
 * and natural size for all the rows which have been calculated
 * with the said context).
 *
 * The [class@Sit.CellAreaContext] is an opaque object specific to the
 * `SitCellArea` which created it (see [method@Sit.CellArea.create_context]).
 *
 * The owning cell-layouting widget can create as many contexts as
 * it wishes to calculate sizes of rows which should receive the
 * same size in at least one orientation (horizontally or vertically),
 * However, it’s important that the same [class@Sit.CellAreaContext] which
 * was used to request the sizes for a given `SitTreeModel` row be
 * used when rendering or processing events for that row.
 *
 * In order to request the width of all the rows at the root level
 * of a `SitTreeModel` one would do the following:
 *
 * ```c
 * SitTreeIter iter;
 * int minimum_width;
 * int natural_width;
 *
 * valid = sit_tree_model_get_iter_first (model, &iter);
 * while (valid)
 *   {
 *     sit_cell_area_apply_attributes (area, model, &iter, FALSE, FALSE);
 *     sit_cell_area_get_preferred_width (area, context, widget, NULL, NULL);
 *
 *     valid = sit_tree_model_iter_next (model, &iter);
 *   }
 *
 * sit_cell_area_context_get_preferred_width (context, &minimum_width, &natural_width);
 * ```
 *
 * Note that in this example it’s not important to observe the
 * returned minimum and natural width of the area for each row
 * unless the cell-layouting object is actually interested in the
 * widths of individual rows. The overall width is however stored
 * in the accompanying `SitCellAreaContext` object and can be consulted
 * at any time.
 *
 * This can be useful since `SitCellLayout` widgets usually have to
 * support requesting and rendering rows in treemodels with an
 * exceedingly large amount of rows. The `SitCellLayout` widget in
 * that case would calculate the required width of the rows in an
 * idle or timeout source (see [func@GLib.timeout_add]) and when the widget
 * is requested its actual width in [vfunc@Sit.Widget.measure]
 * it can simply consult the width accumulated so far in the
 * `SitCellAreaContext` object.
 *
 * A simple example where rows are rendered from top to bottom and
 * take up the full width of the layouting widget would look like:
 *
 * ```c
 * static void
 * foo_get_preferred_width (SitWidget *widget,
 *                          int       *minimum_size,
 *                          int       *natural_size)
 * {
 *   Foo *self = FOO (widget);
 *   FooPrivate *priv = foo_get_instance_private (self);
 *
 *   foo_ensure_at_least_one_handfull_of_rows_have_been_requested (self);
 *
 *   sit_cell_area_context_get_preferred_width (priv->context, minimum_size, natural_size);
 * }
 * ```
 *
 * In the above example the `Foo` widget has to make sure that some
 * row sizes have been calculated (the amount of rows that `Foo` judged
 * was appropriate to request space for in a single timeout iteration)
 * before simply returning the amount of space required by the area via
 * the `SitCellAreaContext`.
 *
 * Requesting the height for width (or width for height) of an area is
 * a similar task except in this case the `SitCellAreaContext` does not
 * store the data (actually, it does not know how much space the layouting
 * widget plans to allocate it for every row. It’s up to the layouting
 * widget to render each row of data with the appropriate height and
 * width which was requested by the `SitCellArea`).
 *
 * In order to request the height for width of all the rows at the
 * root level of a `SitTreeModel` one would do the following:
 *
 * ```c
 * SitTreeIter iter;
 * int minimum_height;
 * int natural_height;
 * int full_minimum_height = 0;
 * int full_natural_height = 0;
 *
 * valid = sit_tree_model_get_iter_first (model, &iter);
 * while (valid)
 *   {
 *     sit_cell_area_apply_attributes (area, model, &iter, FALSE, FALSE);
 *     sit_cell_area_get_preferred_height_for_width (area, context, widget,
 *                                                   width, &minimum_height, &natural_height);
 *
 *     if (width_is_for_allocation)
 *        cache_row_height (&iter, minimum_height, natural_height);
 *
 *     full_minimum_height += minimum_height;
 *     full_natural_height += natural_height;
 *
 *     valid = sit_tree_model_iter_next (model, &iter);
 *   }
 * ```
 *
 * Note that in the above example we would need to cache the heights
 * returned for each row so that we would know what sizes to render the
 * areas for each row. However we would only want to really cache the
 * heights if the request is intended for the layouting widgets real
 * allocation.
 *
 * In some cases the layouting widget is requested the height for an
 * arbitrary for_width, this is a special case for layouting widgets
 * who need to request size for tens of thousands  of rows. For this
 * case it’s only important that the layouting widget calculate
 * one reasonably sized chunk of rows and return that height
 * synchronously. The reasoning here is that any layouting widget is
 * at least capable of synchronously calculating enough height to fill
 * the screen height (or scrolled window height) in response to a single
 * call to [vfunc@Sit.Widget.measure]. Returning
 * a perfect height for width that is larger than the screen area is
 * inconsequential since after the layouting receives an allocation
 * from a scrolled window it simply continues to drive the scrollbar
 * values while more and more height is required for the row heights
 * that are calculated in the background.
 *
 * ## Rendering Areas
 *
 * Once area sizes have been acquired at least for the rows in the
 * visible area of the layouting widget they can be rendered at
 * [vfunc@Sit.Widget.snapshot] time.
 *
 * A crude example of how to render all the rows at the root level
 * runs as follows:
 *
 * ```c
 * SitAllocation allocation;
 * SitRectangle cell_area = { 0, };
 * SitTreeIter iter;
 * int minimum_width;
 * int natural_width;
 *
 * sit_widget_get_allocation (widget, &allocation);
 * cell_area.width = allocation.width;
 *
 * valid = sit_tree_model_get_iter_first (model, &iter);
 * while (valid)
 *   {
 *     cell_area.height = get_cached_height_for_row (&iter);
 *
 *     sit_cell_area_apply_attributes (area, model, &iter, FALSE, FALSE);
 *     sit_cell_area_render (area, context, widget, cr,
 *                           &cell_area, &cell_area, state_flags, FALSE);
 *
 *     cell_area.y += cell_area.height;
 *
 *     valid = sit_tree_model_iter_next (model, &iter);
 *   }
 * ```
 *
 * Note that the cached height in this example really depends on how
 * the layouting widget works. The layouting widget might decide to
 * give every row its minimum or natural height or, if the model content
 * is expected to fit inside the layouting widget without scrolling, it
 * would make sense to calculate the allocation for each row at
 * the time the widget is allocated using [func@Sit.distribute_natural_allocation].
 *
 * ## Handling Events and Driving Keyboard Focus
 *
 * Passing events to the area is as simple as handling events on any
 * normal widget and then passing them to the [method@Sit.CellArea.event]
 * API as they come in. Usually `SitCellArea` is only interested in
 * button events, however some customized derived areas can be implemented
 * who are interested in handling other events. Handling an event can
 * trigger the [signal@Sit.CellArea::focus-changed] signal to fire; as well
 * as [signal@Sit.CellArea::add-editable] in the case that an editable cell
 * was clicked and needs to start editing. You can call
 * [method@Sit.CellArea.stop_editing] at any time to cancel any cell editing
 * that is currently in progress.
 *
 * The `SitCellArea` drives keyboard focus from cell to cell in a way
 * similar to `SitWidget`. For layouting widgets that support giving
 * focus to cells it’s important to remember to pass `SIT_CELL_RENDERER_FOCUSED`
 * to the area functions for the row that has focus and to tell the
 * area to paint the focus at render time.
 *
 * Layouting widgets that accept focus on cells should implement the
 * [vfunc@Sit.Widget.focus] virtual method. The layouting widget is always
 * responsible for knowing where `SitTreeModel` rows are rendered inside
 * the widget, so at [vfunc@Sit.Widget.focus] time the layouting widget
 * should use the `SitCellArea` methods to navigate focus inside the area
 * and then observe the [enum@Sit.DirectionType] to pass the focus to adjacent
 * rows and areas.
 *
 * A basic example of how the [vfunc@Sit.Widget.focus] virtual method
 * should be implemented:
 *
 * ```
 * static gboolean
 * foo_focus (SitWidget       *widget,
 *            SitDirectionType direction)
 * {
 *   Foo *self = FOO (widget);
 *   FooPrivate *priv = foo_get_instance_private (self);
 *   int focus_row = priv->focus_row;
 *   gboolean have_focus = FALSE;
 *
 *   if (!sit_widget_has_focus (widget))
 *     sit_widget_grab_focus (widget);
 *
 *   valid = sit_tree_model_iter_nth_child (priv->model, &iter, NULL, priv->focus_row);
 *   while (valid)
 *     {
 *       sit_cell_area_apply_attributes (priv->area, priv->model, &iter, FALSE, FALSE);
 *
 *       if (sit_cell_area_focus (priv->area, direction))
 *         {
 *            priv->focus_row = focus_row;
 *            have_focus = TRUE;
 *            break;
 *         }
 *       else
 *         {
 *           if (direction == SIT_DIR_RIGHT ||
 *               direction == SIT_DIR_LEFT)
 *             break;
 *           else if (direction == SIT_DIR_UP ||
 *                    direction == SIT_DIR_TAB_BACKWARD)
 *            {
 *               if (focus_row == 0)
 *                 break;
 *               else
 *                {
 *                   focus_row--;
 *                   valid = sit_tree_model_iter_nth_child (priv->model, &iter, NULL, focus_row);
 *                }
 *             }
 *           else
 *             {
 *               if (focus_row == last_row)
 *                 break;
 *               else
 *                 {
 *                   focus_row++;
 *                   valid = sit_tree_model_iter_next (priv->model, &iter);
 *                 }
 *             }
 *         }
 *     }
 *     return have_focus;
 * }
 * ```
 *
 * Note that the layouting widget is responsible for matching the
 * `SitDirectionType` values to the way it lays out its cells.
 *
 * ## Cell Properties
 *
 * The `SitCellArea` introduces cell properties for `SitCellRenderer`s.
 * This provides some general interfaces for defining the relationship
 * cell areas have with their cells. For instance in a [class@Sit.CellAreaBox]
 * a cell might “expand” and receive extra space when the area is allocated
 * more than its full natural request, or a cell might be configured to “align”
 * with adjacent rows which were requested and rendered with the same
 * `SitCellAreaContext`.
 *
 * Use [method@Sit.CellAreaClass.install_cell_property] to install cell
 * properties for a cell area class and [method@Sit.CellAreaClass.find_cell_property]
 * or [method@Sit.CellAreaClass.list_cell_properties] to get information about
 * existing cell properties.
 *
 * To set the value of a cell property, use [method@Sit.CellArea.cell_set_property],
 * [method@Sit.CellArea.cell_set] or [method@Sit.CellArea.cell_set_valist]. To obtain
 * the value of a cell property, use [method@Sit.CellArea.cell_get_property]
 * [method@Sit.CellArea.cell_get] or [method@Sit.CellArea.cell_get_valist].
 *
 * Deprecated: 4.10: List views use widgets for displaying their
 *   contents
 */

#include "config.h"

#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

#include "deprecated/sitcelllayout.h"
#include "sitcellarea.h"
#include "deprecated/sitcellareacontext.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "deprecated/sitrender.h"
#include "sitstylecontext.h"
#include "sitnative.h"

#include <gobject/gvaluecollector.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/* GObjectClass */
static void      sit_cell_area_dispose                             (GObject            *object);
static void      sit_cell_area_finalize                            (GObject            *object);
static void      sit_cell_area_set_property                        (GObject            *object,
                                                                    guint               prop_id,
                                                                    const GValue       *value,
                                                                    GParamSpec         *pspec);
static void      sit_cell_area_get_property                        (GObject            *object,
                                                                    guint               prop_id,
                                                                    GValue             *value,
                                                                    GParamSpec         *pspec);

/* SitCellAreaClass */
static void      sit_cell_area_real_add                            (SitCellArea         *area,
								    SitCellRenderer     *renderer);
static void      sit_cell_area_real_remove                         (SitCellArea         *area,
								    SitCellRenderer     *renderer);
static void      sit_cell_area_real_foreach                        (SitCellArea         *area,
								    SitCellCallback      callback,
								    gpointer             callback_data);
static void      sit_cell_area_real_foreach_alloc                  (SitCellArea         *area,
								    SitCellAreaContext  *context,
								    SitWidget           *widget,
								    const SitRectangle  *cell_area,
								    const SitRectangle  *background_area,
								    SitCellAllocCallback callback,
								    gpointer             callback_data);
static int       sit_cell_area_real_event                          (SitCellArea          *area,
                                                                    SitCellAreaContext   *context,
                                                                    SitWidget            *widget,
                                                                    SitEvent             *event,
                                                                    const SitRectangle   *cell_area,
                                                                    SitCellRendererState  flags);
static void      sit_cell_area_real_snapshot                       (SitCellArea          *area,
                                                                    SitCellAreaContext   *context,
                                                                    SitWidget            *widget,
                                                                    SitSnapshot          *snapshot,
                                                                    const SitRectangle   *background_area,
                                                                    const SitRectangle   *cell_area,
                                                                    SitCellRendererState  flags,
                                                                    gboolean              paint_focus);
static void      sit_cell_area_real_apply_attributes               (SitCellArea           *area,
                                                                    SitTreeModel          *tree_model,
                                                                    SitTreeIter           *iter,
                                                                    gboolean               is_expander,
                                                                    gboolean               is_expanded);

static SitCellAreaContext *sit_cell_area_real_create_context       (SitCellArea           *area);
static SitCellAreaContext *sit_cell_area_real_copy_context         (SitCellArea           *area,
								    SitCellAreaContext    *context);
static SitSizeRequestMode  sit_cell_area_real_get_request_mode     (SitCellArea           *area);
static void      sit_cell_area_real_get_preferred_width            (SitCellArea           *area,
								    SitCellAreaContext    *context,
								    SitWidget             *widget,
								    int                   *minimum_width,
								    int                   *natural_width);
static void      sit_cell_area_real_get_preferred_height           (SitCellArea           *area,
								    SitCellAreaContext    *context,
								    SitWidget             *widget,
								    int                   *minimum_height,
								    int                   *natural_height);
static void      sit_cell_area_real_get_preferred_height_for_width (SitCellArea           *area,
                                                                    SitCellAreaContext    *context,
                                                                    SitWidget             *widget,
                                                                    int                    width,
                                                                    int                   *minimum_height,
                                                                    int                   *natural_height);
static void      sit_cell_area_real_get_preferred_width_for_height (SitCellArea           *area,
                                                                    SitCellAreaContext    *context,
                                                                    SitWidget             *widget,
                                                                    int                    height,
                                                                    int                   *minimum_width,
                                                                    int                   *natural_width);
static gboolean  sit_cell_area_real_is_activatable                 (SitCellArea           *area);
static gboolean  sit_cell_area_real_activate                       (SitCellArea           *area,
                                                                    SitCellAreaContext    *context,
                                                                    SitWidget             *widget,
                                                                    const SitRectangle    *cell_area,
                                                                    SitCellRendererState   flags,
                                                                    gboolean               edit_only);
static gboolean  sit_cell_area_real_focus                          (SitCellArea           *area,
								    SitDirectionType       direction);

/* SitCellLayoutIface */
static void      sit_cell_area_cell_layout_init              (SitCellLayoutIface    *iface);
static void      sit_cell_area_pack_default                  (SitCellLayout         *cell_layout,
                                                              SitCellRenderer       *renderer,
                                                              gboolean               expand);
static void      sit_cell_area_clear                         (SitCellLayout         *cell_layout);
static void      sit_cell_area_add_attribute                 (SitCellLayout         *cell_layout,
                                                              SitCellRenderer       *renderer,
                                                              const char            *attribute,
                                                              int                    column);
static void      sit_cell_area_set_cell_data_func            (SitCellLayout         *cell_layout,
                                                              SitCellRenderer       *cell,
                                                              SitCellLayoutDataFunc  func,
                                                              gpointer               func_data,
                                                              GDestroyNotify         destroy);
static void      sit_cell_area_clear_attributes              (SitCellLayout         *cell_layout,
                                                              SitCellRenderer       *renderer);
static void      sit_cell_area_reorder                       (SitCellLayout         *cell_layout,
                                                              SitCellRenderer       *cell,
                                                              int                    position);
static GList    *sit_cell_area_get_cells                     (SitCellLayout         *cell_layout);
static SitCellArea *sit_cell_area_get_area                   (SitCellLayout         *cell_layout);

/* SitBuildableIface */
static void      sit_cell_area_buildable_init                (SitBuildableIface     *iface);
static void      sit_cell_area_buildable_custom_tag_end      (SitBuildable          *buildable,
                                                              SitBuilder            *builder,
                                                              GObject               *child,
                                                              const char            *tagname,
                                                              gpointer               data);

/* Used in foreach loop to check if a child renderer is present */
typedef struct {
  SitCellRenderer *renderer;
  gboolean         has_renderer;
} HasRendererCheck;

/* Used in foreach loop to get a cell's allocation */
typedef struct {
  SitCellRenderer *renderer;
  SitRectangle     allocation;
} RendererAllocationData;

/* Used in foreach loop to render cells */
typedef struct {
  SitCellArea         *area;
  SitWidget           *widget;
  SitSnapshot         *snapshot;
  SitRectangle         focus_rect;
  SitCellRendererState render_flags;
  guint                paint_focus : 1;
  guint                focus_all   : 1;
  guint                first_focus : 1;
} CellRenderData;

/* Used in foreach loop to get a cell by position */
typedef struct {
  int              x;
  int              y;
  SitCellRenderer *renderer;
  SitRectangle     cell_area;
} CellByPositionData;

/* Attribute/Cell metadata */
typedef struct {
  const char *attribute;
  int          column;
} CellAttribute;

typedef struct {
  GSList          *attributes;

  SitCellLayoutDataFunc  func;
  gpointer               data;
  GDestroyNotify         destroy;
  SitCellLayout         *proxy;
} CellInfo;

static CellInfo       *cell_info_new       (SitCellLayoutDataFunc  func,
                                            gpointer               data,
                                            GDestroyNotify         destroy);
static void            cell_info_free      (CellInfo              *info);
static CellAttribute  *cell_attribute_new  (SitCellRenderer       *renderer,
                                            const char            *attribute,
                                            int                    column);
static void            cell_attribute_free (CellAttribute         *attribute);
static int             cell_attribute_find (CellAttribute         *cell_attribute,
                                            const char            *attribute);

/* Internal functions/signal emissions */
static void            sit_cell_area_add_editable     (SitCellArea        *area,
                                                       SitCellRenderer    *renderer,
                                                       SitCellEditable    *editable,
                                                       const SitRectangle *cell_area);
static void            sit_cell_area_remove_editable  (SitCellArea        *area,
                                                       SitCellRenderer    *renderer,
                                                       SitCellEditable    *editable);
static void            sit_cell_area_set_edit_widget  (SitCellArea        *area,
                                                       SitCellEditable    *editable);
static void            sit_cell_area_set_edited_cell  (SitCellArea        *area,
                                                       SitCellRenderer    *renderer);


/* Struct to pass data along while looping over
 * cell renderers to apply attributes
 */
typedef struct {
  SitCellArea  *area;
  SitTreeModel *model;
  SitTreeIter  *iter;
  gboolean      is_expander;
  gboolean      is_expanded;
} AttributeData;

typedef struct _SitCellAreaPrivate       SitCellAreaPrivate;

struct _SitCellAreaPrivate
{
  /* The SitCellArea bookkeeps any connected
   * attributes in this hash table.
   */
  GHashTable      *cell_info;

  /* Current path is saved as a side-effect
   * of sit_cell_area_apply_attributes()
   */
  char            *current_path;

  /* Current cell being edited and editable widget used */
  SitCellEditable *edit_widget;
  SitCellRenderer *edited_cell;

  /* Signal connections to the editable widget */
  gulong           remove_widget_id;

  /* Currently focused cell */
  SitCellRenderer *focus_cell;

  /* Tracking which cells are focus siblings of focusable cells */
  GHashTable      *focus_siblings;
};

enum {
  PROP_0,
  PROP_FOCUS_CELL,
  PROP_EDITED_CELL,
  PROP_EDIT_WIDGET
};

enum {
  SIGNAL_APPLY_ATTRIBUTES,
  SIGNAL_ADD_EDITABLE,
  SIGNAL_REMOVE_EDITABLE,
  SIGNAL_FOCUS_CHANGED,
  LAST_SIGNAL
};

/* Keep the paramspec pool internal, no need to deliver notifications
 * on cells. at least no perceived need for now
 */
static GParamSpecPool *cell_property_pool = NULL;
static guint           cell_area_signals[LAST_SIGNAL] = { 0 };

#define PARAM_SPEC_PARAM_ID(pspec)              ((pspec)->param_id)
#define PARAM_SPEC_SET_PARAM_ID(pspec, id)      ((pspec)->param_id = (id))

G_DEFINE_ABSTRACT_TYPE_WITH_CODE (SitCellArea, sit_cell_area, G_TYPE_INITIALLY_UNOWNED,
                                  G_ADD_PRIVATE (SitCellArea)
                                  G_IMPLEMENT_INTERFACE (SIT_TYPE_CELL_LAYOUT,
                                                         sit_cell_area_cell_layout_init)
                                  G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                         sit_cell_area_buildable_init))

static void
sit_cell_area_init (SitCellArea *area)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  priv->cell_info = g_hash_table_new_full (g_direct_hash,
                                           g_direct_equal,
                                           NULL,
                                           (GDestroyNotify)cell_info_free);

  priv->focus_siblings = g_hash_table_new_full (g_direct_hash,
                                                g_direct_equal,
                                                NULL,
                                                (GDestroyNotify)g_list_free);

  priv->focus_cell         = NULL;
  priv->edited_cell        = NULL;
  priv->edit_widget        = NULL;

  priv->remove_widget_id   = 0;
}

static void
sit_cell_area_class_init (SitCellAreaClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  /* GObjectClass */
  object_class->dispose      = sit_cell_area_dispose;
  object_class->finalize     = sit_cell_area_finalize;
  object_class->get_property = sit_cell_area_get_property;
  object_class->set_property = sit_cell_area_set_property;

  /* general */
  class->add              = sit_cell_area_real_add;
  class->remove           = sit_cell_area_real_remove;
  class->foreach          = sit_cell_area_real_foreach;
  class->foreach_alloc    = sit_cell_area_real_foreach_alloc;
  class->event            = sit_cell_area_real_event;
  class->snapshot         = sit_cell_area_real_snapshot;
  class->apply_attributes = sit_cell_area_real_apply_attributes;

  /* geometry */
  class->create_context                 = sit_cell_area_real_create_context;
  class->copy_context                   = sit_cell_area_real_copy_context;
  class->get_request_mode               = sit_cell_area_real_get_request_mode;
  class->get_preferred_width            = sit_cell_area_real_get_preferred_width;
  class->get_preferred_height           = sit_cell_area_real_get_preferred_height;
  class->get_preferred_height_for_width = sit_cell_area_real_get_preferred_height_for_width;
  class->get_preferred_width_for_height = sit_cell_area_real_get_preferred_width_for_height;

  /* focus */
  class->is_activatable = sit_cell_area_real_is_activatable;
  class->activate       = sit_cell_area_real_activate;
  class->focus          = sit_cell_area_real_focus;

  /* Signals */
  /**
   * SitCellArea::apply-attributes:
   * @area: the `SitCellArea` to apply the attributes to
   * @model: the `SitTreeModel` to apply the attributes from
   * @iter: the `SitTreeIter` indicating which row to apply the attributes of
   * @is_expander: whether the view shows children for this row
   * @is_expanded: whether the view is currently showing the children of this row
   *
   * This signal is emitted whenever applying attributes to @area from @model
   */
  cell_area_signals[SIGNAL_APPLY_ATTRIBUTES] =
    g_signal_new (I_("apply-attributes"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  G_STRUCT_OFFSET (SitCellAreaClass, apply_attributes),
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_BOXED_BOOLEAN_BOOLEAN,
                  G_TYPE_NONE, 4,
                  SIT_TYPE_TREE_MODEL,
                  SIT_TYPE_TREE_ITER,
                  G_TYPE_BOOLEAN,
                  G_TYPE_BOOLEAN);
  g_signal_set_va_marshaller (cell_area_signals[SIGNAL_APPLY_ATTRIBUTES], G_TYPE_FROM_CLASS (class),
                              _sit_marshal_VOID__OBJECT_BOXED_BOOLEAN_BOOLEANv);

  /**
   * SitCellArea::add-editable:
   * @area: the `SitCellArea` where editing started
   * @renderer: the `SitCellRenderer` that started the edited
   * @editable: the `SitCellEditable` widget to add
   * @cell_area: the `SitWidget` relative `SitRectangle` coordinates
   *             where @editable should be added
   * @path: the `SitTreePath` string this edit was initiated for
   *
   * Indicates that editing has started on @renderer and that @editable
   * should be added to the owning cell-layouting widget at @cell_area.
   */
  cell_area_signals[SIGNAL_ADD_EDITABLE] =
    g_signal_new (I_("add-editable"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  0, /* No class closure here */
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_OBJECT_BOXED_STRING,
                  G_TYPE_NONE, 4,
                  SIT_TYPE_CELL_RENDERER,
                  SIT_TYPE_CELL_EDITABLE,
                  SIT_TYPE_RECTANGLE,
                  G_TYPE_STRING);


  /**
   * SitCellArea::remove-editable:
   * @area: the `SitCellArea` where editing finished
   * @renderer: the `SitCellRenderer` that finished editeding
   * @editable: the `SitCellEditable` widget to remove
   *
   * Indicates that editing finished on @renderer and that @editable
   * should be removed from the owning cell-layouting widget.
   */
  cell_area_signals[SIGNAL_REMOVE_EDITABLE] =
    g_signal_new (I_("remove-editable"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  0, /* No class closure here */
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_OBJECT,
                  G_TYPE_NONE, 2,
                  SIT_TYPE_CELL_RENDERER,
                  SIT_TYPE_CELL_EDITABLE);

  /**
   * SitCellArea::focus-changed:
   * @area: the `SitCellArea` where focus changed
   * @renderer: the `SitCellRenderer` that has focus
   * @path: the current `SitTreePath` string set for @area
   *
   * Indicates that focus changed on this @area. This signal
   * is emitted either as a result of focus handling or event
   * handling.
   *
   * It's possible that the signal is emitted even if the
   * currently focused renderer did not change, this is
   * because focus may change to the same renderer in the
   * same cell area for a different row of data.
   */
  cell_area_signals[SIGNAL_FOCUS_CHANGED] =
    g_signal_new (I_("focus-changed"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  0, /* No class closure here */
                  NULL, NULL,
                  _sit_marshal_VOID__OBJECT_STRING,
                  G_TYPE_NONE, 2,
                  SIT_TYPE_CELL_RENDERER,
                  G_TYPE_STRING);

  /* Properties */
  /**
   * SitCellArea:focus-cell:
   *
   * The cell in the area that currently has focus
   */
  g_object_class_install_property (object_class,
                                   PROP_FOCUS_CELL,
                                   g_param_spec_object ("focus-cell", NULL, NULL,
                                                        SIT_TYPE_CELL_RENDERER,
                                                        SIT_PARAM_READWRITE));

  /**
   * SitCellArea:edited-cell:
   *
   * The cell in the area that is currently edited
   *
   * This property is read-only and only changes as
   * a result of a call sit_cell_area_activate_cell().
   */
  g_object_class_install_property (object_class,
                                   PROP_EDITED_CELL,
                                   g_param_spec_object ("edited-cell", NULL, NULL,
                                                        SIT_TYPE_CELL_RENDERER,
                                                        SIT_PARAM_READABLE));

  /**
   * SitCellArea:edit-widget:
   *
   * The widget currently editing the edited cell
   *
   * This property is read-only and only changes as
   * a result of a call sit_cell_area_activate_cell().
   */
  g_object_class_install_property (object_class,
                                   PROP_EDIT_WIDGET,
                                   g_param_spec_object ("edit-widget", NULL, NULL,
                                                        SIT_TYPE_CELL_EDITABLE,
                                                        SIT_PARAM_READABLE));

  /* Pool for Cell Properties */
  if (!cell_property_pool)
    cell_property_pool = g_param_spec_pool_new (FALSE);
}

/*************************************************************
 *                    CellInfo Basics                        *
 *************************************************************/
static CellInfo *
cell_info_new (SitCellLayoutDataFunc  func,
               gpointer               data,
               GDestroyNotify         destroy)
{
  CellInfo *info = g_slice_new0 (CellInfo);

  info->func     = func;
  info->data     = data;
  info->destroy  = destroy;

  return info;
}

static void
cell_info_free (CellInfo *info)
{
  if (info->destroy)
    info->destroy (info->data);

  g_slist_free_full (info->attributes, (GDestroyNotify)cell_attribute_free);

  g_slice_free (CellInfo, info);
}

static CellAttribute  *
cell_attribute_new  (SitCellRenderer       *renderer,
                     const char            *attribute,
                     int                    column)
{
  GParamSpec *pspec;

  /* Check if the attribute really exists and point to
   * the property string installed on the cell renderer
   * class (dont dup the string)
   */
  pspec = g_object_class_find_property (G_OBJECT_GET_CLASS (renderer), attribute);

  if (pspec)
    {
      CellAttribute *cell_attribute = g_slice_new (CellAttribute);

      cell_attribute->attribute = pspec->name;
      cell_attribute->column    = column;

      return cell_attribute;
    }

  return NULL;
}

static void
cell_attribute_free (CellAttribute *attribute)
{
  g_slice_free (CellAttribute, attribute);
}

/* GCompareFunc for g_slist_find_custom() */
static int
cell_attribute_find (CellAttribute *cell_attribute,
                     const char    *attribute)
{
  return g_strcmp0 (cell_attribute->attribute, attribute);
}

/*************************************************************
 *                      GObjectClass                         *
 *************************************************************/
static void
sit_cell_area_finalize (GObject *object)
{
  SitCellArea        *area   = SIT_CELL_AREA (object);
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  /* All cell renderers should already be removed at this point,
   * just kill our (empty) hash tables here.
   */
  g_hash_table_destroy (priv->cell_info);
  g_hash_table_destroy (priv->focus_siblings);

  g_free (priv->current_path);

  G_OBJECT_CLASS (sit_cell_area_parent_class)->finalize (object);
}


static void
sit_cell_area_dispose (GObject *object)
{
  /* This removes every cell renderer that may be added to the SitCellArea,
   * subclasses should be breaking references to the SitCellRenderers
   * at this point.
   */
  sit_cell_layout_clear (SIT_CELL_LAYOUT (object));

  /* Remove any ref to a focused/edited cell */
  sit_cell_area_set_focus_cell (SIT_CELL_AREA (object), NULL);
  sit_cell_area_set_edited_cell (SIT_CELL_AREA (object), NULL);
  sit_cell_area_set_edit_widget (SIT_CELL_AREA (object), NULL);

  G_OBJECT_CLASS (sit_cell_area_parent_class)->dispose (object);
}

static void
sit_cell_area_set_property (GObject       *object,
                            guint          prop_id,
                            const GValue  *value,
                            GParamSpec    *pspec)
{
  SitCellArea *area = SIT_CELL_AREA (object);

  switch (prop_id)
    {
    case PROP_FOCUS_CELL:
      sit_cell_area_set_focus_cell (area, (SitCellRenderer *)g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_cell_area_get_property (GObject     *object,
                            guint        prop_id,
                            GValue      *value,
                            GParamSpec  *pspec)
{
  SitCellArea        *area = SIT_CELL_AREA (object);
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  switch (prop_id)
    {
    case PROP_FOCUS_CELL:
      g_value_set_object (value, priv->focus_cell);
      break;
    case PROP_EDITED_CELL:
      g_value_set_object (value, priv->edited_cell);
      break;
    case PROP_EDIT_WIDGET:
      g_value_set_object (value, priv->edit_widget);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

/*************************************************************
 *                    SitCellAreaClass                       *
 *************************************************************/
static void
sit_cell_area_real_add (SitCellArea         *area,
			SitCellRenderer     *renderer)
{
    g_warning ("SitCellAreaClass::add not implemented for '%s'",
               g_type_name (G_TYPE_FROM_INSTANCE (area)));
}

static void
sit_cell_area_real_remove (SitCellArea         *area,
			   SitCellRenderer     *renderer)
{
    g_warning ("SitCellAreaClass::remove not implemented for '%s'",
               g_type_name (G_TYPE_FROM_INSTANCE (area)));
}

static void
sit_cell_area_real_foreach (SitCellArea         *area,
			    SitCellCallback      callback,
			    gpointer             callback_data)
{
    g_warning ("SitCellAreaClass::foreach not implemented for '%s'",
               g_type_name (G_TYPE_FROM_INSTANCE (area)));
}

static void
sit_cell_area_real_foreach_alloc (SitCellArea         *area,
				  SitCellAreaContext  *context,
				  SitWidget           *widget,
				  const SitRectangle  *cell_area,
				  const SitRectangle  *background_area,
				  SitCellAllocCallback callback,
				  gpointer             callback_data)
{
    g_warning ("SitCellAreaClass::foreach_alloc not implemented for '%s'",
               g_type_name (G_TYPE_FROM_INSTANCE (area)));
}

static int
sit_cell_area_real_event (SitCellArea          *area,
                          SitCellAreaContext   *context,
                          SitWidget            *widget,
                          SitEvent             *event,
                          const SitRectangle   *cell_area,
                          SitCellRendererState  flags)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  gboolean            retval = FALSE;
  SitEventType        event_type = sit_event_get_event_type (event);

  if (event_type == SIT_KEY_PRESS && (flags & SIT_CELL_RENDERER_FOCUSED) != 0)
    {
      /* Cancel any edits in progress */
      if (priv->edited_cell &&
          sit_key_event_get_keyval (event) == SIT_KEY_Escape)
        {
          sit_cell_area_stop_editing (area, TRUE);
          retval = TRUE;
        }
    }
  else if (event_type == SIT_BUTTON_PRESS)
    {
      guint button;

      button = sit_button_event_get_button (event);
      if (button == SIT_BUTTON_PRIMARY)
        {
          SitCellRenderer *renderer = NULL;
          SitCellRenderer *focus_renderer;
          SitRectangle     alloc_area;
          double event_x, event_y;
          double nx, ny;
          double x, y;
          SitNative *native;

          /* We may need some semantics to tell us the offset of the event
           * window we are handling events for (i.e. SitTreeView has a bin_window) */
          sit_event_get_position (event, &event_x, &event_y);

          native = sit_widget_get_native (widget);
          sit_native_get_surface_transform (native, &nx, &ny);
          sit_widget_translate_coordinates (SIT_WIDGET (native), widget, event_x - nx, event_y - ny, &x, &y);
          event_x = x;
          event_y = y;

          /* Dont try to search for an event coordinate that is not in the area, that will
           * trigger a runtime warning.
           */
          if (event_x >= cell_area->x && event_x <= cell_area->x + cell_area->width &&
              event_y >= cell_area->y && event_y <= cell_area->y + cell_area->height)
            renderer =
              sit_cell_area_get_cell_at_position (area, context, widget,
                                                  cell_area, event_x, event_y,
                                                  &alloc_area);

          if (renderer)
            {
              focus_renderer = sit_cell_area_get_focus_from_sibling (area, renderer);
              if (!focus_renderer)
                focus_renderer = renderer;

              /* If we're already editing, cancel it and set focus */
              if (sit_cell_area_get_edited_cell (area))
                {
                  /* XXX Was it really canceled in this case ? */
                  sit_cell_area_stop_editing (area, TRUE);
                  sit_cell_area_set_focus_cell (area, focus_renderer);
                  retval = TRUE;
                }
              else
                {
                  /* If we are activating via a focus sibling,
                   * we need to fetch the right cell area for the real event renderer */
                  if (focus_renderer != renderer)
                    sit_cell_area_get_cell_allocation (area, context, widget, focus_renderer,
                                                       cell_area, &alloc_area);

                  sit_cell_area_set_focus_cell (area, focus_renderer);
                  retval = sit_cell_area_activate_cell (area, widget, focus_renderer,
                                                        event, &alloc_area, flags);
                }
            }
        }
    }

  return retval;
}

static gboolean
snapshot_cell (SitCellRenderer        *renderer,
               const SitRectangle     *cell_area,
               const SitRectangle     *cell_background,
               CellRenderData         *data)
{
  SitCellRenderer      *focus_cell;
  SitCellRendererState  flags;
  SitRectangle          inner_area;

  focus_cell = sit_cell_area_get_focus_cell (data->area);
  flags      = data->render_flags;

  sit_cell_area_inner_cell_area (data->area, data->widget, cell_area, &inner_area);

  if ((flags & SIT_CELL_RENDERER_FOCUSED) &&
      (data->focus_all ||
       (focus_cell &&
        (renderer == focus_cell ||
         sit_cell_area_is_focus_sibling (data->area, focus_cell, renderer)))))
    {
      SitRectangle cell_focus;

      sit_cell_renderer_get_aligned_area (renderer, data->widget, flags, &inner_area, &cell_focus);

      if (data->first_focus)
        {
          data->first_focus = FALSE;
          data->focus_rect  = cell_focus;
        }
      else
        {
          sit_rectangle_union (&data->focus_rect, &cell_focus, &data->focus_rect);
        }
    }

  sit_cell_renderer_snapshot (renderer, data->snapshot, data->widget,
                              cell_background, &inner_area, flags);

  return FALSE;
}

static void
sit_cell_area_real_snapshot (SitCellArea          *area,
                             SitCellAreaContext   *context,
                             SitWidget            *widget,
                             SitSnapshot          *snapshot,
                             const SitRectangle   *background_area,
                             const SitRectangle   *cell_area,
                             SitCellRendererState  flags,
                             gboolean              paint_focus)
{
  CellRenderData render_data =
    {
      area,
      widget,
      snapshot,
      { 0, },
      flags,
      paint_focus,
      FALSE, TRUE
    };

  /* Make sure we dont paint a focus rectangle while there
   * is an editable widget in play
   */
  if (sit_cell_area_get_edited_cell (area))
    render_data.paint_focus = FALSE;

  if (!sit_widget_has_visible_focus (widget))
    render_data.paint_focus = FALSE;

  /* If no cell can activate but the caller wants focus painted,
   * then we paint focus around all cells */
  if ((flags & SIT_CELL_RENDERER_FOCUSED) != 0 && paint_focus &&
      !sit_cell_area_is_activatable (area))
    render_data.focus_all = TRUE;

  sit_cell_area_foreach_alloc (area, context, widget, cell_area, background_area,
                               (SitCellAllocCallback) snapshot_cell, &render_data);

  if (render_data.paint_focus &&
      render_data.focus_rect.width != 0 &&
      render_data.focus_rect.height != 0)
    {
      SitStyleContext *style_context;
      SitStateFlags renderer_state = 0;

      style_context = sit_widget_get_style_context (widget);
      sit_style_context_save (style_context);

      renderer_state = sit_cell_renderer_get_state (NULL, widget, flags);
      sit_style_context_set_state (style_context, renderer_state);

      sit_snapshot_render_focus (snapshot, style_context,
                                 render_data.focus_rect.x,     render_data.focus_rect.y,
                                 render_data.focus_rect.width, render_data.focus_rect.height);

      sit_style_context_restore (style_context);
    }
}

static void
apply_cell_attributes (SitCellRenderer *renderer,
                       CellInfo        *info,
                       AttributeData   *data)
{
  CellAttribute *attribute;
  GSList        *list;
  GValue         value = G_VALUE_INIT;
  gboolean       is_expander;
  gboolean       is_expanded;

  g_object_freeze_notify (G_OBJECT (renderer));

  /* Whether a row expands or is presently expanded can only be
   * provided by the view (as these states can vary across views
   * accessing the same model).
   */
  is_expander = sit_cell_renderer_get_is_expander (renderer);
  if (is_expander != data->is_expander)
    sit_cell_renderer_set_is_expander (renderer, data->is_expander);

  is_expanded = sit_cell_renderer_get_is_expanded (renderer);
  if (is_expanded != data->is_expanded)
    sit_cell_renderer_set_is_expanded (renderer, data->is_expanded);

  /* Apply the attributes directly to the renderer */
  for (list = info->attributes; list; list = list->next)
    {
      attribute = list->data;

      sit_tree_model_get_value (data->model, data->iter, attribute->column, &value);
      g_object_set_property (G_OBJECT (renderer), attribute->attribute, &value);
      g_value_unset (&value);
    }

  /* Call any SitCellLayoutDataFunc that may have been set by the user
   */
  if (info->func)
    info->func (info->proxy ? info->proxy : SIT_CELL_LAYOUT (data->area), renderer,
		data->model, data->iter, info->data);

  g_object_thaw_notify (G_OBJECT (renderer));
}

static void
sit_cell_area_real_apply_attributes (SitCellArea           *area,
                                     SitTreeModel          *tree_model,
                                     SitTreeIter           *iter,
                                     gboolean               is_expander,
                                     gboolean               is_expanded)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  AttributeData       data;
  SitTreePath        *path;

  /* Feed in data needed to apply to every renderer */
  data.area        = area;
  data.model       = tree_model;
  data.iter        = iter;
  data.is_expander = is_expander;
  data.is_expanded = is_expanded;

  /* Go over any cells that have attributes or custom SitCellLayoutDataFuncs and
   * apply the data from the treemodel */
  g_hash_table_foreach (priv->cell_info, (GHFunc)apply_cell_attributes, &data);

  /* Update the currently applied path */
  g_free (priv->current_path);
  path               = sit_tree_model_get_path (tree_model, iter);
  priv->current_path = sit_tree_path_to_string (path);
  sit_tree_path_free (path);
}

static SitCellAreaContext *
sit_cell_area_real_create_context (SitCellArea *area)
{
  g_warning ("SitCellAreaClass::create_context not implemented for '%s'",
             g_type_name (G_TYPE_FROM_INSTANCE (area)));

  return NULL;
}

static SitCellAreaContext *
sit_cell_area_real_copy_context (SitCellArea        *area,
				 SitCellAreaContext *context)
{
  g_warning ("SitCellAreaClass::copy_context not implemented for '%s'",
             g_type_name (G_TYPE_FROM_INSTANCE (area)));

  return NULL;
}

static SitSizeRequestMode
sit_cell_area_real_get_request_mode (SitCellArea *area)
{
  /* By default cell areas are height-for-width. */
  return SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
sit_cell_area_real_get_preferred_width (SitCellArea        *area,
					SitCellAreaContext *context,
					SitWidget          *widget,
					int                *minimum_width,
					int                *natural_width)
{
  g_warning ("SitCellAreaClass::get_preferred_width not implemented for '%s'",
	     g_type_name (G_TYPE_FROM_INSTANCE (area)));
}

static void
sit_cell_area_real_get_preferred_height (SitCellArea        *area,
					 SitCellAreaContext *context,
					 SitWidget          *widget,
					 int                *minimum_height,
					 int                *natural_height)
{
  g_warning ("SitCellAreaClass::get_preferred_height not implemented for '%s'",
	     g_type_name (G_TYPE_FROM_INSTANCE (area)));
}

static void
sit_cell_area_real_get_preferred_height_for_width (SitCellArea        *area,
                                                   SitCellAreaContext *context,
                                                   SitWidget          *widget,
						   int                 width,
                                                   int                *minimum_height,
                                                   int                *natural_height)
{
  /* If the area doesn't do height-for-width, fallback on base preferred height */
  SIT_CELL_AREA_GET_CLASS (area)->get_preferred_height (area, context, widget, minimum_height, natural_height);
}

static void
sit_cell_area_real_get_preferred_width_for_height (SitCellArea        *area,
                                                   SitCellAreaContext *context,
                                                   SitWidget          *widget,
                                                   int                 height,
                                                   int                *minimum_width,
                                                   int                *natural_width)
{
  /* If the area doesn't do width-for-height, fallback on base preferred width */
  SIT_CELL_AREA_GET_CLASS (area)->get_preferred_width (area, context, widget, minimum_width, natural_width);
}

static gboolean
get_is_activatable (SitCellRenderer *renderer,
                    gboolean        *activatable)
{

  if (sit_cell_renderer_is_activatable (renderer))
    *activatable = TRUE;

  return *activatable;
}

static gboolean
sit_cell_area_real_is_activatable (SitCellArea *area)
{
  gboolean activatable = FALSE;

  /* Checks if any renderer can focus for the currently applied
   * attributes.
   *
   * Subclasses can override this in the case that they are also
   * rendering widgets as well as renderers.
   */
  sit_cell_area_foreach (area, (SitCellCallback)get_is_activatable, &activatable);

  return activatable;
}

static gboolean
sit_cell_area_real_activate (SitCellArea         *area,
                             SitCellAreaContext  *context,
                             SitWidget           *widget,
                             const SitRectangle  *cell_area,
                             SitCellRendererState flags,
                             gboolean             edit_only)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  SitRectangle        renderer_area;
  SitCellRenderer    *activate_cell = NULL;
  SitCellRendererMode mode;

  if (priv->focus_cell)
    {
      g_object_get (priv->focus_cell, "mode", &mode, NULL);

      if (sit_cell_renderer_get_visible (priv->focus_cell) &&
          (edit_only ? mode == SIT_CELL_RENDERER_MODE_EDITABLE :
           mode != SIT_CELL_RENDERER_MODE_INERT))
        activate_cell = priv->focus_cell;
    }
  else
    {
      GList *cells, *l;

      /* SitTreeView sometimes wants to activate a cell when no
       * cells are in focus.
       */
      cells = sit_cell_layout_get_cells (SIT_CELL_LAYOUT (area));
      for (l = cells; l && !activate_cell; l = l->next)
        {
          SitCellRenderer *renderer = l->data;

          g_object_get (renderer, "mode", &mode, NULL);

          if (sit_cell_renderer_get_visible (renderer) &&
              (edit_only ? mode == SIT_CELL_RENDERER_MODE_EDITABLE :
               mode != SIT_CELL_RENDERER_MODE_INERT))
            activate_cell = renderer;
        }
      g_list_free (cells);
    }

  if (activate_cell)
    {
      /* Get the allocation of the focused cell.
       */
      sit_cell_area_get_cell_allocation (area, context, widget, activate_cell,
                                         cell_area, &renderer_area);

      /* Activate or Edit the cell
       *
       * Currently just not sending an event, renderers afaics dont use
       * the event argument anyway, worst case is we can synthesize one.
       */
      if (sit_cell_area_activate_cell (area, widget, activate_cell, NULL,
                                       &renderer_area, flags))
        return TRUE;
    }

  return FALSE;
}

static gboolean
sit_cell_area_real_focus (SitCellArea           *area,
			  SitDirectionType       direction)
{
  g_warning ("SitCellAreaClass::focus not implemented for '%s'",
             g_type_name (G_TYPE_FROM_INSTANCE (area)));
  return FALSE;
}

/*************************************************************
 *                   SitCellLayoutIface                      *
 *************************************************************/
static void
sit_cell_area_cell_layout_init (SitCellLayoutIface *iface)
{
  iface->pack_start         = sit_cell_area_pack_default;
  iface->pack_end           = sit_cell_area_pack_default;
  iface->clear              = sit_cell_area_clear;
  iface->add_attribute      = sit_cell_area_add_attribute;
  iface->set_cell_data_func = sit_cell_area_set_cell_data_func;
  iface->clear_attributes   = sit_cell_area_clear_attributes;
  iface->reorder            = sit_cell_area_reorder;
  iface->get_cells          = sit_cell_area_get_cells;
  iface->get_area           = sit_cell_area_get_area;
}

static void
sit_cell_area_pack_default (SitCellLayout         *cell_layout,
                            SitCellRenderer       *renderer,
                            gboolean               expand)
{
  sit_cell_area_add (SIT_CELL_AREA (cell_layout), renderer);
}

static void
sit_cell_area_clear (SitCellLayout *cell_layout)
{
  SitCellArea *area = SIT_CELL_AREA (cell_layout);
  GList *l, *cells  =
    sit_cell_layout_get_cells (cell_layout);

  for (l = cells; l; l = l->next)
    {
      SitCellRenderer *renderer = l->data;
      sit_cell_area_remove (area, renderer);
    }

  g_list_free (cells);
}

static void
sit_cell_area_add_attribute (SitCellLayout         *cell_layout,
                             SitCellRenderer       *renderer,
                             const char            *attribute,
                             int                    column)
{
  sit_cell_area_attribute_connect (SIT_CELL_AREA (cell_layout),
                                   renderer, attribute, column);
}

static void
sit_cell_area_set_cell_data_func (SitCellLayout         *cell_layout,
                                  SitCellRenderer       *renderer,
                                  SitCellLayoutDataFunc  func,
                                  gpointer               func_data,
                                  GDestroyNotify         destroy)
{
  SitCellArea *area   = SIT_CELL_AREA (cell_layout);

  _sit_cell_area_set_cell_data_func_with_proxy (area, renderer, (GFunc)func, func_data, destroy, NULL);
}

static void
sit_cell_area_clear_attributes (SitCellLayout         *cell_layout,
                                SitCellRenderer       *renderer)
{
  SitCellArea        *area = SIT_CELL_AREA (cell_layout);
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  CellInfo           *info;

  info = g_hash_table_lookup (priv->cell_info, renderer);

  if (info)
    {
      g_slist_free_full (info->attributes, (GDestroyNotify)cell_attribute_free);
      info->attributes = NULL;
    }
}

static void
sit_cell_area_reorder (SitCellLayout   *cell_layout,
                       SitCellRenderer *cell,
                       int              position)
{
  g_warning ("SitCellLayout::reorder not implemented for '%s'",
             g_type_name (G_TYPE_FROM_INSTANCE (cell_layout)));
}

static gboolean
accum_cells (SitCellRenderer *renderer,
             GList          **accum)
{
  *accum = g_list_prepend (*accum, renderer);

  return FALSE;
}

static GList *
sit_cell_area_get_cells (SitCellLayout *cell_layout)
{
  GList *cells = NULL;

  sit_cell_area_foreach (SIT_CELL_AREA (cell_layout),
                         (SitCellCallback)accum_cells,
                         &cells);

  return g_list_reverse (cells);
}

static SitCellArea *
sit_cell_area_get_area (SitCellLayout *cell_layout)
{
  return SIT_CELL_AREA (cell_layout);
}

/*************************************************************
 *                   SitBuildableIface                       *
 *************************************************************/
static void
sit_cell_area_buildable_init (SitBuildableIface *iface)
{
  iface->add_child = _sit_cell_layout_buildable_add_child;
  iface->custom_tag_start = _sit_cell_layout_buildable_custom_tag_start;
  iface->custom_tag_end = sit_cell_area_buildable_custom_tag_end;
}

static void
sit_cell_area_buildable_custom_tag_end (SitBuildable *buildable,
                                        SitBuilder   *builder,
                                        GObject      *child,
                                        const char   *tagname,
                                        gpointer      data)
{
  /* Just ignore the boolean return from here */
  _sit_cell_layout_buildable_custom_tag_end (buildable, builder, child, tagname, data);
}

/*************************************************************
 *                            API                            *
 *************************************************************/

/**
 * sit_cell_area_add:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` to add to @area
 *
 * Adds @renderer to @area with the default child cell properties.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_add (SitCellArea        *area,
                   SitCellRenderer    *renderer)
{
  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));

  SIT_CELL_AREA_GET_CLASS (area)->add (area, renderer);
}

/**
 * sit_cell_area_remove:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` to remove from @area
 *
 * Removes @renderer from @area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_remove (SitCellArea        *area,
                      SitCellRenderer    *renderer)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  GList              *renderers, *l;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));

  /* Remove any custom attributes and custom cell data func here first */
  g_hash_table_remove (priv->cell_info, renderer);

  /* Remove focus siblings of this renderer */
  g_hash_table_remove (priv->focus_siblings, renderer);

  /* Remove this renderer from any focus renderer's sibling list */
  renderers = sit_cell_layout_get_cells (SIT_CELL_LAYOUT (area));

  for (l = renderers; l; l = l->next)
    {
      SitCellRenderer *focus_renderer = l->data;

      if (sit_cell_area_is_focus_sibling (area, focus_renderer, renderer))
        {
          sit_cell_area_remove_focus_sibling (area, focus_renderer, renderer);
          break;
        }
    }

  g_list_free (renderers);

  SIT_CELL_AREA_GET_CLASS (area)->remove (area, renderer);
}

static gboolean
get_has_renderer (SitCellRenderer  *renderer,
                  HasRendererCheck *check)
{
  if (renderer == check->renderer)
    check->has_renderer = TRUE;

  return check->has_renderer;
}

/**
 * sit_cell_area_has_renderer:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` to check
 *
 * Checks if @area contains @renderer.
 *
 * Returns: %TRUE if @renderer is in the @area.
 *
 * Deprecated: 4.10
 */
gboolean
sit_cell_area_has_renderer (SitCellArea     *area,
                            SitCellRenderer *renderer)
{
  HasRendererCheck check = { renderer, FALSE };

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), FALSE);
  g_return_val_if_fail (SIT_IS_CELL_RENDERER (renderer), FALSE);

  sit_cell_area_foreach (area, (SitCellCallback)get_has_renderer, &check);

  return check.has_renderer;
}

/**
 * sit_cell_area_foreach:
 * @area: a `SitCellArea`
 * @callback: (scope call): the `SitCellCallback` to call
 * @callback_data: user provided data pointer
 *
 * Calls @callback for every `SitCellRenderer` in @area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_foreach (SitCellArea        *area,
                       SitCellCallback     callback,
                       gpointer            callback_data)
{
  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (callback != NULL);

  SIT_CELL_AREA_GET_CLASS (area)->foreach (area, callback, callback_data);
}

/**
 * sit_cell_area_foreach_alloc:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context for this row of data.
 * @widget: the `SitWidget` that @area is rendering to
 * @cell_area: the @widget relative coordinates and size for @area
 * @background_area: the @widget relative coordinates of the background area
 * @callback: (scope call): the `SitCellAllocCallback` to call
 * @callback_data: user provided data pointer
 *
 * Calls @callback for every `SitCellRenderer` in @area with the
 * allocated rectangle inside @cell_area.
 */
void
sit_cell_area_foreach_alloc (SitCellArea          *area,
                             SitCellAreaContext   *context,
                             SitWidget            *widget,
                             const SitRectangle   *cell_area,
                             const SitRectangle   *background_area,
                             SitCellAllocCallback  callback,
                             gpointer              callback_data)
{
  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (cell_area != NULL);
  g_return_if_fail (callback != NULL);

  SIT_CELL_AREA_GET_CLASS (area)->foreach_alloc (area, context, widget,
						 cell_area, background_area,
						 callback, callback_data);
}

/**
 * sit_cell_area_event:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context for this row of data.
 * @widget: the `SitWidget` that @area is rendering to
 * @event: the `SitEvent` to handle
 * @cell_area: the @widget relative coordinates for @area
 * @flags: the `SitCellRenderer`State for @area in this row.
 *
 * Delegates event handling to a `SitCellArea`.
 *
 * Returns: %TRUE if the event was handled by @area.
 *
 * Deprecated: 4.10
 */
int
sit_cell_area_event (SitCellArea          *area,
                     SitCellAreaContext   *context,
                     SitWidget            *widget,
                     SitEvent             *event,
                     const SitRectangle   *cell_area,
                     SitCellRendererState  flags)
{
  SitCellAreaClass *class;

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), 0);
  g_return_val_if_fail (SIT_IS_CELL_AREA_CONTEXT (context), 0);
  g_return_val_if_fail (SIT_IS_WIDGET (widget), 0);
  g_return_val_if_fail (event != NULL, 0);
  g_return_val_if_fail (cell_area != NULL, 0);

  class = SIT_CELL_AREA_GET_CLASS (area);

  if (class->event)
    return class->event (area, context, widget, event, cell_area, flags);

  g_warning ("SitCellAreaClass::event not implemented for '%s'",
             g_type_name (G_TYPE_FROM_INSTANCE (area)));
  return 0;
}

/**
 * sit_cell_area_snapshot:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context for this row of data.
 * @widget: the `SitWidget` that @area is rendering to
 * @snapshot: the `SitSnapshot` to draw to
 * @background_area: the @widget relative coordinates for @area’s background
 * @cell_area: the @widget relative coordinates for @area
 * @flags: the `SitCellRenderer`State for @area in this row.
 * @paint_focus: whether @area should paint focus on focused cells for focused rows or not.
 *
 * Snapshots @area’s cells according to @area’s layout onto at
 * the given coordinates.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_snapshot (SitCellArea          *area,
                        SitCellAreaContext   *context,
                        SitWidget            *widget,
                        SitSnapshot          *snapshot,
                        const SitRectangle   *background_area,
                        const SitRectangle   *cell_area,
                        SitCellRendererState  flags,
                        gboolean              paint_focus)
{
  SitCellAreaClass *class;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (snapshot != NULL);
  g_return_if_fail (background_area != NULL);
  g_return_if_fail (cell_area != NULL);

  class = SIT_CELL_AREA_GET_CLASS (area);

  if (class->snapshot)
    class->snapshot (area, context, widget, snapshot, background_area, cell_area, flags, paint_focus);
  else
    g_warning ("SitCellAreaClass::snapshot not implemented for '%s'",
               g_type_name (G_TYPE_FROM_INSTANCE (area)));
}

static gboolean
get_cell_allocation (SitCellRenderer        *renderer,
                     const SitRectangle     *cell_area,
                     const SitRectangle     *cell_background,
                     RendererAllocationData *data)
{
  if (data->renderer == renderer)
    data->allocation = *cell_area;

  return (data->renderer == renderer);
}

/**
 * sit_cell_area_get_cell_allocation:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context used to hold sizes for @area.
 * @widget: the `SitWidget` that @area is rendering on
 * @renderer: the `SitCellRenderer` to get the allocation for
 * @cell_area: the whole allocated area for @area in @widget
 *             for this row
 * @allocation: (out): where to store the allocation for @renderer
 *
 * Derives the allocation of @renderer inside @area if @area
 * were to be rendered in @cell_area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_get_cell_allocation (SitCellArea          *area,
                                   SitCellAreaContext   *context,
                                   SitWidget            *widget,
                                   SitCellRenderer      *renderer,
                                   const SitRectangle   *cell_area,
                                   SitRectangle         *allocation)
{
  RendererAllocationData data = { renderer, { 0, } };

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_AREA_CONTEXT (context));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));
  g_return_if_fail (cell_area != NULL);
  g_return_if_fail (allocation != NULL);

  sit_cell_area_foreach_alloc (area, context, widget, cell_area, cell_area,
                               (SitCellAllocCallback)get_cell_allocation, &data);

  *allocation = data.allocation;
}

static gboolean
get_cell_by_position (SitCellRenderer     *renderer,
                      const SitRectangle  *cell_area,
                      const SitRectangle  *cell_background,
                      CellByPositionData  *data)
{
  if (data->x >= cell_area->x && data->x < cell_area->x + cell_area->width &&
      data->y >= cell_area->y && data->y < cell_area->y + cell_area->height)
    {
      data->renderer  = renderer;
      data->cell_area = *cell_area;
    }

  return (data->renderer != NULL);
}

/**
 * sit_cell_area_get_cell_at_position:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context used to hold sizes for @area.
 * @widget: the `SitWidget` that @area is rendering on
 * @cell_area: the whole allocated area for @area in @widget
 *   for this row
 * @x: the x position
 * @y: the y position
 * @alloc_area: (out) (optional): where to store the inner allocated area of the
 *   returned cell renderer
 *
 * Gets the `SitCellRenderer` at @x and @y coordinates inside @area and optionally
 * returns the full cell allocation for it inside @cell_area.
 *
 * Returns: (transfer none): the `SitCellRenderer` at @x and @y.
 *
 * Deprecated: 4.10
 */
SitCellRenderer *
sit_cell_area_get_cell_at_position (SitCellArea          *area,
                                    SitCellAreaContext   *context,
                                    SitWidget            *widget,
                                    const SitRectangle   *cell_area,
                                    int                   x,
                                    int                   y,
                                    SitRectangle         *alloc_area)
{
  CellByPositionData data = { x, y, NULL, { 0, } };

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);
  g_return_val_if_fail (SIT_IS_CELL_AREA_CONTEXT (context), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (widget), NULL);
  g_return_val_if_fail (cell_area != NULL, NULL);
  g_return_val_if_fail (x >= cell_area->x && x <= cell_area->x + cell_area->width, NULL);
  g_return_val_if_fail (y >= cell_area->y && y <= cell_area->y + cell_area->height, NULL);

  sit_cell_area_foreach_alloc (area, context, widget, cell_area, cell_area,
                               (SitCellAllocCallback)get_cell_by_position, &data);

  if (alloc_area)
    *alloc_area = data.cell_area;

  return data.renderer;
}

/*************************************************************
 *                      API: Geometry                        *
 *************************************************************/
/**
 * sit_cell_area_create_context:
 * @area: a `SitCellArea`
 *
 * Creates a `SitCellArea`Context to be used with @area for
 * all purposes. `SitCellArea`Context stores geometry information
 * for rows for which it was operated on, it is important to use
 * the same context for the same row of data at all times (i.e.
 * one should render and handle events with the same `SitCellArea`Context
 * which was used to request the size of those rows of data).
 *
 * Returns: (transfer full): a newly created `SitCellArea`Context which can be used with @area.
 *
 * Deprecated: 4.10
 */
SitCellAreaContext *
sit_cell_area_create_context (SitCellArea *area)
{
  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);

  return SIT_CELL_AREA_GET_CLASS (area)->create_context (area);
}

/**
 * sit_cell_area_copy_context:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context to copy
 *
 * This is sometimes needed for cases where rows need to share
 * alignments in one orientation but may be separately grouped
 * in the opposing orientation.
 *
 * For instance, `SitIconView` creates all icons (rows) to have
 * the same width and the cells theirin to have the same
 * horizontal alignments. However each row of icons may have
 * a separate collective height. `SitIconView` uses this to
 * request the heights of each row based on a context which
 * was already used to request all the row widths that are
 * to be displayed.
 *
 * Returns: (transfer full): a newly created `SitCellArea`Context copy of @context.
 *
 * Deprecated: 4.10
 */
SitCellAreaContext *
sit_cell_area_copy_context (SitCellArea        *area,
                            SitCellAreaContext *context)
{
  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);
  g_return_val_if_fail (SIT_IS_CELL_AREA_CONTEXT (context), NULL);

  return SIT_CELL_AREA_GET_CLASS (area)->copy_context (area, context);
}

/**
 * sit_cell_area_get_request_mode:
 * @area: a `SitCellArea`
 *
 * Gets whether the area prefers a height-for-width layout
 * or a width-for-height layout.
 *
 * Returns: The `SitSizeRequestMode` preferred by @area.
 */
SitSizeRequestMode
sit_cell_area_get_request_mode (SitCellArea *area)
{
  g_return_val_if_fail (SIT_IS_CELL_AREA (area),
                        SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH);

  return SIT_CELL_AREA_GET_CLASS (area)->get_request_mode (area);
}

/**
 * sit_cell_area_get_preferred_width:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context to perform this request with
 * @widget: the `SitWidget` where @area will be rendering
 * @minimum_width: (out) (optional): location to store the minimum width
 * @natural_width: (out) (optional): location to store the natural width
 *
 * Retrieves a cell area’s initial minimum and natural width.
 *
 * @area will store some geometrical information in @context along the way;
 * when requesting sizes over an arbitrary number of rows, it’s not important
 * to check the @minimum_width and @natural_width of this call but rather to
 * consult sit_cell_area_context_get_preferred_width() after a series of
 * requests.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_get_preferred_width (SitCellArea        *area,
                                   SitCellAreaContext *context,
                                   SitWidget          *widget,
                                   int                *minimum_width,
                                   int                *natural_width)
{
  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_WIDGET (widget));

  SIT_CELL_AREA_GET_CLASS (area)->get_preferred_width (area, context, widget,
						       minimum_width, natural_width);
}

/**
 * sit_cell_area_get_preferred_height_for_width:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context which has already been requested for widths.
 * @widget: the `SitWidget` where @area will be rendering
 * @width: the width for which to check the height of this area
 * @minimum_height: (out) (optional): location to store the minimum height
 * @natural_height: (out) (optional): location to store the natural height
 *
 * Retrieves a cell area’s minimum and natural height if it would be given
 * the specified @width.
 *
 * @area stores some geometrical information in @context along the way
 * while calling sit_cell_area_get_preferred_width(). It’s important to
 * perform a series of sit_cell_area_get_preferred_width() requests with
 * @context first and then call sit_cell_area_get_preferred_height_for_width()
 * on each cell area individually to get the height for width of each
 * fully requested row.
 *
 * If at some point, the width of a single row changes, it should be
 * requested with sit_cell_area_get_preferred_width() again and then
 * the full width of the requested rows checked again with
 * sit_cell_area_context_get_preferred_width().
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_get_preferred_height_for_width (SitCellArea        *area,
                                              SitCellAreaContext *context,
                                              SitWidget          *widget,
                                              int                 width,
                                              int                *minimum_height,
                                              int                *natural_height)
{
  SitCellAreaClass *class;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_WIDGET (widget));

  class = SIT_CELL_AREA_GET_CLASS (area);
  class->get_preferred_height_for_width (area, context, widget, width, minimum_height, natural_height);
}


/**
 * sit_cell_area_get_preferred_height:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context to perform this request with
 * @widget: the `SitWidget` where @area will be rendering
 * @minimum_height: (out) (optional): location to store the minimum height
 * @natural_height: (out) (optional): location to store the natural height
 *
 * Retrieves a cell area’s initial minimum and natural height.
 *
 * @area will store some geometrical information in @context along the way;
 * when requesting sizes over an arbitrary number of rows, it’s not important
 * to check the @minimum_height and @natural_height of this call but rather to
 * consult sit_cell_area_context_get_preferred_height() after a series of
 * requests.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_get_preferred_height (SitCellArea        *area,
                                    SitCellAreaContext *context,
                                    SitWidget          *widget,
                                    int                *minimum_height,
                                    int                *natural_height)
{
  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_WIDGET (widget));

  SIT_CELL_AREA_GET_CLASS (area)->get_preferred_height (area, context, widget,
							minimum_height, natural_height);
}

/**
 * sit_cell_area_get_preferred_width_for_height:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context which has already been requested for widths.
 * @widget: the `SitWidget` where @area will be rendering
 * @height: the height for which to check the width of this area
 * @minimum_width: (out) (optional): location to store the minimum width
 * @natural_width: (out) (optional): location to store the natural width
 *
 * Retrieves a cell area’s minimum and natural width if it would be given
 * the specified @height.
 *
 * @area stores some geometrical information in @context along the way
 * while calling sit_cell_area_get_preferred_height(). It’s important to
 * perform a series of sit_cell_area_get_preferred_height() requests with
 * @context first and then call sit_cell_area_get_preferred_width_for_height()
 * on each cell area individually to get the height for width of each
 * fully requested row.
 *
 * If at some point, the height of a single row changes, it should be
 * requested with sit_cell_area_get_preferred_height() again and then
 * the full height of the requested rows checked again with
 * sit_cell_area_context_get_preferred_height().
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_get_preferred_width_for_height (SitCellArea        *area,
                                              SitCellAreaContext *context,
                                              SitWidget          *widget,
                                              int                 height,
                                              int                *minimum_width,
                                              int                *natural_width)
{
  SitCellAreaClass *class;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_WIDGET (widget));

  class = SIT_CELL_AREA_GET_CLASS (area);
  class->get_preferred_width_for_height (area, context, widget, height, minimum_width, natural_width);
}

/*************************************************************
 *                      API: Attributes                      *
 *************************************************************/

/**
 * sit_cell_area_attribute_connect:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` to connect an attribute for
 * @attribute: the attribute name
 * @column: the `SitTreeModel` column to fetch attribute values from
 *
 * Connects an @attribute to apply values from @column for the
 * `SitTreeModel` in use.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_attribute_connect (SitCellArea        *area,
                                 SitCellRenderer    *renderer,
                                 const char         *attribute,
                                 int                 column)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  CellInfo           *info;
  CellAttribute      *cell_attribute;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));
  g_return_if_fail (attribute != NULL);
  g_return_if_fail (sit_cell_area_has_renderer (area, renderer));

  info = g_hash_table_lookup (priv->cell_info, renderer);

  if (!info)
    {
      info = cell_info_new (NULL, NULL, NULL);

      g_hash_table_insert (priv->cell_info, renderer, info);
    }
  else
    {
      GSList *node;

      /* Check we are not adding the same attribute twice */
      if ((node = g_slist_find_custom (info->attributes, attribute,
                                       (GCompareFunc)cell_attribute_find)) != NULL)
        {
          cell_attribute = node->data;

          g_warning ("Cannot connect attribute '%s' for cell renderer class '%s' "
                     "since '%s' is already attributed to column %d",
                     attribute,
                     G_OBJECT_TYPE_NAME (renderer),
                     attribute, cell_attribute->column);
          return;
        }
    }

  cell_attribute = cell_attribute_new (renderer, attribute, column);

  if (!cell_attribute)
    {
      g_warning ("Cannot connect attribute '%s' for cell renderer class '%s' "
                 "since attribute does not exist",
                 attribute,
                 G_OBJECT_TYPE_NAME (renderer));
      return;
    }

  info->attributes = g_slist_prepend (info->attributes, cell_attribute);
}

/**
 * sit_cell_area_attribute_disconnect:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` to disconnect an attribute for
 * @attribute: the attribute name
 *
 * Disconnects @attribute for the @renderer in @area so that
 * attribute will no longer be updated with values from the
 * model.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_attribute_disconnect (SitCellArea        *area,
                                    SitCellRenderer    *renderer,
                                    const char         *attribute)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  CellInfo           *info;
  CellAttribute      *cell_attribute;
  GSList             *node;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));
  g_return_if_fail (attribute != NULL);
  g_return_if_fail (sit_cell_area_has_renderer (area, renderer));

  info = g_hash_table_lookup (priv->cell_info, renderer);

  if (info)
    {
      node = g_slist_find_custom (info->attributes, attribute,
                                  (GCompareFunc)cell_attribute_find);
      if (node)
        {
          cell_attribute = node->data;

          cell_attribute_free (cell_attribute);

          info->attributes = g_slist_delete_link (info->attributes, node);
        }
    }
}

/**
 * sit_cell_area_attribute_get_column:
 * @area: a `SitCellArea`
 * @renderer: a `SitCellRenderer`
 * @attribute: an attribute on the renderer
 *
 * Returns the model column that an attribute has been mapped to,
 * or -1 if the attribute is not mapped.
 *
 * Returns: the model column, or -1
 *
 * Deprecated: 4.10
 */
int
sit_cell_area_attribute_get_column (SitCellArea     *area,
                                    SitCellRenderer *renderer,
                                    const char      *attribute)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  CellInfo           *info;
  CellAttribute      *cell_attribute;
  GSList             *node;

  info = g_hash_table_lookup (priv->cell_info, renderer);

  if (info)
    {
      node = g_slist_find_custom (info->attributes, attribute,
                                  (GCompareFunc)cell_attribute_find);
      if (node)
        {
          cell_attribute = node->data;
          return cell_attribute->column;
        }
    }

  return -1;
}

/**
 * sit_cell_area_apply_attributes:
 * @area: a `SitCellArea`
 * @tree_model: the `SitTreeModel` to pull values from
 * @iter: the `SitTreeIter` in @tree_model to apply values for
 * @is_expander: whether @iter has children
 * @is_expanded: whether @iter is expanded in the view and
 *               children are visible
 *
 * Applies any connected attributes to the renderers in
 * @area by pulling the values from @tree_model.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_apply_attributes (SitCellArea  *area,
                                SitTreeModel *tree_model,
                                SitTreeIter  *iter,
                                gboolean      is_expander,
                                gboolean      is_expanded)
{
  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_TREE_MODEL (tree_model));
  g_return_if_fail (iter != NULL);

  g_signal_emit (area, cell_area_signals[SIGNAL_APPLY_ATTRIBUTES], 0,
                 tree_model, iter, is_expander, is_expanded);
}

/**
 * sit_cell_area_get_current_path_string:
 * @area: a `SitCellArea`
 *
 * Gets the current `SitTreePath` string for the currently
 * applied `SitTreeIter`, this is implicitly updated when
 * sit_cell_area_apply_attributes() is called and can be
 * used to interact with renderers from `SitCellArea`
 * subclasses.
 *
 * Returns: The current `SitTreePath` string for the current
 * attributes applied to @area. This string belongs to the area and
 * should not be freed.
 */
const char *
sit_cell_area_get_current_path_string (SitCellArea *area)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);

  return priv->current_path;
}


/*************************************************************
 *                    API: Cell Properties                   *
 *************************************************************/
/**
 * sit_cell_area_class_install_cell_property:
 * @aclass: a `SitCellAreaClass`
 * @property_id: the id for the property
 * @pspec: the `GParamSpec` for the property
 *
 * Installs a cell property on a cell area class.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_class_install_cell_property (SitCellAreaClass   *aclass,
                                           guint               property_id,
                                           GParamSpec         *pspec)
{
  g_return_if_fail (SIT_IS_CELL_AREA_CLASS (aclass));
  g_return_if_fail (G_IS_PARAM_SPEC (pspec));
  if (pspec->flags & G_PARAM_WRITABLE)
    g_return_if_fail (aclass->set_cell_property != NULL);
  if (pspec->flags & G_PARAM_READABLE)
    g_return_if_fail (aclass->get_cell_property != NULL);
  g_return_if_fail (property_id > 0);
  g_return_if_fail (PARAM_SPEC_PARAM_ID (pspec) == 0);  /* paranoid */
  g_return_if_fail ((pspec->flags & (G_PARAM_CONSTRUCT | G_PARAM_CONSTRUCT_ONLY)) == 0);

  if (g_param_spec_pool_lookup (cell_property_pool, pspec->name, G_OBJECT_CLASS_TYPE (aclass), TRUE))
    {
      g_warning (G_STRLOC ": class '%s' already contains a cell property named '%s'",
                 G_OBJECT_CLASS_NAME (aclass), pspec->name);
      return;
    }
  g_param_spec_ref (pspec);
  g_param_spec_sink (pspec);
  PARAM_SPEC_SET_PARAM_ID (pspec, property_id);
  g_param_spec_pool_insert (cell_property_pool, pspec, G_OBJECT_CLASS_TYPE (aclass));
}

/**
 * sit_cell_area_class_find_cell_property:
 * @aclass: a `SitCellAreaClass`
 * @property_name: the name of the child property to find
 *
 * Finds a cell property of a cell area class by name.
 *
 * Returns: (transfer none): the `GParamSpec` of the child property
 *
 * Deprecated: 4.10
 */
GParamSpec*
sit_cell_area_class_find_cell_property (SitCellAreaClass   *aclass,
                                        const char         *property_name)
{
  g_return_val_if_fail (SIT_IS_CELL_AREA_CLASS (aclass), NULL);
  g_return_val_if_fail (property_name != NULL, NULL);

  return g_param_spec_pool_lookup (cell_property_pool,
                                   property_name,
                                   G_OBJECT_CLASS_TYPE (aclass),
                                   TRUE);
}

/**
 * sit_cell_area_class_list_cell_properties:
 * @aclass: a `SitCellAreaClass`
 * @n_properties: (out): location to return the number of cell properties found
 *
 * Returns all cell properties of a cell area class.
 *
 * Returns: (array length=n_properties) (transfer container): a newly
 *     allocated %NULL-terminated array of `GParamSpec`*.  The array
 *     must be freed with g_free().
 *
 * Deprecated: 4.10
 */
GParamSpec**
sit_cell_area_class_list_cell_properties (SitCellAreaClass  *aclass,
                                          guint             *n_properties)
{
  GParamSpec **pspecs;
  guint n;

  g_return_val_if_fail (SIT_IS_CELL_AREA_CLASS (aclass), NULL);

  pspecs = g_param_spec_pool_list (cell_property_pool,
                                   G_OBJECT_CLASS_TYPE (aclass),
                                   &n);
  if (n_properties)
    *n_properties = n;

  return pspecs;
}

/**
 * sit_cell_area_add_with_properties:
 * @area: a `SitCellArea`
 * @renderer: a `SitCellRenderer` to be placed inside @area
 * @first_prop_name: the name of the first cell property to set
 * @...: a %NULL-terminated list of property names and values, starting
 *     with @first_prop_name
 *
 * Adds @renderer to @area, setting cell properties at the same time.
 * See sit_cell_area_add() and sit_cell_area_cell_set() for more details.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_add_with_properties (SitCellArea        *area,
                                   SitCellRenderer    *renderer,
                                   const char         *first_prop_name,
                                   ...)
{
  SitCellAreaClass *class;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));

  class = SIT_CELL_AREA_GET_CLASS (area);

  if (class->add)
    {
      va_list var_args;

      class->add (area, renderer);

      va_start (var_args, first_prop_name);
      sit_cell_area_cell_set_valist (area, renderer, first_prop_name, var_args);
      va_end (var_args);
    }
  else
    g_warning ("SitCellAreaClass::add not implemented for '%s'",
               g_type_name (G_TYPE_FROM_INSTANCE (area)));
}

/**
 * sit_cell_area_cell_set:
 * @area: a `SitCellArea`
 * @renderer: a `SitCellRenderer` which is a cell inside @area
 * @first_prop_name: the name of the first cell property to set
 * @...: a %NULL-terminated list of property names and values, starting
 *           with @first_prop_name
 *
 * Sets one or more cell properties for @cell in @area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_cell_set (SitCellArea        *area,
                        SitCellRenderer    *renderer,
                        const char         *first_prop_name,
                        ...)
{
  va_list var_args;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));

  va_start (var_args, first_prop_name);
  sit_cell_area_cell_set_valist (area, renderer, first_prop_name, var_args);
  va_end (var_args);
}

/**
 * sit_cell_area_cell_get:
 * @area: a `SitCellArea`
 * @renderer: a `SitCellRenderer` which is inside @area
 * @first_prop_name: the name of the first cell property to get
 * @...: return location for the first cell property, followed
 *     optionally by more name/return location pairs, followed by %NULL
 *
 * Gets the values of one or more cell properties for @renderer in @area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_cell_get (SitCellArea        *area,
                        SitCellRenderer    *renderer,
                        const char         *first_prop_name,
                        ...)
{
  va_list var_args;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));

  va_start (var_args, first_prop_name);
  sit_cell_area_cell_get_valist (area, renderer, first_prop_name, var_args);
  va_end (var_args);
}

static inline void
area_get_cell_property (SitCellArea     *area,
                        SitCellRenderer *renderer,
                        GParamSpec      *pspec,
                        GValue          *value)
{
  SitCellAreaClass *class = g_type_class_peek (pspec->owner_type);

  class->get_cell_property (area, renderer, PARAM_SPEC_PARAM_ID (pspec), value, pspec);
}

static inline void
area_set_cell_property (SitCellArea     *area,
                        SitCellRenderer *renderer,
                        GParamSpec      *pspec,
                        const GValue    *value)
{
  GValue tmp_value = G_VALUE_INIT;
  SitCellAreaClass *class = g_type_class_peek (pspec->owner_type);

  /* provide a copy to work from, convert (if necessary) and validate */
  g_value_init (&tmp_value, G_PARAM_SPEC_VALUE_TYPE (pspec));
  if (!g_value_transform (value, &tmp_value))
    g_warning ("unable to set cell property '%s' of type '%s' from value of type '%s'",
               pspec->name,
               g_type_name (G_PARAM_SPEC_VALUE_TYPE (pspec)),
               G_VALUE_TYPE_NAME (value));
  else if (g_param_value_validate (pspec, &tmp_value) && !(pspec->flags & G_PARAM_LAX_VALIDATION))
    {
      char *contents = g_strdup_value_contents (value);

      g_warning ("value \"%s\" of type '%s' is invalid for property '%s' of type '%s'",
                 contents,
                 G_VALUE_TYPE_NAME (value),
                 pspec->name,
                 g_type_name (G_PARAM_SPEC_VALUE_TYPE (pspec)));
      g_free (contents);
    }
  else
    {
      class->set_cell_property (area, renderer, PARAM_SPEC_PARAM_ID (pspec), &tmp_value, pspec);
    }
  g_value_unset (&tmp_value);
}

/**
 * sit_cell_area_cell_set_valist:
 * @area: a `SitCellArea`
 * @renderer: a `SitCellRenderer` which inside @area
 * @first_property_name: the name of the first cell property to set
 * @var_args: a %NULL-terminated list of property names and values, starting
 *           with @first_prop_name
 *
 * Sets one or more cell properties for @renderer in @area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_cell_set_valist (SitCellArea        *area,
                               SitCellRenderer    *renderer,
                               const char         *first_property_name,
                               va_list             var_args)
{
  const char *name;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));

  name = first_property_name;
  while (name)
    {
      GValue value = G_VALUE_INIT;
      char *error = NULL;
      GParamSpec *pspec =
        g_param_spec_pool_lookup (cell_property_pool, name,
                                  G_OBJECT_TYPE (area), TRUE);
      if (!pspec)
        {
          g_warning ("%s: cell area class '%s' has no cell property named '%s'",
                     G_STRLOC, G_OBJECT_TYPE_NAME (area), name);
          break;
        }
      if (!(pspec->flags & G_PARAM_WRITABLE))
        {
          g_warning ("%s: cell property '%s' of cell area class '%s' is not writable",
                     G_STRLOC, pspec->name, G_OBJECT_TYPE_NAME (area));
          break;
        }

      G_VALUE_COLLECT_INIT (&value, G_PARAM_SPEC_VALUE_TYPE (pspec),
                            var_args, 0, &error);
      if (error)
        {
          g_warning ("%s: %s", G_STRLOC, error);
          g_free (error);

          /* we purposely leak the value here, it might not be
           * in a sane state if an error condition occurred
           */
          break;
        }
      area_set_cell_property (area, renderer, pspec, &value);
      g_value_unset (&value);
      name = va_arg (var_args, char *);
    }
}

/**
 * sit_cell_area_cell_get_valist:
 * @area: a `SitCellArea`
 * @renderer: a `SitCellRenderer` inside @area
 * @first_property_name: the name of the first property to get
 * @var_args: return location for the first property, followed
 *     optionally by more name/return location pairs, followed by %NULL
 *
 * Gets the values of one or more cell properties for @renderer in @area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_cell_get_valist (SitCellArea        *area,
                               SitCellRenderer    *renderer,
                               const char         *first_property_name,
                               va_list             var_args)
{
  const char *name;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));

  name = first_property_name;
  while (name)
    {
      GValue value = G_VALUE_INIT;
      GParamSpec *pspec;
      char *error;

      pspec = g_param_spec_pool_lookup (cell_property_pool, name,
                                        G_OBJECT_TYPE (area), TRUE);
      if (!pspec)
        {
          g_warning ("%s: cell area class '%s' has no cell property named '%s'",
                     G_STRLOC, G_OBJECT_TYPE_NAME (area), name);
          break;
        }
      if (!(pspec->flags & G_PARAM_READABLE))
        {
          g_warning ("%s: cell property '%s' of cell area class '%s' is not readable",
                     G_STRLOC, pspec->name, G_OBJECT_TYPE_NAME (area));
          break;
        }

      g_value_init (&value, G_PARAM_SPEC_VALUE_TYPE (pspec));
      area_get_cell_property (area, renderer, pspec, &value);
      G_VALUE_LCOPY (&value, var_args, 0, &error);
      if (error)
        {
          g_warning ("%s: %s", G_STRLOC, error);
          g_free (error);
          g_value_unset (&value);
          break;
        }
      g_value_unset (&value);
      name = va_arg (var_args, char *);
    }
}

/**
 * sit_cell_area_cell_set_property:
 * @area: a `SitCellArea`
 * @renderer: a `SitCellRenderer` inside @area
 * @property_name: the name of the cell property to set
 * @value: the value to set the cell property to
 *
 * Sets a cell property for @renderer in @area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_cell_set_property (SitCellArea        *area,
                                 SitCellRenderer    *renderer,
                                 const char         *property_name,
                                 const GValue       *value)
{
  GParamSpec *pspec;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));
  g_return_if_fail (property_name != NULL);
  g_return_if_fail (G_IS_VALUE (value));

  pspec = g_param_spec_pool_lookup (cell_property_pool, property_name,
                                    G_OBJECT_TYPE (area), TRUE);
  if (!pspec)
    g_warning ("%s: cell area class '%s' has no cell property named '%s'",
               G_STRLOC, G_OBJECT_TYPE_NAME (area), property_name);
  else if (!(pspec->flags & G_PARAM_WRITABLE))
    g_warning ("%s: cell property '%s' of cell area class '%s' is not writable",
               G_STRLOC, pspec->name, G_OBJECT_TYPE_NAME (area));
  else
    {
      area_set_cell_property (area, renderer, pspec, value);
    }
}

/**
 * sit_cell_area_cell_get_property:
 * @area: a `SitCellArea`
 * @renderer: a `SitCellRenderer` inside @area
 * @property_name: the name of the property to get
 * @value: a location to return the value
 *
 * Gets the value of a cell property for @renderer in @area.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_cell_get_property (SitCellArea        *area,
                                 SitCellRenderer    *renderer,
                                 const char         *property_name,
                                 GValue             *value)
{
  GParamSpec *pspec;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));
  g_return_if_fail (property_name != NULL);
  g_return_if_fail (G_IS_VALUE (value));

  pspec = g_param_spec_pool_lookup (cell_property_pool, property_name,
                                    G_OBJECT_TYPE (area), TRUE);
  if (!pspec)
    g_warning ("%s: cell area class '%s' has no cell property named '%s'",
               G_STRLOC, G_OBJECT_TYPE_NAME (area), property_name);
  else if (!(pspec->flags & G_PARAM_READABLE))
    g_warning ("%s: cell property '%s' of cell area class '%s' is not readable",
               G_STRLOC, pspec->name, G_OBJECT_TYPE_NAME (area));
  else
    {
      GValue *prop_value, tmp_value = G_VALUE_INIT;

      /* auto-conversion of the callers value type
       */
      if (G_VALUE_TYPE (value) == G_PARAM_SPEC_VALUE_TYPE (pspec))
        {
          g_value_reset (value);
          prop_value = value;
        }
      else if (!g_value_type_transformable (G_PARAM_SPEC_VALUE_TYPE (pspec), G_VALUE_TYPE (value)))
        {
          g_warning ("can't retrieve cell property '%s' of type '%s' as value of type '%s'",
                     pspec->name,
                     g_type_name (G_PARAM_SPEC_VALUE_TYPE (pspec)),
                     G_VALUE_TYPE_NAME (value));
          return;
        }
      else
        {
          g_value_init (&tmp_value, G_PARAM_SPEC_VALUE_TYPE (pspec));
          prop_value = &tmp_value;
        }

      area_get_cell_property (area, renderer, pspec, prop_value);

      if (prop_value != value)
        {
          g_value_transform (prop_value, value);
          g_value_unset (&tmp_value);
        }
    }
}

/*************************************************************
 *                         API: Focus                        *
 *************************************************************/

/**
 * sit_cell_area_is_activatable:
 * @area: a `SitCellArea`
 *
 * Returns whether the area can do anything when activated,
 * after applying new attributes to @area.
 *
 * Returns: whether @area can do anything when activated.
 *
 * Deprecated: 4.10
 */
gboolean
sit_cell_area_is_activatable (SitCellArea *area)
{
  g_return_val_if_fail (SIT_IS_CELL_AREA (area), FALSE);

  return SIT_CELL_AREA_GET_CLASS (area)->is_activatable (area);
}

/**
 * sit_cell_area_focus:
 * @area: a `SitCellArea`
 * @direction: the `SitDirectionType`
 *
 * This should be called by the @area’s owning layout widget
 * when focus is to be passed to @area, or moved within @area
 * for a given @direction and row data.
 *
 * Implementing `SitCellArea` classes should implement this
 * method to receive and navigate focus in its own way particular
 * to how it lays out cells.
 *
 * Returns: %TRUE if focus remains inside @area as a result of this call.
 *
 * Deprecated: 4.10
 */
gboolean
sit_cell_area_focus (SitCellArea      *area,
                     SitDirectionType  direction)
{
  g_return_val_if_fail (SIT_IS_CELL_AREA (area), FALSE);

  return SIT_CELL_AREA_GET_CLASS (area)->focus (area, direction);
}

/**
 * sit_cell_area_activate:
 * @area: a `SitCellArea`
 * @context: the `SitCellArea`Context in context with the current row data
 * @widget: the `SitWidget` that @area is rendering on
 * @cell_area: the size and location of @area relative to @widget’s allocation
 * @flags: the `SitCellRenderer`State flags for @area for this row of data.
 * @edit_only: if %TRUE then only cell renderers that are %SIT_CELL_RENDERER_MODE_EDITABLE
 *             will be activated.
 *
 * Activates @area, usually by activating the currently focused
 * cell, however some subclasses which embed widgets in the area
 * can also activate a widget if it currently has the focus.
 *
 * Returns: Whether @area was successfully activated.
 *
 * Deprecated: 4.10
 */
gboolean
sit_cell_area_activate (SitCellArea         *area,
                        SitCellAreaContext  *context,
                        SitWidget           *widget,
                        const SitRectangle  *cell_area,
                        SitCellRendererState flags,
                        gboolean             edit_only)
{
  g_return_val_if_fail (SIT_IS_CELL_AREA (area), FALSE);

  return SIT_CELL_AREA_GET_CLASS (area)->activate (area, context, widget, cell_area, flags, edit_only);
}


/**
 * sit_cell_area_set_focus_cell:
 * @area: a `SitCellArea`
 * @renderer: (nullable): the `SitCellRenderer` to give focus to
 *
 * Explicitly sets the currently focused cell to @renderer.
 *
 * This is generally called by implementations of
 * `SitCellAreaClass.focus()` or `SitCellAreaClass.event()`,
 * however it can also be used to implement functions such
 * as sit_tree_view_set_cursor_on_cell().
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_set_focus_cell (SitCellArea     *area,
                              SitCellRenderer *renderer)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (renderer == NULL || SIT_IS_CELL_RENDERER (renderer));

  if (priv->focus_cell != renderer)
    {
      if (priv->focus_cell)
        g_object_unref (priv->focus_cell);

      priv->focus_cell = renderer;

      if (priv->focus_cell)
        g_object_ref (priv->focus_cell);

      g_object_notify (G_OBJECT (area), "focus-cell");
    }

  /* Signal that the current focus renderer for this path changed
   * (it may be that the focus cell did not change, but the row
   * may have changed so we need to signal it) */
  g_signal_emit (area, cell_area_signals[SIGNAL_FOCUS_CHANGED], 0,
                 priv->focus_cell, priv->current_path);

}

/**
 * sit_cell_area_get_focus_cell:
 * @area: a `SitCellArea`
 *
 * Retrieves the currently focused cell for @area
 *
 * Returns: (transfer none) (nullable): the currently focused cell in @area.
 *
 * Deprecated: 4.10
 */
SitCellRenderer *
sit_cell_area_get_focus_cell (SitCellArea *area)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);

  return priv->focus_cell;
}


/*************************************************************
 *                    API: Focus Siblings                    *
 *************************************************************/

/**
 * sit_cell_area_add_focus_sibling:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` expected to have focus
 * @sibling: the `SitCellRenderer` to add to @renderer’s focus area
 *
 * Adds @sibling to @renderer’s focusable area, focus will be drawn
 * around @renderer and all of its siblings if @renderer can
 * focus for a given row.
 *
 * Events handled by focus siblings can also activate the given
 * focusable @renderer.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_add_focus_sibling (SitCellArea     *area,
                                 SitCellRenderer *renderer,
                                 SitCellRenderer *sibling)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  GList              *siblings;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));
  g_return_if_fail (SIT_IS_CELL_RENDERER (sibling));
  g_return_if_fail (renderer != sibling);
  g_return_if_fail (sit_cell_area_has_renderer (area, renderer));
  g_return_if_fail (sit_cell_area_has_renderer (area, sibling));
  g_return_if_fail (!sit_cell_area_is_focus_sibling (area, renderer, sibling));

  /* XXX We should also check that sibling is not in any other renderer's sibling
   * list already, a renderer can be sibling of only one focusable renderer
   * at a time.
   */

  siblings = g_hash_table_lookup (priv->focus_siblings, renderer);

  if (siblings)
    {
      G_GNUC_UNUSED GList *unused = g_list_append (siblings, sibling);
    }
  else
    {
      siblings = g_list_append (siblings, sibling);
      g_hash_table_insert (priv->focus_siblings, renderer, siblings);
    }
}

/**
 * sit_cell_area_remove_focus_sibling:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` expected to have focus
 * @sibling: the `SitCellRenderer` to remove from @renderer’s focus area
 *
 * Removes @sibling from @renderer’s focus sibling list
 * (see sit_cell_area_add_focus_sibling()).
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_remove_focus_sibling (SitCellArea     *area,
                                    SitCellRenderer *renderer,
                                    SitCellRenderer *sibling)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  GList              *siblings;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));
  g_return_if_fail (SIT_IS_CELL_RENDERER (sibling));
  g_return_if_fail (sit_cell_area_is_focus_sibling (area, renderer, sibling));

  siblings = g_hash_table_lookup (priv->focus_siblings, renderer);

  siblings = g_list_copy (siblings);
  siblings = g_list_remove (siblings, sibling);

  if (!siblings)
    g_hash_table_remove (priv->focus_siblings, renderer);
  else
    g_hash_table_insert (priv->focus_siblings, renderer, siblings);
}

/**
 * sit_cell_area_is_focus_sibling:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` expected to have focus
 * @sibling: the `SitCellRenderer` to check against @renderer’s sibling list
 *
 * Returns whether @sibling is one of @renderer’s focus siblings
 * (see sit_cell_area_add_focus_sibling()).
 *
 * Returns: %TRUE if @sibling is a focus sibling of @renderer
 *
 * Deprecated: 4.10
 */
gboolean
sit_cell_area_is_focus_sibling (SitCellArea     *area,
                                SitCellRenderer *renderer,
                                SitCellRenderer *sibling)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  GList              *siblings, *l;

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), FALSE);
  g_return_val_if_fail (SIT_IS_CELL_RENDERER (renderer), FALSE);
  g_return_val_if_fail (SIT_IS_CELL_RENDERER (sibling), FALSE);

  siblings = g_hash_table_lookup (priv->focus_siblings, renderer);

  for (l = siblings; l; l = l->next)
    {
      SitCellRenderer *a_sibling = l->data;

      if (a_sibling == sibling)
        return TRUE;
    }

  return FALSE;
}

/**
 * sit_cell_area_get_focus_siblings:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` expected to have focus
 *
 * Gets the focus sibling cell renderers for @renderer.
 *
 * Returns: (element-type SitCellRenderer) (transfer none): A `GList` of `SitCellRenderer`s.
 *       The returned list is internal and should not be freed.
 *
 * Deprecated: 4.10
 */
const GList *
sit_cell_area_get_focus_siblings (SitCellArea     *area,
                                  SitCellRenderer *renderer)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);
  g_return_val_if_fail (SIT_IS_CELL_RENDERER (renderer), NULL);

  return g_hash_table_lookup (priv->focus_siblings, renderer);
}

/**
 * sit_cell_area_get_focus_from_sibling:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer`
 *
 * Gets the `SitCellRenderer` which is expected to be focusable
 * for which @renderer is, or may be a sibling.
 *
 * This is handy for `SitCellArea` subclasses when handling events,
 * after determining the renderer at the event location it can
 * then chose to activate the focus cell for which the event
 * cell may have been a sibling.
 *
 * Returns: (nullable) (transfer none): the `SitCellRenderer`
 *   for which @renderer is a sibling
 *
 * Deprecated: 4.10
 */
SitCellRenderer *
sit_cell_area_get_focus_from_sibling (SitCellArea          *area,
                                      SitCellRenderer      *renderer)
{
  SitCellRenderer *ret_renderer = NULL;
  GList           *renderers, *l;

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);
  g_return_val_if_fail (SIT_IS_CELL_RENDERER (renderer), NULL);

  renderers = sit_cell_layout_get_cells (SIT_CELL_LAYOUT (area));

  for (l = renderers; l; l = l->next)
    {
      SitCellRenderer *a_renderer = l->data;
      const GList     *list;

      for (list = sit_cell_area_get_focus_siblings (area, a_renderer);
           list; list = list->next)
        {
          SitCellRenderer *sibling_renderer = list->data;

          if (sibling_renderer == renderer)
            {
              ret_renderer = a_renderer;
              break;
            }
        }
    }
  g_list_free (renderers);

  return ret_renderer;
}

/*************************************************************
 *              API: Cell Activation/Editing                 *
 *************************************************************/
static void
sit_cell_area_add_editable (SitCellArea        *area,
                            SitCellRenderer    *renderer,
                            SitCellEditable    *editable,
                            const SitRectangle *cell_area)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_signal_emit (area, cell_area_signals[SIGNAL_ADD_EDITABLE], 0,
                 renderer, editable, cell_area, priv->current_path);
}

static void
sit_cell_area_remove_editable  (SitCellArea        *area,
                                SitCellRenderer    *renderer,
                                SitCellEditable    *editable)
{
  g_signal_emit (area, cell_area_signals[SIGNAL_REMOVE_EDITABLE], 0, renderer, editable);
}

static void
cell_area_remove_widget_cb (SitCellEditable *editable,
                            SitCellArea     *area)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_assert (priv->edit_widget == editable);
  g_assert (priv->edited_cell != NULL);

  sit_cell_area_remove_editable (area, priv->edited_cell, priv->edit_widget);

  /* Now that we're done with editing the widget and it can be removed,
   * remove our references to the widget and disconnect handlers */
  sit_cell_area_set_edited_cell (area, NULL);
  sit_cell_area_set_edit_widget (area, NULL);
}

static void
sit_cell_area_set_edited_cell (SitCellArea     *area,
                               SitCellRenderer *renderer)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (renderer == NULL || SIT_IS_CELL_RENDERER (renderer));

  if (priv->edited_cell != renderer)
    {
      if (priv->edited_cell)
        g_object_unref (priv->edited_cell);

      priv->edited_cell = renderer;

      if (priv->edited_cell)
        g_object_ref (priv->edited_cell);

      g_object_notify (G_OBJECT (area), "edited-cell");
    }
}

static void
sit_cell_area_set_edit_widget (SitCellArea     *area,
                               SitCellEditable *editable)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (editable == NULL || SIT_IS_CELL_EDITABLE (editable));

  if (priv->edit_widget != editable)
    {
      if (priv->edit_widget)
        {
          g_signal_handler_disconnect (priv->edit_widget, priv->remove_widget_id);

          g_object_unref (priv->edit_widget);
        }

      priv->edit_widget = editable;

      if (priv->edit_widget)
        {
          priv->remove_widget_id =
            g_signal_connect (priv->edit_widget, "remove-widget",
                              G_CALLBACK (cell_area_remove_widget_cb), area);

          g_object_ref (priv->edit_widget);
        }

      g_object_notify (G_OBJECT (area), "edit-widget");
    }
}

/**
 * sit_cell_area_get_edited_cell:
 * @area: a `SitCellArea`
 *
 * Gets the `SitCellRenderer` in @area that is currently
 * being edited.
 *
 * Returns: (transfer none) (nullable): The currently edited `SitCellRenderer`
 *
 * Deprecated: 4.10
 */
SitCellRenderer   *
sit_cell_area_get_edited_cell (SitCellArea *area)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);

  return priv->edited_cell;
}

/**
 * sit_cell_area_get_edit_widget:
 * @area: a `SitCellArea`
 *
 * Gets the `SitCellEditable` widget currently used
 * to edit the currently edited cell.
 *
 * Returns: (transfer none) (nullable): The currently active `SitCellEditable` widget
 *
 * Deprecated: 4.10
 */
SitCellEditable *
sit_cell_area_get_edit_widget (SitCellArea *area)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), NULL);

  return priv->edit_widget;
}

/**
 * sit_cell_area_activate_cell:
 * @area: a `SitCellArea`
 * @widget: the `SitWidget` that @area is rendering onto
 * @renderer: the `SitCellRenderer` in @area to activate
 * @event: the `SitEvent` for which cell activation should occur
 * @cell_area: the `SitRectangle` in @widget relative coordinates
 *             of @renderer for the current row.
 * @flags: the `SitCellRenderer`State for @renderer
 *
 * This is used by `SitCellArea` subclasses when handling events
 * to activate cells, the base `SitCellArea` class activates cells
 * for keyboard events for free in its own SitCellArea->activate()
 * implementation.
 *
 * Returns: whether cell activation was successful
 *
 * Deprecated: 4.10
 */
gboolean
sit_cell_area_activate_cell (SitCellArea          *area,
                             SitWidget            *widget,
                             SitCellRenderer      *renderer,
                             SitEvent             *event,
                             const SitRectangle   *cell_area,
                             SitCellRendererState  flags)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  SitCellRendererMode mode;

  g_return_val_if_fail (SIT_IS_CELL_AREA (area), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (widget), FALSE);
  g_return_val_if_fail (SIT_IS_CELL_RENDERER (renderer), FALSE);
  g_return_val_if_fail (cell_area != NULL, FALSE);

  if (!sit_cell_renderer_get_sensitive (renderer))
    return FALSE;

  g_object_get (renderer, "mode", &mode, NULL);

  if (mode == SIT_CELL_RENDERER_MODE_ACTIVATABLE)
    {
      if (sit_cell_renderer_activate (renderer,
                                      event, widget,
                                      priv->current_path,
                                      cell_area,
                                      cell_area,
                                      flags))
        return TRUE;
    }
  else if (mode == SIT_CELL_RENDERER_MODE_EDITABLE)
    {
      SitCellEditable *editable_widget;
      SitRectangle inner_area;

      sit_cell_area_inner_cell_area (area, widget, cell_area, &inner_area);

      editable_widget =
        sit_cell_renderer_start_editing (renderer,
                                         event, widget,
                                         priv->current_path,
                                         &inner_area,
                                         &inner_area,
                                         flags);

      if (editable_widget != NULL)
        {
          g_return_val_if_fail (SIT_IS_CELL_EDITABLE (editable_widget), FALSE);

          sit_cell_area_set_edited_cell (area, renderer);
          sit_cell_area_set_edit_widget (area, editable_widget);

          /* Signal that editing started so that callers can get
           * a handle on the editable_widget */
          sit_cell_area_add_editable (area, priv->focus_cell, editable_widget, cell_area);

          /* If the signal was successfully handled start the editing */
          if (sit_widget_get_parent (SIT_WIDGET (editable_widget)))
            {
              sit_cell_editable_start_editing (editable_widget, event);
              sit_widget_grab_focus (SIT_WIDGET (editable_widget));
            }
          else
            {
              /* Otherwise clear the editing state and fire a warning */
              sit_cell_area_set_edited_cell (area, NULL);
              sit_cell_area_set_edit_widget (area, NULL);

              g_warning ("SitCellArea::add-editable fired in the dark, no cell editing was started.");
            }

          return TRUE;
        }
    }

  return FALSE;
}

/**
 * sit_cell_area_stop_editing:
 * @area: a `SitCellArea`
 * @canceled: whether editing was canceled.
 *
 * Explicitly stops the editing of the currently edited cell.
 *
 * If @canceled is %TRUE, the currently edited cell renderer
 * will emit the ::editing-canceled signal, otherwise the
 * the ::editing-done signal will be emitted on the current
 * edit widget.
 *
 * See sit_cell_area_get_edited_cell() and sit_cell_area_get_edit_widget().
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_stop_editing (SitCellArea *area,
                            gboolean     canceled)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);

  g_return_if_fail (SIT_IS_CELL_AREA (area));

  if (priv->edited_cell)
    {
      SitCellEditable *edit_widget = g_object_ref (priv->edit_widget);
      SitCellRenderer *edit_cell   = g_object_ref (priv->edited_cell);

      /* Stop editing of the cell renderer */
      sit_cell_renderer_stop_editing (priv->edited_cell, canceled);

      /* When editing is explicitly halted either
       * the "editing-canceled" signal is emitted on the cell
       * renderer or the "editing-done" signal on the SitCellEditable widget
       */
      if (!canceled)
	sit_cell_editable_editing_done (edit_widget);

      /* Remove any references to the editable widget */
      sit_cell_area_set_edited_cell (area, NULL);
      sit_cell_area_set_edit_widget (area, NULL);

      /* Send the remove-widget signal explicitly (this is done after setting
       * the edit cell/widget NULL to avoid feedback)
       */
      sit_cell_area_remove_editable (area, edit_cell, edit_widget);
      g_object_unref (edit_cell);
      g_object_unref (edit_widget);
    }
}

/*************************************************************
 *         API: Convenience for area implementations         *
 *************************************************************/

/**
 * sit_cell_area_inner_cell_area:
 * @area: a `SitCellArea`
 * @widget: the `SitWidget` that @area is rendering onto
 * @cell_area: the @widget relative coordinates where one of @area’s cells
 *             is to be placed
 * @inner_area: (out): the return location for the inner cell area
 *
 * This is a convenience function for `SitCellArea` implementations
 * to get the inner area where a given `SitCellRenderer` will be
 * rendered. It removes any padding previously added by sit_cell_area_request_renderer().
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_inner_cell_area (SitCellArea        *area,
                               SitWidget          *widget,
                               const SitRectangle *cell_area,
                               SitRectangle       *inner_area)
{
  SitBorder border;
  SitStyleContext *context;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (cell_area != NULL);
  g_return_if_fail (inner_area != NULL);

  context = sit_widget_get_style_context (widget);
  sit_style_context_get_padding (context, &border);

  *inner_area = *cell_area;

  if (border.left + border.right > cell_area->width)
    {
      border.left = cell_area->width / 2;
      border.right = (cell_area->width + 1) / 2;
    }
  inner_area->x += border.left;
  inner_area->width -= border.left + border.right;
  if (border.top + border.bottom > cell_area->height)
    {
      border.top = cell_area->height / 2;
      border.bottom = (cell_area->height + 1) / 2;
    }
  inner_area->y += border.top;
  inner_area->height -= border.top + border.bottom;
}

/**
 * sit_cell_area_request_renderer:
 * @area: a `SitCellArea`
 * @renderer: the `SitCellRenderer` to request size for
 * @orientation: the `SitOrientation` in which to request size
 * @widget: the `SitWidget` that @area is rendering onto
 * @for_size: the allocation contextual size to request for, or -1 if
 * the base request for the orientation is to be returned.
 * @minimum_size: (out) (optional): location to store the minimum size
 * @natural_size: (out) (optional): location to store the natural size
 *
 * This is a convenience function for `SitCellArea` implementations
 * to request size for cell renderers. It’s important to use this
 * function to request size and then use sit_cell_area_inner_cell_area()
 * at render and event time since this function will add padding
 * around the cell for focus painting.
 *
 * Deprecated: 4.10
 */
void
sit_cell_area_request_renderer (SitCellArea        *area,
                                SitCellRenderer    *renderer,
                                SitOrientation      orientation,
                                SitWidget          *widget,
                                int                 for_size,
                                int                *minimum_size,
                                int                *natural_size)
{
  SitBorder border;
  SitStyleContext *context;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (renderer));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (minimum_size != NULL);
  g_return_if_fail (natural_size != NULL);

  context = sit_widget_get_style_context (widget);
  sit_style_context_get_padding (context, &border);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      if (for_size < 0)
          sit_cell_renderer_get_preferred_width (renderer, widget, minimum_size, natural_size);
      else
        {
          for_size = MAX (0, for_size - border.left - border.right);

          sit_cell_renderer_get_preferred_width_for_height (renderer, widget, for_size,
                                                            minimum_size, natural_size);
        }

      *minimum_size += border.left + border.right;
      *natural_size += border.left + border.right;
    }
  else /* SIT_ORIENTATION_VERTICAL */
    {
      if (for_size < 0)
        sit_cell_renderer_get_preferred_height (renderer, widget, minimum_size, natural_size);
      else
        {
          for_size = MAX (0, for_size - border.top - border.bottom);

          sit_cell_renderer_get_preferred_height_for_width (renderer, widget, for_size,
                                                            minimum_size, natural_size);
        }

      *minimum_size += border.top + border.bottom;
      *natural_size += border.top + border.bottom;
    }
}

void
_sit_cell_area_set_cell_data_func_with_proxy (SitCellArea           *area,
					      SitCellRenderer       *cell,
					      GFunc                  func,
					      gpointer               func_data,
					      GDestroyNotify         destroy,
					      gpointer               proxy)
{
  SitCellAreaPrivate *priv = sit_cell_area_get_instance_private (area);
  CellInfo           *info;

  g_return_if_fail (SIT_IS_CELL_AREA (area));
  g_return_if_fail (SIT_IS_CELL_RENDERER (cell));

  info = g_hash_table_lookup (priv->cell_info, cell);

  /* Note we do not take a reference to the proxy, the proxy is a SitCellLayout
   * that is forwarding its implementation to a delegate SitCellArea therefore
   * its life-cycle is longer than the area's life cycle.
   */
  if (info)
    {
      if (info->destroy && info->data)
	info->destroy (info->data);

      if (func)
	{
	  info->func    = (SitCellLayoutDataFunc)func;
	  info->data    = func_data;
	  info->destroy = destroy;
	  info->proxy   = proxy;
	}
      else
	{
	  info->func    = NULL;
	  info->data    = NULL;
	  info->destroy = NULL;
	  info->proxy   = NULL;
	}
    }
  else
    {
      info = cell_info_new ((SitCellLayoutDataFunc)func, func_data, destroy);
      info->proxy = proxy;

      g_hash_table_insert (priv->cell_info, cell, info);
    }
}
