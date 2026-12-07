/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Red Hat, Inc.
 * Author: Matthias Clasen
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

#include <string.h>

#include "sitgrid.h"

#include "sitbuildable.h"
#include "sitcsspositionvalueprivate.h"
#include "sitgridlayout.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include "sitsizerequest.h"
#include "sitcssnodeprivate.h"
#include "sitwidgetprivate.h"


/**
 * SitGrid:
 *
 * Arranges its child widgets in rows and columns.
 *
 * <picture>
 *   <source srcset="grid-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitGrid" src="grid.png">
 * </picture>
 *
 * It supports arbitrary positions and horizontal/vertical spans.
 *
 * Children are added using [method@Sit.Grid.attach]. They can span multiple
 * rows or columns. It is also possible to add a child next to an existing
 * child, using [method@Sit.Grid.attach_next_to]. To remove a child from the
 * grid, use [method@Sit.Grid.remove].
 *
 * The behaviour of `SitGrid` when several children occupy the same grid
 * cell is undefined.
 *
 * # SitGrid as SitBuildable
 *
 * Every child in a `SitGrid` has access to a custom [iface@Sit.Buildable]
 * element, called `<layout>`. It can by used to specify a position in the
 * grid and optionally spans. All properties that can be used in the `<layout>`
 * element are implemented by [class@Sit.GridLayoutChild].
 *
 * It is implemented by `SitWidget` using [class@Sit.LayoutManager].
 *
 * To showcase it, here is a simple example:
 *
 * ```xml
 * <object class="SitGrid" id="my_grid">
 *   <child>
 *     <object class="SitButton" id="button1">
 *       <property name="label">Button 1</property>
 *       <layout>
 *         <property name="column">0</property>
 *         <property name="row">0</property>
 *       </layout>
 *     </object>
 *   </child>
 *   <child>
 *     <object class="SitButton" id="button2">
 *       <property name="label">Button 2</property>
 *       <layout>
 *         <property name="column">1</property>
 *         <property name="row">0</property>
 *       </layout>
 *     </object>
 *   </child>
 *   <child>
 *     <object class="SitButton" id="button3">
 *       <property name="label">Button 3</property>
 *       <layout>
 *         <property name="column">2</property>
 *         <property name="row">0</property>
 *         <property name="row-span">2</property>
 *       </layout>
 *     </object>
 *   </child>
 *   <child>
 *     <object class="SitButton" id="button4">
 *       <property name="label">Button 4</property>
 *       <layout>
 *         <property name="column">0</property>
 *         <property name="row">1</property>
 *         <property name="column-span">2</property>
 *       </layout>
 *     </object>
 *   </child>
 * </object>
 * ```
 *
 * It organizes the first two buttons side-by-side in one cell each.
 * The third button is in the last column but spans across two rows.
 * This is defined by the `row-span` property. The last button is
 * located in the second row and spans across two columns, which is
 * defined by the `column-span` property.
 *
 * # CSS nodes
 *
 * `SitGrid` uses a single CSS node with name `grid`.
 *
 * # Accessibility
 *
 * Until GTK 4.10, `SitGrid` used the [enum@Sit.AccessibleRole.group] role.
 *
 * Starting from GTK 4.12, `SitGrid` uses the [enum@Sit.AccessibleRole.generic] role.
 */

typedef struct
{
  SitLayoutManager *layout_manager;

  SitOrientation orientation;
} SitGridPrivate;

enum
{
  PROP_0,
  PROP_ROW_SPACING,
  PROP_COLUMN_SPACING,
  PROP_ROW_HOMOGENEOUS,
  PROP_COLUMN_HOMOGENEOUS,
  PROP_BASELINE_ROW,
  N_PROPERTIES,

  /* SitOrientable */
  PROP_ORIENTATION
};

static void sit_grid_buildable_iface_init (SitBuildableIface *iface);

static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };

G_DEFINE_TYPE_WITH_CODE (SitGrid, sit_grid, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitGrid)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ORIENTABLE, NULL)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_grid_buildable_iface_init))


static void
sit_grid_get_property (GObject    *object,
                       guint       prop_id,
                       GValue     *value,
                       GParamSpec *pspec)
{
  SitGrid *grid = SIT_GRID (object);
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      g_value_set_enum (value, priv->orientation);
      break;

    case PROP_ROW_SPACING:
      g_value_set_int (value, sit_grid_layout_get_row_spacing (SIT_GRID_LAYOUT (priv->layout_manager)));
      break;

    case PROP_COLUMN_SPACING:
      g_value_set_int (value, sit_grid_layout_get_column_spacing (SIT_GRID_LAYOUT (priv->layout_manager)));
      break;

    case PROP_ROW_HOMOGENEOUS:
      g_value_set_boolean (value, sit_grid_layout_get_row_homogeneous (SIT_GRID_LAYOUT (priv->layout_manager)));
      break;

    case PROP_COLUMN_HOMOGENEOUS:
      g_value_set_boolean (value, sit_grid_layout_get_column_homogeneous (SIT_GRID_LAYOUT (priv->layout_manager)));
      break;

    case PROP_BASELINE_ROW:
      g_value_set_int (value, sit_grid_layout_get_baseline_row (SIT_GRID_LAYOUT (priv->layout_manager)));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_grid_set_orientation (SitGrid        *grid,
                          SitOrientation  orientation)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  if (priv->orientation != orientation)
    {
      priv->orientation = orientation;

      sit_widget_update_orientation (SIT_WIDGET (grid), priv->orientation);

      g_object_notify (G_OBJECT (grid), "orientation");
    }
}

static void
sit_grid_set_property (GObject      *object,
                       guint         prop_id,
                       const GValue *value,
                       GParamSpec   *pspec)
{
  SitGrid *grid = SIT_GRID (object);

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      sit_grid_set_orientation (grid, g_value_get_enum (value));
      break;

    case PROP_ROW_SPACING:
      sit_grid_set_row_spacing (grid, g_value_get_int (value));
      break;

    case PROP_COLUMN_SPACING:
      sit_grid_set_column_spacing (grid, g_value_get_int (value));
      break;

    case PROP_ROW_HOMOGENEOUS:
      sit_grid_set_row_homogeneous (grid, g_value_get_boolean (value));
      break;

    case PROP_COLUMN_HOMOGENEOUS:
      sit_grid_set_column_homogeneous (grid, g_value_get_boolean (value));
      break;

    case PROP_BASELINE_ROW:
      sit_grid_set_baseline_row (grid, g_value_get_int (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
grid_attach (SitGrid   *grid,
             SitWidget *widget,
             int        column,
             int        row,
             int        width,
             int        height)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitGridLayoutChild *grid_child;

  sit_widget_set_parent (widget, SIT_WIDGET (grid));

  grid_child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, widget));
  sit_grid_layout_child_set_column (grid_child, column);
  sit_grid_layout_child_set_row (grid_child, row);
  sit_grid_layout_child_set_column_span (grid_child, width);
  sit_grid_layout_child_set_row_span (grid_child, height);
}

/* Find the position 'touching' existing
 * children. @orientation and @max determine
 * from which direction to approach (horizontal
 * + max = right, vertical + !max = top, etc).
 * @op_pos, @op_span determine the rows/columns
 * in which the touching has to happen.
 */
static int
find_attach_position (SitGrid         *grid,
                      SitOrientation   orientation,
                      int              op_pos,
                      int              op_span,
                      gboolean         max)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitWidget *child;
  gboolean hit;
  int pos;

  if (max)
    pos = -G_MAXINT;
  else
    pos = G_MAXINT;

  hit = FALSE;

  for (child = sit_widget_get_first_child (SIT_WIDGET (grid));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      SitGridLayoutChild *grid_child;
      int attach_pos = 0, attach_span = 0;
      int opposite_pos = 0, opposite_span = 0;

      grid_child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, child));

      switch (orientation)
        {
        case SIT_ORIENTATION_HORIZONTAL:
          attach_pos = sit_grid_layout_child_get_column (grid_child);
          attach_span = sit_grid_layout_child_get_column_span (grid_child);
          opposite_pos = sit_grid_layout_child_get_row (grid_child);
          opposite_span = sit_grid_layout_child_get_row_span (grid_child);
          break;

        case SIT_ORIENTATION_VERTICAL:
          attach_pos = sit_grid_layout_child_get_row (grid_child);
          attach_span = sit_grid_layout_child_get_row_span (grid_child);
          opposite_pos = sit_grid_layout_child_get_column (grid_child);
          opposite_span = sit_grid_layout_child_get_column_span (grid_child);
          break;

        default:
          break;
        }

      /* check if the ranges overlap */
      if (opposite_pos <= op_pos + op_span && op_pos <= opposite_pos + opposite_span)
        {
          hit = TRUE;

          if (max)
            pos = MAX (pos, attach_pos + attach_span);
          else
            pos = MIN (pos, attach_pos);
        }
     }

  if (!hit)
    pos = 0;

  return pos;
}

static void
sit_grid_compute_expand (SitWidget *widget,
                         gboolean  *hexpand_p,
                         gboolean  *vexpand_p)
{
  SitWidget *w;
  gboolean hexpand = FALSE;
  gboolean vexpand = FALSE;

  for (w = sit_widget_get_first_child (widget);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      hexpand = hexpand || sit_widget_compute_expand (w, SIT_ORIENTATION_HORIZONTAL);
      vexpand = vexpand || sit_widget_compute_expand (w, SIT_ORIENTATION_VERTICAL);
    }

  *hexpand_p = hexpand;
  *vexpand_p = vexpand;
}

static SitSizeRequestMode
sit_grid_get_request_mode (SitWidget *widget)
{
  SitWidget *w;
  int wfh = 0, hfw = 0;

  for (w = sit_widget_get_first_child (widget);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      SitSizeRequestMode mode = sit_widget_get_request_mode (w);

      switch (mode)
        {
        case SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH:
          hfw ++;
          break;
        case SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT:
          wfh ++;
          break;
        case SIT_SIZE_REQUEST_CONSTANT_SIZE:
        default:
          break;
        }
    }

  if (hfw == 0 && wfh == 0)
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
  else
    return wfh > hfw ?
        SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT :
        SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
sit_grid_dispose (GObject *object)
{
  SitWidget *child;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (object))))
    sit_grid_remove (SIT_GRID (object), child);

  G_OBJECT_CLASS (sit_grid_parent_class)->dispose (object);
}

static void
sit_grid_class_init (SitGridClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = sit_grid_dispose;
  object_class->get_property = sit_grid_get_property;
  object_class->set_property = sit_grid_set_property;

  widget_class->compute_expand = sit_grid_compute_expand;
  widget_class->get_request_mode = sit_grid_get_request_mode;

  g_object_class_override_property (object_class, PROP_ORIENTATION, "orientation");

  /**
   * SitGrid:row-spacing:
   *
   * The amount of space between two consecutive rows.
   */
  obj_properties[PROP_ROW_SPACING] =
    g_param_spec_int ("row-spacing", NULL, NULL,
                      0, G_MAXINT16, 0,
                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitGrid:column-spacing:
   *
   * The amount of space between two consecutive columns.
   */
  obj_properties[PROP_COLUMN_SPACING] =
    g_param_spec_int ("column-spacing", NULL, NULL,
                      0, G_MAXINT16, 0,
                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitGrid:row-homogeneous:
   *
   * If %TRUE, the rows are all the same height.
   */
  obj_properties[PROP_ROW_HOMOGENEOUS] =
    g_param_spec_boolean ("row-homogeneous", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitGrid:column-homogeneous:
   *
   * If %TRUE, the columns are all the same width.
   */
  obj_properties[PROP_COLUMN_HOMOGENEOUS] =
    g_param_spec_boolean ("column-homogeneous", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitGrid:baseline-row:
   *
   * The row to align to the baseline when valign is using baseline alignment.
   */
  obj_properties[PROP_BASELINE_ROW] =
    g_param_spec_int ("baseline-row", NULL, NULL,
                      0, G_MAXINT, 0,
                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);

  sit_widget_class_set_css_name (widget_class, I_("grid"));
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_GRID_LAYOUT);
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GENERIC);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_grid_buildable_add_child (SitBuildable *buildable,
                              SitBuilder   *builder,
                              GObject      *child,
                              const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      SitGrid *grid = SIT_GRID ( buildable);
      SitGridPrivate *priv = sit_grid_get_instance_private (grid);
      int pos[2] = { 0, 0 };

      pos[priv->orientation] = find_attach_position (grid, priv->orientation, 0, 1, TRUE);
      grid_attach (grid, SIT_WIDGET (child), pos[0], pos[1], 1, 1);
    }
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_grid_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_grid_buildable_add_child;
}

static void
sit_grid_init (SitGrid *grid)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  priv->layout_manager = sit_widget_get_layout_manager (SIT_WIDGET (grid));

  priv->orientation = SIT_ORIENTATION_HORIZONTAL;
  sit_widget_update_orientation (SIT_WIDGET (grid), priv->orientation);
}

/**
 * sit_grid_new:
 *
 * Creates a new grid widget.
 *
 * Returns: the new `SitGrid`
 */
SitWidget *
sit_grid_new (void)
{
  return g_object_new (SIT_TYPE_GRID, NULL);
}

/**
 * sit_grid_attach:
 * @grid: a `SitGrid`
 * @child: the widget to add
 * @column: the column number to attach the left side of @child to
 * @row: the row number to attach the top side of @child to
 * @width: the number of columns that @child will span
 * @height: the number of rows that @child will span
 *
 * Adds a widget to the grid.
 *
 * The position of @child is determined by @column and @row.
 * The number of “cells” that @child will occupy is determined
 * by @width and @height.
 */
void
sit_grid_attach (SitGrid   *grid,
                 SitWidget *child,
                 int        column,
                 int        row,
                 int        width,
                 int        height)
{
  g_return_if_fail (SIT_IS_GRID (grid));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (_sit_widget_get_parent (child) == NULL);
  g_return_if_fail (width > 0);
  g_return_if_fail (height > 0);

  grid_attach (grid, child, column, row, width, height);
}

/**
 * sit_grid_attach_next_to:
 * @grid: a `SitGrid`
 * @child: the widget to add
 * @sibling: (nullable): the child of @grid that @child will be placed
 *   next to, or %NULL to place @child at the beginning or end
 * @side: the side of @sibling that @child is positioned next to
 * @width: the number of columns that @child will span
 * @height: the number of rows that @child will span
 *
 * Adds a widget to the grid.
 *
 * The widget is placed next to @sibling, on the side determined by
 * @side. When @sibling is %NULL, the widget is placed in row (for
 * left or right placement) or column 0 (for top or bottom placement),
 * at the end indicated by @side.
 *
 * Attaching widgets labeled `[1]`, `[2]`, `[3]` with `@sibling == %NULL` and
 * `@side == %SIT_POS_LEFT` yields a layout of `[3][2][1]`.
 */
void
sit_grid_attach_next_to (SitGrid         *grid,
                         SitWidget       *child,
                         SitWidget       *sibling,
                         SitPositionType  side,
                         int              width,
                         int              height)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitGridLayoutChild *grid_sibling;
  int left, top;

  g_return_if_fail (SIT_IS_GRID (grid));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (_sit_widget_get_parent (child) == NULL);
  g_return_if_fail (sibling == NULL || _sit_widget_get_parent (sibling) == (SitWidget*)grid);
  g_return_if_fail (width > 0);
  g_return_if_fail (height > 0);

  if (sibling != NULL)
    {
      grid_sibling = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, sibling));

      switch (side)
        {
        case SIT_POS_LEFT:
          left = sit_grid_layout_child_get_column (grid_sibling) - width;
          top = sit_grid_layout_child_get_row (grid_sibling);
          break;
        case SIT_POS_RIGHT:
          left = sit_grid_layout_child_get_column (grid_sibling) +
                 sit_grid_layout_child_get_column_span (grid_sibling);
          top = sit_grid_layout_child_get_row (grid_sibling);
          break;
        case SIT_POS_TOP:
          left = sit_grid_layout_child_get_column (grid_sibling);
          top = sit_grid_layout_child_get_row (grid_sibling) - height;
          break;
        case SIT_POS_BOTTOM:
          left = sit_grid_layout_child_get_column (grid_sibling);
          top = sit_grid_layout_child_get_row (grid_sibling) +
                sit_grid_layout_child_get_row_span (grid_sibling);
          break;
        default:
          g_assert_not_reached ();
        }
    }
  else
    {
      switch (side)
        {
        case SIT_POS_LEFT:
          left = find_attach_position (grid, SIT_ORIENTATION_HORIZONTAL, 0, height, FALSE);
          left -= width;
          top = 0;
          break;
        case SIT_POS_RIGHT:
          left = find_attach_position (grid, SIT_ORIENTATION_HORIZONTAL, 0, height, TRUE);
          top = 0;
          break;
        case SIT_POS_TOP:
          left = 0;
          top = find_attach_position (grid, SIT_ORIENTATION_VERTICAL, 0, width, FALSE);
          top -= height;
          break;
        case SIT_POS_BOTTOM:
          left = 0;
          top = find_attach_position (grid, SIT_ORIENTATION_VERTICAL, 0, width, TRUE);
          break;
        default:
          g_assert_not_reached ();
        }
    }

  grid_attach (grid, child, left, top, width, height);
}

/**
 * sit_grid_get_child_at:
 * @grid: a `SitGrid`
 * @column: the left edge of the cell
 * @row: the top edge of the cell
 *
 * Gets the child of @grid whose area covers the grid
 * cell at @column, @row.
 *
 * Returns: (transfer none) (nullable): the child at the given position
 */
SitWidget *
sit_grid_get_child_at (SitGrid *grid,
                       int      column,
                       int      row)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitWidget *child;

  g_return_val_if_fail (SIT_IS_GRID (grid), NULL);

  for (child = sit_widget_get_first_child (SIT_WIDGET (grid));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      SitGridLayoutChild *grid_child;
      int child_column, child_row, child_width, child_height;

      grid_child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, child));
      child_column = sit_grid_layout_child_get_column (grid_child);
      child_row = sit_grid_layout_child_get_row (grid_child);
      child_width = sit_grid_layout_child_get_column_span (grid_child);
      child_height = sit_grid_layout_child_get_row_span (grid_child);

      if (child_column <= column && child_column + child_width > column &&
          child_row <= row && child_row + child_height > row)
        return child;
    }

  return NULL;
}

/**
 * sit_grid_remove:
 * @grid: a `SitGrid`
 * @child: the child widget to remove
 *
 * Removes a child from @grid.
 *
 * The child must have been added with
 * [method@Sit.Grid.attach] or [method@Sit.Grid.attach_next_to].
 */
void
sit_grid_remove (SitGrid   *grid,
                 SitWidget *child)
{
  g_return_if_fail (SIT_IS_GRID (grid));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (sit_widget_get_parent (child) == SIT_WIDGET (grid));

  sit_widget_unparent (child);
}

/**
 * sit_grid_insert_row:
 * @grid: a `SitGrid`
 * @position: the position to insert the row at
 *
 * Inserts a row at the specified position.
 *
 * Children which are attached at or below this position
 * are moved one row down. Children which span across this
 * position are grown to span the new row.
 */
void
sit_grid_insert_row (SitGrid *grid,
                     int      position)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitWidget *child;
  int top, height;

  g_return_if_fail (SIT_IS_GRID (grid));

  for (child = sit_widget_get_first_child (SIT_WIDGET (grid));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      SitGridLayoutChild *grid_child;
      
      grid_child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, child));
      top = sit_grid_layout_child_get_row (grid_child);
      height = sit_grid_layout_child_get_row_span (grid_child);

      if (top >= position)
        sit_grid_layout_child_set_row (grid_child, top + 1);
      else if (top + height > position)
        sit_grid_layout_child_set_row_span (grid_child, height + 1);
    }
}

/**
 * sit_grid_remove_row:
 * @grid: a `SitGrid`
 * @position: the position of the row to remove
 *
 * Removes a row from the grid.
 *
 * Children that are placed in this row are removed,
 * spanning children that overlap this row have their
 * height reduced by one, and children below the row
 * are moved up.
 */
void
sit_grid_remove_row (SitGrid *grid,
                     int      position)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitWidget *child;

  g_return_if_fail (SIT_IS_GRID (grid));

  child = sit_widget_get_first_child (SIT_WIDGET (grid));
  while (child)
    {
      SitWidget *next = sit_widget_get_next_sibling (child);
      SitGridLayoutChild *grid_child;
      int top, height;

      grid_child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, child));
      top = sit_grid_layout_child_get_row (grid_child);
      height = sit_grid_layout_child_get_row_span (grid_child);

      if (top <= position && top + height > position)
        height--;
      if (top > position)
        top--;

      if (height <= 0)
        {
          sit_grid_remove (grid, child);
        }
      else
        {
          sit_grid_layout_child_set_row_span (grid_child, height);
          sit_grid_layout_child_set_row (grid_child, top);
        }

      child = next;
    }
}

/**
 * sit_grid_insert_column:
 * @grid: a `SitGrid`
 * @position: the position to insert the column at
 *
 * Inserts a column at the specified position.
 *
 * Children which are attached at or to the right of this position
 * are moved one column to the right. Children which span across this
 * position are grown to span the new column.
 */
void
sit_grid_insert_column (SitGrid *grid,
                        int      position)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitWidget *child;

  g_return_if_fail (SIT_IS_GRID (grid));

  for (child = sit_widget_get_first_child (SIT_WIDGET (grid));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      SitGridLayoutChild *grid_child;
      int left, width;

      grid_child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, child));
      left = sit_grid_layout_child_get_column (grid_child);
      width = sit_grid_layout_child_get_column_span (grid_child);

      if (left >= position)
        sit_grid_layout_child_set_column (grid_child, left + 1);
      else if (left + width > position)
        sit_grid_layout_child_set_column_span (grid_child, width + 1);
    }
}

/**
 * sit_grid_remove_column:
 * @grid: a `SitGrid`
 * @position: the position of the column to remove
 *
 * Removes a column from the grid.
 *
 * Children that are placed in this column are removed,
 * spanning children that overlap this column have their
 * width reduced by one, and children after the column
 * are moved to the left.
 */
void
sit_grid_remove_column (SitGrid *grid,
                        int      position)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitWidget *child;

  g_return_if_fail (SIT_IS_GRID (grid));

  child = sit_widget_get_first_child (SIT_WIDGET (grid));
  while (child)
    {
      SitWidget *next = sit_widget_get_next_sibling (child);
      SitGridLayoutChild *grid_child;
      int left, width;

      grid_child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, child));

      left = sit_grid_layout_child_get_column (grid_child);
      width = sit_grid_layout_child_get_column_span (grid_child);

      if (left <= position && left + width > position)
        width--;
      if (left > position)
        left--;

      if (width <= 0)
        {
          sit_grid_remove (grid, child);
        }
      else
        {
          sit_grid_layout_child_set_column_span (grid_child, width);
          sit_grid_layout_child_set_column (grid_child, left);
        }

      child = next;
    }
}

/**
 * sit_grid_insert_next_to:
 * @grid: a `SitGrid`
 * @sibling: the child of @grid that the new row or column will be
 *   placed next to
 * @side: the side of @sibling that @child is positioned next to
 *
 * Inserts a row or column at the specified position.
 *
 * The new row or column is placed next to @sibling, on the side
 * determined by @side. If @side is %SIT_POS_TOP or %SIT_POS_BOTTOM,
 * a row is inserted. If @side is %SIT_POS_LEFT of %SIT_POS_RIGHT,
 * a column is inserted.
 */
void
sit_grid_insert_next_to (SitGrid         *grid,
                         SitWidget       *sibling,
                         SitPositionType  side)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitGridLayoutChild *child;

  g_return_if_fail (SIT_IS_GRID (grid));
  g_return_if_fail (SIT_IS_WIDGET (sibling));
  g_return_if_fail (_sit_widget_get_parent (sibling) == (SitWidget*)grid);

  child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, sibling));

  switch (side)
    {
    case SIT_POS_LEFT:
      sit_grid_insert_column (grid, sit_grid_layout_child_get_column (child));
      break;
    case SIT_POS_RIGHT:
      {
        int col = sit_grid_layout_child_get_column (child) +
                  sit_grid_layout_child_get_column_span (child);
        sit_grid_insert_column (grid, col);
      }
      break;
    case SIT_POS_TOP:
      sit_grid_insert_row (grid, sit_grid_layout_child_get_row (child));
      break;
    case SIT_POS_BOTTOM:
      {
        int row = sit_grid_layout_child_get_row (child) +
                  sit_grid_layout_child_get_row_span (child);
        sit_grid_insert_row (grid, row);
      }
      break;
    default:
      g_assert_not_reached ();
    }
}

/**
 * sit_grid_set_row_homogeneous:
 * @grid: a `SitGrid`
 * @homogeneous: %TRUE to make rows homogeneous
 *
 * Sets whether all rows of @grid will have the same height.
 */
void
sit_grid_set_row_homogeneous (SitGrid  *grid,
                              gboolean  homogeneous)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  gboolean old_val;

  g_return_if_fail (SIT_IS_GRID (grid));

  old_val = sit_grid_layout_get_row_homogeneous (SIT_GRID_LAYOUT (priv->layout_manager));
  if (old_val != !!homogeneous)
    {
      sit_grid_layout_set_row_homogeneous (SIT_GRID_LAYOUT (priv->layout_manager), homogeneous);
      g_object_notify_by_pspec (G_OBJECT (grid), obj_properties [PROP_ROW_HOMOGENEOUS]);
    }
}

/**
 * sit_grid_get_row_homogeneous:
 * @grid: a `SitGrid`
 *
 * Returns whether all rows of @grid have the same height.
 *
 * Returns: whether all rows of @grid have the same height.
 */
gboolean
sit_grid_get_row_homogeneous (SitGrid *grid)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  g_return_val_if_fail (SIT_IS_GRID (grid), FALSE);

  return sit_grid_layout_get_row_homogeneous (SIT_GRID_LAYOUT (priv->layout_manager));
}

/**
 * sit_grid_set_column_homogeneous:
 * @grid: a `SitGrid`
 * @homogeneous: %TRUE to make columns homogeneous
 *
 * Sets whether all columns of @grid will have the same width.
 */
void
sit_grid_set_column_homogeneous (SitGrid  *grid,
                                 gboolean  homogeneous)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  gboolean old_val;

  g_return_if_fail (SIT_IS_GRID (grid));

  old_val = sit_grid_layout_get_column_homogeneous (SIT_GRID_LAYOUT (priv->layout_manager));
  if (old_val != !!homogeneous)
    {
      sit_grid_layout_set_column_homogeneous (SIT_GRID_LAYOUT (priv->layout_manager), homogeneous);
      g_object_notify_by_pspec (G_OBJECT (grid), obj_properties [PROP_COLUMN_HOMOGENEOUS]);
    }
}

/**
 * sit_grid_get_column_homogeneous:
 * @grid: a `SitGrid`
 *
 * Returns whether all columns of @grid have the same width.
 *
 * Returns: whether all columns of @grid have the same width.
 */
gboolean
sit_grid_get_column_homogeneous (SitGrid *grid)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  g_return_val_if_fail (SIT_IS_GRID (grid), FALSE);

  return sit_grid_layout_get_column_homogeneous (SIT_GRID_LAYOUT (priv->layout_manager));
}

/**
 * sit_grid_set_row_spacing:
 * @grid: a `SitGrid`
 * @spacing: the amount of space to insert between rows
 *
 * Sets the amount of space between rows of @grid.
 */
void
sit_grid_set_row_spacing (SitGrid *grid,
                          guint    spacing)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  guint old_spacing;

  g_return_if_fail (SIT_IS_GRID (grid));
  g_return_if_fail (spacing <= G_MAXINT16);

  old_spacing = sit_grid_layout_get_row_spacing (SIT_GRID_LAYOUT (priv->layout_manager));
  if (old_spacing != spacing)
    {
      sit_grid_layout_set_row_spacing (SIT_GRID_LAYOUT (priv->layout_manager), spacing);
      g_object_notify_by_pspec (G_OBJECT (grid), obj_properties [PROP_ROW_SPACING]);
    }
}

/**
 * sit_grid_get_row_spacing:
 * @grid: a `SitGrid`
 *
 * Returns the amount of space between the rows of @grid.
 *
 * Returns: the row spacing of @grid
 */
guint
sit_grid_get_row_spacing (SitGrid *grid)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  g_return_val_if_fail (SIT_IS_GRID (grid), 0);

  return sit_grid_layout_get_row_spacing (SIT_GRID_LAYOUT (priv->layout_manager));
}

/**
 * sit_grid_set_column_spacing:
 * @grid: a `SitGrid`
 * @spacing: the amount of space to insert between columns
 *
 * Sets the amount of space between columns of @grid.
 */
void
sit_grid_set_column_spacing (SitGrid *grid,
                             guint    spacing)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  guint old_spacing;

  g_return_if_fail (SIT_IS_GRID (grid));
  g_return_if_fail (spacing <= G_MAXINT16);

  old_spacing = sit_grid_layout_get_column_spacing (SIT_GRID_LAYOUT (priv->layout_manager));
  if (old_spacing != spacing)
    {
      sit_grid_layout_set_column_spacing (SIT_GRID_LAYOUT (priv->layout_manager), spacing);
      g_object_notify_by_pspec (G_OBJECT (grid), obj_properties [PROP_COLUMN_SPACING]);
    }
}

/**
 * sit_grid_get_column_spacing:
 * @grid: a `SitGrid`
 *
 * Returns the amount of space between the columns of @grid.
 *
 * Returns: the column spacing of @grid
 */
guint
sit_grid_get_column_spacing (SitGrid *grid)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  g_return_val_if_fail (SIT_IS_GRID (grid), 0);

  return sit_grid_layout_get_column_spacing (SIT_GRID_LAYOUT (priv->layout_manager));
}

/**
 * sit_grid_set_row_baseline_position:
 * @grid: a `SitGrid`
 * @row: a row index
 * @pos: a `SitBaselinePosition`
 *
 * Sets how the baseline should be positioned on @row of the
 * grid, in case that row is assigned more space than is requested.
 *
 * The default baseline position is %SIT_BASELINE_POSITION_CENTER.
 */
void
sit_grid_set_row_baseline_position (SitGrid            *grid,
				    int                 row,
				    SitBaselinePosition pos)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  g_return_if_fail (SIT_IS_GRID (grid));

  sit_grid_layout_set_row_baseline_position (SIT_GRID_LAYOUT (priv->layout_manager),
                                             row,
                                             pos);
}

/**
 * sit_grid_get_row_baseline_position:
 * @grid: a `SitGrid`
 * @row: a row index
 *
 * Returns the baseline position of @row.
 *
 * See [method@Sit.Grid.set_row_baseline_position].
 *
 * Returns: the baseline position of @row
 */
SitBaselinePosition
sit_grid_get_row_baseline_position (SitGrid      *grid,
				    int           row)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  g_return_val_if_fail (SIT_IS_GRID (grid), SIT_BASELINE_POSITION_CENTER);

  return sit_grid_layout_get_row_baseline_position (SIT_GRID_LAYOUT (priv->layout_manager), row);
}

/**
 * sit_grid_set_baseline_row:
 * @grid: a `SitGrid`
 * @row: the row index
 *
 * Sets which row defines the global baseline for the entire grid.
 *
 * Each row in the grid can have its own local baseline, but only
 * one of those is global, meaning it will be the baseline in the
 * parent of the @grid.
 */
void
sit_grid_set_baseline_row (SitGrid *grid,
			   int      row)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  int old_row;

  g_return_if_fail (SIT_IS_GRID (grid));

  old_row = sit_grid_layout_get_baseline_row (SIT_GRID_LAYOUT (priv->layout_manager));
  if (old_row != row)
    {
      sit_grid_layout_set_baseline_row (SIT_GRID_LAYOUT (priv->layout_manager), row);
      g_object_notify (G_OBJECT (grid), "baseline-row");
    }
}

/**
 * sit_grid_get_baseline_row:
 * @grid: a `SitGrid`
 *
 * Returns which row defines the global baseline of @grid.
 *
 * Returns: the row index defining the global baseline
 */
int
sit_grid_get_baseline_row (SitGrid *grid)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);

  g_return_val_if_fail (SIT_IS_GRID (grid), 0);

  return sit_grid_layout_get_baseline_row (SIT_GRID_LAYOUT (priv->layout_manager));
}

/**
 * sit_grid_query_child:
 * @grid: a `SitGrid`
 * @child: a `SitWidget` child of @grid
 * @column: (out) (optional): the column used to attach the left side of @child
 * @row: (out) (optional): the row used to attach the top side of @child
 * @width: (out) (optional): the number of columns @child spans
 * @height: (out) (optional): the number of rows @child spans
 *
 * Queries the attach points and spans of @child inside the given `SitGrid`.
 */
void
sit_grid_query_child (SitGrid   *grid,
                      SitWidget *child,
                      int       *column,
                      int       *row,
                      int       *width,
                      int       *height)
{
  SitGridPrivate *priv = sit_grid_get_instance_private (grid);
  SitGridLayoutChild *grid_child;

  g_return_if_fail (SIT_IS_GRID (grid));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (_sit_widget_get_parent (child) == (SitWidget *) grid);

  grid_child = SIT_GRID_LAYOUT_CHILD (sit_layout_manager_get_layout_child (priv->layout_manager, child));

  if (column != NULL)
    *column = sit_grid_layout_child_get_column (grid_child);
  if (row != NULL)
    *row = sit_grid_layout_child_get_row (grid_child);
  if (width != NULL)
    *width = sit_grid_layout_child_get_column_span (grid_child);
  if (height != NULL)
    *height = sit_grid_layout_child_get_row_span (grid_child);
}
