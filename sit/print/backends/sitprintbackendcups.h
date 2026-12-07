/* GTK - The GIMP Toolkit
 * sitprintbackendcups.h: Default implementation of SitPrintBackend for the Common Unix Print System (CUPS)
 * Copyright (C) 2006, 2007 Red Hat, Inc.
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

#include <glib-object.h>
#include "sit/print/sitprintbackendprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_PRINT_BACKEND_CUPS             (sit_print_backend_cups_get_type ())
#define SIT_PRINT_BACKEND_CUPS(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_BACKEND_CUPS, SitPrintBackendCups))
#define SIT_IS_PRINT_BACKEND_CUPS(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_BACKEND_CUPS))

typedef struct _SitPrintBackendCups      SitPrintBackendCups;

SitPrintBackend *sit_print_backend_cups_new      (void);
GType          sit_print_backend_cups_get_type (void) G_GNUC_CONST;

G_END_DECLS
