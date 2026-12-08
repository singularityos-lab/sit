/* sitaccessiblerange.h: Accessible range interface
 *
 * SPDX-FileCopyrightText: 2022 Red Hat Inc.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitaccessible.h>

G_BEGIN_DECLS
#define SIT_TYPE_ACCESSIBLE_RANGE (sit_accessible_range_get_type())

GDK_AVAILABLE_IN_4_10
G_DECLARE_INTERFACE (SitAccessibleRange, sit_accessible_range, SIT, ACCESSIBLE_RANGE, SitAccessible)

struct _SitAccessibleRangeInterface
{
  GTypeInterface g_iface;

  /**
   * SitAccessibleRangeInterface::set_current_value:
   * @self: a `SitAccessibleRange`
   * @value: the value to set
   *
   * Sets the current value of the accessible range.
   *
   * This operation should behave similarly as if the user performed the
   * action.
   *
   * Returns: true if the operation was performed, false otherwise
   *
   * Since: 4.10
   */
  gboolean (* set_current_value) (SitAccessibleRange *self,
                                  double              value);
};

G_END_DECLS
