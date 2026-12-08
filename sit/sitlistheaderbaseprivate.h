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

#pragma once

#include "sitwidget.h"

G_BEGIN_DECLS

#define SIT_TYPE_LIST_HEADER_BASE         (sit_list_header_base_get_type ())
#define SIT_LIST_HEADER_BASE(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LIST_HEADER_BASE, SitListHeaderBase))
#define SIT_LIST_HEADER_BASE_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_LIST_HEADER_BASE, SitListHeaderBaseClass))
#define SIT_IS_LIST_HEADER_BASE(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LIST_HEADER_BASE))
#define SIT_IS_LIST_HEADER_BASE_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_LIST_HEADER_BASE))
#define SIT_LIST_HEADER_BASE_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_LIST_HEADER_BASE, SitListHeaderBaseClass))

typedef struct _SitListHeaderBase SitListHeaderBase;
typedef struct _SitListHeaderBaseClass SitListHeaderBaseClass;

struct _SitListHeaderBase
{
  SitWidget parent_instance;
};

struct _SitListHeaderBaseClass
{
  SitWidgetClass parent_class;

  void                  (* update)                              (SitListHeaderBase      *self,
                                                                 gpointer                item,
                                                                 guint                   start,
                                                                 guint                   end);
};

GType                   sit_list_header_base_get_type           (void) G_GNUC_CONST;

void                    sit_list_header_base_update             (SitListHeaderBase      *self,
                                                                 gpointer                item,
                                                                 guint                   start,
                                                                 guint                   end);

guint                   sit_list_header_base_get_start          (SitListHeaderBase      *self);
guint                   sit_list_header_base_get_end            (SitListHeaderBase      *self);
gpointer                sit_list_header_base_get_item           (SitListHeaderBase      *self);

G_END_DECLS

