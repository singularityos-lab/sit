/*
 * Copyright © 2019 Matthias Clasen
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS

/**
 * SitSorterOrder:
 * @SIT_SORTER_ORDER_PARTIAL: A partial order. Any `SitOrdering` is possible.
 * @SIT_SORTER_ORDER_NONE: No order, all elements are considered equal.
 *   sit_sorter_compare() will only return %SIT_ORDERING_EQUAL.
 * @SIT_SORTER_ORDER_TOTAL: A total order. sit_sorter_compare() will only
 *   return %SIT_ORDERING_EQUAL if an item is compared with itself. Two
 *   different items will never cause this value to be returned.
 *
 * Describes the type of order that a `SitSorter` may produce.
 */
typedef enum {
  SIT_SORTER_ORDER_PARTIAL,
  SIT_SORTER_ORDER_NONE,
  SIT_SORTER_ORDER_TOTAL
} SitSorterOrder;

/**
 * SitSorterChange:
 * @SIT_SORTER_CHANGE_DIFFERENT: The sorter change cannot be described
 *   by any of the other enumeration values
 * @SIT_SORTER_CHANGE_INVERTED: The sort order was inverted. Comparisons
 *   that returned %SIT_ORDERING_SMALLER now return %SIT_ORDERING_LARGER
 *   and vice versa. Other comparisons return the same values as before.
 * @SIT_SORTER_CHANGE_LESS_STRICT: The sorter is less strict: Comparisons
 *   may now return %SIT_ORDERING_EQUAL that did not do so before.
 * @SIT_SORTER_CHANGE_MORE_STRICT: The sorter is more strict: Comparisons
 *   that did return %SIT_ORDERING_EQUAL may not do so anymore.
 *
 * Describes changes in a sorter in more detail and allows users
 * to optimize resorting.
 */
typedef enum {
  SIT_SORTER_CHANGE_DIFFERENT,
  SIT_SORTER_CHANGE_INVERTED,
  SIT_SORTER_CHANGE_LESS_STRICT,
  SIT_SORTER_CHANGE_MORE_STRICT
} SitSorterChange;

#define SIT_TYPE_SORTER             (sit_sorter_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_DERIVABLE_TYPE (SitSorter, sit_sorter, SIT, SORTER, GObject)

/**
 * SitSorterClass
 * @compare: Compare two items. See sit_sorter_compare() for details.
 * @get_order: Get the `SitSorderOrder` that applies to the current sorter.
 *   If unimplemented, it returns %SIT_SORTER_ORDER_PARTIAL.
 *
 * The virtual table for `SitSorter`.
 */
struct _SitSorterClass
{
  GObjectClass parent_class;

  SitOrdering           (* compare)                             (SitSorter              *self,
                                                                 gpointer                item1,
                                                                 gpointer                item2);

  /* optional */
  SitSorterOrder        (* get_order)                           (SitSorter              *self);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
  void (*_sit_reserved5) (void);
  void (*_sit_reserved6) (void);
  void (*_sit_reserved7) (void);
  void (*_sit_reserved8) (void);
};

SIT_AVAILABLE_IN_ALL
SitOrdering             sit_sorter_compare                      (SitSorter              *self,
                                                                 gpointer                item1,
                                                                 gpointer                item2);
SIT_AVAILABLE_IN_ALL
SitSorterOrder          sit_sorter_get_order                    (SitSorter              *self);

/* for sorter implementations */
SIT_AVAILABLE_IN_ALL
void                    sit_sorter_changed                      (SitSorter              *self,
                                                                 SitSorterChange         change);


G_END_DECLS


