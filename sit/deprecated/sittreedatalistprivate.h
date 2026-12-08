/* gtktreedatalist.h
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

#pragma once

#include <sit/deprecated/sittreemodel.h>
#include <sit/deprecated/sittreesortable.h>

typedef struct _SitTreeDataList SitTreeDataList;
struct _SitTreeDataList
{
  SitTreeDataList *next;

  union {
    int 	   v_int;
    gint8          v_char;
    guint8         v_uchar;
    guint	   v_uint;
    glong	   v_long;
    gulong	   v_ulong;
    gint64	   v_int64;
    guint64        v_uint64;
    float	   v_float;
    double         v_double;
    gpointer	   v_pointer;
  } data;
};

typedef struct _SitTreeDataSortHeader
{
  int sort_column_id;
  SitTreeIterCompareFunc func;
  gpointer data;
  GDestroyNotify destroy;
} SitTreeDataSortHeader;

SitTreeDataList *_sit_tree_data_list_alloc          (void);
void             _sit_tree_data_list_free           (SitTreeDataList *list,
						     GType           *column_headers);
gboolean         _sit_tree_data_list_check_type     (GType            type);
void             _sit_tree_data_list_node_to_value  (SitTreeDataList *list,
						     GType            type,
						     GValue          *value);
void             _sit_tree_data_list_value_to_node  (SitTreeDataList *list,
						     GValue          *value);

SitTreeDataList *_sit_tree_data_list_node_copy      (SitTreeDataList *list,
                                                     GType            type);

/* Header code */
int                    _sit_tree_data_list_compare_func (SitTreeModel *model,
							 SitTreeIter  *a,
							 SitTreeIter  *b,
							 gpointer      user_data);
GList *                _sit_tree_data_list_header_new  (int           n_columns,
							GType        *types);
void                   _sit_tree_data_list_header_free (GList        *header_list);
SitTreeDataSortHeader *_sit_tree_data_list_get_header  (GList        *header_list,
							int           sort_column_id);
GList                 *_sit_tree_data_list_set_header  (GList                  *header_list,
							int                     sort_column_id,
							SitTreeIterCompareFunc  func,
							gpointer                data,
							GDestroyNotify          destroy);

