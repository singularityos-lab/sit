/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2022 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/sitwindow.h>

G_BEGIN_DECLS

#define SIT_TYPE_ALERT_DIALOG (sit_alert_dialog_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitAlertDialog, sit_alert_dialog, SIT, ALERT_DIALOG, GObject)

SIT_AVAILABLE_IN_4_10
SitAlertDialog *sit_alert_dialog_new               (const char           *format,
                                                    ...) G_GNUC_PRINTF (1, 2);

SIT_AVAILABLE_IN_4_10
gboolean        sit_alert_dialog_get_modal          (SitAlertDialog      *self);

SIT_AVAILABLE_IN_4_10
void            sit_alert_dialog_set_modal          (SitAlertDialog      *self,
                                                     gboolean             modal);

SIT_AVAILABLE_IN_4_10
const char *    sit_alert_dialog_get_message        (SitAlertDialog      *self);

SIT_AVAILABLE_IN_4_10
void            sit_alert_dialog_set_message        (SitAlertDialog      *self,
                                                     const char          *message);

SIT_AVAILABLE_IN_4_10
const char *    sit_alert_dialog_get_detail         (SitAlertDialog      *self);

SIT_AVAILABLE_IN_4_10
void            sit_alert_dialog_set_detail         (SitAlertDialog      *self,
                                                     const char          *detail);

SIT_AVAILABLE_IN_4_10
const char * const *
                sit_alert_dialog_get_buttons        (SitAlertDialog      *self);

SIT_AVAILABLE_IN_4_10
void            sit_alert_dialog_set_buttons        (SitAlertDialog      *self,
                                                     const char * const  *labels);

SIT_AVAILABLE_IN_4_10
int             sit_alert_dialog_get_cancel_button  (SitAlertDialog      *self);

SIT_AVAILABLE_IN_4_10
void            sit_alert_dialog_set_cancel_button  (SitAlertDialog      *self,
                                                     int                  button);
SIT_AVAILABLE_IN_4_10
int             sit_alert_dialog_get_default_button (SitAlertDialog      *self);

SIT_AVAILABLE_IN_4_10
void            sit_alert_dialog_set_default_button (SitAlertDialog      *self,
                                                     int                  button);

SIT_AVAILABLE_IN_4_10
void            sit_alert_dialog_choose             (SitAlertDialog      *self,
                                                     SitWindow           *parent,
                                                     GCancellable        *cancellable,
                                                     GAsyncReadyCallback  callback,
                                                     gpointer             user_data);

SIT_AVAILABLE_IN_4_10
int             sit_alert_dialog_choose_finish      (SitAlertDialog      *self,
                                                     GAsyncResult        *result,
                                                     GError             **error);

SIT_AVAILABLE_IN_4_10
void            sit_alert_dialog_show               (SitAlertDialog      *self,
                                                     SitWindow           *parent);

G_END_DECLS
