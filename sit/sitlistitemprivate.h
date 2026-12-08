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

#include "sitlistitem.h"

#include "sitlistitemwidgetprivate.h"
#include "sitcolumnviewcellwidgetprivate.h"
#include "sitversion.h"

G_BEGIN_DECLS

struct _SitListItem
{
  GObject parent_instance;

  SitListItemWidget *owner; /* has a reference */

  SitWidget *child;

  char *accessible_label;
  char *accessible_description;

  guint activatable : 1;
  guint selectable : 1;
  guint focusable : 1;
#if !SIT_CHECK_VERSION (5, 0, 0)
  guint focusable_set : 1;
#endif
};

struct _SitListItemClass
{
  GObjectClass parent_class;
};

SitListItem *   sit_list_item_new                               (void);

void            sit_list_item_do_notify                         (SitListItem *list_item,
                                                                 gboolean notify_item,
                                                                 gboolean notify_position,
                                                                 gboolean notify_selected);


G_END_DECLS

