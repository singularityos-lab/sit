/* GTK - The GIMP Toolkit
 * sitprintbackendcpdb.h: Default implementation of SitPrintBackend
 * for the Common Print Dialog Backends (CPDB)
 * Copyright (C) 2022, 2023 TinyTrebuchet <tinytrebuchet@protonmail.com>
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
#include <sit/sit.h>
#include "sit/print/sitprintbackendprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_PRINT_BACKEND_CPDB             (sit_print_backend_cpdb_get_type ())
#define SIT_PRINT_BACKEND_CPDB(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_BACKEND_CPDB, SitPrintBackendCpdb))
#define SIT_IS_PRINT_BACKEND_CPDB(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_BACKEND_CPDB))

typedef struct _SitPrintBackendCpdbClass SitPrintBackendCpdbClass;
typedef struct _SitPrintBackendCpdb      SitPrintBackendCpdb;

SitPrintBackend  *sit_print_backend_cpdb_new        (void);
GType             sit_print_backend_cpdb_get_type   (void) G_GNUC_CONST;

G_END_DECLS
