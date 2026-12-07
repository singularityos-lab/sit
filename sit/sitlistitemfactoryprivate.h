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


#pragma once

#include <sit/sitlistitem.h>
#include "sit/sitlistitemwidgetprivate.h"

G_BEGIN_DECLS

struct _SitListItemFactory
{
  GObject parent_instance;
};

struct _SitListItemFactoryClass
{
  GObjectClass parent_class;

  /* setup @list_item so it can be bound */
  void                  (* setup)                               (SitListItemFactory     *self,
                                                                 GObject                *item,
                                                                 gboolean                bind,
                                                                 GFunc                   func,
                                                                 gpointer                data);
  /* undo the effects of SitListItemFactoryClass::setup() */
  void                  (* teardown)                            (SitListItemFactory     *self,
                                                                 GObject                *item,
                                                                 gboolean                unbind,
                                                                 GFunc                   func,
                                                                 gpointer                data);

  /* Update properties on @list_item to the given @item, which is in @position and @selected state.
   * One or more of those properties might be unchanged. */
  void                  (* update)                              (SitListItemFactory     *self,
                                                                 GObject                *item,
                                                                 gboolean                unbind,
                                                                 gboolean                bind,
                                                                 GFunc                   func,
                                                                 gpointer                data);
};

void                    sit_list_item_factory_setup             (SitListItemFactory     *self,
                                                                 GObject                *item,
                                                                 gboolean                bind,
                                                                 GFunc                   func,
                                                                 gpointer                data);
void                    sit_list_item_factory_teardown          (SitListItemFactory     *self,
                                                                 GObject                *item,
                                                                 gboolean                unbind,
                                                                 GFunc                   func,
                                                                 gpointer                data);

void                    sit_list_item_factory_update            (SitListItemFactory     *self,
                                                                 GObject                *item,
                                                                 gboolean                unbind,
                                                                 gboolean                bind,
                                                                 GFunc                   func,
                                                                 gpointer                data);


G_END_DECLS

