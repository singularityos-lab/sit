/* sitpopoverbin.h: A single-child container with a popover
 *
 * SPDX-FileCopyrightText: 2025  Emmanuele Bassi
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>
#include <sit/sitpopover.h>

G_BEGIN_DECLS

#define SIT_TYPE_POPOVER_BIN (sit_popover_bin_get_type())

GDK_AVAILABLE_IN_4_22
G_DECLARE_FINAL_TYPE (SitPopoverBin, sit_popover_bin, SIT, POPOVER_BIN, SitWidget)

GDK_AVAILABLE_IN_4_22
SitWidget *     sit_popover_bin_new             (void);

GDK_AVAILABLE_IN_4_22
void            sit_popover_bin_set_child       (SitPopoverBin *self,
                                                 SitWidget     *child);
GDK_AVAILABLE_IN_4_22
SitWidget *     sit_popover_bin_get_child       (SitPopoverBin *self);

GDK_AVAILABLE_IN_4_22
void            sit_popover_bin_set_menu_model  (SitPopoverBin *self,
                                                 GMenuModel    *model);
GDK_AVAILABLE_IN_4_22
GMenuModel *    sit_popover_bin_get_menu_model  (SitPopoverBin *self);
GDK_AVAILABLE_IN_4_22
void            sit_popover_bin_set_popover     (SitPopoverBin *self,
                                                 SitWidget     *popover);
GDK_AVAILABLE_IN_4_22
SitWidget *     sit_popover_bin_get_popover     (SitPopoverBin *self);
GDK_AVAILABLE_IN_4_22
void            sit_popover_bin_popup           (SitPopoverBin *self);
GDK_AVAILABLE_IN_4_22
void            sit_popover_bin_popdown         (SitPopoverBin *self);

GDK_AVAILABLE_IN_4_22
void            sit_popover_bin_set_handle_input (SitPopoverBin *self,
                                                  gboolean       handle_input);
GDK_AVAILABLE_IN_4_22
gboolean        sit_popover_bin_get_handle_input (SitPopoverBin *self);

G_END_DECLS
