/* GTK - The GIMP Toolkit
 * sitnativedialog.h: Native dialog
 * Copyright (C) 2015, Red Hat, Inc.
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

#include <sit/sitwindow.h>

G_BEGIN_DECLS

#define SIT_TYPE_NATIVE_DIALOG             (sit_native_dialog_get_type ())

SIT_AVAILABLE_IN_ALL
G_DECLARE_DERIVABLE_TYPE (SitNativeDialog, sit_native_dialog, SIT, NATIVE_DIALOG, GObject)

/**
 * SitNativeDialogClass:
 * @response: class handler for the `SitNativeDialog::response` signal
 *
 * Class structure for `SitNativeDialog`.
 */
struct _SitNativeDialogClass
{
  /*< private >*/
  GObjectClass parent_class;

  /*< public >*/
  void (* response) (SitNativeDialog *self, int response_id);

  /* <private> */
  void (* show) (SitNativeDialog *self);
  void (* hide) (SitNativeDialog *self);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

SIT_AVAILABLE_IN_ALL
void                  sit_native_dialog_show (SitNativeDialog *self);
SIT_AVAILABLE_IN_ALL
void                  sit_native_dialog_hide (SitNativeDialog *self);
SIT_AVAILABLE_IN_ALL
void                  sit_native_dialog_destroy (SitNativeDialog *self);
SIT_AVAILABLE_IN_ALL
gboolean              sit_native_dialog_get_visible (SitNativeDialog *self);
SIT_AVAILABLE_IN_ALL
void                  sit_native_dialog_set_modal (SitNativeDialog *self,
                                                   gboolean modal);
SIT_AVAILABLE_IN_ALL
gboolean              sit_native_dialog_get_modal (SitNativeDialog *self);
SIT_AVAILABLE_IN_ALL
void                  sit_native_dialog_set_title (SitNativeDialog *self,
                                                   const char *title);
SIT_AVAILABLE_IN_ALL
const char *          sit_native_dialog_get_title (SitNativeDialog *self);
SIT_AVAILABLE_IN_ALL
void                  sit_native_dialog_set_transient_for (SitNativeDialog *self,
                                                           SitWindow *parent);
SIT_AVAILABLE_IN_ALL
SitWindow *           sit_native_dialog_get_transient_for (SitNativeDialog *self);

G_END_DECLS

