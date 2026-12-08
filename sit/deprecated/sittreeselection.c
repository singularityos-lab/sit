/* sittreeselection.h
 * Copyright (C) 2000  Red Hat, Inc.,  Jonathan Blandford <jrb@redhat.com>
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
#include <string.h>
#include "sittreeselection.h"
#include "sittreeprivate.h"
#include "sittreerbtreeprivate.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"


G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitTreeSelection:
 *
 * The selection object for SitTreeView
 *
 * The `SitTreeSelection` object is a helper object to manage the selection
 * for a `SitTreeView` widget.  The `SitTreeSelection` object is
 * automatically created when a new `SitTreeView` widget is created, and
 * cannot exist independently of this widget.  The primary reason the
 * `SitTreeSelection` objects exists is for cleanliness of code and API.
 * That is, there is no conceptual reason all these functions could not be
 * methods on the `SitTreeView` widget instead of a separate function.
 *
 * The `SitTreeSelection` object is gotten from a `SitTreeView` by calling
 * sit_tree_view_get_selection().  It can be manipulated to check the
 * selection status of the tree, as well as select and deselect individual
 * rows.  Selection is done completely view side.  As a result, multiple
 * views of the same model can have completely different selections.
 * Additionally, you cannot change the selection of a row on the model that
 * is not currently displayed by the view without expanding its parents
 * first.
 *
 * One of the important things to remember when monitoring the selection of
 * a view is that the `SitTreeSelection`::changed signal is mostly a hint.
 * That is, it may only emit one signal when a range of rows is selected.
 * Additionally, it may on occasion emit a `SitTreeSelection`::changed signal
 * when nothing has happened (mostly as a result of programmers calling
 * select_row on an already selected row).
 *
 * Deprecated: 4.10: Use [iface@Sit.SelectionModel] instead
 */

typedef struct _SitTreeSelectionClass   SitTreeSelectionClass;

struct _SitTreeSelection
{
  GObject parent;

  SitTreeView *tree_view;
  SitSelectionMode type;
  SitTreeSelectionFunc user_func;
  gpointer user_data;
  GDestroyNotify destroy;
};

struct _SitTreeSelectionClass
{
  GObjectClass parent_class;

  void (* changed) (SitTreeSelection *selection);
};

static void sit_tree_selection_finalize          (GObject               *object);
static int  sit_tree_selection_real_select_all   (SitTreeSelection      *selection);
static int  sit_tree_selection_real_unselect_all (SitTreeSelection      *selection);
static int  sit_tree_selection_real_select_node  (SitTreeSelection      *selection,
						  SitTreeRBTree         *tree,
						  SitTreeRBNode         *node,
						  gboolean               select);
static void sit_tree_selection_set_property      (GObject               *object,
                                                  guint                  prop_id,
                                                  const GValue          *value,
                                                  GParamSpec            *pspec);
static void sit_tree_selection_get_property      (GObject               *object,
                                                  guint                  prop_id,
                                                  GValue                *value,
                                                  GParamSpec            *pspec);

enum
{
  PROP_0,
  PROP_MODE,
  N_PROPERTIES
};

enum
{
  CHANGED,
  LAST_SIGNAL
};

static GParamSpec *properties[N_PROPERTIES];
static guint tree_selection_signals [LAST_SIGNAL] = { 0 };

G_DEFINE_TYPE(SitTreeSelection, sit_tree_selection, G_TYPE_OBJECT)

static void
sit_tree_selection_class_init (SitTreeSelectionClass *class)
{
  GObjectClass *object_class;

  object_class = (GObjectClass*) class;

  object_class->finalize = sit_tree_selection_finalize;
  object_class->set_property = sit_tree_selection_set_property;
  object_class->get_property = sit_tree_selection_get_property;
  class->changed = NULL;

  /* Properties */

  /**
   * SitTreeSelection:mode:
   *
   * Selection mode.
   * See sit_tree_selection_set_mode() for more information on this property.
   */
  properties[PROP_MODE] = g_param_spec_enum ("mode", NULL, NULL,
                                             SIT_TYPE_SELECTION_MODE,
                                             SIT_SELECTION_SINGLE,
                                             SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /* Install all properties */
  g_object_class_install_properties (object_class, N_PROPERTIES, properties);

  /* Signals */

  /**
   * SitTreeSelection::changed:
   * @treeselection: the object which received the signal.
   *
   * Emitted whenever the selection has (possibly) changed. Please note that
   * this signal is mostly a hint.  It may only be emitted once when a range
   * of rows are selected, and it may occasionally be emitted when nothing
   * has happened.
   */
  tree_selection_signals[CHANGED] =
    g_signal_new (I_("changed"),
		  G_OBJECT_CLASS_TYPE (object_class),
		  G_SIGNAL_RUN_FIRST,
		  G_STRUCT_OFFSET (SitTreeSelectionClass, changed),
		  NULL, NULL,
		  NULL,
		  G_TYPE_NONE, 0);
}

static void
sit_tree_selection_init (SitTreeSelection *selection)
{
  selection->type = SIT_SELECTION_SINGLE;
}

static void
sit_tree_selection_finalize (GObject *object)
{
  SitTreeSelection *selection = SIT_TREE_SELECTION (object);

  if (selection->destroy)
    selection->destroy (selection->user_data);

  /* chain parent_class' handler */
  G_OBJECT_CLASS (sit_tree_selection_parent_class)->finalize (object);
}

static void
sit_tree_selection_set_property (GObject *object,
                                 guint prop_id,
                                 const GValue *value,
                                 GParamSpec *pspec)
{
  g_return_if_fail (SIT_IS_TREE_SELECTION (object));

  switch (prop_id)
    {
      case PROP_MODE:
        sit_tree_selection_set_mode (SIT_TREE_SELECTION (object), g_value_get_enum (value));
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
        break;
    }
}

static void
sit_tree_selection_get_property (GObject *object,
                                 guint prop_id,
                                 GValue *value,
                                 GParamSpec *pspec)
{
  g_return_if_fail (SIT_IS_TREE_SELECTION (object));

  switch (prop_id)
    {
      case PROP_MODE:
        g_value_set_enum (value, sit_tree_selection_get_mode (SIT_TREE_SELECTION (object)));
        break;
      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
        break;
    }
}

/**
 * _sit_tree_selection_new:
 *
 * Creates a new `SitTreeSelection` object.  This function should not be invoked,
 * as each `SitTreeView` will create its own `SitTreeSelection`.
 *
 * Returns: A newly created `SitTreeSelection` object.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
SitTreeSelection*
_sit_tree_selection_new (void)
{
  SitTreeSelection *selection;

  selection = g_object_new (SIT_TYPE_TREE_SELECTION, NULL);

  return selection;
}

/**
 * _sit_tree_selection_new_with_tree_view:
 * @tree_view: The `SitTreeView`.
 *
 * Creates a new `SitTreeSelection` object.  This function should not be invoked,
 * as each `SitTreeView` will create its own `SitTreeSelection`.
 *
 * Returns: A newly created `SitTreeSelection` object.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
SitTreeSelection*
_sit_tree_selection_new_with_tree_view (SitTreeView *tree_view)
{
  SitTreeSelection *selection;

  g_return_val_if_fail (SIT_IS_TREE_VIEW (tree_view), NULL);

  selection = _sit_tree_selection_new ();
  _sit_tree_selection_set_tree_view (selection, tree_view);

  return selection;
}

/**
 * _sit_tree_selection_set_tree_view:
 * @selection: A `SitTreeSelection`.
 * @tree_view: The `SitTreeView`.
 *
 * Sets the `SitTreeView` of @selection.  This function should not be invoked, as
 * it is used internally by `SitTreeView`.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
_sit_tree_selection_set_tree_view (SitTreeSelection *selection,
                                   SitTreeView      *tree_view)
{

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  if (tree_view != NULL)
    g_return_if_fail (SIT_IS_TREE_VIEW (tree_view));

  selection->tree_view = tree_view;
}

/**
 * sit_tree_selection_set_mode:
 * @selection: A `SitTreeSelection`.
 * @type: The selection mode
 *
 * Sets the selection mode of the @selection.  If the previous type was
 * %SIT_SELECTION_MULTIPLE, then the anchor is kept selected, if it was
 * previously selected.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_set_mode (SitTreeSelection *selection,
			     SitSelectionMode  type)
{
  SitTreeSelectionFunc tmp_func;

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));

  if (selection->type == type)
    return;

  if (type == SIT_SELECTION_NONE)
    {
      /* We do this so that we unconditionally unset all rows
       */
      tmp_func = selection->user_func;
      selection->user_func = NULL;
      sit_tree_selection_unselect_all (selection);
      selection->user_func = tmp_func;

      _sit_tree_view_set_anchor_path (selection->tree_view, NULL);
    }
  else if (type == SIT_SELECTION_SINGLE ||
	   type == SIT_SELECTION_BROWSE)
    {
      SitTreeRBTree *tree = NULL;
      SitTreeRBNode *node = NULL;
      int selected = FALSE;
      SitTreePath *anchor_path = NULL;

      anchor_path = _sit_tree_view_get_anchor_path (selection->tree_view);

      if (anchor_path)
	{
	  _sit_tree_view_find_node (selection->tree_view,
				    anchor_path,
				    &tree,
				    &node);

	  if (node && SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
	    selected = TRUE;
	}

      /* We do this so that we unconditionally unset all rows
       */
      tmp_func = selection->user_func;
      selection->user_func = NULL;
      sit_tree_selection_unselect_all (selection);
      selection->user_func = tmp_func;

      if (node && selected)
	_sit_tree_selection_internal_select_node (selection,
						  node,
						  tree,
						  anchor_path,
                                                  0,
						  FALSE);
      if (anchor_path)
	sit_tree_path_free (anchor_path);
    }

  selection->type = type;

  g_object_notify_by_pspec (G_OBJECT (selection), properties[PROP_MODE]);
}

/**
 * sit_tree_selection_get_mode:
 * @selection: a `SitTreeSelection`
 *
 * Gets the selection mode for @selection. See
 * sit_tree_selection_set_mode().
 *
 * Returns: the current selection mode
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
SitSelectionMode
sit_tree_selection_get_mode (SitTreeSelection *selection)
{
  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), SIT_SELECTION_SINGLE);

  return selection->type;
}

/**
 * sit_tree_selection_set_select_function:
 * @selection: A `SitTreeSelection`.
 * @func: (nullable): The selection function. May be %NULL
 * @data: The selection function’s data. May be %NULL
 * @destroy: The destroy function for user data.  May be %NULL
 *
 * Sets the selection function.
 *
 * If set, this function is called before any node is selected or unselected,
 * giving some control over which nodes are selected. The select function
 * should return %TRUE if the state of the node may be toggled, and %FALSE
 * if the state of the node should be left unchanged.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 */
void
sit_tree_selection_set_select_function (SitTreeSelection     *selection,
					SitTreeSelectionFunc  func,
					gpointer              data,
					GDestroyNotify        destroy)
{

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));

  if (selection->destroy)
    selection->destroy (selection->user_data);

  selection->user_func = func;
  selection->user_data = data;
  selection->destroy = destroy;
}

/**
 * sit_tree_selection_get_select_function: (skip)
 * @selection: A `SitTreeSelection`.
 *
 * Returns the current selection function.
 *
 * Returns: The function.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
SitTreeSelectionFunc
sit_tree_selection_get_select_function (SitTreeSelection *selection)
{
  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), NULL);

  return selection->user_func;
}

/**
 * sit_tree_selection_get_user_data: (skip)
 * @selection: A `SitTreeSelection`.
 *
 * Returns the user data for the selection function.
 *
 * Returns: The user data.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
gpointer
sit_tree_selection_get_user_data (SitTreeSelection *selection)
{
  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), NULL);

  return selection->user_data;
}

/**
 * sit_tree_selection_get_tree_view:
 * @selection: A `SitTreeSelection`
 *
 * Returns the tree view associated with @selection.
 *
 * Returns: (transfer none): A `SitTreeView`
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
SitTreeView *
sit_tree_selection_get_tree_view (SitTreeSelection *selection)
{
  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), NULL);

  return selection->tree_view;
}

/**
 * sit_tree_selection_get_selected:
 * @selection: A `SitTreeSelection`.
 * @model: (out) (optional) (transfer none): A pointer to set to the `SitTreeModel`
 * @iter: (out) (optional): The `SitTreeIter`
 *
 * Sets @iter to the currently selected node if @selection is set to
 * %SIT_SELECTION_SINGLE or %SIT_SELECTION_BROWSE.  @iter may be NULL if you
 * just want to test if @selection has any selected nodes.  @model is filled
 * with the current model as a convenience.  This function will not work if you
 * use @selection is %SIT_SELECTION_MULTIPLE.
 *
 * Returns: TRUE, if there is a selected node.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
gboolean
sit_tree_selection_get_selected (SitTreeSelection  *selection,
				 SitTreeModel     **model,
				 SitTreeIter       *iter)
{
  SitTreeRBTree *tree;
  SitTreeRBNode *node;
  SitTreePath *anchor_path;
  gboolean retval = FALSE;
  gboolean found_node;

  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), FALSE);
  g_return_val_if_fail (selection->type != SIT_SELECTION_MULTIPLE, FALSE);
  g_return_val_if_fail (selection->tree_view != NULL, FALSE);

  /* Clear the iter */
  if (iter)
    memset (iter, 0, sizeof (SitTreeIter));

  if (model)
    *model = sit_tree_view_get_model (selection->tree_view);

  anchor_path = _sit_tree_view_get_anchor_path (selection->tree_view);

  if (anchor_path == NULL)
    return FALSE;

  found_node = !_sit_tree_view_find_node (selection->tree_view,
                                          anchor_path,
                                          &tree,
                                          &node);

  if (found_node && SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
    {
      /* we only want to return the anchor if it exists in the rbtree and
       * is selected.
       */
      if (iter == NULL)
	retval = TRUE;
      else
        retval = sit_tree_model_get_iter (sit_tree_view_get_model (selection->tree_view),
                                          iter,
                                          anchor_path);
    }
  else
    {
      /* We don't want to return the anchor if it isn't actually selected.
       */
      retval = FALSE;
    }

  sit_tree_path_free (anchor_path);

  return retval;
}

/**
 * sit_tree_selection_get_selected_rows:
 * @selection: A `SitTreeSelection`.
 * @model: (out) (optional) (transfer none): A pointer to set to the `SitTreeModel`
 *
 * Creates a list of path of all selected rows. Additionally, if you are
 * planning on modifying the model after calling this function, you may
 * want to convert the returned list into a list of `SitTreeRowReference`s.
 * To do this, you can use sit_tree_row_reference_new().
 *
 * To free the return value, use:
 *
 * ```c
 * g_list_free_full (list, (GDestroyNotify) sit_tree_path_free);
 * ```
 *
 * Returns: (element-type SitTreePath) (transfer full): A `GList` containing a `SitTreePath` for each selected row.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
GList *
sit_tree_selection_get_selected_rows (SitTreeSelection   *selection,
                                      SitTreeModel      **model)
{
  GList *list = NULL;
  SitTreeRBTree *tree = NULL;
  SitTreeRBNode *node = NULL;
  SitTreePath *path;

  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), NULL);
  g_return_val_if_fail (selection->tree_view != NULL, NULL);

  if (model)
    *model = sit_tree_view_get_model (selection->tree_view);

  tree = _sit_tree_view_get_rbtree (selection->tree_view);

  if (tree == NULL || tree->root == NULL)
    return NULL;

  if (selection->type == SIT_SELECTION_NONE)
    return NULL;
  else if (selection->type != SIT_SELECTION_MULTIPLE)
    {
      SitTreeIter iter;

      if (sit_tree_selection_get_selected (selection, NULL, &iter))
        {
	  path = sit_tree_model_get_path (sit_tree_view_get_model (selection->tree_view), &iter);
	  list = g_list_append (list, path);

	  return list;
	}

      return NULL;
    }

  node = sit_tree_rbtree_first (tree);
  path = sit_tree_path_new_first ();

  while (node != NULL)
    {
      if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
	list = g_list_prepend (list, sit_tree_path_copy (path));

      if (node->children)
        {
	  tree = node->children;
          node = sit_tree_rbtree_first (tree);

	  sit_tree_path_append_index (path, 0);
	}
      else
        {
	  gboolean done = FALSE;

	  do
	    {
	      node = sit_tree_rbtree_next (tree, node);
	      if (node != NULL)
	        {
		  done = TRUE;
		  sit_tree_path_next (path);
		}
	      else
	        {
		  node = tree->parent_node;
		  tree = tree->parent_tree;

		  if (!tree)
		    {
		      sit_tree_path_free (path);

		      goto done;
		    }

		  sit_tree_path_up (path);
		}
	    }
	  while (!done);
	}
    }

  sit_tree_path_free (path);

 done:
  return g_list_reverse (list);
}

static void
sit_tree_selection_count_selected_rows_helper (SitTreeRBTree *tree,
                                               SitTreeRBNode *node,
                                               gpointer       data)
{
  int *count = (int *)data;

  g_return_if_fail (node != NULL);

  if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
    (*count)++;

  if (node->children)
    sit_tree_rbtree_traverse (node->children, node->children->root,
                              G_PRE_ORDER,
                              sit_tree_selection_count_selected_rows_helper, data);
}

/**
 * sit_tree_selection_count_selected_rows:
 * @selection: A `SitTreeSelection`.
 *
 * Returns the number of rows that have been selected in @tree.
 *
 * Returns: The number of rows selected.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
int
sit_tree_selection_count_selected_rows (SitTreeSelection *selection)
{
  int count = 0;
  SitTreeRBTree *tree;

  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), 0);
  g_return_val_if_fail (selection->tree_view != NULL, 0);

  tree = _sit_tree_view_get_rbtree (selection->tree_view);

  if (tree == NULL || tree->root == NULL)
    return 0;

  if (selection->type == SIT_SELECTION_SINGLE ||
      selection->type == SIT_SELECTION_BROWSE)
    {
      if (sit_tree_selection_get_selected (selection, NULL, NULL))
        return 1;
      else
        return 0;
    }

  sit_tree_rbtree_traverse (tree, tree->root,
                            G_PRE_ORDER,
                            sit_tree_selection_count_selected_rows_helper,
                            &count);

  return count;
}

/* sit_tree_selection_selected_foreach helper */
static void
model_changed (gpointer data)
{
  gboolean *stop = (gboolean *)data;

  *stop = TRUE;
}

/**
 * sit_tree_selection_selected_foreach:
 * @selection: A `SitTreeSelection`.
 * @func: (scope call): The function to call for each selected node.
 * @data: user data to pass to the function.
 *
 * Calls a function for each selected node. Note that you cannot modify
 * the tree or selection from within this function. As a result,
 * sit_tree_selection_get_selected_rows() might be more useful.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_selected_foreach (SitTreeSelection            *selection,
				     SitTreeSelectionForeachFunc  func,
				     gpointer                     data)
{
  SitTreePath *path;
  SitTreeRBTree *tree;
  SitTreeRBNode *node;
  SitTreeIter iter;
  SitTreeModel *model;

  gulong inserted_id, deleted_id, reordered_id, changed_id;
  gboolean stop = FALSE;

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);

  tree = _sit_tree_view_get_rbtree (selection->tree_view);

  if (func == NULL || tree == NULL || tree->root == NULL)
    return;

  model = sit_tree_view_get_model (selection->tree_view);

  if (selection->type == SIT_SELECTION_SINGLE ||
      selection->type == SIT_SELECTION_BROWSE)
    {
      path = _sit_tree_view_get_anchor_path (selection->tree_view);

      if (path)
	{
	  sit_tree_model_get_iter (model, &iter, path);
	  (* func) (model, path, &iter, data);
	  sit_tree_path_free (path);
	}
      return;
    }

  node = sit_tree_rbtree_first (tree);

  g_object_ref (model);

  /* connect to signals to monitor changes in treemodel */
  inserted_id = g_signal_connect_swapped (model, "row-inserted",
					  G_CALLBACK (model_changed),
				          &stop);
  deleted_id = g_signal_connect_swapped (model, "row-deleted",
					 G_CALLBACK (model_changed),
				         &stop);
  reordered_id = g_signal_connect_swapped (model, "rows-reordered",
					   G_CALLBACK (model_changed),
				           &stop);
  changed_id = g_signal_connect_swapped (selection->tree_view, "notify::model",
					 G_CALLBACK (model_changed),
					 &stop);

  /* find the node internally */
  path = sit_tree_path_new_first ();

  while (node != NULL)
    {
      if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
        {
          sit_tree_model_get_iter (model, &iter, path);
	  (* func) (model, path, &iter, data);
        }

      if (stop)
	goto out;

      if (node->children)
	{
	  tree = node->children;
          node = sit_tree_rbtree_first (tree);

	  sit_tree_path_append_index (path, 0);
	}
      else
	{
	  gboolean done = FALSE;

	  do
	    {
	      node = sit_tree_rbtree_next (tree, node);
	      if (node != NULL)
		{
		  done = TRUE;
		  sit_tree_path_next (path);
		}
	      else
		{
		  node = tree->parent_node;
		  tree = tree->parent_tree;

		  if (tree == NULL)
		    {
		      /* we've run out of tree */
		      /* We're done with this function */

		      goto out;
		    }

		  sit_tree_path_up (path);
		}
	    }
	  while (!done);
	}
    }

out:
  if (path)
    sit_tree_path_free (path);

  g_signal_handler_disconnect (model, inserted_id);
  g_signal_handler_disconnect (model, deleted_id);
  g_signal_handler_disconnect (model, reordered_id);
  g_signal_handler_disconnect (selection->tree_view, changed_id);
  g_object_unref (model);

  /* check if we have to spew a scary message */
  if (stop)
    g_warning ("The model has been modified from within sit_tree_selection_selected_foreach.\n"
	       "This function is for observing the selections of the tree only.  If\n"
	       "you are trying to get all selected items from the tree, try using\n"
	       "sit_tree_selection_get_selected_rows instead.");
}

/**
 * sit_tree_selection_select_path:
 * @selection: A `SitTreeSelection`.
 * @path: The `SitTreePath` to be selected.
 *
 * Select the row at @path.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_select_path (SitTreeSelection *selection,
                                SitTreePath      *path)
{
  SitTreeRBNode *node;
  SitTreeRBTree *tree;
  gboolean ret;
  SitTreeSelectMode mode = 0;

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);
  g_return_if_fail (path != NULL);

  ret = _sit_tree_view_find_node (selection->tree_view,
				  path,
				  &tree,
				  &node);

  if (node == NULL || SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED) ||
      ret == TRUE)
    return;

  if (selection->type == SIT_SELECTION_MULTIPLE)
    mode = SIT_TREE_SELECT_MODE_TOGGLE;

  _sit_tree_selection_internal_select_node (selection,
					    node,
					    tree,
					    path,
                                            mode,
					    FALSE);
}

/**
 * sit_tree_selection_unselect_path:
 * @selection: A `SitTreeSelection`.
 * @path: The `SitTreePath` to be unselected.
 *
 * Unselects the row at @path.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_unselect_path (SitTreeSelection *selection,
				  SitTreePath      *path)
{
  SitTreeRBNode *node;
  SitTreeRBTree *tree;
  gboolean ret;

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);
  g_return_if_fail (path != NULL);

  ret = _sit_tree_view_find_node (selection->tree_view,
				  path,
				  &tree,
				  &node);

  if (node == NULL || !SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED) ||
      ret == TRUE)
    return;

  _sit_tree_selection_internal_select_node (selection,
					    node,
					    tree,
					    path,
                                            SIT_TREE_SELECT_MODE_TOGGLE,
					    TRUE);
}

/**
 * sit_tree_selection_select_iter:
 * @selection: A `SitTreeSelection`.
 * @iter: The `SitTreeIter` to be selected.
 *
 * Selects the specified iterator.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_select_iter (SitTreeSelection *selection,
				SitTreeIter      *iter)
{
  SitTreePath *path;
  SitTreeModel *model;

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);

  model = sit_tree_view_get_model (selection->tree_view);
  g_return_if_fail (model != NULL);
  g_return_if_fail (iter != NULL);

  path = sit_tree_model_get_path (model, iter);

  if (path == NULL)
    return;

  sit_tree_selection_select_path (selection, path);
  sit_tree_path_free (path);
}


/**
 * sit_tree_selection_unselect_iter:
 * @selection: A `SitTreeSelection`.
 * @iter: The `SitTreeIter` to be unselected.
 *
 * Unselects the specified iterator.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_unselect_iter (SitTreeSelection *selection,
				  SitTreeIter      *iter)
{
  SitTreePath *path;
  SitTreeModel *model;

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);

  model = sit_tree_view_get_model (selection->tree_view);
  g_return_if_fail (model != NULL);
  g_return_if_fail (iter != NULL);

  path = sit_tree_model_get_path (model, iter);

  if (path == NULL)
    return;

  sit_tree_selection_unselect_path (selection, path);
  sit_tree_path_free (path);
}

/**
 * sit_tree_selection_path_is_selected:
 * @selection: A `SitTreeSelection`.
 * @path: A `SitTreePath` to check selection on.
 *
 * Returns %TRUE if the row pointed to by @path is currently selected.  If @path
 * does not point to a valid location, %FALSE is returned
 *
 * Returns: %TRUE if @path is selected.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
gboolean
sit_tree_selection_path_is_selected (SitTreeSelection *selection,
				     SitTreePath      *path)
{
  SitTreeRBNode *node;
  SitTreeRBTree *tree;
  gboolean ret;

  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), FALSE);
  g_return_val_if_fail (path != NULL, FALSE);
  g_return_val_if_fail (selection->tree_view != NULL, FALSE);

  if (sit_tree_view_get_model (selection->tree_view) == NULL)
    return FALSE;

  ret = _sit_tree_view_find_node (selection->tree_view,
				  path,
				  &tree,
				  &node);

  if ((node == NULL) || !SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED) ||
      ret == TRUE)
    return FALSE;

  return TRUE;
}

/**
 * sit_tree_selection_iter_is_selected:
 * @selection: A `SitTreeSelection`
 * @iter: A valid `SitTreeIter`
 *
 * Returns %TRUE if the row at @iter is currently selected.
 *
 * Returns: %TRUE, if @iter is selected
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
gboolean
sit_tree_selection_iter_is_selected (SitTreeSelection *selection,
				     SitTreeIter      *iter)
{
  SitTreePath *path;
  SitTreeModel *model;
  gboolean retval;

  g_return_val_if_fail (SIT_IS_TREE_SELECTION (selection), FALSE);
  g_return_val_if_fail (iter != NULL, FALSE);
  g_return_val_if_fail (selection->tree_view != NULL, FALSE);

  model = sit_tree_view_get_model (selection->tree_view);
  g_return_val_if_fail (model != NULL, FALSE);

  path = sit_tree_model_get_path (model, iter);
  if (path == NULL)
    return FALSE;

  retval = sit_tree_selection_path_is_selected (selection, path);
  sit_tree_path_free (path);

  return retval;
}


/* Wish I was in python, right now... */
struct _TempTuple {
  SitTreeSelection *selection;
  int dirty;
};

static void
select_all_helper (SitTreeRBTree  *tree,
		   SitTreeRBNode  *node,
		   gpointer    data)
{
  struct _TempTuple *tuple = data;

  if (node->children)
    sit_tree_rbtree_traverse (node->children,
			  node->children->root,
			  G_PRE_ORDER,
			  select_all_helper,
			  data);
  if (!SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
    {
      tuple->dirty = sit_tree_selection_real_select_node (tuple->selection, tree, node, TRUE) || tuple->dirty;
    }
}


/* We have a real_{un,}select_all function that doesn't emit the signal, so we
 * can use it in other places without fear of the signal being emitted.
 */
static int
sit_tree_selection_real_select_all (SitTreeSelection *selection)
{
  struct _TempTuple *tuple;
  SitTreeRBTree *tree;

  tree = _sit_tree_view_get_rbtree (selection->tree_view);

  if (tree == NULL)
    return FALSE;

  /* Mark all nodes selected */
  tuple = g_new (struct _TempTuple, 1);
  tuple->selection = selection;
  tuple->dirty = FALSE;

  sit_tree_rbtree_traverse (tree, tree->root,
                            G_PRE_ORDER,
                            select_all_helper,
                            tuple);
  if (tuple->dirty)
    {
      g_free (tuple);
      return TRUE;
    }
  g_free (tuple);
  return FALSE;
}

/**
 * sit_tree_selection_select_all:
 * @selection: A `SitTreeSelection`.
 *
 * Selects all the nodes. @selection must be set to %SIT_SELECTION_MULTIPLE
 * mode.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_select_all (SitTreeSelection *selection)
{

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);

  if (_sit_tree_view_get_rbtree (selection->tree_view) == NULL ||
      sit_tree_view_get_model (selection->tree_view) == NULL)
    return;

  g_return_if_fail (selection->type == SIT_SELECTION_MULTIPLE);

  if (sit_tree_selection_real_select_all (selection))
    g_signal_emit (selection, tree_selection_signals[CHANGED], 0);
}

static void
unselect_all_helper (SitTreeRBTree *tree,
                     SitTreeRBNode *node,
                     gpointer       data)
{
  struct _TempTuple *tuple = data;

  if (node->children)
    sit_tree_rbtree_traverse (node->children,
                              node->children->root,
                              G_PRE_ORDER,
                              unselect_all_helper,
                              data);
  if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
    {
      tuple->dirty = sit_tree_selection_real_select_node (tuple->selection, tree, node, FALSE) || tuple->dirty;
    }
}

static gboolean
sit_tree_selection_real_unselect_all (SitTreeSelection *selection)
{
  struct _TempTuple *tuple;

  if (selection->type == SIT_SELECTION_SINGLE ||
      selection->type == SIT_SELECTION_BROWSE)
    {
      SitTreeRBTree *tree = NULL;
      SitTreeRBNode *node = NULL;
      SitTreePath *anchor_path;

      anchor_path = _sit_tree_view_get_anchor_path (selection->tree_view);

      if (anchor_path == NULL)
        return FALSE;

      _sit_tree_view_find_node (selection->tree_view,
                                anchor_path,
				&tree,
				&node);

      sit_tree_path_free (anchor_path);

      if (tree == NULL)
        return FALSE;

      if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
	{
	  if (sit_tree_selection_real_select_node (selection, tree, node, FALSE))
	    {
	      _sit_tree_view_set_anchor_path (selection->tree_view, NULL);
	      return TRUE;
	    }
	}
      return FALSE;
    }
  else
    {
      SitTreeRBTree *tree;

      tuple = g_new (struct _TempTuple, 1);
      tuple->selection = selection;
      tuple->dirty = FALSE;

      tree = _sit_tree_view_get_rbtree (selection->tree_view);
      sit_tree_rbtree_traverse (tree, tree->root,
                                G_PRE_ORDER,
                                unselect_all_helper,
                                tuple);

      if (tuple->dirty)
        {
          g_free (tuple);
          return TRUE;
        }
      g_free (tuple);
      return FALSE;
    }
}

/**
 * sit_tree_selection_unselect_all:
 * @selection: A `SitTreeSelection`.
 *
 * Unselects all the nodes.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_unselect_all (SitTreeSelection *selection)
{

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);

  if (_sit_tree_view_get_rbtree (selection->tree_view) == NULL ||
      sit_tree_view_get_model (selection->tree_view) == NULL)
    return;

  if (sit_tree_selection_real_unselect_all (selection))
    g_signal_emit (selection, tree_selection_signals[CHANGED], 0);
}

enum
{
  RANGE_SELECT,
  RANGE_UNSELECT
};

static int
sit_tree_selection_real_modify_range (SitTreeSelection *selection,
                                      int               mode,
				      SitTreePath      *start_path,
				      SitTreePath      *end_path)
{
  SitTreeRBNode *start_node = NULL, *end_node = NULL;
  SitTreeRBTree *start_tree, *end_tree;
  SitTreePath *anchor_path = NULL;
  gboolean dirty = FALSE;

  switch (sit_tree_path_compare (start_path, end_path))
    {
    case 1:
      _sit_tree_view_find_node (selection->tree_view,
				end_path,
				&start_tree,
				&start_node);
      _sit_tree_view_find_node (selection->tree_view,
				start_path,
				&end_tree,
				&end_node);
      anchor_path = start_path;
      break;
    case 0:
      _sit_tree_view_find_node (selection->tree_view,
				start_path,
				&start_tree,
				&start_node);
      end_tree = start_tree;
      end_node = start_node;
      anchor_path = start_path;
      break;
    case -1:
      _sit_tree_view_find_node (selection->tree_view,
				start_path,
				&start_tree,
				&start_node);
      _sit_tree_view_find_node (selection->tree_view,
				end_path,
				&end_tree,
				&end_node);
      anchor_path = start_path;
      break;
    default:
      g_assert_not_reached ();
      break;
    }

  /* Invalid start or end node? */
  if (start_node == NULL || end_node == NULL)
    return dirty;

  if (anchor_path)
    _sit_tree_view_set_anchor_path (selection->tree_view, anchor_path);

  do
    {
      dirty |= sit_tree_selection_real_select_node (selection, start_tree, start_node, (mode == RANGE_SELECT)?TRUE:FALSE);

      if (start_node == end_node)
	break;

      if (start_node->children)
	{
	  start_tree = start_node->children;
          start_node = sit_tree_rbtree_first (start_tree);
	}
      else
	{
	  sit_tree_rbtree_next_full (start_tree, start_node, &start_tree, &start_node);
	  if (start_tree == NULL)
	    {
	      /* we just ran out of tree.  That means someone passed in bogus values.
	       */
	      return dirty;
	    }
	}
    }
  while (TRUE);

  return dirty;
}

/**
 * sit_tree_selection_select_range:
 * @selection: A `SitTreeSelection`.
 * @start_path: The initial node of the range.
 * @end_path: The final node of the range.
 *
 * Selects a range of nodes, determined by @start_path and @end_path inclusive.
 * @selection must be set to %SIT_SELECTION_MULTIPLE mode.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_select_range (SitTreeSelection *selection,
				 SitTreePath      *start_path,
				 SitTreePath      *end_path)
{

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);
  g_return_if_fail (selection->type == SIT_SELECTION_MULTIPLE);
  g_return_if_fail (sit_tree_view_get_model (selection->tree_view) != NULL);

  if (sit_tree_selection_real_modify_range (selection, RANGE_SELECT, start_path, end_path))
    g_signal_emit (selection, tree_selection_signals[CHANGED], 0);
}

/**
 * sit_tree_selection_unselect_range:
 * @selection: A `SitTreeSelection`.
 * @start_path: The initial node of the range.
 * @end_path: The initial node of the range.
 *
 * Unselects a range of nodes, determined by @start_path and @end_path
 * inclusive.
 *
 * Deprecated: 4.10: Use SitListView or SitColumnView
 **/
void
sit_tree_selection_unselect_range (SitTreeSelection *selection,
                                   SitTreePath      *start_path,
				   SitTreePath      *end_path)
{

  g_return_if_fail (SIT_IS_TREE_SELECTION (selection));
  g_return_if_fail (selection->tree_view != NULL);
  g_return_if_fail (sit_tree_view_get_model (selection->tree_view) != NULL);

  if (sit_tree_selection_real_modify_range (selection, RANGE_UNSELECT, start_path, end_path))
    g_signal_emit (selection, tree_selection_signals[CHANGED], 0);
}

gboolean
_sit_tree_selection_row_is_selectable (SitTreeSelection *selection,
                                       SitTreeRBNode    *node,
                                       SitTreePath      *path)
{
  SitTreeIter iter;
  SitTreeModel *model;
  SitTreeViewRowSeparatorFunc separator_func;
  gpointer separator_data;
  gboolean sensitive = FALSE;

  model = sit_tree_view_get_model (selection->tree_view);

  _sit_tree_view_get_row_separator_func (selection->tree_view,
					 &separator_func, &separator_data);

  if (!sit_tree_model_get_iter (model, &iter, path))
    sensitive = TRUE;

  if (!sensitive && separator_func)
    {
      /* never allow separators to be selected */
      if ((* separator_func) (model, &iter, separator_data))
	return FALSE;
    }

  if (selection->user_func)
    return (*selection->user_func) (selection, model, path,
				    SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED),
				    selection->user_data);
  else
    return TRUE;
}


/* Called internally by sittreeview.c It handles actually selecting the tree.
 */

/*
 * docs about the “override_browse_mode”, we set this flag when we want to
 * unset select the node and override the select browse mode behaviour (that is
 * 'one node should *always* be selected').
 */
void
_sit_tree_selection_internal_select_node (SitTreeSelection *selection,
                                          SitTreeRBNode    *node,
                                          SitTreeRBTree    *tree,
                                          SitTreePath      *path,
                                          SitTreeSelectMode mode,
                                          gboolean          override_browse_mode)
{
  int flags;
  int dirty = FALSE;
  SitTreePath *anchor_path = NULL;

  if (selection->type == SIT_SELECTION_NONE)
    return;

  anchor_path = _sit_tree_view_get_anchor_path (selection->tree_view);

  if (selection->type == SIT_SELECTION_SINGLE ||
      selection->type == SIT_SELECTION_BROWSE)
    {
      /* just unselect */
      if (selection->type == SIT_SELECTION_BROWSE && override_browse_mode)
        {
	  dirty = sit_tree_selection_real_unselect_all (selection);
	}
      /* Did we try to select the same node again? */
      else if (selection->type == SIT_SELECTION_SINGLE &&
	       anchor_path && sit_tree_path_compare (path, anchor_path) == 0)
	{
	  if ((mode & SIT_TREE_SELECT_MODE_TOGGLE) == SIT_TREE_SELECT_MODE_TOGGLE)
	    {
	      dirty = sit_tree_selection_real_unselect_all (selection);
	    }
	}
      else
	{
	  if (anchor_path)
	    {
	      /* We only want to select the new node if we can unselect the old one,
	       * and we can select the new one. */
	      dirty = _sit_tree_selection_row_is_selectable (selection, node, path);

	      /* if dirty is FALSE, we weren't able to select the new one, otherwise, we try to
	       * unselect the new one
	       */
	      if (dirty)
		dirty = sit_tree_selection_real_unselect_all (selection);

	      /* if dirty is TRUE at this point, we successfully unselected the
	       * old one, and can then select the new one */
	      if (dirty)
		{

		  _sit_tree_view_set_anchor_path (selection->tree_view, NULL);

		  if (sit_tree_selection_real_select_node (selection, tree, node, TRUE))
		    _sit_tree_view_set_anchor_path (selection->tree_view, path);
		}
	    }
	  else
	    {
	      if (sit_tree_selection_real_select_node (selection, tree, node, TRUE))
		{
		  dirty = TRUE;

		  _sit_tree_view_set_anchor_path (selection->tree_view, path);
		}
	    }
	}
    }
  else if (selection->type == SIT_SELECTION_MULTIPLE)
    {
      if ((mode & SIT_TREE_SELECT_MODE_EXTEND) == SIT_TREE_SELECT_MODE_EXTEND
          && (anchor_path == NULL))
	{
	  _sit_tree_view_set_anchor_path (selection->tree_view, path);

	  dirty = sit_tree_selection_real_select_node (selection, tree, node, TRUE);
	}
      else if ((mode & (SIT_TREE_SELECT_MODE_EXTEND | SIT_TREE_SELECT_MODE_TOGGLE)) == (SIT_TREE_SELECT_MODE_EXTEND | SIT_TREE_SELECT_MODE_TOGGLE))
	{
	  sit_tree_selection_select_range (selection,
					   anchor_path,
					   path);
	}
      else if ((mode & SIT_TREE_SELECT_MODE_TOGGLE) == SIT_TREE_SELECT_MODE_TOGGLE)
	{
	  flags = node->flags;

	  _sit_tree_view_set_anchor_path (selection->tree_view, path);

	  if ((flags & SIT_TREE_RBNODE_IS_SELECTED) == SIT_TREE_RBNODE_IS_SELECTED)
	    dirty |= sit_tree_selection_real_select_node (selection, tree, node, FALSE);
	  else
	    dirty |= sit_tree_selection_real_select_node (selection, tree, node, TRUE);
	}
      else if ((mode & SIT_TREE_SELECT_MODE_EXTEND) == SIT_TREE_SELECT_MODE_EXTEND)
	{
	  dirty = sit_tree_selection_real_unselect_all (selection);
	  dirty |= sit_tree_selection_real_modify_range (selection,
                                                         RANGE_SELECT,
							 anchor_path,
							 path);
	}
      else
	{
	  dirty = sit_tree_selection_real_unselect_all (selection);

	  _sit_tree_view_set_anchor_path (selection->tree_view, path);

	  dirty |= sit_tree_selection_real_select_node (selection, tree, node, TRUE);
	}
    }

  if (anchor_path)
    sit_tree_path_free (anchor_path);

  if (dirty)
    g_signal_emit (selection, tree_selection_signals[CHANGED], 0);
}


void
_sit_tree_selection_emit_changed (SitTreeSelection *selection)
{
  g_signal_emit (selection, tree_selection_signals[CHANGED], 0);
}

/* NOTE: Any {un,}selection ever done _MUST_ be done through this function!
 */

static int
sit_tree_selection_real_select_node (SitTreeSelection *selection,
                                     SitTreeRBTree    *tree,
                                     SitTreeRBNode    *node,
                                     gboolean          select)
{
  gboolean toggle = FALSE;
  SitTreePath *path = NULL;

  g_return_val_if_fail (node != NULL, FALSE);

  select = !! select;

  if (SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED) != select)
    {
      path = _sit_tree_path_new_from_rbtree (tree, node);
      toggle = _sit_tree_selection_row_is_selectable (selection, node, path);
      sit_tree_path_free (path);
    }

  if (toggle)
    {
      if (!SIT_TREE_RBNODE_FLAG_SET (node, SIT_TREE_RBNODE_IS_SELECTED))
        {
          SIT_TREE_RBNODE_SET_FLAG (node, SIT_TREE_RBNODE_IS_SELECTED);
        }
      else
        {
          SIT_TREE_RBNODE_UNSET_FLAG (node, SIT_TREE_RBNODE_IS_SELECTED);
        }

      sit_widget_queue_draw (SIT_WIDGET (selection->tree_view));

      return TRUE;
    }

  return FALSE;
}
