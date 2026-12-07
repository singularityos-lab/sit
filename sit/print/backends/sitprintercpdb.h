/* SitPrinterCpdb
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
#include <cpdb/cpdb-frontend.h>
#include <sit/print/sitprinterprivate.h>

G_BEGIN_DECLS

#define SIT_TYPE_PRINTER_CPDB           (sit_printer_cpdb_get_type ())
G_DECLARE_FINAL_TYPE                    (SitPrinterCpdb, sit_printer_cpdb, SIT, PRINTER_CPDB, SitPrinter)

struct _SitPrinterCpdb
{
  SitPrinter parent_instance;
  cpdb_printer_obj_t *printer_obj;
};

void                  sit_printer_cpdb_register_type          (GTypeModule          *module);

cpdb_printer_obj_t   *sit_printer_cpdb_get_printer_obj        (SitPrinterCpdb       *cpdb_printer);

void                  sit_printer_cpdb_set_printer_obj        (SitPrinterCpdb       *cpdb_printer,
                                                               cpdb_printer_obj_t   *printer_obj);

G_END_DECLS
