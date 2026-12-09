/* SitPrinter
 * Copyright (C) 2006 John (J5) Palmieri <johnp@redhat.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_UNIX_PRINT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/situnixprint.h> can be included directly."
#endif

#include <cairo.h>
#include <sit/sit.h>

G_BEGIN_DECLS

#define SIT_TYPE_PRINT_CAPABILITIES (sit_print_capabilities_get_type ())

/* Note, this type is manually registered with GObject in sitprinter.c
 * If you add any flags, update the registration as well!
 */
/**
 * SitPrintCapabilities:
 * @SIT_PRINT_CAPABILITY_PAGE_SET: Print dialog will offer printing even/odd pages.
 * @SIT_PRINT_CAPABILITY_COPIES: Print dialog will allow to print multiple copies.
 * @SIT_PRINT_CAPABILITY_COLLATE: Print dialog will allow to collate multiple copies.
 * @SIT_PRINT_CAPABILITY_REVERSE: Print dialog will allow to print pages in reverse order.
 * @SIT_PRINT_CAPABILITY_SCALE: Print dialog will allow to scale the output.
 * @SIT_PRINT_CAPABILITY_GENERATE_PDF: The program will send the document to
 *   the printer in PDF format
 * @SIT_PRINT_CAPABILITY_GENERATE_PS: The program will send the document to
 *   the printer in Postscript format
 * @SIT_PRINT_CAPABILITY_PREVIEW: Print dialog will offer a preview
 * @SIT_PRINT_CAPABILITY_NUMBER_UP: Print dialog will offer printing multiple
 *   pages per sheet
 * @SIT_PRINT_CAPABILITY_NUMBER_UP_LAYOUT: Print dialog will allow to rearrange
 *   pages when printing multiple pages per sheet
 *
 * Specifies which features the print dialog should offer.
 *
 * If neither %SIT_PRINT_CAPABILITY_GENERATE_PDF nor
 * %SIT_PRINT_CAPABILITY_GENERATE_PS is specified, SIT assumes that all
 * formats are supported.
 */
typedef enum
{
  SIT_PRINT_CAPABILITY_PAGE_SET         = 1 << 0,
  SIT_PRINT_CAPABILITY_COPIES           = 1 << 1,
  SIT_PRINT_CAPABILITY_COLLATE          = 1 << 2,
  SIT_PRINT_CAPABILITY_REVERSE          = 1 << 3,
  SIT_PRINT_CAPABILITY_SCALE            = 1 << 4,
  SIT_PRINT_CAPABILITY_GENERATE_PDF     = 1 << 5,
  SIT_PRINT_CAPABILITY_GENERATE_PS      = 1 << 6,
  SIT_PRINT_CAPABILITY_PREVIEW          = 1 << 7,
  SIT_PRINT_CAPABILITY_NUMBER_UP        = 1 << 8,
  SIT_PRINT_CAPABILITY_NUMBER_UP_LAYOUT = 1 << 9
} SitPrintCapabilities;

SIT_AVAILABLE_IN_ALL
GType sit_print_capabilities_get_type (void) G_GNUC_CONST;

#define SIT_TYPE_PRINTER                  (sit_printer_get_type ())
#define SIT_PRINTER(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINTER, SitPrinter))
#define SIT_IS_PRINTER(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINTER))

typedef struct _SitPrinter      SitPrinter;
typedef struct _SitPrintBackend SitPrintBackend;

SIT_AVAILABLE_IN_ALL
GType                    sit_printer_get_type              (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitPrinter              *sit_printer_new                   (const char      *name,
							    SitPrintBackend *backend,
							    gboolean         virtual_);
SIT_AVAILABLE_IN_ALL
SitPrintBackend         *sit_printer_get_backend           (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
const char *            sit_printer_get_name              (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
const char *            sit_printer_get_state_message     (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
const char *            sit_printer_get_description       (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
const char *            sit_printer_get_location          (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
const char *            sit_printer_get_icon_name         (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
int                      sit_printer_get_job_count         (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_is_active             (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_is_paused             (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_is_accepting_jobs     (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_is_virtual            (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_is_default            (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_accepts_pdf           (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_accepts_ps            (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
GList                   *sit_printer_list_papers           (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
SitPageSetup            *sit_printer_get_default_page_size (SitPrinter      *printer);
SIT_AVAILABLE_IN_ALL
int                      sit_printer_compare               (SitPrinter *a,
						    	    SitPrinter *b);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_has_details           (SitPrinter       *printer);
SIT_AVAILABLE_IN_ALL
void                     sit_printer_request_details       (SitPrinter       *printer);
SIT_AVAILABLE_IN_ALL
SitPrintCapabilities     sit_printer_get_capabilities      (SitPrinter       *printer);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_get_hard_margins      (SitPrinter       *printer,
                                                            double           *top,
                                                            double           *bottom,
                                                            double           *left,
                                                            double           *right);
SIT_AVAILABLE_IN_ALL
gboolean                 sit_printer_get_hard_margins_for_paper_size (SitPrinter       *printer,
								      SitPaperSize     *paper_size,
								      double           *top,
								      double           *bottom,
								      double           *left,
								      double           *right);

/**
 * SitPrinterFunc:
 * @printer: a `SitPrinter`
 * @data: (closure): user data passed to sit_enumerate_printers()
 *
 * The type of function passed to sit_enumerate_printers().
 *
 * Note that you need to ref @printer, if you want to keep
 * a reference to it after the function has returned.
 *
 * Returns: %TRUE to stop the enumeration, %FALSE to continue
 */
typedef gboolean (*SitPrinterFunc) (SitPrinter *printer,
				    gpointer    data);

SIT_AVAILABLE_IN_ALL
void                     sit_enumerate_printers        (SitPrinterFunc   func,
							gpointer         data,
							GDestroyNotify   destroy,
							gboolean         wait);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPrinter, g_object_unref)

G_END_DECLS

