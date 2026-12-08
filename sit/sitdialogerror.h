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

G_BEGIN_DECLS

/**
 * SIT_DIALOG_ERROR:
 *
 * The error domain for errors returned by async dialog functions.
 *
 * Since: 4.10
 */
#define SIT_DIALOG_ERROR (sit_dialog_error_quark ())

/**
 * SitDialogError:
 * @SIT_DIALOG_ERROR_FAILED: Generic error condition for when
 *   an operation fails and no more specific code is applicable
 * @SIT_DIALOG_ERROR_CANCELLED: The async function call was cancelled
 *   via its `GCancellable`
 * @SIT_DIALOG_ERROR_DISMISSED: The operation was cancelled
 *   by the user (via a Cancel or Close button)
 *
 * Error codes in the `SIT_DIALOG_ERROR` domain that can be returned
 * by async dialog functions.
 *
 * Since: 4.10
 */
typedef enum
{
  SIT_DIALOG_ERROR_FAILED,
  SIT_DIALOG_ERROR_CANCELLED,
  SIT_DIALOG_ERROR_DISMISSED
} SitDialogError;

SIT_AVAILABLE_IN_4_10
GQuark sit_dialog_error_quark (void);

G_END_DECLS
