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

#include "sit/sittypes.h"
#include "sit/sitenums.h"

#include "sit/sitlistitembaseprivate.h"
#include "sit/sitlistheaderbaseprivate.h"
#include "sit/sitlistitemfactory.h"
#include "sit/sitrbtreeprivate.h"
#include "sit/sitselectionmodel.h"

G_BEGIN_DECLS

#define SIT_TYPE_LIST_ITEM_MANAGER         (sit_list_item_manager_get_type ())
#define SIT_LIST_ITEM_MANAGER(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LIST_ITEM_MANAGER, SitListItemManager))
#define SIT_LIST_ITEM_MANAGER_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_LIST_ITEM_MANAGER, SitListItemManagerClass))
#define SIT_IS_LIST_ITEM_MANAGER(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LIST_ITEM_MANAGER))
#define SIT_IS_LIST_ITEM_MANAGER_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_LIST_ITEM_MANAGER))
#define SIT_LIST_ITEM_MANAGER_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_LIST_ITEM_MANAGER, SitListItemManagerClass))

typedef struct _SitListItemManager SitListItemManager;
typedef struct _SitListItemManagerClass SitListItemManagerClass;
typedef struct _SitListTile SitListTile;
typedef struct _SitListTileAugment SitListTileAugment;
typedef struct _SitListItemTracker SitListItemTracker;

typedef enum
{
  SIT_LIST_TILE_ITEM,
  SIT_LIST_TILE_HEADER,
  SIT_LIST_TILE_FOOTER,
  SIT_LIST_TILE_UNMATCHED_HEADER,
  SIT_LIST_TILE_UNMATCHED_FOOTER,
  SIT_LIST_TILE_REMOVED,
} SitListTileType;

struct _SitListTile
{
  SitListTileType type;
  SitWidget *widget;
  guint n_items;
  /* area occupied by tile. May be empty if tile has no allocation */
  cairo_rectangle_int_t area;
};

struct _SitListTileAugment
{
  guint n_items;

  guint has_header :1;
  guint has_footer :1;

  /* union of all areas of tile and children */
  cairo_rectangle_int_t area;
};


GType                   sit_list_item_manager_get_type          (void) G_GNUC_CONST;

SitListItemManager *    sit_list_item_manager_new               (SitWidget              *widget,
                                                                 SitListTile *           (* split_func) (SitWidget *, SitListTile *, guint),
                                                                 SitListItemBase *       (* create_widget) (SitWidget *),
                                                                 void                    (* prepare_section) (SitWidget *, SitListTile *, guint),
                                                                 SitListHeaderBase *     (* create_header_widget) (SitWidget *));

void                    sit_list_item_manager_get_tile_bounds   (SitListItemManager     *self,
                                                                 SitRectangle           *out_bounds);
gpointer                sit_list_item_manager_get_root          (SitListItemManager     *self);
gpointer                sit_list_item_manager_get_first         (SitListItemManager     *self);
gpointer                sit_list_item_manager_get_last          (SitListItemManager     *self);
gpointer                sit_list_item_manager_get_nth           (SitListItemManager     *self,
                                                                 guint                   position,
                                                                 guint                  *offset);
SitListTile *           sit_list_item_manager_get_nearest_tile  (SitListItemManager     *self,
                                                                 int                     x,
                                                                 int                     y);
void                    sit_list_item_manager_gc_tiles          (SitListItemManager     *self);

static inline gboolean
sit_list_tile_is_header (SitListTile *tile)
{
  return tile->type == SIT_LIST_TILE_HEADER || tile->type == SIT_LIST_TILE_UNMATCHED_HEADER;
}

static inline gboolean
sit_list_tile_is_footer (SitListTile *tile)
{
  return tile->type == SIT_LIST_TILE_FOOTER || tile->type == SIT_LIST_TILE_UNMATCHED_FOOTER;
}

guint                   sit_list_tile_get_position              (SitListItemManager     *self,
                                                                 SitListTile            *tile);
gpointer                sit_list_tile_get_augment               (SitListItemManager     *self,
                                                                 SitListTile            *tile);
void                    sit_list_tile_set_area                  (SitListItemManager     *self,
                                                                 SitListTile            *tile,
                                                                 const cairo_rectangle_int_t *area);
void                    sit_list_tile_set_area_position         (SitListItemManager     *self,
                                                                 SitListTile            *tile,
                                                                 int                     x,
                                                                 int                     y);
void                    sit_list_tile_set_area_size             (SitListItemManager     *self,
                                                                 SitListTile            *tile,
                                                                 int                     width,
                                                                 int                     height);

SitListTile *           sit_list_tile_split                     (SitListItemManager     *self,
                                                                 SitListTile            *tile,
                                                                 guint                   n_items);

void                    sit_list_item_manager_set_model         (SitListItemManager     *self,
                                                                 SitSelectionModel      *model);
SitSelectionModel *     sit_list_item_manager_get_model         (SitListItemManager     *self);
void                    sit_list_item_manager_set_has_sections  (SitListItemManager     *self,
                                                                 gboolean                has_sections);
gboolean                sit_list_item_manager_get_has_sections  (SitListItemManager     *self);

SitListItemTracker *    sit_list_item_tracker_new               (SitListItemManager     *self);
void                    sit_list_item_tracker_free              (SitListItemManager     *self,
                                                                 SitListItemTracker     *tracker);
void                    sit_list_item_tracker_set_position      (SitListItemManager     *self,
                                                                 SitListItemTracker     *tracker,
                                                                 guint                   position,
                                                                 guint                   n_before,
                                                                 guint                   n_after);
guint                   sit_list_item_tracker_get_position      (SitListItemManager     *self,
                                                                 SitListItemTracker     *tracker);


G_END_DECLS

