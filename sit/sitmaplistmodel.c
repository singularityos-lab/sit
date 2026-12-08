/*
 * Copyright © 2018 Benjamin Otte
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

#include "sitmaplistmodel.h"

#include "sitrbtreeprivate.h"
#include "sitsectionmodel.h"
#include "sitprivate.h"

/**
 * SitMapListModel:
 *
 * A list model that maps the items in another model to different items.
 *
 * `SitMapListModel` uses a [callback@Sit.MapListModelMapFunc].
 *
 * Example: Create a list of `SitEventControllers`
 * ```c
 * static gpointer
 * map_to_controllers (gpointer widget,
 *                     gpointer data)
 * {
 *   gpointer result = sit_widget_observe_controllers (widget);
 *   g_object_unref (widget);
 *   return result;
 * }
 *
 * widgets = sit_widget_observe_children (widget);
 *
 * controllers = sit_map_list_model_new (widgets,
 *                                       map_to_controllers,
 *                                       NULL, NULL);
 *
 * model = sit_flatten_list_model_new (SIT_TYPE_EVENT_CONTROLLER,
 *                                     controllers);
 * ```
 *
 * `SitMapListModel` will attempt to discard the mapped objects as soon as
 * they are no longer needed and recreate them if necessary.
 *
 * `SitMapListModel` passes through sections from the underlying model.
 */

enum {
  PROP_0,
  PROP_HAS_MAP,
  PROP_ITEM_TYPE,
  PROP_MODEL,
  PROP_N_ITEMS,

  NUM_PROPERTIES
};

typedef struct _MapNode MapNode;
typedef struct _MapAugment MapAugment;

struct _MapNode
{
  guint n_items;
  gpointer item; /* can only be set when n_items == 1 */
};

struct _MapAugment
{
  guint n_items;
};

struct _SitMapListModel
{
  GObject parent_instance;

  GListModel *model;
  SitMapListModelMapFunc map_func;
  gpointer user_data;
  GDestroyNotify user_destroy;

  SitRbTree *items; /* NULL if map_func == NULL */
};

struct _SitMapListModelClass
{
  GObjectClass parent_class;
};

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

static MapNode *
sit_map_list_model_get_nth (SitRbTree *tree,
                            guint      position,
                            guint     *out_start_pos)
{
  MapNode *node, *tmp;
  guint start_pos = position;

  node = sit_rb_tree_get_root (tree);

  while (node)
    {
      tmp = sit_rb_tree_node_get_left (node);
      if (tmp)
        {
          MapAugment *aug = sit_rb_tree_get_augment (tree, tmp);
          if (position < aug->n_items)
            {
              node = tmp;
              continue;
            }
          position -= aug->n_items;
        }

      if (position < node->n_items)
        {
          start_pos -= position;
          break;
        }
      position -= node->n_items;

      node = sit_rb_tree_node_get_right (node);
    }

  if (out_start_pos)
    *out_start_pos = start_pos;

  return node;
}

static GType
sit_map_list_model_get_item_type (GListModel *list)
{
  return G_TYPE_OBJECT;
}

static guint
sit_map_list_model_get_n_items (GListModel *list)
{
  SitMapListModel *self = SIT_MAP_LIST_MODEL (list);

  if (self->model == NULL)
    return 0;

  return g_list_model_get_n_items (self->model);
}

static gpointer
sit_map_list_model_get_item (GListModel *list,
                             guint       position)
{
  SitMapListModel *self = SIT_MAP_LIST_MODEL (list);
  MapNode *node;
  guint offset;

  if (self->model == NULL)
    return NULL;

  if (self->items == NULL)
    return g_list_model_get_item (self->model, position);

  node = sit_map_list_model_get_nth (self->items, position, &offset);
  if (node == NULL)
    return NULL;

  if (node->item)
    return g_object_ref (node->item);

  if (offset != position)
    {
      MapNode *before = sit_rb_tree_insert_before (self->items, node);
      before->n_items = position - offset;
      node->n_items -= before->n_items;
      sit_rb_tree_node_mark_dirty (node);
    }

  if (node->n_items > 1)
    {
      MapNode *after = sit_rb_tree_insert_after (self->items, node);
      after->n_items = node->n_items - 1;
      node->n_items = 1;
      sit_rb_tree_node_mark_dirty (node);
    }

  node->item = self->map_func (g_list_model_get_item (self->model, position), self->user_data);
  g_object_add_weak_pointer (node->item, &node->item);

  return node->item;
}

static void
sit_map_list_model_model_init (GListModelInterface *iface)
{
  iface->get_item_type = sit_map_list_model_get_item_type;
  iface->get_n_items = sit_map_list_model_get_n_items;
  iface->get_item = sit_map_list_model_get_item;
}

static void
sit_map_list_model_get_section (SitSectionModel *model,
                                guint            position,
                                guint           *out_start,
                                guint           *out_end)
{
  SitMapListModel *self = SIT_MAP_LIST_MODEL (model);

  if (SIT_IS_SECTION_MODEL (self->model))
    {
      sit_section_model_get_section (SIT_SECTION_MODEL (self->model), position, out_start, out_end);
      return;
    }

  *out_start = 0;
  *out_end = self->model ? g_list_model_get_n_items (self->model) : 0;
}

static void
sit_map_list_model_sections_changed_cb (SitSectionModel *model,
                                        unsigned int     position,
                                        unsigned int     n_items,
                                        gpointer         user_data)
{
  sit_section_model_sections_changed (SIT_SECTION_MODEL (user_data), position, n_items);
}


static void
sit_map_list_model_section_model_init (SitSectionModelInterface *iface)
{
  iface->get_section = sit_map_list_model_get_section;
}

G_DEFINE_TYPE_WITH_CODE (SitMapListModel, sit_map_list_model, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, sit_map_list_model_model_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SECTION_MODEL, sit_map_list_model_section_model_init))

static void
sit_map_list_model_items_changed_cb (GListModel      *model,
                                     guint            position,
                                     guint            removed,
                                     guint            added,
                                     SitMapListModel *self)
{
  MapNode *node;
  guint start, end;
  guint count;

  if (self->items == NULL)
    {
      g_list_model_items_changed (G_LIST_MODEL (self), position, removed, added);
      if (removed != added)
        g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
      return;
    }

  node = sit_map_list_model_get_nth (self->items, position, &start);
  g_assert (start <= position);

  count = removed;
  while (count > 0)
    {
      end = start + node->n_items;
      if (start == position && end <= position + count)
        {
          MapNode *next = sit_rb_tree_node_get_next (node);
          count -= node->n_items;
          sit_rb_tree_remove (self->items, node);
          node = next;
        }
      else
        {
          if (end >= position + count)
            {
              node->n_items -= count;
              count = 0;
              sit_rb_tree_node_mark_dirty (node);
            }
          else if (start < position)
            {
              guint overlap = node->n_items - (position - start);
              node->n_items -= overlap;
              sit_rb_tree_node_mark_dirty (node);
              count -= overlap;
              start = position;
              node = sit_rb_tree_node_get_next (node);
            }
        }
    }

  if (added)
    {
      if (node == NULL)
        node = sit_rb_tree_insert_before (self->items, NULL);
      else if (node->item)
        node = sit_rb_tree_insert_before (self->items, node);

      node->n_items += added;
      sit_rb_tree_node_mark_dirty (node);
    }

  g_list_model_items_changed (G_LIST_MODEL (self), position, removed, added);
  if (removed != added)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);
}

static void
sit_map_list_model_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitMapListModel *self = SIT_MAP_LIST_MODEL (object);

  switch (prop_id)
    {
    case PROP_MODEL:
      sit_map_list_model_set_model (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_map_list_model_get_property (GObject     *object,
                                 guint        prop_id,
                                 GValue      *value,
                                 GParamSpec  *pspec)
{
  SitMapListModel *self = SIT_MAP_LIST_MODEL (object);

  switch (prop_id)
    {
    case PROP_HAS_MAP:
      g_value_set_boolean (value, self->items != NULL);
      break;

    case PROP_ITEM_TYPE:
      g_value_set_gtype (value, sit_map_list_model_get_item_type (G_LIST_MODEL (self)));
      break;

    case PROP_MODEL:
      g_value_set_object (value, self->model);
      break;

    case PROP_N_ITEMS:
      g_value_set_uint (value, sit_map_list_model_get_n_items (G_LIST_MODEL (self)));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_map_list_model_clear_model (SitMapListModel *self)
{
  if (self->model == NULL)
    return;

  g_signal_handlers_disconnect_by_func (self->model, sit_map_list_model_sections_changed_cb, self);
  g_signal_handlers_disconnect_by_func (self->model, sit_map_list_model_items_changed_cb, self);
  g_clear_object (&self->model);
}

static void
sit_map_list_model_dispose (GObject *object)
{
  SitMapListModel *self = SIT_MAP_LIST_MODEL (object);

  sit_map_list_model_clear_model (self);
  if (self->user_destroy)
    self->user_destroy (self->user_data);
  self->map_func = NULL;
  self->user_data = NULL;
  self->user_destroy = NULL;
  g_clear_pointer (&self->items, sit_rb_tree_unref);

  G_OBJECT_CLASS (sit_map_list_model_parent_class)->dispose (object);
}

static void
sit_map_list_model_class_init (SitMapListModelClass *class)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (class);

  gobject_class->set_property = sit_map_list_model_set_property;
  gobject_class->get_property = sit_map_list_model_get_property;
  gobject_class->dispose = sit_map_list_model_dispose;

  /**
   * SitMapListModel:has-map:
   *
   * If a map is set for this model
   */
  properties[PROP_HAS_MAP] =
      g_param_spec_boolean ("has-map", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitMapListModel:item-type:
   *
   * The type of items. See [method@Gio.ListModel.get_item_type].
   *
   * Since: 4.8
   **/
  properties[PROP_ITEM_TYPE] =
    g_param_spec_gtype ("item-type", NULL, NULL,
                        G_TYPE_OBJECT,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitMapListModel:model:
   *
   * The model being mapped.
   */
  properties[PROP_MODEL] =
      g_param_spec_object ("model", NULL, NULL,
                           G_TYPE_LIST_MODEL,
                           SIT_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * SitMapListModel:n-items:
   *
   * The number of items. See [method@Gio.ListModel.get_n_items].
   *
   * Since: 4.8
   **/
  properties[PROP_N_ITEMS] =
    g_param_spec_uint ("n-items", NULL, NULL,
                       0, G_MAXUINT, 0,
                       G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, NUM_PROPERTIES, properties);
}

static void
sit_map_list_model_init (SitMapListModel *self)
{
}


static void
sit_map_list_model_augment (SitRbTree *map,
                            gpointer   _aug,
                            gpointer   _node,
                            gpointer   left,
                            gpointer   right)
{
  MapNode *node = _node;
  MapAugment *aug = _aug;

  aug->n_items = node->n_items;

  if (left)
    {
      MapAugment *left_aug = sit_rb_tree_get_augment (map, left);
      aug->n_items += left_aug->n_items;
    }
  if (right)
    {
      MapAugment *right_aug = sit_rb_tree_get_augment (map, right);
      aug->n_items += right_aug->n_items;
    }
}

/**
 * sit_map_list_model_new:
 * @model: (transfer full) (nullable): The model to map
 * @map_func: (nullable) (scope notified) (closure user_data) (destroy user_destroy): map function
 * @user_data:  user data passed to @map_func
 * @user_destroy: destroy notifier for @user_data
 *
 * Creates a new `SitMapListModel` for the given arguments.
 *
 * Returns: a new `SitMapListModel`
 */
SitMapListModel *
sit_map_list_model_new (GListModel             *model,
                        SitMapListModelMapFunc  map_func,
                        gpointer                user_data,
                        GDestroyNotify          user_destroy)
{
  SitMapListModel *result;

  g_return_val_if_fail (model == NULL || G_IS_LIST_MODEL (model), NULL);

  result = g_object_new (SIT_TYPE_MAP_LIST_MODEL,
                         "model", model,
                         NULL);

  /* consume the reference */
  g_clear_object (&model);

  if (map_func)
    sit_map_list_model_set_map_func (result, map_func, user_data, user_destroy);

  return result;
}

static void
sit_map_list_model_clear_node (gpointer _node)
{
  MapNode *node = _node;

  if (node->item)
    g_object_remove_weak_pointer (node->item, &node->item);
}

static void
sit_map_list_model_init_items (SitMapListModel *self)
{
  if (self->map_func && self->model)
    {
      guint n_items;

      if (self->items)
        {
          sit_rb_tree_remove_all (self->items);
        }
      else
        {
          self->items = sit_rb_tree_new (MapNode,
                                         MapAugment,
                                         sit_map_list_model_augment,
                                         sit_map_list_model_clear_node,
                                         NULL);
        }

      n_items = g_list_model_get_n_items (self->model);
      if (n_items)
        {
          MapNode *node = sit_rb_tree_insert_before (self->items, NULL);
          node->n_items = g_list_model_get_n_items (self->model);
          sit_rb_tree_node_mark_dirty (node);
        }
    }
  else
    {
      g_clear_pointer (&self->items, sit_rb_tree_unref);
    }
}

/**
 * sit_map_list_model_set_map_func:
 * @self: a `SitMapListModel`
 * @map_func: (nullable) (scope notified) (closure user_data) (destroy user_destroy): map function
 * @user_data: user data passed to @map_func
 * @user_destroy: destroy notifier for @user_data
 *
 * Sets the function used to map items.
 *
 * The function will be called whenever an item needs to be mapped
 * and must return the item to use for the given input item.
 *
 * Note that `SitMapListModel` may call this function multiple times
 * on the same item, because it may delete items it doesn't need anymore.
 *
 * GTK makes no effort to ensure that @map_func conforms to the item type
 * of @self. It assumes that the caller knows what they are doing and the map
 * function returns items of the appropriate type.
 */
void
sit_map_list_model_set_map_func (SitMapListModel        *self,
                                 SitMapListModelMapFunc  map_func,
                                 gpointer                user_data,
                                 GDestroyNotify          user_destroy)
{
  gboolean was_maped, will_be_maped;
  guint n_items;

  g_return_if_fail (SIT_IS_MAP_LIST_MODEL (self));
  g_return_if_fail (map_func != NULL || (user_data == NULL && !user_destroy));

  was_maped = self->map_func != NULL;
  will_be_maped = map_func != NULL;

  if (!was_maped && !will_be_maped)
    return;

  if (self->user_destroy)
    self->user_destroy (self->user_data);

  self->map_func = map_func;
  self->user_data = user_data;
  self->user_destroy = user_destroy;

  sit_map_list_model_init_items (self);

  if (self->model)
    n_items = g_list_model_get_n_items (self->model);
  else
    n_items = 0;
  if (n_items)
    g_list_model_items_changed (G_LIST_MODEL (self), 0, n_items, n_items);

  if (was_maped != will_be_maped)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_HAS_MAP]);
}

/**
 * sit_map_list_model_set_model:
 * @self: a `SitMapListModel`
 * @model: (nullable): The model to be mapped
 *
 * Sets the model to be mapped.
 *
 * GTK makes no effort to ensure that @model conforms to the item type
 * expected by the map function. It assumes that the caller knows what
 * they are doing and have set up an appropriate map function.
 */
void
sit_map_list_model_set_model (SitMapListModel *self,
                              GListModel      *model)
{
  guint removed, added;

  g_return_if_fail (SIT_IS_MAP_LIST_MODEL (self));
  g_return_if_fail (model == NULL || G_IS_LIST_MODEL (model));

  if (self->model == model)
    return;

  removed = g_list_model_get_n_items (G_LIST_MODEL (self));
  sit_map_list_model_clear_model (self);

  if (model)
    {
      self->model = g_object_ref (model);
      g_signal_connect (model, "items-changed", G_CALLBACK (sit_map_list_model_items_changed_cb), self);
      added = g_list_model_get_n_items (model);

      if (SIT_IS_SECTION_MODEL (model))
        g_signal_connect (model, "sections-changed", G_CALLBACK (sit_map_list_model_sections_changed_cb), self);
    }
  else
    {
      added = 0;
    }

  sit_map_list_model_init_items (self);

  if (removed > 0 || added > 0)
    g_list_model_items_changed (G_LIST_MODEL (self), 0, removed, added);
  if (removed != added)
    g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_N_ITEMS]);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MODEL]);
}

/**
 * sit_map_list_model_get_model:
 * @self: a `SitMapListModel`
 *
 * Gets the model that is currently being mapped or %NULL if none.
 *
 * Returns: (nullable) (transfer none): The model that gets mapped
 */
GListModel *
sit_map_list_model_get_model (SitMapListModel *self)
{
  g_return_val_if_fail (SIT_IS_MAP_LIST_MODEL (self), NULL);

  return self->model;
}

/**
 * sit_map_list_model_has_map:
 * @self: a `SitMapListModel`
 *
 * Checks if a map function is currently set on @self.
 *
 * Returns: %TRUE if a map function is set
 */
gboolean
sit_map_list_model_has_map (SitMapListModel *self)
{
  g_return_val_if_fail (SIT_IS_MAP_LIST_MODEL (self), FALSE);

  return self->map_func != NULL;
}
