/* GTK - The GIMP Toolkit
 * sitprinteroptionset.h: printer option set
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
#include "sitprinteroptionprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_PRINTER_OPTION_SET             (sit_printer_option_set_get_type ())
#define SIT_PRINTER_OPTION_SET(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINTER_OPTION_SET, SitPrinterOptionSet))
#define SIT_IS_PRINTER_OPTION_SET(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINTER_OPTION_SET))

typedef struct _SitPrinterOptionSet       SitPrinterOptionSet;
typedef struct _SitPrinterOptionSetClass  SitPrinterOptionSetClass;

struct _SitPrinterOptionSet
{
  GObject parent_instance;

  /*< private >*/
  GPtrArray *array;
  GHashTable *hash;
};

struct _SitPrinterOptionSetClass
{
  GObjectClass parent_class;

  void (*changed) (SitPrinterOptionSet *option);


  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

typedef void (*SitPrinterOptionSetFunc) (SitPrinterOption  *option,
					 gpointer           user_data);


SIT_AVAILABLE_IN_ALL
GType   sit_printer_option_set_get_type       (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitPrinterOptionSet *sit_printer_option_set_new              (void);
SIT_AVAILABLE_IN_ALL
void                 sit_printer_option_set_add              (SitPrinterOptionSet     *set,
							      SitPrinterOption        *option);
SIT_AVAILABLE_IN_ALL
void                 sit_printer_option_set_remove           (SitPrinterOptionSet     *set,
							      SitPrinterOption        *option);
SIT_AVAILABLE_IN_ALL
SitPrinterOption *   sit_printer_option_set_lookup           (SitPrinterOptionSet     *set,
							      const char              *name);
SIT_AVAILABLE_IN_ALL
void                 sit_printer_option_set_foreach          (SitPrinterOptionSet     *set,
							      SitPrinterOptionSetFunc  func,
							      gpointer                 user_data);
SIT_AVAILABLE_IN_ALL
void                 sit_printer_option_set_clear_conflicts  (SitPrinterOptionSet     *set);
SIT_AVAILABLE_IN_ALL
GList *              sit_printer_option_set_get_groups       (SitPrinterOptionSet     *set);
SIT_AVAILABLE_IN_ALL
void                 sit_printer_option_set_foreach_in_group (SitPrinterOptionSet     *set,
							      const char              *group,
							      SitPrinterOptionSetFunc  func,
							      gpointer                 user_data);

G_END_DECLS

