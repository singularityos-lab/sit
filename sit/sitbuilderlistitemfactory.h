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

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitlistitemfactory.h>

G_BEGIN_DECLS

#define SIT_TYPE_BUILDER_LIST_ITEM_FACTORY         (sit_builder_list_item_factory_get_type ())
#define SIT_BUILDER_LIST_ITEM_FACTORY(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_BUILDER_LIST_ITEM_FACTORY, SitBuilderListItemFactory))
#define SIT_BUILDER_LIST_ITEM_FACTORY_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_BUILDER_LIST_ITEM_FACTORY, SitBuilderListItemFactoryClass))
#define SIT_IS_BUILDER_LIST_ITEM_FACTORY(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_BUILDER_LIST_ITEM_FACTORY))
#define SIT_IS_BUILDER_LIST_ITEM_FACTORY_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_BUILDER_LIST_ITEM_FACTORY))
#define SIT_BUILDER_LIST_ITEM_FACTORY_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_BUILDER_LIST_ITEM_FACTORY, SitBuilderListItemFactoryClass))

typedef struct _SitBuilderListItemFactory SitBuilderListItemFactory;
typedef struct _SitBuilderListItemFactoryClass SitBuilderListItemFactoryClass;

SIT_AVAILABLE_IN_ALL
GType                   sit_builder_list_item_factory_get_type          (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitListItemFactory *    sit_builder_list_item_factory_new_from_bytes    (SitBuilderScope                *scope,
                                                                         GBytes                         *bytes);
SIT_AVAILABLE_IN_ALL
SitListItemFactory *    sit_builder_list_item_factory_new_from_resource (SitBuilderScope                *scope,
                                                                         const char                     *resource_path);

SIT_AVAILABLE_IN_ALL
GBytes *                sit_builder_list_item_factory_get_bytes         (SitBuilderListItemFactory      *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
const char *            sit_builder_list_item_factory_get_resource      (SitBuilderListItemFactory      *self) G_GNUC_PURE;
SIT_AVAILABLE_IN_ALL
SitBuilderScope *       sit_builder_list_item_factory_get_scope         (SitBuilderListItemFactory      *self) G_GNUC_PURE;

G_END_DECLS

