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

#include "config.h"

#include "sitgridview.h"

#include "sitbitset.h"
#include "sitlistbaseprivate.h"
#include "sitlistitemfactory.h"
#include "sitlistitemmanagerprivate.h"
#include "sitlistitemwidgetprivate.h"
#include "sitmultiselection.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"

/* Maximum number of list items created by the gridview.
 * For debugging, you can set this to G_MAXUINT to ensure
 * there's always a list item for every row.
 *
 * We multiply this number with SitGridView:max-columns so
 * that we can always display at least this many rows.
 */
#define SIT_GRID_VIEW_MAX_VISIBLE_ROWS (30)

#define DEFAULT_MAX_COLUMNS (7)

/**
 * SitGridView:
 *
 * Presents a large dynamic grid of items.
 *
 * `SitGridView` uses its factory to generate one child widget for each
 * visible item and shows them in a grid. The orientation of the grid view
 * determines if the grid reflows vertically or horizontally.
 *
 * `SitGridView` allows the user to select items according to the selection
 * characteristics of the model. For models that allow multiple selected items,
 * it is possible to turn on _rubberband selection_, using
 * [property@Sit.GridView:enable-rubberband].
 *
 * To learn more about the list widget framework, see the
 * [overview](section-list-widget.html).
 *
 * # Actions
 *
 * `SitGridView` defines a set of built-in actions:
 *
 * - `list.activate-item` activates the item at given position by emitting the
 *   the [signal@Sit.GridView::activate] signal.
 *
 * # CSS nodes
 *
 * ```
 * gridview
 * ├── child[.activatable]
 * │
 * ├── child[.activatable]
 * │
 * ┊
 * ╰── [rubberband]
 * ```
 *
 * `SitGridView` uses a single CSS node with name `gridview`. Each child uses
 * a single CSS node with name `child`. If the [property@Sit.ListItem:activatable]
 * property is set, the corresponding row will have the `.activatable` style
 * class. For rubberband selection, a subnode with name `rubberband` is used.
 *
 * # Accessibility
 *
 * `SitGridView` uses the [enum@Sit.AccessibleRole.grid] role, and the items
 * use the [enum@Sit.AccessibleRole.grid_cell] role.
 */

struct _SitGridView
{
  SitListBase parent_instance;

  SitListItemManager *item_manager;
  SitListItemFactory *factory;
  guint min_columns;
  guint max_columns;
  gboolean single_click_activate;
  /* set in size_allocate */
  guint n_columns;
  double column_width;
};

struct _SitGridViewClass
{
  SitListBaseClass parent_class;
};

enum
{
  PROP_0,
  PROP_ENABLE_RUBBERBAND,
  PROP_FACTORY,
  PROP_MAX_COLUMNS,
  PROP_MIN_COLUMNS,
  PROP_MODEL,
  PROP_SINGLE_CLICK_ACTIVATE,
  PROP_TAB_BEHAVIOR,

  N_PROPS
};

enum {
  ACTIVATE,
  LAST_SIGNAL
};

G_DEFINE_TYPE (SitGridView, sit_grid_view, SIT_TYPE_LIST_BASE)

static GParamSpec *properties[N_PROPS] = { NULL, };
static guint signals[LAST_SIGNAL] = { 0 };

static void G_GNUC_UNUSED
dump (SitGridView *self)
{
  SitListTile *tile;
  guint n_widgets, n_list_rows, n_items;

  n_widgets = 0;
  n_list_rows = 0;
  n_items = 0;
  //g_print ("ANCHOR: %u - %u\n", self->anchor_start, self->anchor_end);
  for (tile = sit_list_item_manager_get_first (self->item_manager);
       tile;
       tile = sit_rb_tree_node_get_next (tile))
    {
      if (tile->widget)
        n_widgets++;
      n_list_rows++;
      n_items += tile->n_items;
      g_print ("%6u%6u %5ux%3u %s (%d,%d,%d,%d)\n",
               tile->n_items, n_items,
               n_items / (self->n_columns ? self->n_columns : self->min_columns),
               n_items % (self->n_columns ? self->n_columns : self->min_columns),
               tile->widget ? " (widget)" : "",
               tile->area.x, tile->area.y, tile->area.width, tile->area.height);
    }

  g_print ("  => %u widgets in %u list rows\n", n_widgets, n_list_rows);
}

static int
column_index (SitGridView *self,
              int          spacing,
              int          x)
{
  return (x + spacing / 2.0) / (self->column_width + spacing);
}

static int
column_start (SitGridView *self,
              int          spacing,
              int          col)
{
  return ceil ((self->column_width + spacing) * col);
}

static int
column_end (SitGridView *self,
            int          spacing,
            int          col)
{
  return ceil (self->column_width * (col + 1) + (spacing * col));
}

static SitListTile *
sit_grid_view_split (SitListBase *base,
                     SitListTile *tile,
                     guint        n_items)
{
  SitGridView *self = SIT_GRID_VIEW (base);
  SitListTile *split;
  guint col, row_height;
  int xspacing, yspacing;

  sit_list_base_get_border_spacing (base, &xspacing, &yspacing);

  row_height = (tile->area.height + yspacing) / MAX (tile->n_items / self->n_columns, 1) - yspacing;

  /* split off the multirow at the top */
  if (n_items >= self->n_columns)
    {
      guint top_rows = n_items / self->n_columns;
      guint top_items = top_rows * self->n_columns;

      split = tile;
      tile = sit_list_tile_split (self->item_manager, tile, top_items);
      sit_list_tile_set_area (self->item_manager,
                              tile,
                              &(GdkRectangle) {
                                split->area.x,
                                split->area.y + (row_height + yspacing) * top_rows,
                                split->area.width,
                                split->area.height - (row_height + yspacing) * top_rows,
                              });
      sit_list_tile_set_area_size (self->item_manager,
                                   split,
                                   split->area.width,
                                   row_height * top_rows + yspacing * (top_rows - 1));
      n_items -= top_items;
      if (n_items == 0)
        return tile;
    }

  /* split off the multirow at the bottom */
  if (tile->n_items > self->n_columns)
    {
      split = sit_list_tile_split (self->item_manager, tile, self->n_columns);
      sit_list_tile_set_area (self->item_manager,
                              split,
                              &(GdkRectangle) {
                                tile->area.x,
                                tile->area.y + row_height + yspacing,
                                tile->area.width,
                                tile->area.height - row_height - yspacing,
                              });
      sit_list_tile_set_area_size (self->item_manager,
                                   tile,
                                   tile->area.width,
                                   row_height);
    }

  g_assert (n_items < tile->n_items);
  g_assert (tile->n_items <= self->n_columns);

  /* now it's a single row, do a split at the column boundary */
  col = column_index (self, xspacing, tile->area.x);
  split = sit_list_tile_split (self->item_manager, tile, n_items);
  sit_list_tile_set_area (self->item_manager,
                          split,
                          &(GdkRectangle) {
                            column_start (self, xspacing, col + n_items),
                            tile->area.y,
                            column_end (self, xspacing, col + n_items + split->n_items - 1)
                            - column_start (self, xspacing, col + n_items),
                            tile->area.height,
                          });
  sit_list_tile_set_area_size (self->item_manager,
                               tile,
                               column_end (self, xspacing, col + n_items - 1) - tile->area.x,
                               tile->area.height);

  return split;
}

/* We define the listview as **inert** when the factory isn't used. */
static gboolean
sit_grid_view_is_inert (SitGridView *self)
{
  SitWidget *widget = SIT_WIDGET (self);

  return !sit_widget_get_visible (widget) ||
         sit_widget_get_root (widget) == NULL;
}

static void
sit_grid_view_update_factories_with (SitGridView        *self,
                                     SitListItemFactory *factory)
{
  SitListTile *tile;

  for (tile = sit_list_item_manager_get_first (self->item_manager);
       tile != NULL;
       tile = sit_rb_tree_node_get_next (tile))
    {
      if (tile->widget)
        sit_list_factory_widget_set_factory (SIT_LIST_FACTORY_WIDGET (tile->widget), factory);
    }
}

static void
sit_grid_view_update_factories (SitGridView *self)
{
  sit_grid_view_update_factories_with (self,
                                       sit_grid_view_is_inert (self) ? NULL : self->factory);
}

static void
sit_grid_view_clear_factories (SitGridView *self)
{
  sit_grid_view_update_factories_with (self, NULL);
}

static SitListItemBase *
sit_grid_view_create_list_widget (SitListBase *base)
{
  SitGridView *self = SIT_GRID_VIEW (base);
  SitListItemFactory *factory;
  SitWidget *result;

  if (sit_grid_view_is_inert (self))
    factory = NULL;
  else
    factory = self->factory;

  result = sit_list_item_widget_new (factory,
                                     "child",
                                     SIT_ACCESSIBLE_ROLE_GRID_CELL);

  sit_list_factory_widget_set_single_click_activate (SIT_LIST_FACTORY_WIDGET (result), self->single_click_activate);

  return SIT_LIST_ITEM_BASE (result);
}

static gboolean
sit_grid_view_get_allocation (SitListBase  *base,
                              guint         pos,
                              GdkRectangle *area)
{
  SitGridView *self = SIT_GRID_VIEW (base);
  SitListTile *tile;
  guint offset;
  int xspacing, yspacing;

  tile = sit_list_item_manager_get_nth (self->item_manager, pos, &offset);
  if (tile == NULL)
    return FALSE;

  sit_list_base_get_border_spacing (base, &xspacing, &yspacing);

  if (tile->area.width <= 0 || tile->area.height <= 0)
    {
      /* item is not allocated yet */
      SitListTile *other;

      for (other = sit_rb_tree_node_get_previous (tile);
           other;
           other = sit_rb_tree_node_get_previous (other))
        {
          if (other->area.width || other->area.height)
            {
              area->x = other->area.x + other->area.width;
              area->y = other->area.y + other->area.height;
              break;
            }
        }
      if (other == NULL)
        {
          for (other = sit_rb_tree_node_get_next (tile);
               other;
               other = sit_rb_tree_node_get_next (other))
            {
              if (other->area.width || other->area.height)
                {
                  area->x = other->area.x;
                  area->y = other->area.y;
                  break;
                }
            }
        }
      return TRUE;
    }

  *area = tile->area;

  if (tile->n_items > self->n_columns)
    {
      area->height = (area->height + yspacing) / (tile->n_items / self->n_columns) - yspacing;
      area->y += (offset / self->n_columns) * (area->height + yspacing);
      offset %= self->n_columns;
    }

  if (tile->n_items > 1)
    {
      guint col = column_index (self, xspacing, area->x);
      area->x = column_start (self, xspacing, col + offset);
      area->width = column_end (self, xspacing, col + offset) - area->x;
    }

  return TRUE;
}

static gboolean
sit_grid_view_get_position_from_allocation (SitListBase           *base,
                                            int                    x,
                                            int                    y,
                                            guint                 *position,
                                            cairo_rectangle_int_t *area)
{
  SitGridView *self = SIT_GRID_VIEW (base);
  SitListTile *tile;
  guint pos;

  tile = sit_list_item_manager_get_nearest_tile (self->item_manager, x, y);
  if (tile == NULL)
    return FALSE;

  while (tile && tile->n_items == 0)
    tile = sit_rb_tree_node_get_previous (tile);
  if (tile == NULL)
    {
      tile = sit_list_item_manager_get_first (self->item_manager);
      while (tile && tile->n_items == 0)
        tile = sit_rb_tree_node_get_next (tile);
      if (tile == NULL)
        return FALSE;
    }

  pos = sit_list_tile_get_position (self->item_manager, tile);
  if (tile->n_items > 1 && tile->area.width > 0 && tile->area.height > 0)
    {
      int xspacing, yspacing;

      sit_list_base_get_border_spacing (base, &xspacing, &yspacing);

      /* offset in x direction */
      pos += column_index (self, xspacing, MAX (tile->area.width - 1, x - tile->area.x));
      if (area)
        {
          guint col = MIN (column_index (self, xspacing, x), self->n_columns - 1);
          area->x = column_start (self, xspacing, col);
          area->width = column_end (self, xspacing, col) - area->x;
        }

      /* offset in y direction */
      if (tile->n_items > self->n_columns)
        {
          guint rows_in_tile = tile->n_items / self->n_columns;
          guint row_height = (tile->area.height + yspacing) / rows_in_tile - yspacing;
          guint row_index = MIN (tile->area.height - 1, y - tile->area.y) / (row_height + yspacing);
          pos += self->n_columns * row_index;

          if (area)
            {
              area->y = tile->area.y  + row_index * (row_height + yspacing);
              area->height = row_height;
            }
        }
      else
        {
          if (area)
            {
              area->y = tile->area.y;
              area->height = tile->area.height;
            }
        }

    }
  else
    {
      if (area)
        *area = tile->area;
    }

  *position = pos;

  return TRUE;
}

static SitBitset *
sit_grid_view_get_items_in_rect (SitListBase        *base,
                                 const GdkRectangle *rect)
{
  SitGridView *self = SIT_GRID_VIEW (base);
  guint first_row, last_row, first_column, last_column;
  cairo_rectangle_int_t area;
  int xspacing, yspacing;
  SitBitset *result;

  sit_list_base_get_border_spacing (base, &xspacing, &yspacing);
  result = sit_bitset_new_empty ();

  first_column = MAX (column_index (self, xspacing, rect->x), 0);
  if (column_end (self, xspacing, first_column) <= rect->x)
    first_column++;
  last_column = MIN (column_index (self, xspacing, rect->x + rect->width), self->n_columns - 1);
  if (column_start (self, xspacing, last_column) > rect->x + rect->width)
    last_column--;
  /* match y = 0 here because we care about the rows, not the cells */
  if (!sit_grid_view_get_position_from_allocation (base, column_start (self, xspacing, 0), rect->y, &first_row, &area))
    g_return_val_if_reached (result);
  if (area.y + area.height < rect->y)
    first_row += self->n_columns;
  if (!sit_grid_view_get_position_from_allocation (base, column_start (self, xspacing, 0), rect->y + rect->height, &last_row, NULL))
    g_return_val_if_reached (result);
  if (area.y >= rect->y + rect->height)
    last_row -= self->n_columns;

  if (first_column <= last_column && first_row <= last_row)
    {
      sit_bitset_add_rectangle (result,
                                first_row + first_column,
                                last_column - first_column + 1,
                                (last_row - first_row) / self->n_columns + 1,
                                self->n_columns);
    }

  return result;
}

static guint
sit_grid_view_move_focus_along (SitListBase *base,
                                guint        pos,
                                int          steps)
{
  SitGridView *self = SIT_GRID_VIEW (base);

  steps *= self->n_columns;

  if (steps < 0)
    {
      if (pos >= self->n_columns)
        pos -= MIN (pos, -steps);
    }
  else
    {
      guint n_items = sit_list_base_get_n_items (base);
      if (n_items / self->n_columns > pos / self->n_columns)
        pos += MIN (n_items - pos - 1, steps);
    }

  return pos;
}

static guint
sit_grid_view_move_focus_across (SitListBase *base,
                                 guint        pos,
                                 int          steps)
{
  if (steps < 0)
    return pos - MIN (pos, -steps);
  else
    {
      guint n_items = sit_list_base_get_n_items (base);
      pos += MIN (n_items - pos - 1, steps);
    }

  return pos;
}

static int
compare_ints (gconstpointer first,
              gconstpointer second)
{
  return *(int *) first - *(int *) second;
}

static int
sit_grid_view_get_unknown_row_size (SitGridView *self,
                                    GArray      *heights)
{
  g_return_val_if_fail (heights->len > 0, 0);

  /* return the median and hope rows are generally uniform with few outliers */
  g_array_sort (heights, compare_ints);

  return g_array_index (heights, int, heights->len / 2);
}

static void
sit_grid_view_measure_column_size (SitGridView *self,
                                   int         *minimum,
                                   int         *natural)
{
  SitOrientation opposite;
  SitListTile *tile;
  int min, nat, child_min, child_nat;

  min = 0;
  nat = 0;
  opposite = sit_list_base_get_opposite_orientation (SIT_LIST_BASE (self));

  for (tile = sit_list_item_manager_get_first (self->item_manager);
       tile != NULL;
       tile = sit_rb_tree_node_get_next (tile))
    {
      if (tile->widget == NULL)
        continue;

      sit_widget_measure (tile->widget,
                          opposite, -1,
                          &child_min, &child_nat, NULL, NULL);
      min = MAX (min, child_min);
      nat = MAX (nat, child_nat);
    }

  *minimum = min;
  *natural = nat;
}

static void
sit_grid_view_measure_across (SitWidget *widget,
                              int        for_size,
                              int       *minimum,
                              int       *natural)
{
  SitGridView *self = SIT_GRID_VIEW (widget);
  int xspacing;

  sit_list_base_get_border_spacing (SIT_LIST_BASE (widget), &xspacing, NULL);

  sit_grid_view_measure_column_size (self, minimum, natural);

  *minimum = (*minimum + xspacing) * self->min_columns - xspacing;
  *natural = (*natural + xspacing) * self->max_columns - xspacing;
}

static guint
sit_grid_view_compute_n_columns (SitGridView *self,
                                 guint        for_size,
                                 int          border_spacing,
                                 int          min,
                                 int          nat)
{
  guint n_columns;

  /* rounding down is exactly what we want here, so int division works */
  if (sit_list_base_get_scroll_policy (SIT_LIST_BASE (self),
                                       sit_list_base_get_opposite_orientation (SIT_LIST_BASE (self))) == SIT_SCROLL_MINIMUM)
    n_columns = (for_size + border_spacing) / MAX (1, min + border_spacing);
  else
    n_columns = (for_size + border_spacing) / MAX (1, nat + border_spacing);

  n_columns = CLAMP (n_columns, self->min_columns, self->max_columns);

  g_assert (n_columns > 0);

  return n_columns;
}

static void
sit_grid_view_measure_list (SitWidget *widget,
                            int        for_size,
                            int       *minimum,
                            int       *natural)
{
  SitGridView *self = SIT_GRID_VIEW (widget);
  SitScrollablePolicy scroll_policy;
  SitListTile *tile;
  int height, row_height, child_min, child_nat, column_size, col_min, col_nat;
  int xspacing, yspacing;
  gboolean measured;
  GArray *heights;
  guint n_unknown, n_columns;
  guint i;

  sit_list_base_get_border_spacing (SIT_LIST_BASE (self), &xspacing, &yspacing);
  scroll_policy = sit_list_base_get_scroll_policy (SIT_LIST_BASE (self), sit_list_base_get_orientation (SIT_LIST_BASE (self)));
  heights = g_array_new (FALSE, FALSE, sizeof (int));
  n_unknown = 0;
  height = 0;

  sit_grid_view_measure_column_size (self, &col_min, &col_nat);
  for_size = MAX (for_size, col_min * (int) self->min_columns);
  n_columns = sit_grid_view_compute_n_columns (self, for_size, xspacing, col_min, col_nat);
  column_size = (for_size + xspacing) / n_columns - xspacing;

  i = 0;
  row_height = 0;
  measured = FALSE;
  for (tile = sit_list_item_manager_get_first (self->item_manager);
       tile != NULL;
       tile = sit_rb_tree_node_get_next (tile))
    {
      if (tile->widget)
        {
          sit_widget_measure (tile->widget,
                              sit_list_base_get_orientation (SIT_LIST_BASE (self)),
                              column_size,
                              &child_min, &child_nat, NULL, NULL);
          if (scroll_policy == SIT_SCROLL_MINIMUM)
            row_height = MAX (row_height, child_min);
          else
            row_height = MAX (row_height, child_nat);
          measured = TRUE;
        }

      i += tile->n_items;

      if (i >= n_columns)
        {
          if (measured)
            {
              g_array_append_val (heights, row_height);
              i -= n_columns;
              height += row_height + yspacing;
              measured = FALSE;
              row_height = 0;
            }
          n_unknown += i / n_columns;
          i %= n_columns;
        }
    }

  if (i > 0)
    {
      if (measured)
        {
          g_array_append_val (heights, row_height);
          height += row_height + yspacing;
        }
      else
        n_unknown++;
    }

  if (n_unknown)
    height += n_unknown * (sit_grid_view_get_unknown_row_size (self, heights) + yspacing);
  /* if we have a height, we have at least one row, and because we added spacing for every row... */
  if (height)
    height -= yspacing;

  g_array_free (heights, TRUE);

  *minimum = height;
  *natural = height;
}

static void
sit_grid_view_measure (SitWidget      *widget,
                       SitOrientation  orientation,
                       int             for_size,
                       int            *minimum,
                       int            *natural,
                       int            *minimum_baseline,
                       int            *natural_baseline)
{
  SitGridView *self = SIT_GRID_VIEW (widget);

  if (orientation == sit_list_base_get_orientation (SIT_LIST_BASE (self)))
    sit_grid_view_measure_list (widget, for_size, minimum, natural);
  else
    sit_grid_view_measure_across (widget, for_size, minimum, natural);
}

static void
sit_grid_view_size_allocate (SitWidget *widget,
                             int        width,
                             int        height,
                             int        baseline)
{
  SitGridView *self = SIT_GRID_VIEW (widget);
  SitListTile *tile, *start, *footer;
  GArray *heights;
  int min_row_height, unknown_row_height, row_height, col_min, col_nat;
  SitOrientation orientation;
  SitScrollablePolicy scroll_policy;
  int y, xspacing, yspacing;
  guint i;

  orientation = sit_list_base_get_orientation (SIT_LIST_BASE (self));
  scroll_policy = sit_list_base_get_scroll_policy (SIT_LIST_BASE (self), orientation);
  min_row_height = ceil ((double) height / SIT_GRID_VIEW_MAX_VISIBLE_ROWS);
  sit_list_base_get_border_spacing (SIT_LIST_BASE (self), &xspacing, &yspacing);

  sit_list_item_manager_gc_tiles (self->item_manager);

  /* step 0: exit early if list is empty */
  tile = sit_list_item_manager_get_first (self->item_manager);
  if (tile == NULL)
    {
      sit_list_base_allocate (SIT_LIST_BASE (self));
      return;
    }

  /* step 1: determine width of the list */
  sit_grid_view_measure_column_size (self, &col_min, &col_nat);
  self->n_columns = sit_grid_view_compute_n_columns (self,
                                                     orientation == SIT_ORIENTATION_VERTICAL ? width : height,
                                                     xspacing,
                                                     col_min, col_nat);
  self->column_width = ((orientation == SIT_ORIENTATION_VERTICAL ? width : height) + xspacing) / self->n_columns - xspacing;
  self->column_width = MAX (self->column_width, col_min);

  /* step 2: determine height of known rows */
  heights = g_array_new (FALSE, FALSE, sizeof (int));

  while (tile != NULL)
    {
      /* if it's a multirow tile, handle it here */
      if (tile->n_items > 1 && tile->n_items >= self->n_columns)
        {
          if (tile->n_items % self->n_columns)
            sit_list_tile_split (self->item_manager, tile, tile->n_items / self->n_columns * self->n_columns);
          tile = sit_rb_tree_node_get_next (tile);
          continue;
        }

      /* Not a multirow tile */
      i = 0;
      row_height = 0;

      for (i = 0, start = tile;
           i < self->n_columns && tile != NULL;
           tile = sit_rb_tree_node_get_next (tile))
        {
          if (tile->widget)
            {
              int min, nat, size;
              sit_widget_measure (tile->widget,
                                  sit_list_base_get_orientation (SIT_LIST_BASE (self)),
                                  self->column_width,
                                  &min, &nat, NULL, NULL);
              if (scroll_policy == SIT_SCROLL_MINIMUM)
                size = min;
              else
                size = nat;
              size = MAX (size, min_row_height);
              g_array_append_val (heights, size);
              row_height = MAX (row_height, size);
            }
          if (tile->n_items > self->n_columns - i)
            sit_list_tile_split (self->item_manager, tile, self->n_columns - i);
          i += tile->n_items;
        }
      if (row_height > 0)
        {
          for (i = 0;
               start != tile;
               start = sit_rb_tree_node_get_next (start))
            {
              sit_list_tile_set_area_size (self->item_manager,
                                           start,
                                           column_end (self, xspacing, i + start->n_items - 1)
                                           - column_start (self, xspacing, i),
                                           row_height);
              i += start->n_items;
            }
          g_assert (i <= self->n_columns);
        }
    }

  /* step 3: determine height of rows with only unknown items */
  unknown_row_height = sit_grid_view_get_unknown_row_size (self, heights);
  g_array_free (heights, TRUE);

  /* step 4: determine height for remaining rows and set each row's position */
  y = 0;
  i = 0;
  for (tile = sit_list_item_manager_get_first (self->item_manager);
       tile != NULL;
       tile = sit_rb_tree_node_get_next (tile))
    {
      sit_list_tile_set_area_position (self->item_manager,
                                       tile,
                                       column_start (self, xspacing, i),
                                       y);
      if (tile->n_items >= self->n_columns && tile->widget == NULL)
        {
          g_assert (i == 0);
          g_assert (tile->n_items % self->n_columns == 0);
          sit_list_tile_set_area_size (self->item_manager,
                                       tile,
                                       column_end (self, xspacing, self->n_columns - 1)
                                       - column_start (self, xspacing, 0),
                                       (unknown_row_height + yspacing) * (tile->n_items / self->n_columns) - yspacing);
          y += tile->area.height + yspacing;
        }
      else
        {
          if (tile->area.height == 0)
            {
              /* this case is for the last row - it may not be a full row so it won't
               * be a multirow tile but it may have no widgets either */
              sit_list_tile_set_area_size (self->item_manager,
                                           tile,
                                           column_end (self, xspacing, i + tile->n_items - 1) - tile->area.x,
                                           unknown_row_height);
            }
          i += tile->n_items;
        }

      if (i >= self->n_columns)
        {
          g_assert (i == self->n_columns);
          y += tile->area.height + yspacing;
          i = 0;
        }
    }
  footer = sit_list_item_manager_get_last (self->item_manager);
  g_assert (sit_list_tile_is_footer (footer));
  /* Make the footer tile fill the empty space in the bottom right */
  if (i > 0)
    {
      tile = sit_rb_tree_node_get_previous (footer);
      sit_list_tile_set_area_position (self->item_manager,
                                       footer,
                                       column_start (self, xspacing, i),
                                       y);
      sit_list_tile_set_area_size (self->item_manager,
                                   footer,
                                   column_end (self, xspacing, self->n_columns - 1) - footer->area.x,
                                   tile->area.height);
    }
  else
    {
      sit_list_tile_set_area_size (self->item_manager,
                                   footer,
                                   0,
                                   0);
    }

  /* step 5: allocate the rest */
  sit_list_base_allocate (SIT_LIST_BASE (self));
}

static void
sit_grid_view_root (SitWidget *widget)
{
  SitGridView *self = SIT_GRID_VIEW (widget);

  SIT_WIDGET_CLASS (sit_grid_view_parent_class)->root (widget);

  if (!sit_grid_view_is_inert (self))
    sit_grid_view_update_factories (self);
}

static void
sit_grid_view_unroot (SitWidget *widget)
{
  SitGridView *self = SIT_GRID_VIEW (widget);

  if (!sit_grid_view_is_inert (self))
    sit_grid_view_clear_factories (self);

  SIT_WIDGET_CLASS (sit_grid_view_parent_class)->unroot (widget);
}

static void
sit_grid_view_show (SitWidget *widget)
{
  SitGridView *self = SIT_GRID_VIEW (widget);

  SIT_WIDGET_CLASS (sit_grid_view_parent_class)->show (widget);

  if (!sit_grid_view_is_inert (self))
    sit_grid_view_update_factories (self);
}

static void
sit_grid_view_hide (SitWidget *widget)
{
  SitGridView *self = SIT_GRID_VIEW (widget);

  if (!sit_grid_view_is_inert (self))
    sit_grid_view_clear_factories (self);

  SIT_WIDGET_CLASS (sit_grid_view_parent_class)->hide (widget);
}

static void
sit_grid_view_dispose (GObject *object)
{
  SitGridView *self = SIT_GRID_VIEW (object);

  self->item_manager = NULL;

  g_clear_object (&self->factory);

  G_OBJECT_CLASS (sit_grid_view_parent_class)->dispose (object);
}

static void
sit_grid_view_get_property (GObject    *object,
                            guint       property_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  SitGridView *self = SIT_GRID_VIEW (object);

  switch (property_id)
    {
    case PROP_ENABLE_RUBBERBAND:
      g_value_set_boolean (value, sit_list_base_get_enable_rubberband (SIT_LIST_BASE (self)));
      break;

    case PROP_FACTORY:
      g_value_set_object (value, self->factory);
      break;

    case PROP_MAX_COLUMNS:
      g_value_set_uint (value, self->max_columns);
      break;

    case PROP_MIN_COLUMNS:
      g_value_set_uint (value, self->min_columns);
      break;

    case PROP_MODEL:
      g_value_set_object (value, sit_list_base_get_model (SIT_LIST_BASE (self)));
      break;

    case PROP_SINGLE_CLICK_ACTIVATE:
      g_value_set_boolean (value, self->single_click_activate);
      break;

    case PROP_TAB_BEHAVIOR:
      g_value_set_enum (value, sit_list_base_get_tab_behavior (SIT_LIST_BASE (self)));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_grid_view_set_property (GObject      *object,
                            guint         property_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  SitGridView *self = SIT_GRID_VIEW (object);

  switch (property_id)
    {
    case PROP_ENABLE_RUBBERBAND:
      sit_grid_view_set_enable_rubberband (self, g_value_get_boolean (value));
      break;

    case PROP_FACTORY:
      sit_grid_view_set_factory (self, g_value_get_object (value));
      break;

    case PROP_MAX_COLUMNS:
      sit_grid_view_set_max_columns (self, g_value_get_uint (value));
      break;

    case PROP_MIN_COLUMNS:
      sit_grid_view_set_min_columns (self, g_value_get_uint (value));
      break;

    case PROP_MODEL:
      sit_grid_view_set_model (self, g_value_get_object (value));
      break;

    case PROP_SINGLE_CLICK_ACTIVATE:
      sit_grid_view_set_single_click_activate (self, g_value_get_boolean (value));
      break;

    case PROP_TAB_BEHAVIOR:
      sit_grid_view_set_tab_behavior (self, g_value_get_enum (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_grid_view_activate_item (SitWidget  *widget,
                             const char *action_name,
                             GVariant   *parameter)
{
  SitGridView *self = SIT_GRID_VIEW (widget);
  guint pos;

  if (!g_variant_check_format_string (parameter, "u", FALSE))
    return;

  g_variant_get (parameter, "u", &pos);
  if (pos >= sit_list_base_get_n_items (SIT_LIST_BASE (self)))
    return;

  g_signal_emit (widget, signals[ACTIVATE], 0, pos);
}

static void
sit_grid_view_class_init (SitGridViewClass *klass)
{
  SitListBaseClass *list_base_class = SIT_LIST_BASE_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  list_base_class->split = sit_grid_view_split;
  list_base_class->create_list_widget = sit_grid_view_create_list_widget;
  list_base_class->get_allocation = sit_grid_view_get_allocation;
  list_base_class->get_items_in_rect = sit_grid_view_get_items_in_rect;
  list_base_class->get_position_from_allocation = sit_grid_view_get_position_from_allocation;
  list_base_class->move_focus_along = sit_grid_view_move_focus_along;
  list_base_class->move_focus_across = sit_grid_view_move_focus_across;

  widget_class->measure = sit_grid_view_measure;
  widget_class->size_allocate = sit_grid_view_size_allocate;
  widget_class->root = sit_grid_view_root;
  widget_class->unroot = sit_grid_view_unroot;
  widget_class->show = sit_grid_view_show;
  widget_class->hide = sit_grid_view_hide;

  gobject_class->dispose = sit_grid_view_dispose;
  gobject_class->get_property = sit_grid_view_get_property;
  gobject_class->set_property = sit_grid_view_set_property;

  /**
   * SitGridView:enable-rubberband:
   *
   * Allow rubberband selection.
   */
  properties[PROP_ENABLE_RUBBERBAND] =
    g_param_spec_boolean ("enable-rubberband", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitGridView:factory:
   *
   * Factory for populating list items.
   *
   * The factory must be for configuring [class@Sit.ListItem] objects.
   */
  properties[PROP_FACTORY] =
    g_param_spec_object ("factory", NULL, NULL,
                         SIT_TYPE_LIST_ITEM_FACTORY,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);


  /**
   * SitGridView:max-columns:
   *
   * Maximum number of columns per row.
   *
   * If this number is smaller than [property@Sit.GridView:min-columns],
   * that value is used instead.
   */
  properties[PROP_MAX_COLUMNS] =
    g_param_spec_uint ("max-columns", NULL, NULL,
                       1, G_MAXUINT, DEFAULT_MAX_COLUMNS,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGridView:min-columns:
   *
   * Minimum number of columns per row.
   */
  properties[PROP_MIN_COLUMNS] =
    g_param_spec_uint ("min-columns", NULL, NULL,
                       1, G_MAXUINT, 1,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGridView:model:
   *
   * Model for the items displayed.
   */
  properties[PROP_MODEL] =
    g_param_spec_object ("model", NULL, NULL,
                         SIT_TYPE_SELECTION_MODEL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitGridView:single-click-activate:
   *
   * Activate rows on single click and select them on hover.
   */
  properties[PROP_SINGLE_CLICK_ACTIVATE] =
    g_param_spec_boolean ("single-click-activate", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitGridView:tab-behavior:
   *
   * Behavior of the <kbd>Tab</kbd> key
   *
   * Since: 4.12
   */
  properties[PROP_TAB_BEHAVIOR] =
    g_param_spec_enum ("tab-behavior", NULL, NULL,
                       SIT_TYPE_LIST_TAB_BEHAVIOR,
                       SIT_LIST_TAB_ALL,
                       G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);

  /**
   * SitGridView::activate:
   * @self: The `SitGridView`
   * @position: position of item to activate
   *
   * Emitted when a cell has been activated by the user,
   * usually via activating the SitGridView|list.activate-item action.
   *
   * This allows for a convenient way to handle activation in a gridview.
   * See [property@Sit.ListItem:activatable] for details on how to use
   * this signal.
   */
  signals[ACTIVATE] =
    g_signal_new (I_("activate"),
                  G_TYPE_FROM_CLASS (gobject_class),
                  G_SIGNAL_RUN_LAST,
                  0,
                  NULL, NULL,
                  g_cclosure_marshal_VOID__UINT,
                  G_TYPE_NONE, 1,
                  G_TYPE_UINT);
  g_signal_set_va_marshaller (signals[ACTIVATE],
                              G_TYPE_FROM_CLASS (gobject_class),
                              g_cclosure_marshal_VOID__UINTv);

  /**
   * SitGridView|list.activate-item:
   * @position: position of item to activate
   *
   * Activates the item given in @position by emitting the
   * [signal@Sit.GridView::activate] signal.
   */
  sit_widget_class_install_action (widget_class,
                                   "list.activate-item",
                                   "u",
                                   sit_grid_view_activate_item);

  sit_widget_class_set_css_name (widget_class, I_("gridview"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GRID);
}

static void
sit_grid_view_init (SitGridView *self)
{
  self->item_manager = sit_list_base_get_manager (SIT_LIST_BASE (self));

  self->min_columns = 1;
  self->max_columns = DEFAULT_MAX_COLUMNS;
  self->n_columns = 1;

  sit_list_base_set_anchor_max_widgets (SIT_LIST_BASE (self),
                                        self->max_columns * SIT_GRID_VIEW_MAX_VISIBLE_ROWS,
                                        self->max_columns);

  sit_widget_add_css_class (SIT_WIDGET (self), "view");
}

/**
 * sit_grid_view_new:
 * @model: (nullable) (transfer full): the model to use
 * @factory: (nullable) (transfer full): The factory to populate items with
 *
 * Creates a new `SitGridView` that uses the given @factory for
 * mapping items to widgets.
 *
 * The function takes ownership of the
 * arguments, so you can write code like
 * ```c
 * grid_view = sit_grid_view_new (create_model (),
 *   sit_builder_list_item_factory_new_from_resource ("/resource.ui"));
 * ```
 *
 * Returns: a new `SitGridView` using the given @model and @factory
 */
SitWidget *
sit_grid_view_new (SitSelectionModel  *model,
                   SitListItemFactory *factory)
{
  SitWidget *result;

  g_return_val_if_fail (model == NULL || SIT_IS_SELECTION_MODEL (model), NULL);
  g_return_val_if_fail (factory == NULL || SIT_IS_LIST_ITEM_FACTORY (factory), NULL);

  result = g_object_new (SIT_TYPE_GRID_VIEW,
                         "model", model,
                         "factory", factory,
                         NULL);

  /* consume the references */
  g_clear_object (&model);
  g_clear_object (&factory);

  return result;
}

/**
 * sit_grid_view_get_model:
 * @self: a `SitGridView`
 *
 * Gets the model that's currently used to read the items displayed.
 *
 * Returns: (nullable) (transfer none): The model in use
 **/
SitSelectionModel *
sit_grid_view_get_model (SitGridView *self)
{
  g_return_val_if_fail (SIT_IS_GRID_VIEW (self), NULL);

  return sit_list_base_get_model (SIT_LIST_BASE (self));
}

/**
 * sit_grid_view_set_model:
 * @self: a `SitGridView`
 * @model: (nullable) (transfer none): the model to use
 *
 * Sets the model to use.
 *
 * This must be a [iface@Sit.SelectionModel].
 */
void
sit_grid_view_set_model (SitGridView       *self,
                         SitSelectionModel *model)
{
  g_return_if_fail (SIT_IS_GRID_VIEW (self));
  g_return_if_fail (model == NULL || SIT_IS_SELECTION_MODEL (model));

  if (!sit_list_base_set_model (SIT_LIST_BASE (self), model))
    return;

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_MULTI_SELECTABLE, SIT_IS_MULTI_SELECTION (model),
                                  -1);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MODEL]);
}

/**
 * sit_grid_view_get_factory:
 * @self: a `SitGridView`
 *
 * Gets the factory that's currently used to populate list items.
 *
 * Returns: (nullable) (transfer none): The factory in use
 */
SitListItemFactory *
sit_grid_view_get_factory (SitGridView *self)
{
  g_return_val_if_fail (SIT_IS_GRID_VIEW (self), NULL);

  return self->factory;
}

/**
 * sit_grid_view_set_factory:
 * @self: a `SitGridView`
 * @factory: (nullable) (transfer none): the factory to use
 *
 * Sets the `SitListItemFactory` to use for populating list items.
 */
void
sit_grid_view_set_factory (SitGridView        *self,
                           SitListItemFactory *factory)
{
  g_return_if_fail (SIT_IS_GRID_VIEW (self));
  g_return_if_fail (factory == NULL || SIT_IS_LIST_ITEM_FACTORY (factory));

  if (!g_set_object (&self->factory, factory))
    return;

  sit_grid_view_update_factories (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FACTORY]);
}

/**
 * sit_grid_view_get_max_columns:
 * @self: a `SitGridView`
 *
 * Gets the maximum number of columns that the grid will use.
 *
 * Returns: The maximum number of columns
 */
guint
sit_grid_view_get_max_columns (SitGridView *self)
{
  g_return_val_if_fail (SIT_IS_GRID_VIEW (self), DEFAULT_MAX_COLUMNS);

  return self->max_columns;
}

/**
 * sit_grid_view_set_max_columns:
 * @self: a `SitGridView`
 * @max_columns: The maximum number of columns
 *
 * Sets the maximum number of columns to use.
 *
 * This number must be at least 1.
 *
 * If @max_columns is smaller than the minimum set via
 * [method@Sit.GridView.set_min_columns], that value is used instead.
 */
void
sit_grid_view_set_max_columns (SitGridView *self,
                               guint        max_columns)
{
  g_return_if_fail (SIT_IS_GRID_VIEW (self));
  g_return_if_fail (max_columns > 0);

  if (self->max_columns == max_columns)
    return;

  self->max_columns = max_columns;

  sit_list_base_set_anchor_max_widgets (SIT_LIST_BASE (self),
                                        self->max_columns * SIT_GRID_VIEW_MAX_VISIBLE_ROWS,
                                        self->max_columns);

  sit_widget_queue_resize (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MAX_COLUMNS]);
}

/**
 * sit_grid_view_get_min_columns:
 * @self: a `SitGridView`
 *
 * Gets the minimum number of columns that the grid will use.
 *
 * Returns: The minimum number of columns
 */
guint
sit_grid_view_get_min_columns (SitGridView *self)
{
  g_return_val_if_fail (SIT_IS_GRID_VIEW (self), 1);

  return self->min_columns;
}

/**
 * sit_grid_view_set_min_columns:
 * @self: a `SitGridView`
 * @min_columns: The minimum number of columns
 *
 * Sets the minimum number of columns to use.
 *
 * This number must be at least 1.
 *
 * If @min_columns is smaller than the minimum set via
 * [method@Sit.GridView.set_max_columns], that value is ignored.
 */
void
sit_grid_view_set_min_columns (SitGridView *self,
                               guint        min_columns)
{
  g_return_if_fail (SIT_IS_GRID_VIEW (self));
  g_return_if_fail (min_columns > 0);

  if (self->min_columns == min_columns)
    return;

  self->min_columns = min_columns;

  sit_widget_queue_resize (SIT_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MIN_COLUMNS]);
}

/**
 * sit_grid_view_set_single_click_activate:
 * @self: a `SitGridView`
 * @single_click_activate: %TRUE to activate items on single click
 *
 * Sets whether items should be activated on single click and
 * selected on hover.
 */
void
sit_grid_view_set_single_click_activate (SitGridView *self,
                                         gboolean     single_click_activate)
{
  SitListTile *tile;

  g_return_if_fail (SIT_IS_GRID_VIEW (self));

  if (single_click_activate == self->single_click_activate)
    return;

  self->single_click_activate = single_click_activate;

  for (tile = sit_list_item_manager_get_first (self->item_manager);
       tile != NULL;
       tile = sit_rb_tree_node_get_next (tile))
    {
      if (tile->widget)
        sit_list_factory_widget_set_single_click_activate (SIT_LIST_FACTORY_WIDGET (tile->widget), single_click_activate);
    }


  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SINGLE_CLICK_ACTIVATE]);
}

/**
 * sit_grid_view_get_single_click_activate:
 * @self: a `SitGridView`
 *
 * Returns whether items will be activated on single click and
 * selected on hover.
 *
 * Returns: %TRUE if items are activated on single click
 */
gboolean
sit_grid_view_get_single_click_activate (SitGridView *self)
{
  g_return_val_if_fail (SIT_IS_GRID_VIEW (self), FALSE);

  return self->single_click_activate;
}

/**
 * sit_grid_view_set_enable_rubberband:
 * @self: a `SitGridView`
 * @enable_rubberband: %TRUE to enable rubberband selection
 *
 * Sets whether selections can be changed by dragging with the mouse.
 */
void
sit_grid_view_set_enable_rubberband (SitGridView *self,
                                     gboolean     enable_rubberband)
{
  g_return_if_fail (SIT_IS_GRID_VIEW (self));

  if (enable_rubberband == sit_list_base_get_enable_rubberband (SIT_LIST_BASE (self)))
    return;

  sit_list_base_set_enable_rubberband (SIT_LIST_BASE (self), enable_rubberband);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ENABLE_RUBBERBAND]);
}

/**
 * sit_grid_view_get_enable_rubberband:
 * @self: a `SitGridView`
 *
 * Returns whether rows can be selected by dragging with the mouse.
 *
 * Returns: %TRUE if rubberband selection is enabled
 */
gboolean
sit_grid_view_get_enable_rubberband (SitGridView *self)
{
  g_return_val_if_fail (SIT_IS_GRID_VIEW (self), FALSE);

  return sit_list_base_get_enable_rubberband (SIT_LIST_BASE (self));
}

/**
 * sit_grid_view_set_tab_behavior:
 * @self: a `SitGridView`
 * @tab_behavior: The desired tab behavior
 *
 * Sets the behavior of the <kbd>Tab</kbd> and <kbd>Shift</kbd>+<kbd>Tab</kbd> keys.
 *
 * Since: 4.12
 */
void
sit_grid_view_set_tab_behavior (SitGridView        *self,
                                SitListTabBehavior  tab_behavior)
{
  g_return_if_fail (SIT_IS_GRID_VIEW (self));

  if (tab_behavior == sit_list_base_get_tab_behavior (SIT_LIST_BASE (self)))
    return;

  sit_list_base_set_tab_behavior (SIT_LIST_BASE (self), tab_behavior);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TAB_BEHAVIOR]);
}

/**
 * sit_grid_view_get_tab_behavior:
 * @self: a `SitGridView`
 *
 * Gets the behavior set for the <kbd>Tab</kbd> key.
 *
 * Returns: The behavior of the <kbd>Tab</kbd> key
 *
 * Since: 4.12
 */
SitListTabBehavior
sit_grid_view_get_tab_behavior (SitGridView *self)
{
  g_return_val_if_fail (SIT_IS_GRID_VIEW (self), FALSE);

  return sit_list_base_get_tab_behavior (SIT_LIST_BASE (self));
}

/**
 * sit_grid_view_scroll_to:
 * @self: The gridview to scroll in
 * @pos: position of the item. Must be less than the number of
 *   items in the view.
 * @flags: actions to perform
 * @scroll: (nullable) (transfer full): details of how to perform
 *   the scroll operation or %NULL to scroll into view
 *
 * Scrolls to the item at the given position and performs the actions
 * specified in @flags.
 *
 * This function works no matter if the gridview is shown or focused.
 * If it isn't, then the changes will take effect once that happens.
 *
 * Since: 4.12
 */
void
sit_grid_view_scroll_to (SitGridView        *self,
                         guint               pos,
                         SitListScrollFlags  flags,
                         SitScrollInfo      *scroll)
{
  g_return_if_fail (SIT_IS_GRID_VIEW (self));
  g_return_if_fail (pos < sit_list_base_get_n_items (SIT_LIST_BASE (self)));

  sit_list_base_scroll_to (SIT_LIST_BASE (self), pos, flags, scroll);
}
