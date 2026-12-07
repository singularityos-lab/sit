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
 

#include "sitprintercpdb.h"

enum {
  PROP_0,
  PROP_PRINTER_OBJ
};

static void sit_printer_cpdb_set_property (GObject      *object,
                                           guint         prop_id,
                                           const GValue *value,
                                           GParamSpec   *pspec);
static void sit_printer_cpdb_get_property (GObject      *object,
                                           guint         prop_id,
                                           GValue       *value,
                                           GParamSpec   *pspec);

G_DEFINE_TYPE (SitPrinterCpdb, sit_printer_cpdb, SIT_TYPE_PRINTER)

static void
sit_printer_cpdb_class_init (SitPrinterCpdbClass *klass)
{

  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->set_property = sit_printer_cpdb_set_property;
  object_class->get_property = sit_printer_cpdb_get_property;

  g_object_class_install_property (G_OBJECT_CLASS (klass),
                                   PROP_PRINTER_OBJ,
                                   g_param_spec_pointer ("printer-obj", 
                                                         NULL, 
                                                         NULL,
                                                         G_PARAM_READWRITE));
}

static void
sit_printer_cpdb_init (SitPrinterCpdb *self)
{
}

static void
sit_printer_cpdb_set_property (GObject         *object,
                               guint            prop_id,
                               const GValue    *value,
                               GParamSpec      *pspec)
{
  SitPrinterCpdb *printer_cpdb = SIT_PRINTER_CPDB (object);
  switch (prop_id)
    {
    case PROP_PRINTER_OBJ:
      printer_cpdb->printer_obj = g_value_get_pointer (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_printer_cpdb_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  SitPrinterCpdb *printer_cpdb = SIT_PRINTER_CPDB (object);
  switch (prop_id)
    {
    case PROP_PRINTER_OBJ:
      g_value_set_pointer (value, printer_cpdb->printer_obj);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

cpdb_printer_obj_t *
sit_printer_cpdb_get_printer_obj (SitPrinterCpdb *cpdb_printer)
{
  return cpdb_printer->printer_obj;
}

void
sit_printer_cpdb_set_printer_obj (SitPrinterCpdb *cpdb_printer,
                                  cpdb_printer_obj_t *printer_obj)
{
  cpdb_printer->printer_obj = printer_obj;
}
