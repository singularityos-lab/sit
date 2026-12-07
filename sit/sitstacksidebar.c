/*
 * Copyright (c) 2014 Intel Corporation
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Author:
 *      Ikey Doherty <michael.i.doherty@intel.com>
 */

#include "config.h"

#include "sitstacksidebar.h"

#include "sitbinlayout.h"
#include "sitlabel.h"
#include "sitlistbox.h"
#include "sitscrolledwindow.h"
#include "sitseparator.h"
#include "sitselectionmodel.h"
#include "sitstack.h"
#include "sitprivate.h"
#include "sitwidgetprivate.h"

#include <glib/gi18n-lib.h>

/**
 * SitStackSidebar:
 *
 * Uses a sidebar to switch between `SitStack` pages.
 *
 * <picture>
 *   <source srcset="sidebar-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitStackSidebar" src="sidebar.png">
 * </picture>
 *
 * In order to use a `SitStackSidebar`, you simply use a `SitStack` to
 * organize your UI flow, and add the sidebar to your sidebar area. You
 * can use [method@Sit.StackSidebar.set_stack] to connect the `SitStackSidebar`
 * to the `SitStack`.
 *
 * # CSS nodes
 *
 * `SitStackSidebar` has a single CSS node with name stacksidebar and
 * style class .sidebar.
 *
 * When circumstances require it, `SitStackSidebar` adds the
 * .needs-attention style class to the widgets representing the stack
 * pages.
 */

typedef struct _SitStackSidebarClass   SitStackSidebarClass;

struct _SitStackSidebar
{
  SitWidget parent_instance;

  SitListBox *list;
  SitStack *stack;
  SitSelectionModel *pages;
  /* HashTable<ref SitStackPage, SitListBoxRow> */
  GHashTable *rows;
};

struct _SitStackSidebarClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (SitStackSidebar, sit_stack_sidebar, SIT_TYPE_WIDGET)

enum
{
  PROP_0,
  PROP_STACK,
  N_PROPERTIES
};
static GParamSpec *obj_properties[N_PROPERTIES] = { NULL, };

static void
sit_stack_sidebar_set_property (GObject    *object,
                                guint       prop_id,
                                const       GValue *value,
                                GParamSpec *pspec)
{
  switch (prop_id)
    {
    case PROP_STACK:
      sit_stack_sidebar_set_stack (SIT_STACK_SIDEBAR (object), g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_stack_sidebar_get_property (GObject    *object,
                                guint       prop_id,
                                GValue     *value,
                                GParamSpec *pspec)
{
  SitStackSidebar *self = SIT_STACK_SIDEBAR (object);

  switch (prop_id)
    {
    case PROP_STACK:
      g_value_set_object (value, self->stack);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_stack_sidebar_row_selected (SitListBox    *box,
                                SitListBoxRow *row,
                                gpointer       userdata)
{
  SitStackSidebar *self = SIT_STACK_SIDEBAR (userdata);
  guint index;

  if (row == NULL)
    return;

  index = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (row), "child-index"));
  sit_selection_model_select_item (self->pages, index, TRUE);
}

static void
sit_stack_sidebar_init (SitStackSidebar *self)
{
  SitWidget *sw;

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw),
                                  SIT_POLICY_NEVER,
                                  SIT_POLICY_AUTOMATIC);

  sit_widget_set_parent (sw, SIT_WIDGET (self));

  self->list = SIT_LIST_BOX (sit_list_box_new ());
  sit_widget_add_css_class (SIT_WIDGET (self->list), "navigation-sidebar");
  sit_accessible_update_property (SIT_ACCESSIBLE (self->list),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL,
                                  C_("accessibility", "Sidebar"),
                                  -1);


  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), SIT_WIDGET (self->list));

  g_signal_connect (self->list, "row-selected",
                    G_CALLBACK (sit_stack_sidebar_row_selected), self);

  sit_widget_add_css_class (SIT_WIDGET (self), "sidebar");

  self->rows = g_hash_table_new_full (NULL, NULL, g_object_unref, NULL);
}

static void
update_row (SitStackSidebar *self,
            SitStackPage    *page,
            SitWidget       *row)
{
  SitWidget *item;
  char *title;
  gboolean needs_attention;
  gboolean visible;

  g_object_get (page,
                "title", &title,
                "needs-attention", &needs_attention,
                "visible", &visible,
                NULL);

  item = sit_list_box_row_get_child (SIT_LIST_BOX_ROW (row));
  sit_label_set_text (SIT_LABEL (item), title);

  sit_widget_set_visible (row, visible && title != NULL);

  if (needs_attention)
    sit_widget_add_css_class (row, "needs-attention");
  else
    sit_widget_remove_css_class (row, "needs-attention");

  g_free (title);
}

static void
on_page_updated (SitStackPage    *page,
                 GParamSpec      *pspec,
                 SitStackSidebar *self)
{
  SitWidget *row;

  row = g_hash_table_lookup (self->rows, page);
  update_row (self, page, row);
}

static void
add_child (guint            position,
           SitStackSidebar *self)
{
  SitWidget *item;
  SitWidget *row;
  SitStackPage *page;

  /* Make a pretty item when we add kids */
  item = sit_label_new ("");
  sit_widget_set_halign (item, SIT_ALIGN_START);
  sit_widget_set_valign (item, SIT_ALIGN_CENTER);
  row = sit_list_box_row_new ();
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), item);

  sit_accessible_update_relation (SIT_ACCESSIBLE (row),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY,
                                  item,
                                  NULL,
                                  -1);

  page = g_list_model_get_item (G_LIST_MODEL (self->pages), position);
  update_row (self, page, row);

  sit_list_box_insert (SIT_LIST_BOX (self->list), row, -1);

  g_object_set_data (G_OBJECT (row), "child-index", GUINT_TO_POINTER (position));
  if (sit_selection_model_is_selected (self->pages, position))
    sit_list_box_select_row (self->list, SIT_LIST_BOX_ROW (row));
  else
    sit_list_box_unselect_row (self->list, SIT_LIST_BOX_ROW (row));

  g_signal_connect (page, "notify", G_CALLBACK (on_page_updated), self);

  g_hash_table_insert (self->rows, g_object_ref (page), row);

  g_object_unref (page);
}

static void
populate_sidebar (SitStackSidebar *self)
{
  guint i, n;

  n = g_list_model_get_n_items (G_LIST_MODEL (self->pages));
  for (i = 0; i < n; i++)
    add_child (i, self);
}

static void
clear_sidebar (SitStackSidebar *self)
{
  GHashTableIter iter;
  SitStackPage *page;
  SitWidget *row;

  g_hash_table_iter_init (&iter, self->rows);
  while (g_hash_table_iter_next (&iter, (gpointer *)&page, (gpointer *)&row))
    {
      g_signal_handlers_disconnect_by_func (page, on_page_updated, self);
      sit_list_box_remove (SIT_LIST_BOX (self->list), row);
      /* This will unref page, but it is safe now: */
      g_hash_table_iter_remove (&iter);
    }
}

static void
items_changed_cb (GListModel       *model,
                  guint             position,
                  guint             removed,
                  guint             added,
                  SitStackSidebar  *self)
{
  /* FIXME: we can do better */
  clear_sidebar (self);
  populate_sidebar (self);
}

static void
selection_changed_cb (SitSelectionModel *model,
                      guint              position,
                      guint              n_items,
                      SitStackSidebar   *self)
{
  guint i;

  for (i = position; i < position + n_items; i++)
    {
      SitStackPage *page;
      SitWidget *row;

      page = g_list_model_get_item (G_LIST_MODEL (self->pages), i);
      row = g_hash_table_lookup (self->rows, page);
      if (sit_selection_model_is_selected (self->pages, i))
        sit_list_box_select_row (self->list, SIT_LIST_BOX_ROW (row));
      else
        sit_list_box_unselect_row (self->list, SIT_LIST_BOX_ROW (row));
      g_object_unref (page);
    }
}

static void
set_stack (SitStackSidebar *self,
           SitStack        *stack)
{
  if (stack)
    {
      self->stack = g_object_ref (stack);
      self->pages = sit_stack_get_pages (stack);
      populate_sidebar (self);
      g_signal_connect (self->pages, "items-changed", G_CALLBACK (items_changed_cb), self);
      g_signal_connect (self->pages, "selection-changed", G_CALLBACK (selection_changed_cb), self);
    }
}

static void
unset_stack (SitStackSidebar *self)
{
  if (self->stack)
    {
      g_signal_handlers_disconnect_by_func (self->pages, items_changed_cb, self);
      g_signal_handlers_disconnect_by_func (self->pages, selection_changed_cb, self);
      clear_sidebar (self);
      g_clear_object (&self->stack);
      g_clear_object (&self->pages);
    }
}

static void
sit_stack_sidebar_dispose (GObject *object)
{
  SitStackSidebar *self = SIT_STACK_SIDEBAR (object);
  SitWidget *child;

  unset_stack (self);

  /* The scrolled window */
  child = sit_widget_get_first_child (SIT_WIDGET (self));
  if (child)
    {
      sit_widget_unparent (child);
      self->list = NULL;
    }

  G_OBJECT_CLASS (sit_stack_sidebar_parent_class)->dispose (object);
}

static void
sit_stack_sidebar_finalize (GObject *object)
{
  SitStackSidebar *self = SIT_STACK_SIDEBAR (object);

  g_hash_table_destroy (self->rows);

  G_OBJECT_CLASS (sit_stack_sidebar_parent_class)->finalize (object);
}

static void
sit_stack_sidebar_class_init (SitStackSidebarClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_stack_sidebar_dispose;
  object_class->finalize = sit_stack_sidebar_finalize;
  object_class->set_property = sit_stack_sidebar_set_property;
  object_class->get_property = sit_stack_sidebar_get_property;

   /**
   * SitStackSidebar:stack:
   *
   * The stack.
   */
  obj_properties[PROP_STACK] =
      g_param_spec_object (I_("stack"), NULL, NULL,
                           SIT_TYPE_STACK,
                           G_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, N_PROPERTIES, obj_properties);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("stacksidebar"));
}

/**
 * sit_stack_sidebar_new:
 *
 * Creates a new `SitStackSidebar`.
 *
 * Returns: the new `SitStackSidebar`
 */
SitWidget *
sit_stack_sidebar_new (void)
{
  return SIT_WIDGET (g_object_new (SIT_TYPE_STACK_SIDEBAR, NULL));
}

/**
 * sit_stack_sidebar_set_stack:
 * @self: a `SitStackSidebar`
 * @stack: a `SitStack`
 *
 * Set the `SitStack` associated with this `SitStackSidebar`.
 *
 * The sidebar widget will automatically update according to
 * the order and items within the given `SitStack`.
 */
void
sit_stack_sidebar_set_stack (SitStackSidebar *self,
                             SitStack        *stack)
{
  g_return_if_fail (SIT_IS_STACK_SIDEBAR (self));
  g_return_if_fail (SIT_IS_STACK (stack) || stack == NULL);


  if (self->stack == stack)
    return;

  unset_stack (self);
  set_stack (self, stack);

  sit_widget_queue_resize (SIT_WIDGET (self));

  g_object_notify (G_OBJECT (self), "stack");
}

/**
 * sit_stack_sidebar_get_stack:
 * @self: a `SitStackSidebar`
 *
 * Retrieves the stack.
 *
 * Returns: (nullable) (transfer none): the associated `SitStack` or
 *   %NULL if none has been set explicitly
 */
SitStack *
sit_stack_sidebar_get_stack (SitStackSidebar *self)
{
  g_return_val_if_fail (SIT_IS_STACK_SIDEBAR (self), NULL);

  return SIT_STACK (self->stack);
}
