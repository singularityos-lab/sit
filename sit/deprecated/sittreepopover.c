/*
 * Copyright © 2019 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the licence, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Matthias Clasen
 */

#include "config.h"

#include "sittreepopoverprivate.h"

#include "sittreemodel.h"
#include "sitcellarea.h"
#include "sitcelllayout.h"
#include "sitcellview.h"
#include "sitprivate.h"
#include "sitgizmoprivate.h"
#include "sitwidgetprivate.h"
#include "sitbuiltiniconprivate.h"
#include "sitscrolledwindow.h"
#include "sitviewport.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

// TODO
// positioning + sizing

struct _SitTreePopover
{
  SitPopover parent_instance;

  SitTreeModel *model;

  SitCellArea *area;
  SitCellAreaContext *context;

  gulong size_changed_id;
  gulong row_inserted_id;
  gulong row_deleted_id;
  gulong row_changed_id;
  gulong row_reordered_id;
  gulong apply_attributes_id;

  SitTreeViewRowSeparatorFunc row_separator_func;
  gpointer                    row_separator_data;
  GDestroyNotify              row_separator_destroy;

  SitWidget *active_item;
};

enum {
  PROP_0,
  PROP_MODEL,
  PROP_CELL_AREA,

  NUM_PROPERTIES
};

enum {
  MENU_ACTIVATE,
  NUM_SIGNALS
};

static guint signals[NUM_SIGNALS];

static void sit_tree_popover_cell_layout_init (SitCellLayoutIface  *iface);
static void sit_tree_popover_set_area (SitTreePopover *popover,
                                       SitCellArea    *area);
static void rebuild_menu (SitTreePopover *popover);
static void context_size_changed_cb (SitCellAreaContext *context,
                                     GParamSpec         *pspec,
                                     SitWidget          *popover);
static SitWidget * sit_tree_popover_create_item (SitTreePopover *popover,
                                                 SitTreePath    *path,
                                                 SitTreeIter    *iter,
                                                 gboolean        header_item);
static SitWidget * sit_tree_popover_get_path_item (SitTreePopover *popover,
                                                   SitTreePath    *search);
static void sit_tree_popover_set_active_item (SitTreePopover *popover,
                                              SitWidget      *item);

G_DEFINE_TYPE_WITH_CODE (SitTreePopover, sit_tree_popover, SIT_TYPE_POPOVER,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_CELL_LAYOUT,
                                                sit_tree_popover_cell_layout_init));

static void
sit_tree_popover_constructed (GObject *object)
{
  SitTreePopover *popover = SIT_TREE_POPOVER (object);

  G_OBJECT_CLASS (sit_tree_popover_parent_class)->constructed (object);

  if (!popover->area)
    {
      SitCellArea *area = sit_cell_area_box_new ();
      sit_tree_popover_set_area (popover, area);
    }

  popover->context = sit_cell_area_create_context (popover->area);

  popover->size_changed_id = g_signal_connect (popover->context, "notify",
                                               G_CALLBACK (context_size_changed_cb), popover);
}

static void
sit_tree_popover_dispose (GObject *object)
{
  SitTreePopover *popover = SIT_TREE_POPOVER (object);

  sit_tree_popover_set_model (popover, NULL);
  sit_tree_popover_set_area (popover, NULL);

  if (popover->context)
    {
      g_signal_handler_disconnect (popover->context, popover->size_changed_id);
      popover->size_changed_id = 0;

      g_clear_object (&popover->context);
    }

  G_OBJECT_CLASS (sit_tree_popover_parent_class)->dispose (object);
}

static void
sit_tree_popover_finalize (GObject *object)
{
  SitTreePopover *popover = SIT_TREE_POPOVER (object);

  if (popover->row_separator_destroy)
    popover->row_separator_destroy (popover->row_separator_data);

  G_OBJECT_CLASS (sit_tree_popover_parent_class)->finalize (object);
}

static void
sit_tree_popover_set_property (GObject      *object,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitTreePopover *popover = SIT_TREE_POPOVER (object);

  switch (prop_id)
    {
    case PROP_MODEL:
      sit_tree_popover_set_model (popover, g_value_get_object (value));
      break;

    case PROP_CELL_AREA:
      sit_tree_popover_set_area (popover, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_tree_popover_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitTreePopover *popover = SIT_TREE_POPOVER (object);

  switch (prop_id)
    {
    case PROP_MODEL:
      g_value_set_object (value, popover->model);
      break;

    case PROP_CELL_AREA:
      g_value_set_object (value, popover->area);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_tree_popover_class_init (SitTreePopoverClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->constructed  = sit_tree_popover_constructed;
  object_class->dispose = sit_tree_popover_dispose;
  object_class->finalize = sit_tree_popover_finalize;
  object_class->set_property = sit_tree_popover_set_property;
  object_class->get_property = sit_tree_popover_get_property;

  g_object_class_install_property (object_class,
                                   PROP_MODEL,
                                   g_param_spec_object ("model", NULL, NULL,
                                                        SIT_TYPE_TREE_MODEL,
                                                        SIT_PARAM_READWRITE));

  g_object_class_install_property (object_class,
                                   PROP_CELL_AREA,
                                   g_param_spec_object ("cell-area", NULL, NULL,
                                                        SIT_TYPE_CELL_AREA,
                                                        SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));

  signals[MENU_ACTIVATE] =
    g_signal_new (I_("menu-activate"),
                  G_OBJECT_CLASS_TYPE (object_class),
                  G_SIGNAL_RUN_FIRST,
                  0,
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1, G_TYPE_STRING);
}

static SitWidget *
sit_tree_popover_get_stack (SitTreePopover *popover)
{
  SitWidget *sw = sit_popover_get_child (SIT_POPOVER (popover));
  SitWidget *vp = sit_scrolled_window_get_child (SIT_SCROLLED_WINDOW (sw));
  SitWidget *stack = sit_viewport_get_child (SIT_VIEWPORT (vp));

  return stack;
}

static void
sit_tree_popover_add_submenu (SitTreePopover *popover,
                              SitWidget      *submenu,
                              const char     *name)
{
  SitWidget *stack = sit_tree_popover_get_stack (popover);
  sit_stack_add_named (SIT_STACK (stack), submenu, name);
}

static SitWidget *
sit_tree_popover_get_submenu (SitTreePopover *popover,
                              const char     *name)
{
  SitWidget *stack = sit_tree_popover_get_stack (popover);
  return sit_stack_get_child_by_name (SIT_STACK (stack), name);
}

void
sit_tree_popover_open_submenu (SitTreePopover *popover,
                               const char     *name)
{
  SitWidget *stack = sit_tree_popover_get_stack (popover);
  sit_stack_set_visible_child_name (SIT_STACK (stack), name);
}

static void
sit_tree_popover_init (SitTreePopover *popover)
{
  SitWidget *sw;
  SitWidget *stack;

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (sw), SIT_POLICY_NEVER, SIT_POLICY_AUTOMATIC);
  sit_scrolled_window_set_propagate_natural_width (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_scrolled_window_set_propagate_natural_height (SIT_SCROLLED_WINDOW (sw), TRUE);
  sit_popover_set_child (SIT_POPOVER (popover), sw);

  stack = sit_stack_new ();
  sit_stack_set_vhomogeneous (SIT_STACK (stack), FALSE);
  sit_stack_set_transition_type (SIT_STACK (stack), SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
  sit_stack_set_interpolate_size (SIT_STACK (stack), TRUE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), stack);

  sit_widget_add_css_class (SIT_WIDGET (popover), "menu");
}

static SitCellArea *
sit_tree_popover_cell_layout_get_area (SitCellLayout *layout)
{
  return SIT_TREE_POPOVER (layout)->area;
}

static void
sit_tree_popover_cell_layout_init (SitCellLayoutIface  *iface)
{
  iface->get_area = sit_tree_popover_cell_layout_get_area;
}

static void
insert_at_position (SitBox    *box,
                    SitWidget *child,
                    int        position)
{
  SitWidget *sibling = NULL;

  if (position > 0)
    {
      int i;

      sibling = sit_widget_get_first_child (SIT_WIDGET (box));
      for (i = 1; i < position; i++)
        sibling = sit_widget_get_next_sibling (sibling);
    }

  sit_box_insert_child_after (box, child, sibling);
}

static SitWidget *
ensure_submenu (SitTreePopover *popover,
                SitTreePath    *path)
{
  SitWidget *box;
  char *name;

  if (path)
    name = sit_tree_path_to_string (path);
  else
    name = NULL;

  box = sit_tree_popover_get_submenu (popover, name ? name : "main");
  if (!box)
    {
      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_tree_popover_add_submenu (popover, box, name ? name : "main");
      if (path)
        {
          SitTreeIter iter;
          SitWidget *item;
          sit_tree_model_get_iter (popover->model, &iter, path);
          item = sit_tree_popover_create_item (popover, path, &iter, TRUE);
          sit_box_append (SIT_BOX (box), item);
          sit_box_append (SIT_BOX (box), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
        }

    }

  g_free (name);

  return box;
}

static void
row_inserted_cb (SitTreeModel   *model,
                 SitTreePath    *path,
                 SitTreeIter    *iter,
                 SitTreePopover *popover)
{
  int *indices, depth, index;
  SitWidget *item;
  SitWidget *box;

  indices = sit_tree_path_get_indices (path);
  depth = sit_tree_path_get_depth (path);
  index = indices[depth - 1];

  item = sit_tree_popover_create_item (popover, path, iter, FALSE);
  if (depth == 1)
    {
      box = ensure_submenu (popover, NULL);
      insert_at_position (SIT_BOX (box), item, index);
    }
  else
    {
      SitTreePath *ppath;

      ppath = sit_tree_path_copy (path);
      sit_tree_path_up (ppath);

      box = ensure_submenu (popover, ppath);
      insert_at_position (SIT_BOX (box), item, index + 2);

      sit_tree_path_free (ppath);
    }

  sit_cell_area_context_reset (popover->context);
}

static void
row_deleted_cb (SitTreeModel   *model,
                SitTreePath    *path,
                SitTreePopover *popover)
{
  SitWidget *item;

  item = sit_tree_popover_get_path_item (popover, path);

  if (item)
    {
      sit_widget_unparent (item);
      sit_cell_area_context_reset (popover->context);
    }
}

static void
row_changed_cb (SitTreeModel   *model,
                SitTreePath    *path,
                SitTreeIter    *iter,
                SitTreePopover *popover)
{
  gboolean is_separator = FALSE;
  SitWidget *item;
  int *indices, depth, index;

  item = sit_tree_popover_get_path_item (popover, path);

  if (!item)
    return;

  indices = sit_tree_path_get_indices (path);
  depth = sit_tree_path_get_depth (path);
  index = indices[depth - 1];

  if (popover->row_separator_func)
    is_separator = popover->row_separator_func (model, iter, popover->row_separator_data);

  if (is_separator != SIT_IS_SEPARATOR (item))
    {
      SitWidget *box = sit_widget_get_parent (item);

      sit_box_remove (SIT_BOX (box), item);

      item = sit_tree_popover_create_item (popover, path, iter, FALSE);

      if (depth == 1)
        insert_at_position (SIT_BOX (box), item, index);
      else
        insert_at_position (SIT_BOX (box), item, index + 2);
    }
}

static void
row_reordered_cb (SitTreeModel   *model,
                  SitTreePath    *path,
                  SitTreeIter    *iter,
                  int            *new_order,
                  SitTreePopover *popover)
{
  rebuild_menu (popover);
}

static void
context_size_changed_cb (SitCellAreaContext *context,
                         GParamSpec         *pspec,
                         SitWidget          *popover)
{
  if (!strcmp (pspec->name, "minimum-width") ||
      !strcmp (pspec->name, "natural-width") ||
      !strcmp (pspec->name, "minimum-height") ||
      !strcmp (pspec->name, "natural-height"))
    sit_widget_queue_resize (popover);
}

static gboolean
area_is_sensitive (SitCellArea *area)
{
  GList    *cells, *list;
  gboolean  sensitive = FALSE;

  cells = sit_cell_layout_get_cells (SIT_CELL_LAYOUT (area));

  for (list = cells; list; list = list->next)
    {
      g_object_get (list->data, "sensitive", &sensitive, NULL);

      if (sensitive)
        break;
    }
  g_list_free (cells);

  return sensitive;
}

static SitWidget *
sit_tree_popover_get_path_item (SitTreePopover *popover,
                                SitTreePath    *search)
{
  SitWidget *stack = sit_tree_popover_get_stack (popover);
  SitWidget *item = NULL;
  SitWidget *stackchild;
  SitWidget *child;

  for (stackchild = sit_widget_get_first_child (stack);
       stackchild != NULL;
       stackchild = sit_widget_get_next_sibling (stackchild))
    {
      for (child = sit_widget_get_first_child (stackchild);
           !item && child;
           child = sit_widget_get_next_sibling (child))
        {
          SitTreePath *path  = NULL;

          if (SIT_IS_SEPARATOR (child))
            {
              SitTreeRowReference *row = g_object_get_data (G_OBJECT (child), "sit-tree-path");

              if (row)
                {
                  path = sit_tree_row_reference_get_path (row);
                  if (!path)
                    item = child;
                }
            }
          else
            {
              SitWidget *view = SIT_WIDGET (g_object_get_data (G_OBJECT (child), "view"));

              path = sit_cell_view_get_displayed_row (SIT_CELL_VIEW (view));

              if (!path)
                item = child;
             }

           if (path)
             {
               if (sit_tree_path_compare (search, path) == 0)
                 item = child;
               sit_tree_path_free (path);
             }
        }
    }

  return item;
}

static void
area_apply_attributes_cb (SitCellArea    *area,
                          SitTreeModel   *tree_model,
                          SitTreeIter    *iter,
                          gboolean       is_expander,
                          gboolean       is_expanded,
                          SitTreePopover *popover)
{
  SitTreePath*path;
  SitWidget *item;
  gboolean sensitive;
  SitTreeIter dummy;
  gboolean has_submenu = FALSE;

  if (sit_tree_model_iter_children (popover->model, &dummy, iter))
    has_submenu = TRUE;

  path = sit_tree_model_get_path (tree_model, iter);
  item = sit_tree_popover_get_path_item (popover, path);

  if (item)
    {
      sensitive = area_is_sensitive (popover->area);
      sit_widget_set_sensitive (item, sensitive || has_submenu);
    }

  sit_tree_path_free (path);
}

static void
sit_tree_popover_set_area (SitTreePopover *popover,
                           SitCellArea    *area)
{
  if (popover->area)
    {
      g_signal_handler_disconnect (popover->area, popover->apply_attributes_id);
      popover->apply_attributes_id = 0;
      g_clear_object (&popover->area);
    }

  popover->area = area;

  if (popover->area)
    {
      g_object_ref_sink (popover->area);
      popover->apply_attributes_id = g_signal_connect (popover->area, "apply-attributes",
                                                       G_CALLBACK (area_apply_attributes_cb), popover);
    }
}

static void
activate_item (SitWidget      *item,
               SitTreePopover *popover)
{
  SitCellView *view;
  SitTreePath *path;
  char *path_str;
  gboolean is_header = FALSE;
  gboolean has_submenu = FALSE;

  is_header = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (item), "is-header"));

  view = SIT_CELL_VIEW (g_object_get_data (G_OBJECT (item), "view"));

  path = sit_cell_view_get_displayed_row (view);

  if (is_header)
    {
      sit_tree_path_up (path);
    }
  else
    {
      SitTreeIter iter;
      SitTreeIter dummy;

      sit_tree_model_get_iter (popover->model, &iter, path);
      if (sit_tree_model_iter_children (popover->model, &dummy, &iter))
        has_submenu = TRUE;
    }

  path_str = sit_tree_path_to_string (path);

  if (is_header || has_submenu)
    {
      sit_tree_popover_open_submenu (popover, path_str ? path_str : "main");
    }
  else
    {
      g_signal_emit (popover, signals[MENU_ACTIVATE], 0, path_str);
      sit_popover_popdown (SIT_POPOVER (popover));
    }

  g_free (path_str);
  sit_tree_path_free (path);
}

static void
item_activated_cb (SitGesture     *gesture,
                   guint           n_press,
                   double          x,
                   double          y,
                   SitTreePopover *popover)
{
  SitWidget *item = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));
  activate_item (item, popover);
}

static void
enter_cb (SitEventController   *controller,
          double                x,
          double                y,
          SitTreePopover       *popover)
{
  SitWidget *item;
  item = sit_event_controller_get_widget (controller);

  sit_tree_popover_set_active_item (popover, item);
}

static void
enter_focus_cb (SitEventController   *controller,
                SitTreePopover       *popover)
{
  SitWidget *item = sit_event_controller_get_widget (controller);

  sit_tree_popover_set_active_item (popover, item);
}

static gboolean
activate_shortcut (SitWidget *widget,
                   GVariant  *args,
                   gpointer   user_data)
{
  activate_item (widget, user_data);
  return TRUE;
}

static SitWidget *
sit_tree_popover_create_item (SitTreePopover *popover,
                              SitTreePath    *path,
                              SitTreeIter    *iter,
                              gboolean        header_item)
{
  SitWidget *item, *view;
  gboolean is_separator = FALSE;

  if (popover->row_separator_func)
    is_separator = popover->row_separator_func (popover->model, iter, popover->row_separator_data);

  if (is_separator)
    {
      item = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      g_object_set_data_full (G_OBJECT (item), "sit-tree-path",
                                               sit_tree_row_reference_new (popover->model, path),
                                               (GDestroyNotify)sit_tree_row_reference_free);
    }
  else
    {
      SitEventController *controller;
      SitTreeIter dummy;
      gboolean has_submenu = FALSE;
      SitWidget *indicator;

      if (!header_item &&
          sit_tree_model_iter_children (popover->model, &dummy, iter))
        has_submenu = TRUE;

      view = sit_cell_view_new_with_context (popover->area, popover->context);
      sit_cell_view_set_model (SIT_CELL_VIEW (view), popover->model);
      sit_cell_view_set_displayed_row (SIT_CELL_VIEW (view), path);
      sit_widget_set_hexpand (view, TRUE);

      item = sit_gizmo_new ("modelbutton", NULL, NULL, NULL, NULL,
                            (SitGizmoFocusFunc)sit_widget_focus_self,
                            (SitGizmoGrabFocusFunc)sit_widget_grab_focus_self);
      sit_widget_set_layout_manager (item, sit_box_layout_new (SIT_ORIENTATION_HORIZONTAL));
      sit_widget_set_focusable (item, TRUE);
      sit_widget_add_css_class (item, "flat");

      if (header_item)
        {
          indicator = sit_builtin_icon_new ("arrow");
          sit_widget_add_css_class (indicator, "left");
          sit_widget_set_parent (indicator, item);
        }

      sit_widget_set_parent (view, item);

      indicator = sit_builtin_icon_new (has_submenu ? "arrow" : "none");
      sit_widget_add_css_class (indicator, "right");
      sit_widget_set_parent (indicator, item);

      controller = SIT_EVENT_CONTROLLER (sit_gesture_click_new ());
      g_signal_connect (controller, "pressed", G_CALLBACK (item_activated_cb), popover);
      sit_widget_add_controller (item, SIT_EVENT_CONTROLLER (controller));

      controller = sit_event_controller_motion_new ();
      g_signal_connect (controller, "enter", G_CALLBACK (enter_cb), popover);
      sit_widget_add_controller (item, controller);

      controller = sit_event_controller_focus_new ();
      g_signal_connect (controller, "enter", G_CALLBACK (enter_focus_cb), popover);
      sit_widget_add_controller (item, controller);

      {
        const guint activate_keyvals[] = { SIT_KEY_space, SIT_KEY_KP_Space,
                                           SIT_KEY_Return, SIT_KEY_ISO_Enter,
                                           SIT_KEY_KP_Enter };
        SitShortcutTrigger *trigger;
        SitShortcut *shortcut;

        trigger = g_object_ref (sit_never_trigger_get ());
        for (int i = 0; i < G_N_ELEMENTS (activate_keyvals); i++)
          trigger = sit_alternative_trigger_new (sit_keyval_trigger_new (activate_keyvals[i], 0), trigger);

        shortcut = sit_shortcut_new (trigger, sit_callback_action_new (activate_shortcut, popover, NULL));
        controller = sit_shortcut_controller_new ();
        sit_shortcut_controller_add_shortcut (SIT_SHORTCUT_CONTROLLER (controller), shortcut);
        sit_widget_add_controller (item, controller);
      }

      g_object_set_data (G_OBJECT (item), "is-header", GINT_TO_POINTER (header_item));
      g_object_set_data (G_OBJECT (item), "view", view);
    }

  return item;
}

static void
populate (SitTreePopover *popover,
          SitTreeIter    *parent)
{
  SitTreeIter iter;
  gboolean valid = FALSE;

  if (!popover->model)
    return;

  valid = sit_tree_model_iter_children (popover->model, &iter, parent);

  while (valid)
    {
      SitTreePath *path;

      path = sit_tree_model_get_path (popover->model, &iter);
      row_inserted_cb (popover->model, path, &iter, popover);

      populate (popover, &iter);

      valid = sit_tree_model_iter_next (popover->model, &iter);
      sit_tree_path_free (path);
    }
}

static void
sit_tree_popover_populate (SitTreePopover *popover)
{
  populate (popover, NULL);
}

static void
rebuild_menu (SitTreePopover *popover)
{
  SitWidget *stack;
  SitWidget *child;

  stack = sit_tree_popover_get_stack (popover);
  while ((child = sit_widget_get_first_child (stack)))
    sit_stack_remove (SIT_STACK (stack), child);

  if (popover->model)
    sit_tree_popover_populate (popover);
}

void
sit_tree_popover_set_model (SitTreePopover *popover,
                            SitTreeModel   *model)
{
  if (popover->model == model)
    return;

  if (popover->model)
    {
      g_signal_handler_disconnect (popover->model, popover->row_inserted_id);
      g_signal_handler_disconnect (popover->model, popover->row_deleted_id);
      g_signal_handler_disconnect (popover->model, popover->row_changed_id);
      g_signal_handler_disconnect (popover->model, popover->row_reordered_id);
      popover->row_inserted_id  = 0;
      popover->row_deleted_id = 0;
      popover->row_changed_id = 0;
      popover->row_reordered_id = 0;

      g_object_unref (popover->model);
    }

  popover->model = model;

  if (popover->model)
    {
      g_object_ref (popover->model);

      popover->row_inserted_id = g_signal_connect (popover->model, "row-inserted",
                                                   G_CALLBACK (row_inserted_cb), popover);
      popover->row_deleted_id = g_signal_connect (popover->model, "row-deleted",
                                                  G_CALLBACK (row_deleted_cb), popover);
      popover->row_changed_id = g_signal_connect (popover->model, "row-changed",
                                                  G_CALLBACK (row_changed_cb), popover);
      popover->row_reordered_id = g_signal_connect (popover->model, "rows-reordered",
                                                    G_CALLBACK (row_reordered_cb), popover);
    }

  rebuild_menu (popover);
}

void
sit_tree_popover_set_row_separator_func (SitTreePopover              *popover,
                                         SitTreeViewRowSeparatorFunc  func,
                                         gpointer                     data,
                                         GDestroyNotify               destroy)
{
  if (popover->row_separator_destroy)
    popover->row_separator_destroy (popover->row_separator_data);

  popover->row_separator_func = func;
  popover->row_separator_data = data;
  popover->row_separator_destroy = destroy;

  rebuild_menu (popover);
}

static void
sit_tree_popover_set_active_item (SitTreePopover *popover,
                                  SitWidget      *item)
{
  if (popover->active_item == item)
    return;

  if (popover->active_item)
    {
      sit_widget_unset_state_flags (popover->active_item, SIT_STATE_FLAG_SELECTED);
      g_object_remove_weak_pointer (G_OBJECT (popover->active_item), (gpointer *)&popover->active_item);
    }

  popover->active_item = item;

  if (popover->active_item)
    {
      g_object_add_weak_pointer (G_OBJECT (popover->active_item), (gpointer *)&popover->active_item);
      sit_widget_set_state_flags (popover->active_item, SIT_STATE_FLAG_SELECTED, FALSE);
    }
}

void
sit_tree_popover_set_active (SitTreePopover *popover,
                             int             item)
{
  SitWidget *box;
  SitWidget *child;
  int pos;

  if (item == -1)
    {
      sit_tree_popover_set_active_item (popover, NULL);
      return;
    }

  box = sit_tree_popover_get_submenu (popover, "main");
  if (!box)
    return;

  for (child = sit_widget_get_first_child (box), pos = 0;
       child;
       child = sit_widget_get_next_sibling (child), pos++)
    {
      if (pos == item)
        {
          sit_tree_popover_set_active_item (popover, child);
          break;
        }
    }
}

