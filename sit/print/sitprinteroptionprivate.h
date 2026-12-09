/* GTK - The GIMP Toolkit
 * sitprinteroption.h: printer option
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

/* This is a "semi-private" header; it is meant only for
 * alternate SitPrintDialog backend modules; no stability guarantees
 * are made at this point
 */
#ifndef SIT_PRINT_BACKEND_ENABLE_UNSUPPORTED
#error "SitPrintBackend is not supported API for general use"
#endif

#include <glib-object.h>
#include <sit/display.h>

G_BEGIN_DECLS

#define SIT_TYPE_PRINTER_OPTION             (sit_printer_option_get_type ())
#define SIT_PRINTER_OPTION(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINTER_OPTION, SitPrinterOption))
#define SIT_IS_PRINTER_OPTION(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINTER_OPTION))

typedef struct _SitPrinterOption       SitPrinterOption;
typedef struct _SitPrinterOptionClass  SitPrinterOptionClass;

#define SIT_PRINTER_OPTION_GROUP_IMAGE_QUALITY "ImageQuality"
#define SIT_PRINTER_OPTION_GROUP_FINISHING "Finishing"

typedef enum {
  SIT_PRINTER_OPTION_TYPE_BOOLEAN,
  SIT_PRINTER_OPTION_TYPE_PICKONE,
  SIT_PRINTER_OPTION_TYPE_PICKONE_PASSWORD,
  SIT_PRINTER_OPTION_TYPE_PICKONE_PASSCODE,
  SIT_PRINTER_OPTION_TYPE_PICKONE_REAL,
  SIT_PRINTER_OPTION_TYPE_PICKONE_INT,
  SIT_PRINTER_OPTION_TYPE_PICKONE_STRING,
  SIT_PRINTER_OPTION_TYPE_ALTERNATIVE,
  SIT_PRINTER_OPTION_TYPE_STRING,
  SIT_PRINTER_OPTION_TYPE_FILESAVE,
  SIT_PRINTER_OPTION_TYPE_INFO
} SitPrinterOptionType;

struct _SitPrinterOption
{
  GObject parent_instance;

  char *name;
  char *display_text;
  SitPrinterOptionType type;

  char *value;

  int num_choices;
  char **choices;
  char **choices_display;

  gboolean activates_default;

  gboolean has_conflict;
  char *group;
};

struct _SitPrinterOptionClass
{
  GObjectClass parent_class;

  void (*changed) (SitPrinterOption *option);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

SIT_AVAILABLE_IN_ALL
GType   sit_printer_option_get_type       (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitPrinterOption *sit_printer_option_new                    (const char           *name,
							     const char           *display_text,
							     SitPrinterOptionType  type);
SIT_AVAILABLE_IN_ALL
void              sit_printer_option_set                    (SitPrinterOption     *option,
							     const char           *value);
SIT_AVAILABLE_IN_ALL
void              sit_printer_option_set_has_conflict       (SitPrinterOption     *option,
							     gboolean              has_conflict);
SIT_AVAILABLE_IN_ALL
void              sit_printer_option_clear_has_conflict     (SitPrinterOption     *option);
SIT_AVAILABLE_IN_ALL
void              sit_printer_option_set_boolean            (SitPrinterOption     *option,
							     gboolean              value);
SIT_AVAILABLE_IN_ALL
void              sit_printer_option_allocate_choices       (SitPrinterOption     *option,
							     int                   num);
SIT_AVAILABLE_IN_ALL
void              sit_printer_option_choices_from_array     (SitPrinterOption     *option,
                                                             int                   num_choices,
                                                             const char           **choices,
                                                             const char           **choices_display);
SIT_AVAILABLE_IN_ALL
gboolean          sit_printer_option_has_choice             (SitPrinterOption     *option,
							    const char           *choice);
SIT_AVAILABLE_IN_ALL
void              sit_printer_option_set_activates_default (SitPrinterOption     *option,
							    gboolean              activates);
SIT_AVAILABLE_IN_ALL
gboolean          sit_printer_option_get_activates_default (SitPrinterOption     *option);


G_END_DECLS



