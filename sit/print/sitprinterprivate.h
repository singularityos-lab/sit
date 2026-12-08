/* GTK - The GIMP Toolkit
 * sitprintoperation.h: Print Operation
 * Copyright (C) 2006, Red Hat, Inc.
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

#include <sit/sit.h>
#include "situnixprint.h"
#include "sitprinteroptionsetprivate.h"

G_BEGIN_DECLS

#define SIT_PRINTER_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PRINTER, SitPrinterClass))
#define SIT_IS_PRINTER_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PRINTER))
#define SIT_PRINTER_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PRINTER, SitPrinterClass))

typedef struct _SitPrinterClass     SitPrinterClass;
typedef struct _SitPrinterPrivate   SitPrinterPrivate;

struct _SitPrinter
{
  GObject parent_instance;
};

struct _SitPrinterClass
{
  GObjectClass parent_class;

  void (*details_acquired) (SitPrinter *printer,
                            gboolean    success);
};

SitPrinterOptionSet *_sit_printer_get_options               (SitPrinter          *printer,
							     SitPrintSettings    *settings,
							     SitPageSetup        *page_setup,
							     SitPrintCapabilities capabilities);
gboolean             _sit_printer_mark_conflicts            (SitPrinter          *printer,
							     SitPrinterOptionSet *options);
void                 _sit_printer_get_settings_from_options (SitPrinter          *printer,
							     SitPrinterOptionSet *options,
							     SitPrintSettings    *settings);
void                 _sit_printer_prepare_for_print         (SitPrinter          *printer,
							     SitPrintJob         *print_job,
							     SitPrintSettings    *settings,
							     SitPageSetup        *page_setup);
cairo_surface_t *    _sit_printer_create_cairo_surface      (SitPrinter          *printer,
							     SitPrintSettings    *settings,
							     double               width,
							     double               height,
							     GIOChannel          *cache_io);
GHashTable *         _sit_printer_get_custom_widgets        (SitPrinter          *printer);

/* SitPrintJob private methods: */
SIT_AVAILABLE_IN_ALL
void sit_print_job_set_status (SitPrintJob   *job,
			       SitPrintStatus status);

SitPrinter *         sit_printer_find (const char *name);

G_END_DECLS
