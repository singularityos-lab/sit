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

#include "sitcolumnviewcellwidgetprivate.h"

#include "sitcolumnviewcellprivate.h"
#include "sitcolumnviewcolumnprivate.h"
#include "sitcolumnviewrowwidgetprivate.h"
#include "sitcssboxesprivate.h"
#include "sitcssnodeprivate.h"
#include "sitlistfactorywidgetprivate.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"


struct _SitColumnViewCellWidget
{
  SitListItemWidget parent_instance;

  SitColumnViewColumn *column;

  /* This list isn't sorted - next/prev refer to list elements, not rows in the list */
  SitColumnViewCellWidget *next_cell;
  SitColumnViewCellWidget *prev_cell;
};

struct _SitColumnViewCellWidgetClass
{
  SitListItemWidgetClass parent_class;
};

G_DEFINE_TYPE (SitColumnViewCellWidget, sit_column_view_cell_widget, SIT_TYPE_LIST_FACTORY_WIDGET)

static gboolean
sit_column_view_cell_widget_focus (SitWidget        *widget,
                                   SitDirectionType  direction)
{
  SitWidget *child = sit_widget_get_first_child (widget);

  if (sit_widget_get_focus_child (widget))
    {
      /* focus is in the child */

      /* Try moving inside the child */
      if (sit_widget_child_focus (child, direction))
        return TRUE;

      /* That failed, exit it */
      if (direction == SIT_DIR_TAB_BACKWARD)
        return sit_widget_grab_focus_self (widget);
      else
        return FALSE;
    }
  else if (sit_widget_is_focus (widget))
    {
      /* The widget has focus */
      if (direction == SIT_DIR_TAB_FORWARD)
        {
          if (child)
            return sit_widget_child_focus (child, direction);
        }

      return FALSE;
    }
  else
    {
      /* focus coming in from the outside */
      if (direction == SIT_DIR_TAB_BACKWARD)
        {
          if (child &&
              sit_widget_child_focus (child, direction))
            return TRUE;

          return sit_widget_grab_focus_self (widget);
        }
      else
        {
          if (sit_widget_grab_focus_self (widget))
            return TRUE;

          if (child &&
              sit_widget_child_focus (child, direction))
            return TRUE;

          return FALSE;
        }
    }
}

static gboolean
sit_column_view_cell_widget_grab_focus (SitWidget *widget)
{
  SitWidget *child;

  if (SIT_WIDGET_CLASS (sit_column_view_cell_widget_parent_class)->grab_focus (widget))
    return TRUE;

  child = sit_widget_get_first_child (widget);
  if (child && sit_widget_grab_focus (child))
    return TRUE;

  return FALSE;
}

static gpointer
sit_column_view_cell_widget_create_object (SitListFactoryWidget *fw)
{
  return sit_column_view_cell_new ();
}

static void
sit_column_view_cell_widget_setup_object (SitListFactoryWidget *fw,
                                          gpointer              object)
{
  SitColumnViewCellWidget *self = SIT_COLUMN_VIEW_CELL_WIDGET (fw);
  SitColumnViewCell *cell = object;

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_column_view_cell_widget_parent_class)->setup_object (fw, object);

  cell->cell = self;

  sit_column_view_cell_widget_set_child (SIT_COLUMN_VIEW_CELL_WIDGET (self), cell->child);

  sit_widget_set_focusable (SIT_WIDGET (self), cell->focusable);

  sit_column_view_cell_do_notify (cell,
                                  sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self)) != NULL,
                                  sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)) != SIT_INVALID_LIST_POSITION,
                                  sit_list_item_base_get_selected (SIT_LIST_ITEM_BASE (self)));
}

static void
sit_column_view_cell_widget_teardown_object (SitListFactoryWidget *fw,
                                             gpointer              object)
{
  SitColumnViewCellWidget *self = SIT_COLUMN_VIEW_CELL_WIDGET (fw);
  SitColumnViewCell *cell = object;

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_column_view_cell_widget_parent_class)->teardown_object (fw, object);

  cell->cell = NULL;

  sit_column_view_cell_widget_set_child (SIT_COLUMN_VIEW_CELL_WIDGET (self), NULL);

  sit_widget_set_focusable (SIT_WIDGET (self), FALSE);

  sit_column_view_cell_do_notify (cell,
                                  sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self)) != NULL,
                                  sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)) != SIT_INVALID_LIST_POSITION,
                                  sit_list_item_base_get_selected (SIT_LIST_ITEM_BASE (self)));
}

static void
sit_column_view_cell_widget_update_object (SitListFactoryWidget *fw,
                                           gpointer              object,
                                           guint                 position,
                                           gpointer              item,
                                           gboolean              selected)
{
  SitColumnViewCellWidget *self = SIT_COLUMN_VIEW_CELL_WIDGET (fw);
  SitListItemBase *base = SIT_LIST_ITEM_BASE (self);
  SitColumnViewCell *cell = object;
  /* Track notify manually instead of freeze/thaw_notify for performance reasons. */
  gboolean notify_item = FALSE, notify_position = FALSE, notify_selected = FALSE;

  /* FIXME: It's kinda evil to notify external objects from here... */
  notify_item = sit_list_item_base_get_item (base) != item;
  notify_position = sit_list_item_base_get_position (base) != position;
  notify_selected = sit_list_item_base_get_selected (base) != selected;

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_column_view_cell_widget_parent_class)->update_object (fw,
                                                                                           object,
                                                                                           position,
                                                                                           item,
                                                                                           selected);

  if (cell)
    sit_column_view_cell_do_notify (cell, notify_item, notify_position, notify_selected);
}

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
sit_column_view_cell_widget_measure (SitWidget      *widget,
                                     SitOrientation  orientation,
                                     int             for_size,
                                     int            *minimum,
                                     int            *natural,
                                     int            *minimum_baseline,
                                     int            *natural_baseline)
{
  SitColumnViewCellWidget *cell = SIT_COLUMN_VIEW_CELL_WIDGET (widget);
  SitWidget *child = sit_widget_get_first_child (widget);
  int fixed_width, unadj_width;

  fixed_width = sit_column_view_column_get_fixed_width (cell->column);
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
sit_column_view_cell_widget_size_allocate (SitWidget *widget,
                                           int        width,
                                           int        height,
                                           int        baseline)
{
  SitWidget *child = sit_widget_get_first_child (widget);

  if (child)
    {
      int min;

      sit_widget_measure (child, SIT_ORIENTATION_HORIZONTAL, height, &min, NULL, NULL, NULL);

      sit_widget_allocate (child, MAX (min, width), height, baseline, NULL);
    }
}

/* This should be to be called when unsetting the parent, but we have no
 * set_parent vfunc().
 */
void
sit_column_view_cell_widget_unset_column (SitColumnViewCellWidget *self)
{
  if (self->column)
    {
      sit_column_view_column_remove_cell (self->column, self);

      if (self->prev_cell)
        self->prev_cell->next_cell = self->next_cell;
      if (self->next_cell)
        self->next_cell->prev_cell = self->prev_cell;

      self->prev_cell = NULL;
      self->next_cell = NULL;

      g_clear_object (&self->column);
    }
}

static void
sit_column_view_cell_widget_dispose (GObject *object)
{
  SitColumnViewCellWidget *self = SIT_COLUMN_VIEW_CELL_WIDGET (object);

  /* unset_parent() forgot to call this. Be very angry. */
  g_warn_if_fail (self->column == NULL);

  G_OBJECT_CLASS (sit_column_view_cell_widget_parent_class)->dispose (object);
}

static SitSizeRequestMode
sit_column_view_cell_widget_get_request_mode (SitWidget *widget)
{
  SitWidget *child = sit_widget_get_first_child (widget);

  if (child)
    return sit_widget_get_request_mode (child);
  else
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_column_view_cell_widget_class_init (SitColumnViewCellWidgetClass *klass)
{
  SitListFactoryWidgetClass *factory_class = SIT_LIST_FACTORY_WIDGET_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  factory_class->create_object = sit_column_view_cell_widget_create_object;
  factory_class->setup_object = sit_column_view_cell_widget_setup_object;
  factory_class->update_object = sit_column_view_cell_widget_update_object;
  factory_class->teardown_object = sit_column_view_cell_widget_teardown_object;

  widget_class->focus = sit_column_view_cell_widget_focus;
  widget_class->grab_focus = sit_column_view_cell_widget_grab_focus;
  widget_class->measure = sit_column_view_cell_widget_measure;
  widget_class->size_allocate = sit_column_view_cell_widget_size_allocate;
  widget_class->get_request_mode = sit_column_view_cell_widget_get_request_mode;

  gobject_class->dispose = sit_column_view_cell_widget_dispose;

  sit_widget_class_set_css_name (widget_class, I_("cell"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GRID_CELL);
}

static void
sit_column_view_cell_widget_resize_func (SitWidget *widget)
{
  SitColumnViewCellWidget *self = SIT_COLUMN_VIEW_CELL_WIDGET (widget);

  if (self->column)
    sit_column_view_column_queue_resize (self->column);
}

static void
sit_column_view_cell_widget_init (SitColumnViewCellWidget *self)
{
  SitWidget *widget = SIT_WIDGET (self);

  sit_widget_set_focusable (widget, FALSE);
  sit_widget_set_overflow (widget, SIT_OVERFLOW_HIDDEN);
  /* FIXME: Figure out if setting the manager class to INVALID should work */
  sit_widget_set_layout_manager (widget, NULL);
  widget->priv->resize_func = sit_column_view_cell_widget_resize_func;
}

SitWidget *
sit_column_view_cell_widget_new (SitColumnViewColumn *column,
                                 gboolean             inert)
{
  SitColumnViewCellWidget *self;

  self = g_object_new (SIT_TYPE_COLUMN_VIEW_CELL_WIDGET,
                       "factory", inert ? NULL : sit_column_view_column_get_factory (column),
                       NULL);

  self->column = g_object_ref (column);

  self->next_cell = sit_column_view_column_get_first_cell (self->column);
  if (self->next_cell)
    self->next_cell->prev_cell = self;

  sit_column_view_column_add_cell (self->column, self);

  return SIT_WIDGET (self);
}

void
sit_column_view_cell_widget_remove (SitColumnViewCellWidget *self)
{
  SitWidget *widget = SIT_WIDGET (self);

  sit_column_view_row_widget_remove_child (SIT_COLUMN_VIEW_ROW_WIDGET (sit_widget_get_parent (widget)), widget);
}

SitColumnViewCellWidget *
sit_column_view_cell_widget_get_next (SitColumnViewCellWidget *self)
{
  return self->next_cell;
}

SitColumnViewCellWidget *
sit_column_view_cell_widget_get_prev (SitColumnViewCellWidget *self)
{
  return self->prev_cell;
}

SitColumnViewColumn *
sit_column_view_cell_widget_get_column (SitColumnViewCellWidget *self)
{
  return self->column;
}

void
sit_column_view_cell_widget_set_child (SitColumnViewCellWidget *self,
                                       SitWidget               *child)
{
  SitWidget *cur_child = sit_widget_get_first_child (SIT_WIDGET (self));

  if (cur_child == child)
    return;

  g_clear_pointer (&cur_child, sit_widget_unparent);

  if (child)
    sit_widget_set_parent (child, SIT_WIDGET (self));
}
