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

#include "sitcolumnviewprivate.h"

#include "sitadjustment.h"
#include "sitboxlayout.h"
#include "sitbuildable.h"
#include "sitcolumnviewcolumnprivate.h"
#include "sitcolumnviewsorterprivate.h"
#include "sitcssnodeprivate.h"
#include "sitdragsourceprivate.h"
#include "sitdropcontrollermotion.h"
#include "siteventcontrollerkey.h"
#include "siteventcontrollermotion.h"
#include "sitgestureclick.h"
#include "sitgesturedrag.h"
#include "sitlistviewprivate.h"
#include "sitscrollable.h"
#include "sitscrollinfoprivate.h"
#include "sitsizerequest.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"

/**
 * SitColumnView:
 *
 * Presents a large dynamic list of items using multiple columns with headers.
 *
 * `SitColumnView` uses the factories of its columns to generate a cell widget for
 * each column, for each visible item and displays them together as the row for
 * this item.
 *
 * The [property@Sit.ColumnView:show-row-separators] and
 * [property@Sit.ColumnView:show-column-separators] properties offer a simple way
 * to display separators between the rows or columns.
 *
 * `SitColumnView` allows the user to select items according to the selection
 * characteristics of the model. For models that allow multiple selected items,
 * it is possible to turn on *rubberband selection*, using
 * [property@Sit.ColumnView:enable-rubberband].
 *
 * The column view supports sorting that can be customized by the user by
 * clicking on column headers. To set this up, the `SitSorter` returned by
 * [method@Sit.ColumnView.get_sorter] must be attached to a sort model for the
 * data that the view is showing, and the columns must have sorters attached to
 * them by calling [method@Sit.ColumnViewColumn.set_sorter]. The initial sort
 * order can be set with [method@Sit.ColumnView.sort_by_column].
 *
 * The column view also supports interactive resizing and reordering of
 * columns, via Drag-and-Drop of the column headers. This can be enabled or
 * disabled with the [property@Sit.ColumnView:reorderable] and
 * [property@Sit.ColumnViewColumn:resizable] properties.
 *
 * To learn more about the list widget framework, see the
 * [overview](section-list-widget.html).
 *
 * # CSS nodes
 *
 * ```
 * columnview[.column-separators][.rich-list][.navigation-sidebar][.data-table]
 * ├── header
 * │   ├── <column header>
 * ┊   ┊
 * │   ╰── <column header>
 * │
 * ├── listview
 * │
 * ┊
 * ╰── [rubberband]
 * ```
 *
 * `SitColumnView` uses a single CSS node named columnview. It may carry the
 * .column-separators style class, when [property@Sit.ColumnView:show-column-separators]
 * property is set. Header widgets appear below a node with name header.
 * The rows are contained in a `SitListView` widget, so there is a listview
 * node with the same structure as for a standalone `SitListView` widget.
 * If [property@Sit.ColumnView:show-row-separators] is set, it will be passed
 * on to the list view, causing its CSS node to carry the .separators style class.
 * For rubberband selection, a node with name rubberband is used.
 *
 * The main columnview node may also carry style classes to select
 * the style of [list presentation](section-list-widget.html#list-styles):
 * .rich-list, .navigation-sidebar or .data-table.
 *
 * # Accessibility
 *
 * `SitColumnView` uses the [enum@Sit.AccessibleRole.tree_grid] role, header title
 * widgets are using the [enum@Sit.AccessibleRole.column_header] role. The row widgets
 * are using the [enum@Sit.AccessibleRole.row] role, and individual cells are using
 * the [enum@Sit.AccessibleRole.grid_cell] role
 */

/* We create a subclass of SitListView for the sole purpose of overriding
 * some parameters for item creation.
 */

struct _SitColumnView
{
  SitWidget parent_instance;

  GListStore *columns;

  SitColumnViewColumn *focus_column;

  SitWidget *header;

  SitListView *listview;

  SitSorter *sorter;

  SitAdjustment *hadjustment;

  guint reorderable : 1;
  guint show_column_separators : 1;
  guint in_column_resize : 1;
  guint in_column_reorder : 1;

  int drag_pos;
  int drag_x;
  int drag_offset;
  int drag_column_x;

  guint autoscroll_id;
  double autoscroll_x;
  double autoscroll_delta;

  SitGesture *drag_gesture;
};

struct _SitColumnViewClass
{
  SitWidgetClass parent_class;
};


#define SIT_TYPE_COLUMN_LIST_VIEW (sit_column_list_view_get_type ())
G_DECLARE_FINAL_TYPE (SitColumnListView, sit_column_list_view, SIT, COLUMN_LIST_VIEW, SitListView)

struct _SitColumnListView
{
  SitListView parent_instance;
};

struct _SitColumnListViewClass
{
  SitListViewClass parent_class;
};

G_DEFINE_TYPE (SitColumnListView, sit_column_list_view, SIT_TYPE_LIST_VIEW)

static void
sit_column_list_view_init (SitColumnListView *view)
{
}

static SitListItemBase *
sit_column_list_view_create_list_widget (SitListBase *base)
{
  SitColumnView *self = SIT_COLUMN_VIEW (sit_widget_get_parent (SIT_WIDGET (base)));
  SitWidget *result;
  guint i;

  result = sit_column_view_row_widget_new (sit_list_view_get_factory (self->listview), FALSE);

  sit_list_factory_widget_set_single_click_activate (SIT_LIST_FACTORY_WIDGET (result), SIT_LIST_VIEW (base)->single_click_activate);

  for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (self->columns)); i++)
    {
      SitColumnViewColumn *column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

      if (sit_column_view_column_get_visible (column))
        {
          SitWidget *cell;

          cell = sit_column_view_cell_widget_new (column, sit_column_view_is_inert (self));
          sit_column_view_row_widget_add_child (SIT_COLUMN_VIEW_ROW_WIDGET (result), cell);
        }

      g_object_unref (column);
    }

  return SIT_LIST_ITEM_BASE (result);
}

static void
sit_column_list_view_class_init (SitColumnListViewClass *klass)
{
  SitListBaseClass *list_base_class = SIT_LIST_BASE_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  list_base_class->create_list_widget = sit_column_list_view_create_list_widget;

  sit_widget_class_set_css_name (widget_class, I_("listview"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_LIST);
}


enum
{
  PROP_0,
  PROP_COLUMNS,
  PROP_ENABLE_RUBBERBAND,
  PROP_HADJUSTMENT,
  PROP_HEADER_FACTORY,
  PROP_HSCROLL_POLICY,
  PROP_MODEL,
  PROP_REORDERABLE,
  PROP_ROW_FACTORY,
  PROP_SHOW_ROW_SEPARATORS,
  PROP_SHOW_COLUMN_SEPARATORS,
  PROP_SINGLE_CLICK_ACTIVATE,
  PROP_SORTER,
  PROP_TAB_BEHAVIOR,
  PROP_VADJUSTMENT,
  PROP_VSCROLL_POLICY,

  N_PROPS
};

enum {
  ACTIVATE,
  LAST_SIGNAL
};

static SitBuildableIface *parent_buildable_iface;

static void
sit_column_view_buildable_add_child (SitBuildable  *buildable,
                                     SitBuilder    *builder,
                                     GObject       *child,
                                     const char    *type)
{
  if (SIT_IS_COLUMN_VIEW_COLUMN (child))
    {
      if (type != NULL)
        {
          SIT_BUILDER_WARN_INVALID_CHILD_TYPE (buildable, type);
        }
      else
        {
          sit_column_view_append_column (SIT_COLUMN_VIEW (buildable),
                                         SIT_COLUMN_VIEW_COLUMN (child));
        }
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_column_view_buildable_interface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_column_view_buildable_add_child;
}

static gboolean
sit_column_view_scrollable_get_border (SitScrollable *scrollable,
                                       SitBorder     *border)
{
  SitColumnView *self = SIT_COLUMN_VIEW (scrollable);
  int min, nat;

  sit_widget_measure (self->header, SIT_ORIENTATION_VERTICAL, -1, &min, &nat, NULL, NULL);
  if (sit_scrollable_get_vscroll_policy (SIT_SCROLLABLE (self->listview)) == SIT_SCROLL_MINIMUM)
    border->top = min;
  else
    border->top = nat;

  return TRUE;
}

static void
sit_column_view_scrollable_interface_init (SitScrollableInterface *iface)
{
  iface->get_border = sit_column_view_scrollable_get_border;
}

G_DEFINE_TYPE_WITH_CODE (SitColumnView, sit_column_view, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE, sit_column_view_buildable_interface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SCROLLABLE, sit_column_view_scrollable_interface_init))

static GParamSpec *properties[N_PROPS] = { NULL, };
static guint signals[LAST_SIGNAL] = { 0 };

gboolean
sit_column_view_is_inert (SitColumnView *self)
{
  SitWidget *widget = SIT_WIDGET (self);

  return !sit_widget_get_visible (widget) ||
         sit_widget_get_root (widget) == NULL;
}

static void
sit_column_view_update_cell_factories (SitColumnView *self,
                                       gboolean       inert)
{
  guint i, n;

  n = g_list_model_get_n_items (G_LIST_MODEL (self->columns));

  for (i = 0; i < n; i++)
    {
      SitColumnViewColumn *column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

      sit_column_view_column_update_factory (column, inert);
      g_object_unref (column);
    }
}

static void
sit_column_view_measure (SitWidget      *widget,
                         SitOrientation  orientation,
                         int             for_size,
                         int            *minimum,
                         int            *natural,
                         int            *minimum_baseline,
                         int            *natural_baseline)
{
  SitColumnView *self = SIT_COLUMN_VIEW (widget);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      sit_column_view_measure_across (self, minimum, natural);
    }
  else
    {
      int header_min, header_nat, list_min, list_nat;

      sit_widget_measure (SIT_WIDGET (self->header),
                          orientation, for_size,
                          &header_min, &header_nat,
                          NULL, NULL);
      sit_widget_measure (SIT_WIDGET (self->listview),
                          orientation, for_size,
                          &list_min, &list_nat,
                          NULL, NULL);
      *minimum = header_min + list_min;
      *natural = header_nat + list_nat;
    }
}

void
sit_column_view_distribute_width (SitColumnView    *self,
                                  int               width,
                                  SitRequestedSize *sizes)
{
  SitScrollablePolicy scroll_policy;
  int col_min, col_nat, extra, col_size;
  int n, n_expand, expand_size, n_extra;
  guint i;

  n = g_list_model_get_n_items (G_LIST_MODEL (self->columns));
  n_expand = 0;

  for (i = 0; i < n; i++)
    {
      SitColumnViewColumn *column;

      column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);
      if (sit_column_view_column_get_visible (column))
        {
          sit_column_view_column_measure (column, &sizes[i].minimum_size, &sizes[i].natural_size);
          if (sit_column_view_column_get_expand (column))
            n_expand++;
        }
      else
        sizes[i].minimum_size = sizes[i].natural_size = 0;
      g_object_unref (column);
    }

  sit_column_view_measure_across (self, &col_min, &col_nat);

  scroll_policy = sit_scrollable_get_hscroll_policy (SIT_SCROLLABLE (self->listview));
  if (scroll_policy == SIT_SCROLL_MINIMUM)
    extra = MAX (width - col_min, 0);
  else
    extra = MAX (width - col_min, col_nat - col_min);

  extra = sit_distribute_natural_allocation (extra, n, sizes);
  if (n_expand > 0)
    {
      expand_size = extra / n_expand;
      n_extra = extra % n_expand;
    }
  else
    expand_size = n_extra = 0;

  for (i = 0; i < n; i++)
    {
      SitColumnViewColumn *column;

      column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);
      if (sit_column_view_column_get_visible (column))
        {
          col_size = sizes[i].minimum_size;
          if (sit_column_view_column_get_expand (column))
            {
              col_size += expand_size;
              if (n_extra > 0)
                {
                  col_size++;
                  n_extra--;
                }
            }
          sizes[i].minimum_size = col_size;
        }

      g_object_unref (column);
    }
}

static int
sit_column_view_allocate_columns (SitColumnView *self,
                                  int            width)
{
  gboolean rtl;
  guint i, n;
  int total_width, x;
  SitRequestedSize *sizes;

  rtl = sit_widget_get_direction (SIT_WIDGET (self)) == SIT_TEXT_DIR_RTL;

  n = g_list_model_get_n_items (G_LIST_MODEL (self->columns));

  sizes = g_newa (SitRequestedSize, n);

  sit_column_view_distribute_width (self, width, sizes);

  total_width = 0;
  for (i = 0; i < n; i++)
    total_width += sizes[i].minimum_size;

  x = rtl ? total_width : 0;
  for (i = 0; i < n; i++)
    {
      SitColumnViewColumn *column;
      int col_size;

      column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);
      if (sit_column_view_column_get_visible (column))
        {
          col_size = sizes[i].minimum_size;

          if (rtl)
            x -= col_size;

          sit_column_view_column_allocate (column, x, col_size);
          if (self->in_column_reorder && i == self->drag_pos)
            sit_column_view_column_set_header_position (column, self->drag_x);

          if (!rtl)
            x += col_size;
        }

      g_object_unref (column);
    }

  return total_width;
}

static void
sit_column_view_allocate (SitWidget *widget,
                          int        width,
                          int        height,
                          int        baseline)
{
  SitColumnView *self = SIT_COLUMN_VIEW (widget);
  int full_width, header_height, min, nat, x, dx;

  x = sit_adjustment_get_value (self->hadjustment);
  full_width = sit_column_view_allocate_columns (self, width);

  sit_widget_measure (self->header, SIT_ORIENTATION_VERTICAL, full_width, &min, &nat, NULL, NULL);
  if (sit_scrollable_get_vscroll_policy (SIT_SCROLLABLE (self->listview)) == SIT_SCROLL_MINIMUM)
    header_height = min;
  else
    header_height = nat;

  dx = (_sit_widget_get_direction (widget) != SIT_TEXT_DIR_RTL) ? -x : width - full_width + x;

  sit_widget_allocate (self->header, full_width, header_height, -1,
                       gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT (dx, 0)));

  sit_widget_allocate (SIT_WIDGET (self->listview),
                       full_width, height - header_height, -1,
                       gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT (dx, header_height)));

  sit_adjustment_configure (self->hadjustment, x, 0, MAX (full_width, width),
                            width * 0.1, width * 0.9, width);
}

static void
sit_column_view_root (SitWidget *widget)
{
  SitColumnView *self = SIT_COLUMN_VIEW (widget);

  SIT_WIDGET_CLASS (sit_column_view_parent_class)->root (widget);

  if (!sit_column_view_is_inert (self))
    sit_column_view_update_cell_factories (self, FALSE);
}

static void
sit_column_view_unroot (SitWidget *widget)
{
  SitColumnView *self = SIT_COLUMN_VIEW (widget);

  if (!sit_column_view_is_inert (self))
    sit_column_view_update_cell_factories (self, TRUE);

  SIT_WIDGET_CLASS (sit_column_view_parent_class)->unroot (widget);
}

static void
sit_column_view_show (SitWidget *widget)
{
  SitColumnView *self = SIT_COLUMN_VIEW (widget);

  SIT_WIDGET_CLASS (sit_column_view_parent_class)->show (widget);

  if (!sit_column_view_is_inert (self))
    sit_column_view_update_cell_factories (self, FALSE);
}

static void
sit_column_view_hide (SitWidget *widget)
{
  SitColumnView *self = SIT_COLUMN_VIEW (widget);

  if (!sit_column_view_is_inert (self))
    sit_column_view_update_cell_factories (self, TRUE);

  SIT_WIDGET_CLASS (sit_column_view_parent_class)->hide (widget);
}

static void
sit_column_view_activate_cb (SitListView   *listview,
                             guint          pos,
                             SitColumnView *self)
{
  g_signal_emit (self, signals[ACTIVATE], 0, pos);
}

static void
adjustment_value_changed_cb (SitAdjustment *adjustment,
                             SitColumnView *self)
{
  sit_widget_queue_allocate (SIT_WIDGET (self));
}

static void
clear_adjustment (SitColumnView *self)
{
  if (self->hadjustment == NULL)
    return;

  g_signal_handlers_disconnect_by_func (self->hadjustment, adjustment_value_changed_cb, self);
  g_clear_object (&self->hadjustment);
}

static void
sit_column_view_dispose (GObject *object)
{
  SitColumnView *self = SIT_COLUMN_VIEW (object);

  sit_column_view_sorter_clear (SIT_COLUMN_VIEW_SORTER (self->sorter));

  while (g_list_model_get_n_items (G_LIST_MODEL (self->columns)) > 0)
    {
      SitColumnViewColumn *column = g_list_model_get_item (G_LIST_MODEL (self->columns), 0);
      sit_column_view_remove_column (self, column);
      g_object_unref (column);
    }

  g_assert (self->focus_column == NULL);

  g_clear_pointer (&self->header, sit_widget_unparent);

  g_clear_pointer ((SitWidget **) &self->listview, sit_widget_unparent);

  g_clear_object (&self->sorter);
  clear_adjustment (self);

  G_OBJECT_CLASS (sit_column_view_parent_class)->dispose (object);
}

static void
sit_column_view_finalize (GObject *object)
{
  SitColumnView *self = SIT_COLUMN_VIEW (object);

  g_object_unref (self->columns);

  G_OBJECT_CLASS (sit_column_view_parent_class)->finalize (object);
}

static void
sit_column_view_get_property (GObject    *object,
                              guint       property_id,
                              GValue     *value,
                              GParamSpec *pspec)
{
  SitColumnView *self = SIT_COLUMN_VIEW (object);

  switch (property_id)
    {
    case PROP_COLUMNS:
      g_value_set_object (value, self->columns);
      break;

    case PROP_ENABLE_RUBBERBAND:
      g_value_set_boolean (value, sit_column_view_get_enable_rubberband (self));
      break;

    case PROP_HADJUSTMENT:
      g_value_set_object (value, self->hadjustment);
      break;

    case PROP_HEADER_FACTORY:
      g_value_set_object (value, sit_column_view_get_header_factory (self));
      break;

    case PROP_HSCROLL_POLICY:
      g_value_set_enum (value, sit_scrollable_get_hscroll_policy (SIT_SCROLLABLE (self->listview)));
      break;

    case PROP_MODEL:
      g_value_set_object (value, sit_list_view_get_model (self->listview));
      break;

    case PROP_REORDERABLE:
      g_value_set_boolean (value, sit_column_view_get_reorderable (self));
      break;

    case PROP_ROW_FACTORY:
      g_value_set_object (value, sit_column_view_get_row_factory (self));
      break;

    case PROP_SHOW_ROW_SEPARATORS:
      g_value_set_boolean (value, sit_list_view_get_show_separators (self->listview));
      break;

    case PROP_SHOW_COLUMN_SEPARATORS:
      g_value_set_boolean (value, self->show_column_separators);
      break;

    case PROP_VADJUSTMENT:
      g_value_set_object (value, sit_scrollable_get_vadjustment (SIT_SCROLLABLE (self->listview)));
      break;

    case PROP_VSCROLL_POLICY:
      g_value_set_enum (value, sit_scrollable_get_vscroll_policy (SIT_SCROLLABLE (self->listview)));
      break;

    case PROP_SORTER:
      g_value_set_object (value, self->sorter);
      break;

    case PROP_SINGLE_CLICK_ACTIVATE:
      g_value_set_boolean (value, sit_column_view_get_single_click_activate (self));
      break;

    case PROP_TAB_BEHAVIOR:
      g_value_set_enum (value, sit_list_view_get_tab_behavior (self->listview));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_column_view_set_property (GObject      *object,
                              guint         property_id,
                              const GValue *value,
                              GParamSpec   *pspec)
{
  SitColumnView *self = SIT_COLUMN_VIEW (object);
  SitAdjustment *adjustment;

  switch (property_id)
    {
    case PROP_ENABLE_RUBBERBAND:
      sit_column_view_set_enable_rubberband (self, g_value_get_boolean (value));
      break;

    case PROP_HADJUSTMENT:
      adjustment = g_value_get_object (value);
      if (adjustment == NULL)
        adjustment = sit_adjustment_new (0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
      g_object_ref_sink (adjustment);

      if (self->hadjustment != adjustment)
        {
          clear_adjustment (self);

          self->hadjustment = adjustment;

          g_signal_connect (adjustment, "value-changed", G_CALLBACK (adjustment_value_changed_cb), self);

          g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HADJUSTMENT]);
        }
      break;

    case PROP_HEADER_FACTORY:
      sit_column_view_set_header_factory (self, g_value_get_object (value));
      break;

    case PROP_HSCROLL_POLICY:
      if (sit_scrollable_get_hscroll_policy (SIT_SCROLLABLE (self->listview)) != g_value_get_enum (value))
        {
          sit_scrollable_set_hscroll_policy (SIT_SCROLLABLE (self->listview), g_value_get_enum (value));
          g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HSCROLL_POLICY]);
        }
      break;

    case PROP_MODEL:
      sit_column_view_set_model (self, g_value_get_object (value));
      break;

    case PROP_REORDERABLE:
      sit_column_view_set_reorderable (self, g_value_get_boolean (value));
      break;

    case PROP_ROW_FACTORY:
      sit_column_view_set_row_factory (self, g_value_get_object (value));
      break;

    case PROP_SHOW_ROW_SEPARATORS:
      sit_column_view_set_show_row_separators (self, g_value_get_boolean (value));
      break;

    case PROP_SHOW_COLUMN_SEPARATORS:
      sit_column_view_set_show_column_separators (self, g_value_get_boolean (value));
      break;

    case PROP_VADJUSTMENT:
      if (sit_scrollable_get_vadjustment (SIT_SCROLLABLE (self->listview)) != g_value_get_object (value))
        {
          sit_scrollable_set_vadjustment (SIT_SCROLLABLE (self->listview), g_value_get_object (value));
          g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VADJUSTMENT]);
        }
      break;

    case PROP_VSCROLL_POLICY:
      if (sit_scrollable_get_vscroll_policy (SIT_SCROLLABLE (self->listview)) != g_value_get_enum (value))
        {
          sit_scrollable_set_vscroll_policy (SIT_SCROLLABLE (self->listview), g_value_get_enum (value));
          g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VSCROLL_POLICY]);
        }
      break;

    case PROP_SINGLE_CLICK_ACTIVATE:
      sit_column_view_set_single_click_activate (self, g_value_get_boolean (value));
      break;

    case PROP_TAB_BEHAVIOR:
      sit_column_view_set_tab_behavior (self, g_value_get_enum (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_column_view_class_init (SitColumnViewClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);
  gpointer iface;

  widget_class->focus = sit_widget_focus_child;
  widget_class->grab_focus = sit_widget_grab_focus_child;
  widget_class->measure = sit_column_view_measure;
  widget_class->size_allocate = sit_column_view_allocate;
  widget_class->root = sit_column_view_root;
  widget_class->unroot = sit_column_view_unroot;
  widget_class->show = sit_column_view_show;
  widget_class->hide = sit_column_view_hide;

  gobject_class->dispose = sit_column_view_dispose;
  gobject_class->finalize = sit_column_view_finalize;
  gobject_class->get_property = sit_column_view_get_property;
  gobject_class->set_property = sit_column_view_set_property;

  /* SitScrollable implementation */
  iface = g_type_default_interface_peek (SIT_TYPE_SCROLLABLE);
  properties[PROP_HADJUSTMENT] =
      g_param_spec_override ("hadjustment",
                             g_object_interface_find_property (iface, "hadjustment"));
  properties[PROP_HSCROLL_POLICY] =
      g_param_spec_override ("hscroll-policy",
                             g_object_interface_find_property (iface, "hscroll-policy"));
  properties[PROP_VADJUSTMENT] =
      g_param_spec_override ("vadjustment",
                             g_object_interface_find_property (iface, "vadjustment"));
  properties[PROP_VSCROLL_POLICY] =
      g_param_spec_override ("vscroll-policy",
                             g_object_interface_find_property (iface, "vscroll-policy"));

  /**
   * SitColumnView:columns:
   *
   * The list of columns.
   */
  properties[PROP_COLUMNS] =
    g_param_spec_object ("columns", NULL, NULL,
                         G_TYPE_LIST_MODEL,
                         G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitColumnView:enable-rubberband:
   *
   * Allow rubberband selection.
   */
  properties[PROP_ENABLE_RUBBERBAND] =
    g_param_spec_boolean ("enable-rubberband", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitColumnView:model:
   *
   * Model for the items displayed.
   */
  properties[PROP_MODEL] =
    g_param_spec_object ("model", NULL, NULL,
                         SIT_TYPE_SELECTION_MODEL,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitColumnView:reorderable:
   *
   * Whether columns are reorderable.
   */
  properties[PROP_REORDERABLE] =
    g_param_spec_boolean ("reorderable", NULL, NULL,
                          TRUE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitColumnView:row-factory:
   *
   * The factory used for configuring rows.
   *
   * The factory must be for configuring [class@Sit.ColumnViewRow] objects.
   *
   * Since: 4.12
   */
  properties[PROP_ROW_FACTORY] =
    g_param_spec_object ("row-factory", NULL, NULL,
                         SIT_TYPE_LIST_ITEM_FACTORY,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitColumnView:show-row-separators:
   *
   * Show separators between rows.
   */
  properties[PROP_SHOW_ROW_SEPARATORS] =
    g_param_spec_boolean ("show-row-separators", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitColumnView:show-column-separators:
   *
   * Show separators between columns.
   */
  properties[PROP_SHOW_COLUMN_SEPARATORS] =
    g_param_spec_boolean ("show-column-separators", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitColumnView:sorter:
   *
   * Sorter with the sorting choices of the user.
   */
  properties[PROP_SORTER] =
    g_param_spec_object ("sorter", NULL, NULL,
                         SIT_TYPE_SORTER,
                         G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitColumnView:single-click-activate:
   *
   * Activate rows on single click and select them on hover.
   */
  properties[PROP_SINGLE_CLICK_ACTIVATE] =
    g_param_spec_boolean ("single-click-activate", NULL, NULL,
                          FALSE,
                          G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitColumnView:tab-behavior:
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

  /**
   * SitColumnView:header-factory:
   *
   * Factory for creating header widgets.
   *
   * The factory must be for configuring [class@Sit.ListHeader] objects.
   *
   * Since: 4.12
   */
  properties[PROP_HEADER_FACTORY] =
    g_param_spec_object ("header-factory", NULL, NULL,
                         SIT_TYPE_LIST_ITEM_FACTORY,
                         G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);

  /**
   * SitColumnView::activate:
   * @self: The columnview
   * @position: position of item to activate
   *
   * Emitted when a row has been activated by the user, usually via activating
   * the SitListBase|list.activate-item action.
   *
   * This allows for a convenient way to handle activation in a columnview.
   * See [method@Sit.ListItem.set_activatable] for details on how to use this
   * signal.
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

  sit_widget_class_set_css_name (widget_class, I_("columnview"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_TREE_GRID);
}

static void update_column_resize  (SitColumnView *self,
                                   double         x);
static void update_column_reorder (SitColumnView *self,
                                   double         x);

static gboolean
autoscroll_cb (SitWidget     *widget,
               GdkFrameClock *frame_clock,
               gpointer       data)
{
  SitColumnView *self = data;

  sit_adjustment_set_value (self->hadjustment,
                            sit_adjustment_get_value (self->hadjustment) + self->autoscroll_delta);

  self->autoscroll_x += self->autoscroll_delta;

  if (self->in_column_resize)
    update_column_resize (self, self->autoscroll_x);
  else if (self->in_column_reorder)
    update_column_reorder (self, self->autoscroll_x);

  return G_SOURCE_CONTINUE;
}

static void
add_autoscroll (SitColumnView *self,
                double         x,
                double         delta)
{
  self->autoscroll_x = x;
  self->autoscroll_delta = delta;

  if (self->autoscroll_id == 0)
    self->autoscroll_id = sit_widget_add_tick_callback (SIT_WIDGET (self), autoscroll_cb, self, NULL);
}

static void
remove_autoscroll (SitColumnView *self)
{
  if (self->autoscroll_id != 0)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (self), self->autoscroll_id);
      self->autoscroll_id = 0;
    }
}

#define SCROLL_EDGE_SIZE 30

static void
update_autoscroll (SitColumnView *self,
                   double         x)
{
  double width;
  double delta;
  graphene_point_t v;

  /* x is in header coordinates */
  if (!sit_widget_compute_point (self->header, SIT_WIDGET (self),
                                 &GRAPHENE_POINT_INIT (x, 0),
                                 &v))
    graphene_point_init (&v, 0, 0);
  width = sit_widget_get_width (SIT_WIDGET (self));

  if (v.x < SCROLL_EDGE_SIZE)
    delta = - (SCROLL_EDGE_SIZE - v.x)/3.0;
  else if (width - v.x < SCROLL_EDGE_SIZE)
    delta = (SCROLL_EDGE_SIZE - (width - v.x))/3.0;
  else
    delta = 0;

  if (sit_widget_get_direction (SIT_WIDGET (self)) == SIT_TEXT_DIR_RTL)
    delta = - delta;

  if (delta != 0)
    add_autoscroll (self, x, delta);
  else
    remove_autoscroll (self);
}


#define DRAG_WIDTH 8

static gboolean
sit_column_view_in_resize_rect (SitColumnView       *self,
                                SitColumnViewColumn *column,
                                double               x,
                                double               y)
{
  SitWidget *header;
  graphene_rect_t rect;
  int width;

  header = sit_column_view_column_get_header (column);

  if (!sit_widget_compute_bounds (header, self->header, &rect))
    return FALSE;

  sit_column_view_column_get_allocation (column, NULL, &width);
  rect.size.width = width;

  if (_sit_widget_get_direction (SIT_WIDGET (self)) != SIT_TEXT_DIR_RTL)
    rect.origin.x += rect.size.width;
  rect.origin.x -= DRAG_WIDTH / 2;
  rect.size.width = DRAG_WIDTH;

  return graphene_rect_contains_point (&rect, &(graphene_point_t) { x, y});
}

static gboolean
sit_column_view_in_header (SitColumnView       *self,
                           SitColumnViewColumn *column,
                           double               x,
                           double               y)
{
  SitWidget *header;
  graphene_rect_t rect;

  header = sit_column_view_column_get_header (column);

  if (!sit_widget_compute_bounds (header, self->header, &rect))
    return FALSE;

  return graphene_rect_contains_point (&rect, &(graphene_point_t) { x, y});
}

static void
set_resize_cursor (SitColumnView *self,
                   gboolean       set)
{
  int i, n;

  n = g_list_model_get_n_items (G_LIST_MODEL (self->columns));
  for (i = 0; i < n; i++)
    {
      SitColumnViewColumn *column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);
      SitWidget *header = sit_column_view_column_get_header (column);
      if (set)
        sit_widget_set_cursor_from_name (header, "col-resize");
      else
        sit_widget_set_cursor (header, NULL);
      g_object_unref (column);
    }
}

static void
header_drag_begin (SitGestureDrag *gesture,
                   double          start_x,
                   double          start_y,
                   SitColumnView  *self)
{
  int i, n;

  self->drag_pos = -1;

  n = g_list_model_get_n_items (G_LIST_MODEL (self->columns));
  for (i = n - 1; !self->in_column_resize && i >= 0; i--)
    {
      SitColumnViewColumn *column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

      if (!sit_column_view_column_get_visible (column))
        {
          g_object_unref (column);
          continue;
        }

      if (i + 1 < n &&
          sit_column_view_column_get_resizable (column) &&
          sit_column_view_in_resize_rect (self, column, start_x, start_y))
        {
          int size;

          sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
          if (!sit_widget_has_focus (SIT_WIDGET (self)))
            sit_widget_grab_focus (SIT_WIDGET (self));

          sit_column_view_column_get_allocation (column, NULL, &size);
          sit_column_view_column_set_fixed_width (column, size);

          self->drag_pos = i;
          if (_sit_widget_get_direction (SIT_WIDGET (self)) != SIT_TEXT_DIR_RTL)
            self->drag_x = start_x - size;
          else
            {
              int width = sit_widget_get_width (SIT_WIDGET (self->header));

              self->drag_x = width - (start_x + size);
            }
          self->in_column_resize = TRUE;

          set_resize_cursor (self, TRUE);

          g_object_unref (column);

          break;
        }

      g_object_unref (column);
    }

  for (i = 0; !self->in_column_resize && i < n; i++)
    {
      SitColumnViewColumn *column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

      if (!sit_column_view_column_get_visible (column))
        {
          g_object_unref (column);
          continue;
        }

      if (sit_column_view_get_reorderable (self) &&
          sit_column_view_in_header (self, column, start_x, start_y))
        {
          int pos;

          sit_column_view_column_get_allocation (column, &pos, NULL);

          self->drag_pos = i;
          self->drag_offset = start_x - pos;

          g_object_unref (column);
          break;
        }

      g_object_unref (column);
    }
}

static void
header_drag_end (SitGestureDrag *gesture,
                 double          offset_x,
                 double          offset_y,
                 SitColumnView  *self)
{
  double start_x, x;

  sit_gesture_drag_get_start_point (gesture, &start_x, NULL);
  x = start_x + offset_x;

  remove_autoscroll (self);

  if (self->in_column_resize)
    {
      set_resize_cursor (self, FALSE);
      self->in_column_resize = FALSE;
    }
  else if (self->in_column_reorder)
    {
      GdkEventSequence *sequence;
      SitColumnViewColumn *column;
      SitWidget *header;
      int i;

      self->in_column_reorder = FALSE;

      if (self->drag_pos == -1)
        return;

      column = g_list_model_get_item (G_LIST_MODEL (self->columns), self->drag_pos);
      header = sit_column_view_column_get_header (column);
      sit_widget_remove_css_class (header, "dnd");

      sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
      if (!sit_gesture_handles_sequence (SIT_GESTURE (gesture), sequence))
        {
          g_object_unref (column);
          return;
        }

      for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (self->columns)); i++)
        {
          SitColumnViewColumn *col = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

          if (sit_column_view_column_get_visible (col))
            {
              int pos, size;

              sit_column_view_column_get_allocation (col, &pos, &size);
              if (pos <= x && x <= pos + size)
                {
                  sit_column_view_insert_column (self, i, column);
                  g_object_unref (col);
                  break;
                }
            }

          g_object_unref (col);
        }

      g_object_unref (column);
    }
}

static void
update_column_resize (SitColumnView *self,
                      double         x)
{
  SitColumnViewColumn *column;

  if (_sit_widget_get_direction (SIT_WIDGET (self)) == SIT_TEXT_DIR_RTL)
    {
      int width = sit_widget_get_width (SIT_WIDGET (self->header));

      x = width - x;
    }

  column = g_list_model_get_item (G_LIST_MODEL (self->columns), self->drag_pos);
  sit_column_view_column_set_fixed_width (column, MAX (x - self->drag_x, 0));
  g_object_unref (column);
}

static void
update_column_reorder (SitColumnView *self,
                       double         x)
{
  SitColumnViewColumn *column;
  int width;
  int size;

  column = g_list_model_get_item (G_LIST_MODEL (self->columns), self->drag_pos);
  width = sit_widget_get_width (SIT_WIDGET (self->header));
  sit_column_view_column_get_allocation (column, NULL, &size);

  self->drag_x = CLAMP (x - self->drag_offset, 0, width - size);

  sit_widget_queue_allocate (SIT_WIDGET (self));
  sit_column_view_column_queue_resize (column);
  g_object_unref (column);
}

static void
header_drag_update (SitGestureDrag *gesture,
                    double          offset_x,
                    double          offset_y,
                    SitColumnView  *self)
{
  GdkEventSequence *sequence;
  double start_x, x;

  sequence = sit_gesture_single_get_current_sequence (SIT_GESTURE_SINGLE (gesture));
  if (!sit_gesture_handles_sequence (SIT_GESTURE (gesture), sequence))
    return;

  if (self->drag_pos == -1)
    return;

  if (!self->in_column_resize && !self->in_column_reorder)
    {
      if (sit_drag_check_threshold_double (SIT_WIDGET (self), 0, 0, offset_x, 0))
        {
          SitColumnViewColumn *column;
          SitWidget *header;

          column = g_list_model_get_item (G_LIST_MODEL (self->columns), self->drag_pos);
          header = sit_column_view_column_get_header (column);

          sit_widget_insert_after (header, self->header, sit_widget_get_last_child (self->header));
          sit_widget_add_css_class (header, "dnd");

          sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
          if (!sit_widget_has_focus (SIT_WIDGET (self)))
            sit_widget_grab_focus (SIT_WIDGET (self));

          self->in_column_reorder = TRUE;

          g_object_unref (column);
        }
    }

  sit_gesture_drag_get_start_point (gesture, &start_x, NULL);
  x = start_x + offset_x;

  if (self->in_column_resize)
    update_column_resize (self, x);
  else if (self->in_column_reorder)
    update_column_reorder (self, x);

  if (self->in_column_resize || self->in_column_reorder)
    update_autoscroll (self, x);
}

static void
header_motion (SitEventControllerMotion *controller,
               double                    x,
               double                    y,
               SitColumnView            *self)
{
  gboolean cursor_set = FALSE;
  int i, n;

  if (self->in_column_resize)
    return;

  n = g_list_model_get_n_items (G_LIST_MODEL (self->columns));
  for (i = 0; i < n; i++)
    {
      SitColumnViewColumn *column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

      if (!sit_column_view_column_get_visible (column))
        {
          g_object_unref (column);
          continue;
        }

      if (i + 1 < n &&
          sit_column_view_column_get_resizable (column) &&
          sit_column_view_in_resize_rect (self, column, x, y))
        {
          sit_widget_set_cursor_from_name (self->header, "col-resize");
          cursor_set = TRUE;
        }

      g_object_unref (column);
    }

  if (!cursor_set)
    sit_widget_set_cursor (self->header, NULL);
}

static gboolean
header_key_pressed (SitEventControllerKey *controller,
                    guint                  keyval,
                    guint                  keycode,
                    GdkModifierType        modifiers,
                    SitColumnView         *self)
{
  if (self->in_column_reorder)
    {
      if (keyval == GDK_KEY_Escape)
        sit_gesture_set_state (self->drag_gesture, SIT_EVENT_SEQUENCE_DENIED);
      return TRUE;
    }

  return FALSE;
}

static void
header_pressed (SitGestureClick *gesture,
                int              n_press,
                double           x,
                double           y,
                SitColumnView   *self)
{
  int i, n;

  if (n_press != 2)
    return;

  n = g_list_model_get_n_items (G_LIST_MODEL (self->columns));
  for (i = n - 1; i >= 0; i--)
    {
      SitColumnViewColumn *column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

      g_object_unref (column);

      if (i + 1 < n &&
          sit_column_view_column_get_resizable (column) &&
          sit_column_view_in_resize_rect (self, column, x, y))
        {
          sit_gesture_set_state (self->drag_gesture, SIT_EVENT_SEQUENCE_DENIED);
          sit_column_view_column_set_fixed_width (column, -1);
          break;
        }
    }
}

static void
sit_column_view_drag_motion (SitDropControllerMotion *motion,
                             double                   x,
                             double                   y,
                             gpointer                 unused)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (motion));
  SitColumnView *self = SIT_COLUMN_VIEW (widget);
  graphene_point_t h;

  if (!sit_widget_compute_point (widget, self->header,
                                 &GRAPHENE_POINT_INIT (x, 0), &h))
    graphene_point_init (&h, 0, 0);
  update_autoscroll (SIT_COLUMN_VIEW (widget), h.x);
}

static void
sit_column_view_drag_leave (SitDropControllerMotion *motion,
                            gpointer                 unused)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (motion));

  remove_autoscroll (SIT_COLUMN_VIEW (widget));
}

static void
sit_column_view_init (SitColumnView *self)
{
  SitEventController *controller;

  self->columns = g_list_store_new (SIT_TYPE_COLUMN_VIEW_COLUMN);

  self->header = sit_column_view_row_widget_new (NULL, TRUE);
  sit_widget_set_can_focus (self->header, FALSE);
  sit_widget_set_parent (self->header, SIT_WIDGET (self));

  controller = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
  g_signal_connect (controller, "pressed", G_CALLBACK (header_pressed), self);
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);
  sit_widget_add_controller (self->header, controller);

  controller = SIT_EVENT_CONTROLLER (sit_gesture_drag_new ());
  g_signal_connect (controller, "drag-begin", G_CALLBACK (header_drag_begin), self);
  g_signal_connect (controller, "drag-update", G_CALLBACK (header_drag_update), self);
  g_signal_connect (controller, "drag-end", G_CALLBACK (header_drag_end), self);
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);
  sit_widget_add_controller (self->header, controller);
  self->drag_gesture = SIT_GESTURE (controller);

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "motion", G_CALLBACK (header_motion), self);
  sit_widget_add_controller (self->header, controller);

  controller = sit_event_controller_key_new ();
  g_signal_connect (controller, "key-pressed", G_CALLBACK (header_key_pressed), self);
  sit_widget_add_controller (SIT_WIDGET (self), controller);

  controller = sit_drop_controller_motion_new ();
  g_signal_connect (controller, "motion", G_CALLBACK (sit_column_view_drag_motion), NULL);
  g_signal_connect (controller, "leave", G_CALLBACK (sit_column_view_drag_leave), NULL);
  sit_widget_add_controller (SIT_WIDGET (self), controller);

  self->sorter = SIT_SORTER (sit_column_view_sorter_new ());
  self->listview = SIT_LIST_VIEW (g_object_new (SIT_TYPE_COLUMN_LIST_VIEW, NULL));
  sit_widget_set_hexpand (SIT_WIDGET (self->listview), TRUE);
  sit_widget_set_vexpand (SIT_WIDGET (self->listview), TRUE);
  g_signal_connect (self->listview, "activate", G_CALLBACK (sit_column_view_activate_cb), self);
  sit_widget_set_parent (SIT_WIDGET (self->listview), SIT_WIDGET (self));

  sit_css_node_add_class (sit_widget_get_css_node (SIT_WIDGET (self)),
                          g_quark_from_static_string (I_("view")));

  sit_widget_set_overflow (SIT_WIDGET (self), SIT_OVERFLOW_HIDDEN);

  self->reorderable = TRUE;
}

/**
 * sit_column_view_new:
 * @model: (nullable) (transfer full): the list model to use
 *
 * Creates a new `SitColumnView`.
 *
 * You most likely want to call [method@Sit.ColumnView.append_column]
 * to add columns next.
 *
 * Returns: a new `SitColumnView`
 **/
SitWidget *
sit_column_view_new (SitSelectionModel *model)
{
  SitWidget *result;

  g_return_val_if_fail (model == NULL || SIT_IS_SELECTION_MODEL (model), NULL);

  result = g_object_new (SIT_TYPE_COLUMN_VIEW,
                         "model", model,
                         NULL);

  /* consume the reference */
  g_clear_object (&model);

  return result;
}

/**
 * sit_column_view_get_model:
 * @self: a columnview
 *
 * Gets the model that's currently used to read the items displayed.
 *
 * Returns: (nullable) (transfer none): The model in use
 */
SitSelectionModel *
sit_column_view_get_model (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), NULL);

  return sit_list_view_get_model (self->listview);
}

/**
 * sit_column_view_set_model:
 * @self: a columnview
 * @model: (nullable) (transfer none): the model to use
 *
 * Sets the model to use.
 *
 * This must be a [iface@Sit.SelectionModel].
 */
void
sit_column_view_set_model (SitColumnView     *self,
                           SitSelectionModel *model)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));
  g_return_if_fail (model == NULL || SIT_IS_SELECTION_MODEL (model));

  if (sit_list_view_get_model (self->listview) == model)
    return;

  sit_list_view_set_model (self->listview, model);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MODEL]);
}

/**
 * sit_column_view_get_columns:
 * @self: a columnview
 *
 * Gets the list of columns in this column view.
 *
 * This list is constant over the lifetime of @self and can be used to
 * monitor changes to the columns of @self by connecting to the
 * [signal@Gio.ListModel::items-changed] signal.
 *
 * Returns: (transfer none): The list managing the columns
 */
GListModel *
sit_column_view_get_columns (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), NULL);

  return G_LIST_MODEL (self->columns);
}

/**
 * sit_column_view_set_show_row_separators:
 * @self: a columnview
 * @show_row_separators: whether to show row separators
 *
 * Sets whether the list should show separators between rows.
 */
void
sit_column_view_set_show_row_separators (SitColumnView *self,
                                         gboolean       show_row_separators)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));

  if (sit_list_view_get_show_separators (self->listview) == show_row_separators)
    return;

  sit_list_view_set_show_separators (self->listview, show_row_separators);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_ROW_SEPARATORS]);
}

/**
 * sit_column_view_get_show_row_separators:
 * @self: a columnview
 *
 * Returns whether the list should show separators between rows.
 *
 * Returns: true if the list shows separators
 */
gboolean
sit_column_view_get_show_row_separators (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), FALSE);

  return sit_list_view_get_show_separators (self->listview);
}

/**
 * sit_column_view_set_show_column_separators:
 * @self: a columnview
 * @show_column_separators: whether to show column separators
 *
 * Sets whether the list should show separators between columns.
 */
void
sit_column_view_set_show_column_separators (SitColumnView *self,
                                            gboolean       show_column_separators)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));

  if (self->show_column_separators == show_column_separators)
    return;

  self->show_column_separators = show_column_separators;

  if (show_column_separators)
    sit_widget_add_css_class (SIT_WIDGET (self), "column-separators");
  else
    sit_widget_remove_css_class (SIT_WIDGET (self), "column-separators");

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SHOW_COLUMN_SEPARATORS]);
}

/**
 * sit_column_view_get_show_column_separators:
 * @self: a columnview
 *
 * Returns whether the list should show separators between columns.
 *
 * Returns: true if the list shows column separators
 */
gboolean
sit_column_view_get_show_column_separators (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), FALSE);

  return self->show_column_separators;
}

/**
 * sit_column_view_append_column:
 * @self: a columnview
 * @column: a column that hasn't been added to a `SitColumnView` yet
 *
 * Appends the @column to the end of the columns in @self.
 */
void
sit_column_view_append_column (SitColumnView       *self,
                               SitColumnViewColumn *column)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));
  g_return_if_fail (SIT_IS_COLUMN_VIEW_COLUMN (column));
  g_return_if_fail (sit_column_view_column_get_column_view (column) == NULL);

  sit_column_view_column_set_column_view (column, self);
  g_list_store_append (self->columns, column);
}

/**
 * sit_column_view_remove_column:
 * @self: a columnview
 * @column: a column that's part of @self
 *
 * Removes the @column from the list of columns of @self.
 */
void
sit_column_view_remove_column (SitColumnView       *self,
                               SitColumnViewColumn *column)
{
  guint i;

  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));
  g_return_if_fail (SIT_IS_COLUMN_VIEW_COLUMN (column));
  g_return_if_fail (sit_column_view_column_get_column_view (column) == self);

  for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (self->columns)); i++)
    {
      SitColumnViewColumn *item = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

      g_object_unref (item);
      if (item == column)
        break;
    }

  sit_column_view_sorter_remove_column (SIT_COLUMN_VIEW_SORTER (self->sorter), column);
  sit_column_view_column_set_column_view (column, NULL);
  g_list_store_remove (self->columns, i);

  if (self->focus_column == column)
    {
      SitColumnViewColumn *item;

      if (i < g_list_model_get_n_items (G_LIST_MODEL (self->columns)))
        item = g_list_model_get_item (G_LIST_MODEL (self->columns), i);
      else if (i > 0)
        item = g_list_model_get_item (G_LIST_MODEL (self->columns), i - 1);
      else
        item = NULL;

      sit_column_view_set_focus_column (self, item, TRUE);
    }
}

/**
 * sit_column_view_insert_column:
 * @self: a columnview
 * @position: the position to insert @column at
 * @column: the column to insert
 *
 * Inserts a column at the given position in the columns of @self.
 *
 * If @column is already a column of @self, it will be repositioned.
 */
void
sit_column_view_insert_column (SitColumnView       *self,
                               guint                position,
                               SitColumnViewColumn *column)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));
  g_return_if_fail (SIT_IS_COLUMN_VIEW_COLUMN (column));
  g_return_if_fail (sit_column_view_column_get_column_view (column) == NULL ||
                    sit_column_view_column_get_column_view (column) == self);
  g_return_if_fail (position <= g_list_model_get_n_items (G_LIST_MODEL (self->columns)));
  int old_position = -1;

  g_object_ref (column);

  if (sit_column_view_column_get_column_view (column) == self)
    {
      guint i;

      for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (self->columns)); i++)
        {
          SitColumnViewColumn *item = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

          g_object_unref (item);
          if (item == column)
            {
              old_position = i;
              g_list_store_remove (self->columns, i);
              break;
            }
        }
    }

  g_list_store_insert (self->columns, position, column);

  sit_column_view_column_set_column_view (column, self);

  if (old_position != -1 && position != old_position)
    sit_column_view_column_set_position (column, position);

  sit_column_view_column_queue_resize (column);

  g_object_unref (column);
}

static void
sit_column_view_scroll_to_column (SitColumnView       *self,
                                  SitColumnViewColumn *column,
                                  SitScrollInfo       *scroll_info)
{
  int col_x, col_width, new_value;

  sit_column_view_column_get_header_allocation (column, &col_x, &col_width);

  new_value = sit_scroll_info_compute_for_orientation (scroll_info,
                                                       SIT_ORIENTATION_HORIZONTAL,
                                                       col_x,
                                                       col_width,
                                                       sit_adjustment_get_value (self->hadjustment),
                                                       sit_adjustment_get_page_size (self->hadjustment));

  sit_adjustment_set_value (self->hadjustment, new_value);

  g_clear_pointer (&scroll_info, sit_scroll_info_unref);
}

void
sit_column_view_set_focus_column (SitColumnView       *self,
                                  SitColumnViewColumn *column,
                                  gboolean             scroll)
{
  g_assert (column == NULL || sit_column_view_column_get_column_view (column) == self);

  if (self->focus_column == column)
    return;

  self->focus_column = column;

  if (column && scroll)
    sit_column_view_scroll_to_column (self, column, NULL);
}

SitColumnViewColumn *
sit_column_view_get_focus_column (SitColumnView *self)
{
  return self->focus_column;
}

void
sit_column_view_measure_across (SitColumnView *self,
                                int           *minimum,
                                int           *natural)
{
  guint i;
  int min, nat;

  min = 0;
  nat = 0;

  for (i = 0; i < g_list_model_get_n_items (G_LIST_MODEL (self->columns)); i++)
    {
      SitColumnViewColumn *column;
      int col_min, col_nat;

      column = g_list_model_get_item (G_LIST_MODEL (self->columns), i);

      if (sit_column_view_column_get_visible (column))
        {
          sit_column_view_column_measure (column, &col_min, &col_nat);
          min += col_min;
          nat += col_nat;
        }

      g_object_unref (column);
    }

  *minimum = min;
  *natural = nat;
}

SitColumnViewRowWidget *
sit_column_view_get_header_widget (SitColumnView *self)
{
  return SIT_COLUMN_VIEW_ROW_WIDGET (self->header);
}

SitListView *
sit_column_view_get_list_view (SitColumnView *self)
{
  return SIT_LIST_VIEW (self->listview);
}

/**
 * sit_column_view_get_sorter:
 * @self: a columnview
 *
 * Returns a special sorter that reflects the users sorting
 * choices in the column view.
 *
 * To allow users to customizable sorting by clicking on column
 * headers, this sorter needs to be set on the sort model underneath
 * the model that is displayed by the view.
 *
 * See [method@Sit.ColumnViewColumn.set_sorter] for setting up
 * per-column sorting.
 *
 * Here is an example:
 * ```c
 * sit_column_view_column_set_sorter (column, sorter);
 * sit_column_view_append_column (view, column);
 * sorter = g_object_ref (sit_column_view_get_sorter (view)));
 * model = sit_sort_list_model_new (store, sorter);
 * selection = sit_no_selection_new (model);
 * sit_column_view_set_model (view, selection);
 * ```
 *
 * Returns: (nullable) (transfer none): the `SitSorter` of @self
 */
SitSorter *
sit_column_view_get_sorter (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), NULL);

  return self->sorter;
}

/**
 * sit_column_view_sort_by_column:
 * @self: a columnview
 * @column: (nullable): the column to sort by
 * @direction: the direction to sort in
 *
 * Sets the sorting of the view.
 *
 * This function should be used to set up the initial sorting.
 * At runtime, users can change the sorting of a column view
 * by clicking on the list headers.
 *
 * This call only has an effect if the sorter returned by
 * [method@Sit.ColumnView.get_sorter] is set on a sort model,
 * and [method@Sit.ColumnViewColumn.set_sorter] has been called
 * on @column to associate a sorter with the column.
 *
 * If @column is unset, the view will be unsorted.
 */
void
sit_column_view_sort_by_column (SitColumnView       *self,
                                SitColumnViewColumn *column,
                                SitSortType          direction)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));
  g_return_if_fail (column == NULL || SIT_IS_COLUMN_VIEW_COLUMN (column));
  g_return_if_fail (column == NULL || sit_column_view_column_get_column_view (column) == self);

  if (column == NULL)
    sit_column_view_sorter_clear (SIT_COLUMN_VIEW_SORTER (self->sorter));
  else
    sit_column_view_sorter_set_column (SIT_COLUMN_VIEW_SORTER (self->sorter),
                                       column,
                                       direction == SIT_SORT_DESCENDING);
}

/**
 * sit_column_view_set_single_click_activate:
 * @self: a columnview
 * @single_click_activate: whether to activate items on single click
 *
 * Sets whether rows should be activated on single click and
 * selected on hover.
 */
void
sit_column_view_set_single_click_activate (SitColumnView *self,
                                           gboolean       single_click_activate)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));

  if (single_click_activate == sit_list_view_get_single_click_activate (self->listview))
    return;

  sit_list_view_set_single_click_activate (self->listview, single_click_activate);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_SINGLE_CLICK_ACTIVATE]);
}

/**
 * sit_column_view_get_single_click_activate:
 * @self: a columnview
 *
 * Returns whether rows will be activated on single click and
 * selected on hover.
 *
 * Returns: true if rows are activated on single click
 */
gboolean
sit_column_view_get_single_click_activate (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), FALSE);

  return sit_list_view_get_single_click_activate (self->listview);
}

/**
 * sit_column_view_set_reorderable:
 * @self: a columnview
 * @reorderable: whether columns should be reorderable
 *
 * Sets whether columns should be reorderable by dragging.
 */
void
sit_column_view_set_reorderable (SitColumnView *self,
                                 gboolean       reorderable)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));

  if (self->reorderable == reorderable)
    return;

  self->reorderable = reorderable;

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_REORDERABLE]);
}

/**
 * sit_column_view_get_reorderable:
 * @self: a columnview
 *
 * Returns whether columns are reorderable.
 *
 * Returns: true if columns are reorderable
 */
gboolean
sit_column_view_get_reorderable (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), TRUE);

  return self->reorderable;
}

/**
 * sit_column_view_set_enable_rubberband:
 * @self: a columnview
 * @enable_rubberband: whether to enable rubberband selection
 *
 * Sets whether selections can be changed by dragging with the mouse.
 */
void
sit_column_view_set_enable_rubberband (SitColumnView *self,
                                       gboolean       enable_rubberband)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));

  if (enable_rubberband == sit_list_view_get_enable_rubberband (self->listview))
    return;

  sit_list_view_set_enable_rubberband (self->listview, enable_rubberband);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ENABLE_RUBBERBAND]);
}

/**
 * sit_column_view_get_enable_rubberband:
 * @self: a columnview
 *
 * Returns whether rows can be selected by dragging with the mouse.
 *
 * Returns: true if rubberband selection is enabled
 */
gboolean
sit_column_view_get_enable_rubberband (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), FALSE);

  return sit_list_view_get_enable_rubberband (self->listview);
}

/**
 * sit_column_view_set_row_factory:
 * @self: a columnview
 * @factory: (nullable): The row factory
 *
 * Sets the factory used for configuring rows.
 *
 * The factory must be for configuring [class@Sit.ColumnViewRow] objects.
 *
 * If this factory is not set - which is the default - then the defaults
 * will be used.
 *
 * This factory is not used to set the widgets displayed in the individual
 * cells. For that see [method@SitColumnViewColumn.set_factory] and
 * [class@SitColumnViewCell].
 *
 * Since: 4.12
 */
void
sit_column_view_set_row_factory (SitColumnView      *self,
                                 SitListItemFactory *factory)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));

  if (factory == sit_list_view_get_factory (self->listview))
    return;

  sit_list_view_set_factory (self->listview, factory);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_ROW_FACTORY]);
}

/**
 * sit_column_view_get_row_factory:
 * @self: a columnview
 *
 * Gets the factory set via [method@Sit.ColumnView.set_row_factory].
 *
 * Returns: (nullable) (transfer none): The factory
 *
 * Since: 4.12
 */
SitListItemFactory *
sit_column_view_get_row_factory (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), FALSE);

  return sit_list_view_get_factory (self->listview);
}

/**
 * sit_column_view_set_tab_behavior:
 * @self: a columnview
 * @tab_behavior: The desired tab behavior
 *
 * Sets the <kbd>Tab</kbd> key behavior.
 *
 * This influences how the <kbd>Tab</kbd> and
 * <kbd>Shift</kbd>+<kbd>Tab</kbd> keys move the
 * focus in the columnview.
 *
 * Since: 4.12
 */
void
sit_column_view_set_tab_behavior (SitColumnView      *self,
                                  SitListTabBehavior  tab_behavior)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));

  if (tab_behavior == sit_list_view_get_tab_behavior (self->listview))
    return;

  sit_list_view_set_tab_behavior (self->listview, tab_behavior);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_TAB_BEHAVIOR]);
}

/**
 * sit_column_view_get_tab_behavior:
 * @self: a columnview
 *
 * Gets the behavior set for the <kbd>Tab</kbd> key.
 *
 * Returns: The behavior of the <kbd>Tab</kbd> key
 *
 * Since: 4.12
 */
SitListTabBehavior
sit_column_view_get_tab_behavior (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), FALSE);

  return sit_list_view_get_tab_behavior (self->listview);
}

/**
 * sit_column_view_get_header_factory:
 * @self: a columnview
 *
 * Gets the factory that's currently used to populate section headers.
 *
 * Returns: (nullable) (transfer none): The factory in use
 *
 * Since: 4.12
 */
SitListItemFactory *
sit_column_view_get_header_factory (SitColumnView *self)
{
  g_return_val_if_fail (SIT_IS_COLUMN_VIEW (self), NULL);

  return sit_list_view_get_header_factory (self->listview);
}

/**
 * sit_column_view_set_header_factory:
 * @self: a columnview
 * @factory: (nullable) (transfer none): the factory to use
 *
 * Sets the factory to use for populating the
 * [class@Sit.ListHeader] objects used in section headers.
 *
 * If this factory is set to `NULL`, the list will not show
 * section headers.
 *
 * Since: 4.12
 */
void
sit_column_view_set_header_factory (SitColumnView      *self,
                                    SitListItemFactory *factory)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));
  g_return_if_fail (factory == NULL || SIT_IS_LIST_ITEM_FACTORY (factory));

  if (factory == sit_list_view_get_header_factory (self->listview))
    return;

  sit_list_view_set_header_factory (self->listview, factory);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HEADER_FACTORY]);
}

/**
 * sit_column_view_scroll_to:
 * @self: The columnview
 * @pos: position of the item. Must be less than the number of
 *   items in the view.
 * @column: (nullable) (transfer none): The column to scroll to
 *   or `NULL` to not scroll columns
 * @flags: actions to perform
 * @scroll: (nullable) (transfer full): details of how to perform
 *   the scroll operation or %NULL to scroll into view
 *
 * Scroll to the row at the given position - or cell if a column is
 * given - and performs the actions specified in @flags.
 *
 * This function works no matter if the columnview is shown or focused.
 * If it isn't, then the changes will take effect once that happens.
 *
 * Since: 4.12
 */
void
sit_column_view_scroll_to (SitColumnView       *self,
                           guint                pos,
                           SitColumnViewColumn *column,
                           SitListScrollFlags   flags,
                           SitScrollInfo       *scroll)
{
  g_return_if_fail (SIT_IS_COLUMN_VIEW (self));
  g_return_if_fail (pos < sit_list_base_get_n_items (SIT_LIST_BASE (self->listview)));
  g_return_if_fail (column == NULL || SIT_IS_COLUMN_VIEW_COLUMN (column));
  if (column)
    {
      g_return_if_fail (sit_column_view_column_get_column_view (column) == self);
    }

  if (column && (flags & SIT_LIST_SCROLL_FOCUS))
    sit_column_view_set_focus_column (self, column, FALSE);

  sit_list_view_scroll_to (self->listview,
                           pos,
                           flags,
                           scroll ? sit_scroll_info_ref (scroll) : NULL);

  if (column)
    sit_column_view_scroll_to_column (self, column, scroll);
  else
    g_clear_pointer (&scroll, sit_scroll_info_unref);
}
