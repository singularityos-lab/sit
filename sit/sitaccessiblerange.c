/* sitaccessiblerange.c: Accessible range interface
 *
 * SPDX-FileCopyrightText: 2022 Red Hat Inc.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/**
 * SitAccessibleRange:
 *
 * An interface for accessible objects containing a numeric value.
 *
 * `SitAccessibleRange` describes ranged controls for Assistive Technologies.
 *
 * Ranged controls have a single value within an allowed range that can
 * optionally be changed by the user.
 *
 * This interface is expected to be implemented by controls using the
 * following roles:
 *
 * - `SIT_ACCESSIBLE_ROLE_METER`
 * - `SIT_ACCESSIBLE_ROLE_PROGRESS_BAR`
 * - `SIT_ACCESSIBLE_ROLE_SCROLLBAR`
 * - `SIT_ACCESSIBLE_ROLE_SLIDER`
 * - `SIT_ACCESSIBLE_ROLE_SPIN_BUTTON`
 *
 * If that is not the case, a warning will be issued at run time.
 *
 * In addition to this interface, its implementers are expected to provide the
 * correct values for the following properties:
 *
 * - `SIT_ACCESSIBLE_PROPERTY_VALUE_MAX`
 * - `SIT_ACCESSIBLE_PROPERTY_VALUE_MIN`
 * - `SIT_ACCESSIBLE_PROPERTY_VALUE_NOW`
 * - `SIT_ACCESSIBLE_PROPERTY_VALUE_TEXT`
 *
 * Since: 4.10
 */

#include "config.h"

#include "sitaccessiblerangeprivate.h"

#include "sitaccessibleprivate.h"
#include "sitatcontextprivate.h"
#include "sitaccessiblevalueprivate.h"

G_DEFINE_INTERFACE (SitAccessibleRange, sit_accessible_range, SIT_TYPE_ACCESSIBLE)

static gboolean
sit_accessible_range_default_set_current_value (SitAccessibleRange *accessible_range,
                                                double              value)
{
  return TRUE;
}

static void
sit_accessible_range_default_init (SitAccessibleRangeInterface *iface)
{
  iface->set_current_value = sit_accessible_range_default_set_current_value;
}

/*< private >
 * sit_accessible_range_set_current_value:
 * @self: a `SitAccessibleRange`
 *
 * Sets the current value of this `SitAccessibleRange` to the given value
 *
 * Note that for some widgets implementing this interface, setting a value
 * through the accessibility API makes no sense, so calling this function
 * may in some cases do nothing
 *
 * Returns: true if the call changed the value, and false otherwise
 */
gboolean
sit_accessible_range_set_current_value (SitAccessibleRange *self, double value)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE_RANGE (self), FALSE);

  SitAccessibleRangeInterface *iface = SIT_ACCESSIBLE_RANGE_GET_IFACE (self);

  return iface->set_current_value (self, value);
}
