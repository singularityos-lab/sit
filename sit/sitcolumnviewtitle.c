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

#include "sitcolumnviewtitleprivate.h"

#include "sitcolumnviewprivate.h"
#include "sitcolumnviewcolumnprivate.h"
#include "sitcolumnviewsorterprivate.h"
#include "sitcssboxesprivate.h"
#include "sitcssnodeprivate.h"
#include "sitprivate.h"
#include "sitlabel.h"
#include "sitwidgetprivate.h"
#include "sitbox.h"
#include "sitbuiltiniconprivate.h"
#include "sitgestureclick.h"
#include "sitpopovermenu.h"
#include "sitnative.h"

struct _SitColumnViewTitle
{
  SitWidget parent_instance;

  SitColumnViewColumn *column;

  SitWidget *box;
  SitWidget *title;
  SitWidget *sort;
  SitWidget *popup_menu;
};

struct _SitColumnViewTitleClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (SitColumnViewTitle, sit_column_view_title, SIT_TYPE_WIDGET)

static int
unadjust_width (SitWidget *widget,
                int        width)
{
  SitCssBoxes boxes;

  if (width <= -1)
    return -1;

  sit_css_boxes_init_border_box (&boxes,
                                 sit_css_node_get_style (sit_widget_get_css_node (widget)),
                                 0, 0,
                                 width, 100000);
  return MAX (0, floor (sit_css_boxes_get_content_rect (&boxes)->size.width));
}

static void
sit_column_view_title_measure (SitWidget      *widget,
                               SitOrientation  orientation,
                               int             for_size,
                               int            *minimum,
                               int            *natural,
                               int            *minimum_baseline,
                               int            *natural_baseline)
{
  SitColumnViewTitle *self = SIT_COLUMN_VIEW_TITLE (widget);
  SitWidget *child = sit_widget_get_first_child (widget);
  int fixed_width, unadj_width;

  fixed_width = sit_column_view_column_get_fixed_width (self->column);
  unadj_width = unadjust_width (widget, fixed_width);

  if (orientation == SIT_ORIENTATION_VERTICAL)
    {
      if (fixed_width > -1)
        {
          int min;

          if (for_size == -1)
            for_size = unadj_width;
          else
            for_size = MIN (for_size, unadj_width);

          sit_widget_measure (child, SIT_ORIENTATION_HORIZONTAL, -1, &min, NULL, NULL, NULL);
          for_size = MAX (for_size, min);
        }
    }

  if (child)
    sit_widget_measure (child, orientation, for_size, minimum, natural, minimum_baseline, natural_baseline);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      if (fixed_width > -1)
        {
          *minimum = 0;
          *natural = unadj_width;
        }
    }
}

static void
sit_column_view_title_size_allocate (SitWidget *widget,
                                     int        width,
                                     int        height,
                                     int        baseline)
{
  SitColumnViewTitle *self = SIT_COLUMN_VIEW_TITLE (widget);
  SitWidget *child = sit_widget_get_first_child (widget);

  if (child)
    {
      int min;

      sit_widget_measure (child, SIT_ORIENTATION_HORIZONTAL, height, &min, NULL, NULL, NULL);

      sit_widget_allocate (child, MAX (min, width), height, baseline, NULL);
    }

  if (self->popup_menu)
    sit_popover_present (SIT_POPOVER (self->popup_menu));
}

static void
sit_column_view_title_dispose (GObject *object)
{
  SitColumnViewTitle *self = SIT_COLUMN_VIEW_TITLE (object);

  g_clear_pointer (&self->box, sit_widget_unparent);
  g_clear_pointer (&self->popup_menu, sit_widget_unparent);

  g_clear_object (&self->column);

  G_OBJECT_CLASS (sit_column_view_title_parent_class)->dispose (object);
}

static void
sit_column_view_title_class_init (SitColumnViewTitleClass *klass)
{
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  widget_class->measure = sit_column_view_title_measure;
  widget_class->size_allocate = sit_column_view_title_size_allocate;

  gobject_class->dispose = sit_column_view_title_dispose;

  sit_widget_class_set_css_name (widget_class, I_("button"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_COLUMN_HEADER);
}

static void
sit_column_view_title_resize_func (SitWidget *widget)
{
  SitColumnViewTitle *self = SIT_COLUMN_VIEW_TITLE (widget);

  if (self->column)
    sit_column_view_column_queue_resize (self->column);
}

static void
activate_sort (SitColumnViewTitle *self)
{
  SitSorter *sorter;
  SitColumnView *view;
  SitColumnViewSorter *view_sorter;

  sorter = sit_column_view_column_get_sorter (self->column);
  if (sorter == NULL)
    return;

  view = sit_column_view_column_get_column_view (self->column);
  view_sorter = SIT_COLUMN_VIEW_SORTER (sit_column_view_get_sorter (view));
  sit_column_view_sorter_add_column (view_sorter, self->column);
}

static void
show_menu (SitColumnViewTitle *self,
           double              x,
           double              y)
{
  if (!self->popup_menu)
    {
      GMenuModel *model;

      model = sit_column_view_column_get_header_menu (self->column);
      if (!model)
        return;

      self->popup_menu = sit_popover_menu_new_from_model (model);
      sit_widget_set_parent (self->popup_menu, SIT_WIDGET (self));
      sit_popover_set_position (SIT_POPOVER (self->popup_menu), SIT_POS_BOTTOM);

      sit_popover_set_has_arrow (SIT_POPOVER (self->popup_menu), FALSE);
      sit_widget_set_halign (self->popup_menu, SIT_ALIGN_START);
    }

  if (x != -1 && y != -1)
    {
      GdkRectangle rect = { x, y, 1, 1 };
      sit_popover_set_pointing_to (SIT_POPOVER (self->popup_menu), &rect);
    }
  else
    sit_popover_set_pointing_to (SIT_POPOVER (self->popup_menu), NULL);

  sit_popover_popup (SIT_POPOVER (self->popup_menu));
}

static void
click_released_cb (SitGestureClick *gesture,
                   guint            n_press,
                   double           x,
                   double           y,
                   SitWidget       *widget)
{
  SitColumnViewTitle *self = SIT_COLUMN_VIEW_TITLE (widget);
  guint button;

  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));

  if (button == GDK_BUTTON_PRIMARY)
    activate_sort (self);
  else if (button == GDK_BUTTON_SECONDARY)
    show_menu (self, x, y);
}

static void
click_pressed_cb (SitGestureClick *gesture,
                  int              n_press,
                  double           x,
                  double           y,
                  SitColumnView   *self)
{
  /* Claim the state here to prevent propagation, the event controllers in
   * SitColumView have already been handled in the CAPTURE phase */
  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_CLAIMED);
}

static void
sit_column_view_title_init (SitColumnViewTitle *self)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitGesture *gesture;

  widget->priv->resize_func = sit_column_view_title_resize_func;

  sit_widget_set_overflow (widget, SIT_OVERFLOW_HIDDEN);

  self->box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_parent (self->box, widget);

  self->title = sit_label_new (NULL);
  sit_box_append (SIT_BOX (self->box), self->title);

  self->sort = sit_builtin_icon_new ("sort-indicator");
  sit_box_append (SIT_BOX (self->box), self->sort);

  gesture = sit_gesture_click_new ();
  sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), 0);
  g_signal_connect (gesture, "released", G_CALLBACK (click_released_cb), self);
  g_signal_connect (gesture, "pressed", G_CALLBACK (click_pressed_cb), self);
  sit_widget_add_controller (SIT_WIDGET (self), SIT_EVENT_CONTROLLER (gesture));
}

SitWidget *
sit_column_view_title_new (SitColumnViewColumn *column)
{
  SitColumnViewTitle *title;

  title = g_object_new (SIT_TYPE_COLUMN_VIEW_TITLE, NULL);

  title->column = g_object_ref (column);
  sit_column_view_title_update_sort (title);
  sit_column_view_title_set_title (title, sit_column_view_column_get_title (column));
  sit_column_view_title_set_menu (title, sit_column_view_column_get_header_menu (column));

  return SIT_WIDGET (title);
}

void
sit_column_view_title_set_title (SitColumnViewTitle *self,
                                 const char         *title)
{
  sit_label_set_label (SIT_LABEL (self->title), title);
}

void
sit_column_view_title_set_menu (SitColumnViewTitle *self,
                                GMenuModel         *model)
{
  g_clear_pointer (&self->popup_menu, sit_widget_unparent);
}

void
sit_column_view_title_update_sort (SitColumnViewTitle *self)
{
  if (sit_column_view_column_get_sorter (self->column))
    {
      SitColumnView *view;
      SitColumnViewSorter *view_sorter;
      SitColumnViewColumn *primary;
      SitSortType sort_order;

      view = sit_column_view_column_get_column_view (self->column);
      view_sorter = SIT_COLUMN_VIEW_SORTER (sit_column_view_get_sorter (view));
      primary = sit_column_view_sorter_get_primary_sort_column (view_sorter);
      sort_order = sit_column_view_sorter_get_primary_sort_order (view_sorter);

      sit_widget_set_visible (self->sort, TRUE);
      sit_widget_remove_css_class (self->sort, "ascending");
      sit_widget_remove_css_class (self->sort, "descending");
      sit_widget_remove_css_class (self->sort, "unsorted");

      if (self->column != primary)
        sit_widget_add_css_class (self->sort, "unsorted");
      else if (sort_order == SIT_SORT_DESCENDING)
        sit_widget_add_css_class (self->sort, "descending");
      else
        sit_widget_add_css_class (self->sort, "ascending");
    }
  else
    sit_widget_set_visible (self->sort, FALSE);
}

SitColumnViewColumn *
sit_column_view_title_get_column (SitColumnViewTitle *self)
{
  return self->column;
}
