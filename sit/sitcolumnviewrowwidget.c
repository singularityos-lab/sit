/*
 * Copyright © 2023 Benjamin Otte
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

#include "sitcolumnviewrowwidgetprivate.h"

#include "sitbinlayout.h"
#include "sitcolumnviewprivate.h"
#include "sitcolumnviewcellwidgetprivate.h"
#include "sitcolumnviewcolumnprivate.h"
#include "sitcolumnviewrowprivate.h"
#include "sitcolumnviewtitleprivate.h"
#include "sitlistitemfactoryprivate.h"
#include "sitlistbaseprivate.h"
#include "sitwidget.h"
#include "sitwidgetprivate.h"

G_DEFINE_TYPE (SitColumnViewRowWidget, sit_column_view_row_widget, SIT_TYPE_LIST_FACTORY_WIDGET)

static SitColumnView *
sit_column_view_row_widget_get_column_view (SitColumnViewRowWidget *self)
{
  SitWidget *parent = _sit_widget_get_parent (SIT_WIDGET (self));

  if (SIT_IS_COLUMN_VIEW (parent))
    return SIT_COLUMN_VIEW (parent);

  parent = _sit_widget_get_parent (parent);
  g_assert (SIT_IS_COLUMN_VIEW (parent));

  return SIT_COLUMN_VIEW (parent);
}

static gboolean
sit_column_view_row_widget_is_header (SitColumnViewRowWidget *self)
{
  return sit_widget_get_css_name (SIT_WIDGET (self)) == g_intern_static_string ("header");
}

static SitColumnViewColumn *
sit_column_view_row_child_get_column (SitWidget *child)
{
  if (SIT_IS_COLUMN_VIEW_CELL_WIDGET (child))
    return sit_column_view_cell_widget_get_column (SIT_COLUMN_VIEW_CELL_WIDGET (child));
  else
    return sit_column_view_title_get_column (SIT_COLUMN_VIEW_TITLE (child));

  g_return_val_if_reached (NULL);
}

static SitWidget *
sit_column_view_row_widget_find_child (SitColumnViewRowWidget *self,
                                       SitColumnViewColumn    *column)
{
  SitWidget *child;

  for (child = sit_widget_get_first_child (SIT_WIDGET (self));
       child;
       child = sit_widget_get_next_sibling (child))
    {
      if (sit_column_view_row_child_get_column (child) == column)
        return child;
    }

  return NULL;
}

static void
sit_column_view_row_widget_update (SitListItemBase *base,
                                   guint            position,
                                   gpointer         item,
                                   gboolean         selected)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (base);
  SitWidget *child;

  if (sit_column_view_row_widget_is_header (self))
    return;

  SIT_LIST_ITEM_BASE_CLASS (sit_column_view_row_widget_parent_class)->update (base, position, item, selected);

  for (child = sit_widget_get_first_child (SIT_WIDGET (self));
       child;
       child = sit_widget_get_next_sibling (child))
    {
      sit_list_item_base_update (SIT_LIST_ITEM_BASE (child), position, item, selected);
    }
}

static gpointer
sit_column_view_row_widget_create_object (SitListFactoryWidget *fw)
{
  return sit_column_view_row_new ();
}

static void
sit_column_view_row_widget_setup_object (SitListFactoryWidget *fw,
                                         gpointer              object)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (fw);
  SitColumnViewRow *row = object;

  g_assert (!sit_column_view_row_widget_is_header (self));

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_column_view_row_widget_parent_class)->setup_object (fw, object);

  row->owner = self;

  sit_list_factory_widget_set_activatable (fw, row->activatable);
  sit_list_factory_widget_set_selectable (fw, row->selectable);
  sit_widget_set_focusable (SIT_WIDGET (self), row->focusable);

  sit_accessible_update_property (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, row->accessible_label,
                                  SIT_ACCESSIBLE_PROPERTY_DESCRIPTION, row->accessible_description,
                                  -1);

  sit_column_view_row_do_notify (row,
                                 sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self)) != NULL,
                                 sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)) != SIT_INVALID_LIST_POSITION,
                                 sit_list_item_base_get_selected (SIT_LIST_ITEM_BASE (self)));
}

static void
sit_column_view_row_widget_teardown_object (SitListFactoryWidget *fw,
                                            gpointer              object)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (fw);
  SitColumnViewRow *row = object;

  g_assert (!sit_column_view_row_widget_is_header (self));

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_column_view_row_widget_parent_class)->teardown_object (fw, object);

  row->owner = NULL;

  sit_list_factory_widget_set_activatable (fw, FALSE);
  sit_list_factory_widget_set_selectable (fw, FALSE);
  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);

  sit_accessible_reset_property (SIT_ACCESSIBLE (self), SIT_ACCESSIBLE_PROPERTY_LABEL);
  sit_accessible_reset_property (SIT_ACCESSIBLE (self), SIT_ACCESSIBLE_PROPERTY_DESCRIPTION);

  sit_column_view_row_do_notify (row,
                                 sit_list_item_base_get_item (SIT_LIST_ITEM_BASE (self)) != NULL,
                                 sit_list_item_base_get_position (SIT_LIST_ITEM_BASE (self)) != SIT_INVALID_LIST_POSITION,
                                 sit_list_item_base_get_selected (SIT_LIST_ITEM_BASE (self)));
}

static void
sit_column_view_row_widget_update_object (SitListFactoryWidget *fw,
                                          gpointer              object,
                                          guint                 position,
                                          gpointer              item,
                                          gboolean              selected)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (fw);
  SitListItemBase *base = SIT_LIST_ITEM_BASE (self);
  SitColumnViewRow *row = object;
  /* Track notify manually instead of freeze/thaw_notify for performance reasons. */
  gboolean notify_item = FALSE, notify_position = FALSE, notify_selected = FALSE;

  g_assert (!sit_column_view_row_widget_is_header (self));

  /* FIXME: It's kinda evil to notify external objects from here... */
  notify_item = sit_list_item_base_get_item (base) != item;
  notify_position = sit_list_item_base_get_position (base) != position;
  notify_selected = sit_list_item_base_get_selected (base) != selected;

  SIT_LIST_FACTORY_WIDGET_CLASS (sit_column_view_row_widget_parent_class)->update_object (fw,
                                                                                          object,
                                                                                          position,
                                                                                          item,
                                                                                          selected);

  if (row)
    sit_column_view_row_do_notify (row, notify_item, notify_position, notify_selected);
}

static SitWidget *
sit_column_view_next_focus_widget (SitWidget        *widget,
                                   SitWidget        *current,
                                   SitDirectionType  direction)
{
  gboolean forward;

  switch (direction)
    {
      case SIT_DIR_TAB_FORWARD:
        forward = TRUE;
        break;
      case SIT_DIR_TAB_BACKWARD:
        forward = FALSE;
        break;
      case SIT_DIR_LEFT:
        forward = sit_widget_get_direction (widget) == SIT_TEXT_DIR_RTL;
        break;
      case SIT_DIR_RIGHT:
        forward = sit_widget_get_direction (widget) != SIT_TEXT_DIR_RTL;
        break;
      case SIT_DIR_UP:
      case SIT_DIR_DOWN:
        return NULL;
      default:
        g_return_val_if_reached (NULL);
    }

  if (forward)
    {
      if (current == NULL)
        return widget;
      else if (current == widget)
        return sit_widget_get_first_child (widget);
      else
        return sit_widget_get_next_sibling (current);
    }
  else
    {
      if (current == NULL)
        return sit_widget_get_last_child (widget);
      else if (current == widget)
        return NULL;
      else
        {
          current = sit_widget_get_prev_sibling (current);
          if (current)
            return current;
          else
            return widget;
        }
    }
}

static gboolean
sit_column_view_row_widget_focus (SitWidget        *widget,
                                  SitDirectionType  direction)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (widget);
  SitWidget *child, *current;
  SitColumnView *view;

  current = sit_widget_get_focus_child (widget);

  view = sit_column_view_row_widget_get_column_view (self);
  if (sit_column_view_get_tab_behavior (view) == SIT_LIST_TAB_CELL &&
      (direction == SIT_DIR_TAB_FORWARD || direction == SIT_DIR_TAB_BACKWARD))
    {
      if (current || sit_widget_is_focus (widget))
        return FALSE;
    }

  if (current &&
      (direction == SIT_DIR_UP || direction == SIT_DIR_DOWN ||
      direction == SIT_DIR_LEFT || direction == SIT_DIR_RIGHT))
    {
      if (sit_widget_child_focus (current, direction))
        return TRUE;
    }

  if (current == NULL)
    {
      SitColumnViewColumn *focus_column = sit_column_view_get_focus_column (view);
      if (focus_column)
        {
          current = sit_column_view_row_widget_find_child (self, focus_column);
          if (current && sit_widget_child_focus (current, direction))
            return TRUE;
        }
    }

  if (sit_widget_is_focus (widget))
    current = widget;

  for (child = sit_column_view_next_focus_widget (widget, current, direction);
       child;
       child = sit_column_view_next_focus_widget (widget, child, direction))
    {
      if (child == widget)
        {
          if (sit_widget_grab_focus_self (widget))
            {
              sit_column_view_set_focus_column (view, NULL, FALSE);
              return TRUE;
            }
        }
      else if (child)
        {
          if (sit_widget_child_focus (child, direction))
            return TRUE;
        }
    }

  return FALSE;
}

static gboolean
sit_column_view_row_widget_grab_focus (SitWidget *widget)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (widget);
  SitWidget *child, *focus_child;
  SitColumnViewColumn *focus_column;
  SitColumnView *view;

  view = sit_column_view_row_widget_get_column_view (self);
  focus_column = sit_column_view_get_focus_column (view);
  if (focus_column)
    {
      focus_child = sit_column_view_row_widget_find_child (self, focus_column);
      if (focus_child && sit_widget_grab_focus (focus_child))
        return TRUE;
    }
  else
    focus_child = NULL;

  if (sit_widget_grab_focus_self (widget))
    {
      sit_column_view_set_focus_column (view, NULL, FALSE);
      return TRUE;
    }

  for (child = focus_child ? sit_widget_get_next_sibling (focus_child) : sit_widget_get_first_child (widget);
       child != focus_child;
       child = child ? sit_widget_get_next_sibling (child) : sit_widget_get_first_child (widget))
    {
      /* When we started iterating at focus_child, we want to iterate over the rest
       * of the children, too */
      if (child == NULL)
        continue;

      if (sit_widget_grab_focus (child))
        return TRUE;
    }

  return FALSE;
}

static void
sit_column_view_row_widget_set_focus_child (SitWidget *widget,
                                            SitWidget *child)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (widget);

  SIT_WIDGET_CLASS (sit_column_view_row_widget_parent_class)->set_focus_child (widget, child);

  if (child)
    {
      sit_column_view_set_focus_column (sit_column_view_row_widget_get_column_view (self),
                                        sit_column_view_row_child_get_column (child),
                                        TRUE);
    }
}

static void
sit_column_view_row_widget_dispose (GObject *object)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (object);
  SitWidget *child;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (self))))
    {
      sit_column_view_row_widget_remove_child (self, child);
    }

  G_OBJECT_CLASS (sit_column_view_row_widget_parent_class)->dispose (object);
}

static void
sit_column_view_row_widget_measure_along (SitColumnViewRowWidget *self,
                                          int                     for_size,
                                          int                    *minimum,
                                          int                    *natural,
                                          int                    *minimum_baseline,
                                          int                    *natural_baseline)
{
  SitOrientation orientation = SIT_ORIENTATION_VERTICAL;
  SitColumnView *view;
  SitWidget *child;
  guint i, n;
  SitRequestedSize *sizes = NULL;

  view = sit_column_view_row_widget_get_column_view (self);

  if (for_size > -1)
    {
      n = g_list_model_get_n_items (sit_column_view_get_columns (view));
      sizes = g_newa (SitRequestedSize, n);
      sit_column_view_distribute_width (view, for_size, sizes);
    }

  for (child = _sit_widget_get_first_child (SIT_WIDGET (self)), i = 0;
       child != NULL;
       child = _sit_widget_get_next_sibling (child), i++)
    {
      int child_min = 0;
      int child_nat = 0;
      int child_min_baseline = -1;
      int child_nat_baseline = -1;

      if (!sit_widget_should_layout (child))
        continue;

      sit_widget_measure (child, orientation,
                          for_size > -1 ? sizes[i].minimum_size : -1,
                          &child_min, &child_nat,
                          &child_min_baseline, &child_nat_baseline);

      *minimum = MAX (*minimum, child_min);
      *natural = MAX (*natural, child_nat);

      if (child_min_baseline > -1)
        *minimum_baseline = MAX (*minimum_baseline, child_min_baseline);
      if (child_nat_baseline > -1)
        *natural_baseline = MAX (*natural_baseline, child_nat_baseline);
    }
}

static void
sit_column_view_row_widget_measure (SitWidget      *widget,
                                    SitOrientation  orientation,
                                    int             for_size,
                                    int            *minimum,
                                    int            *natural,
                                    int            *minimum_baseline,
                                    int            *natural_baseline)
{
  SitColumnViewRowWidget *self = SIT_COLUMN_VIEW_ROW_WIDGET (widget);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      sit_column_view_measure_across (sit_column_view_row_widget_get_column_view (self),
                                      minimum,
                                      natural);
    }
  else
    {
      sit_column_view_row_widget_measure_along (self,
                                                for_size,
                                                minimum,
                                                natural,
                                                minimum_baseline,
                                                natural_baseline);
    }
}

static void
sit_column_view_row_widget_allocate (SitWidget *widget,
                                     int        width,
                                     int        height,
                                     int        baseline)
{
  SitWidget *child;

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    {
      SitColumnViewColumn *column;
      int col_x, col_width, min;

      if (!sit_widget_should_layout (child))
        continue;

      column = sit_column_view_row_child_get_column (child);
      sit_column_view_column_get_header_allocation (column, &col_x, &col_width);

      sit_widget_measure (child, SIT_ORIENTATION_HORIZONTAL, -1, &min, NULL, NULL, NULL);

      sit_widget_size_allocate (child, &(SitAllocation) { col_x, 0, MAX (min, col_width), height }, baseline);
    }
}

static void
add_arrow_bindings (SitWidgetClass   *widget_class,
		    guint             keysym,
		    SitDirectionType  direction)
{
  guint keypad_keysym = keysym - SIT_KEY_Left + SIT_KEY_KP_Left;

  sit_widget_class_add_binding_signal (widget_class, keysym, 0,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keysym, SIT_CONTROL_MASK,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keypad_keysym, 0,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keypad_keysym, SIT_CONTROL_MASK,
                                       "move-focus",
                                       "(i)",
                                       direction);
}

static void
sit_column_view_row_widget_class_init (SitColumnViewRowWidgetClass *klass)
{
  SitListFactoryWidgetClass *factory_class = SIT_LIST_FACTORY_WIDGET_CLASS (klass);
  SitListItemBaseClass *base_class = SIT_LIST_ITEM_BASE_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  factory_class->create_object = sit_column_view_row_widget_create_object;
  factory_class->setup_object = sit_column_view_row_widget_setup_object;
  factory_class->update_object = sit_column_view_row_widget_update_object;
  factory_class->teardown_object = sit_column_view_row_widget_teardown_object;

  base_class->update = sit_column_view_row_widget_update;

  widget_class->focus = sit_column_view_row_widget_focus;
  widget_class->grab_focus = sit_column_view_row_widget_grab_focus;
  widget_class->set_focus_child = sit_column_view_row_widget_set_focus_child;
  widget_class->measure = sit_column_view_row_widget_measure;
  widget_class->size_allocate = sit_column_view_row_widget_allocate;

  object_class->dispose = sit_column_view_row_widget_dispose;

  add_arrow_bindings (widget_class, SIT_KEY_Left, SIT_DIR_LEFT);
  add_arrow_bindings (widget_class, SIT_KEY_Right, SIT_DIR_RIGHT);

  /* This gets overwritten by sit_column_view_row_widget_new() but better safe than sorry */
  sit_widget_class_set_css_name (widget_class, g_intern_static_string ("row"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_ROW);
}

static void
sit_column_view_row_widget_init (SitColumnViewRowWidget *self)
{
  sit_widget_set_focusable (SIT_WIDGET (self), TRUE);
}

SitWidget *
sit_column_view_row_widget_new (SitListItemFactory *factory,
                                gboolean            is_header)
{
  return g_object_new (SIT_TYPE_COLUMN_VIEW_ROW_WIDGET,
                       "factory", factory,
                       "css-name", is_header ? "header" : "row",
                       "selectable", TRUE,
                       "activatable", TRUE,
                       NULL);
}

void
sit_column_view_row_widget_add_child (SitColumnViewRowWidget *self,
                                      SitWidget              *child)
{
  sit_widget_set_parent (child, SIT_WIDGET (self));
}

void
sit_column_view_row_widget_reorder_child (SitColumnViewRowWidget *self,
                                          SitWidget              *child,
                                          guint                   position)
{
  SitWidget *widget = SIT_WIDGET (self);
  SitWidget *sibling = NULL;

  if (position > 0)
    {
      SitWidget *c;
      guint i;

      for (c = sit_widget_get_first_child (widget), i = 0;
           c;
           c = sit_widget_get_next_sibling (c), i++)
        {
          if (i + 1 == position)
            {
              sibling = c;
              break;
            }
        }
    }

  if (child != sibling)
    sit_widget_insert_after (child, widget, sibling);
}

void
sit_column_view_row_widget_remove_child (SitColumnViewRowWidget *self,
                                         SitWidget              *child)
{
  if (SIT_IS_COLUMN_VIEW_CELL_WIDGET (child))
    sit_column_view_cell_widget_unset_column (SIT_COLUMN_VIEW_CELL_WIDGET (child));

  sit_widget_unparent (child);
}

