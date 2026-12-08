/*
 * Copyright © 2020 Red Hat, Inc.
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
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "config.h"

#include "sitjoinedmenuprivate.h"

typedef struct
{
  GMenuModel *model;
  gulong      items_changed_handler;
} Menu;

struct _SitJoinedMenu
{
  GMenuModel  parent_instance;
  GArray     *menus;
};

G_DEFINE_TYPE (SitJoinedMenu, sit_joined_menu, G_TYPE_MENU_MODEL)

static void
clear_menu (gpointer data)
{
  Menu *menu = data;

  g_clear_signal_handler (&menu->items_changed_handler, menu->model);
  g_clear_object (&menu->model);
}

static gint
sit_joined_menu_get_offset_at_index (SitJoinedMenu *self,
                                     gint           index)
{
  gint offset = 0;

  for (guint i = 0; i < index; i++)
    offset += g_menu_model_get_n_items (g_array_index (self->menus, Menu, i).model);

  return offset;
}

static gint
sit_joined_menu_get_offset_at_model (SitJoinedMenu *self,
                                     GMenuModel    *model)
{
  gint offset = 0;

  for (guint i = 0; i < self->menus->len; i++)
    {
      const Menu *menu = &g_array_index (self->menus, Menu, i);

      if (menu->model == model)
        break;

      offset += g_menu_model_get_n_items (menu->model);
    }

  return offset;
}

static gboolean
sit_joined_menu_is_mutable (GMenuModel *model)
{
  return TRUE;
}

static gint
sit_joined_menu_get_n_items (GMenuModel *model)
{
  SitJoinedMenu *self = (SitJoinedMenu *)model;

  if (self->menus->len == 0)
    return 0;

  return sit_joined_menu_get_offset_at_index (self, self->menus->len);
}

static const Menu *
sit_joined_menu_get_item (SitJoinedMenu *self,
                          gint          *item_index)
{
  g_assert (SIT_IS_JOINED_MENU (self));

  for (guint i = 0; i < self->menus->len; i++)
    {
      const Menu *menu = &g_array_index (self->menus, Menu, i);
      gint n_items = g_menu_model_get_n_items (menu->model);

      if (n_items > *item_index)
        return menu;

      (*item_index) -= n_items;
    }

  g_return_val_if_reached (NULL);
}

static void
sit_joined_menu_get_item_attributes (GMenuModel  *model,
                                     gint         item_index,
                                     GHashTable **attributes)
{
  const Menu *menu = sit_joined_menu_get_item (SIT_JOINED_MENU (model), &item_index);
  G_MENU_MODEL_GET_CLASS (menu->model)->get_item_attributes (menu->model, item_index, attributes);
}

static GMenuAttributeIter *
sit_joined_menu_iterate_item_attributes (GMenuModel *model,
                                         gint        item_index)
{
  const Menu *menu = sit_joined_menu_get_item (SIT_JOINED_MENU (model), &item_index);
  return G_MENU_MODEL_GET_CLASS (menu->model)->iterate_item_attributes (menu->model, item_index);
}

static GVariant *
sit_joined_menu_get_item_attribute_value (GMenuModel         *model,
                                          gint                item_index,
                                          const gchar        *attribute,
                                          const GVariantType *expected_type)
{
  const Menu *menu = sit_joined_menu_get_item (SIT_JOINED_MENU (model), &item_index);
  return G_MENU_MODEL_GET_CLASS (menu->model)->get_item_attribute_value (menu->model, item_index, attribute, expected_type);
}

static void
sit_joined_menu_get_item_links (GMenuModel  *model,
                                gint         item_index,
                                GHashTable **links)
{
  const Menu *menu = sit_joined_menu_get_item (SIT_JOINED_MENU (model), &item_index);
  G_MENU_MODEL_GET_CLASS (menu->model)->get_item_links (menu->model, item_index, links);
}

static GMenuLinkIter *
sit_joined_menu_iterate_item_links (GMenuModel *model,
                                    gint        item_index)
{
  const Menu *menu = sit_joined_menu_get_item (SIT_JOINED_MENU (model), &item_index);
  return G_MENU_MODEL_GET_CLASS (menu->model)->iterate_item_links (menu->model, item_index);
}

static GMenuModel *
sit_joined_menu_get_item_link (GMenuModel  *model,
                               gint         item_index,
                               const gchar *link)
{
  const Menu *menu = sit_joined_menu_get_item (SIT_JOINED_MENU (model), &item_index);
  return G_MENU_MODEL_GET_CLASS (menu->model)->get_item_link (menu->model, item_index, link);
}

static void
sit_joined_menu_finalize (GObject *object)
{
  SitJoinedMenu *self = (SitJoinedMenu *)object;

  g_clear_pointer (&self->menus, g_array_unref);

  G_OBJECT_CLASS (sit_joined_menu_parent_class)->finalize (object);
}

static void
sit_joined_menu_class_init (SitJoinedMenuClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GMenuModelClass *menu_model_class = G_MENU_MODEL_CLASS (klass);

  object_class->finalize = sit_joined_menu_finalize;

  menu_model_class->is_mutable = sit_joined_menu_is_mutable;
  menu_model_class->get_n_items = sit_joined_menu_get_n_items;
  menu_model_class->get_item_attributes = sit_joined_menu_get_item_attributes;
  menu_model_class->iterate_item_attributes = sit_joined_menu_iterate_item_attributes;
  menu_model_class->get_item_attribute_value = sit_joined_menu_get_item_attribute_value;
  menu_model_class->get_item_links = sit_joined_menu_get_item_links;
  menu_model_class->iterate_item_links = sit_joined_menu_iterate_item_links;
  menu_model_class->get_item_link = sit_joined_menu_get_item_link;
}

static void
sit_joined_menu_init (SitJoinedMenu *self)
{
  self->menus = g_array_new (FALSE, FALSE, sizeof (Menu));
  g_array_set_clear_func (self->menus, clear_menu);
}

static void
sit_joined_menu_on_items_changed (SitJoinedMenu *self,
                                  guint          offset,
                                  guint          removed,
                                  guint          added,
                                  GMenuModel    *model)
{
  g_assert (SIT_IS_JOINED_MENU (self));
  g_assert (G_IS_MENU_MODEL (model));

  offset += sit_joined_menu_get_offset_at_model (self, model);
  g_menu_model_items_changed (G_MENU_MODEL (self), offset, removed, added);
}

SitJoinedMenu *
sit_joined_menu_new (void)
{
  return g_object_new (SIT_TYPE_JOINED_MENU, NULL);
}

static void
sit_joined_menu_insert (SitJoinedMenu *self,
                        GMenuModel    *model,
                        gint           index)
{
  Menu menu = { 0 };
  gint offset;
  gint n_items;

  g_assert (SIT_IS_JOINED_MENU (self));
  g_assert (G_IS_MENU_MODEL (model));
  g_assert (index >= 0);
  g_assert (index <= self->menus->len);

  menu.model = g_object_ref (model);
  menu.items_changed_handler =
    g_signal_connect_swapped (menu.model,
                              "items-changed",
                              G_CALLBACK (sit_joined_menu_on_items_changed),
                              self);
  g_array_insert_val (self->menus, index, menu);

  n_items = g_menu_model_get_n_items (model);
  offset = sit_joined_menu_get_offset_at_index (self, index);
  g_menu_model_items_changed (G_MENU_MODEL (self), offset, 0, n_items);
}

void
sit_joined_menu_append_menu (SitJoinedMenu *self,
                             GMenuModel    *model)
{

  g_return_if_fail (SIT_IS_JOINED_MENU (self));
  g_return_if_fail (G_MENU_MODEL (model));

  sit_joined_menu_insert (self, model, self->menus->len);
}

void
sit_joined_menu_prepend_menu (SitJoinedMenu *self,
                              GMenuModel    *model)
{
  g_return_if_fail (SIT_IS_JOINED_MENU (self));
  g_return_if_fail (G_MENU_MODEL (model));

  sit_joined_menu_insert (self, model, 0);
}

void
sit_joined_menu_remove_index (SitJoinedMenu *self,
                              guint          index)
{
  const Menu *menu;
  gint n_items;
  gint offset;

  g_return_if_fail (SIT_IS_JOINED_MENU (self));
  g_return_if_fail (index < self->menus->len);

  menu = &g_array_index (self->menus, Menu, index);

  offset = sit_joined_menu_get_offset_at_index (self, index);
  n_items = g_menu_model_get_n_items (menu->model);

  g_array_remove_index (self->menus, index);

  g_menu_model_items_changed (G_MENU_MODEL (self), offset, n_items, 0);
}

void
sit_joined_menu_remove_menu (SitJoinedMenu *self,
                             GMenuModel    *model)
{
  g_return_if_fail (SIT_IS_JOINED_MENU (self));
  g_return_if_fail (G_IS_MENU_MODEL (model));

  for (guint i = 0; i < self->menus->len; i++)
    {
      if (g_array_index (self->menus, Menu, i).model == model)
        {
          sit_joined_menu_remove_index (self, i);
          break;
        }
    }
}

guint
sit_joined_menu_get_n_joined (SitJoinedMenu *self)
{
  g_return_val_if_fail (SIT_IS_JOINED_MENU (self), 0);

  return self->menus->len;
}
