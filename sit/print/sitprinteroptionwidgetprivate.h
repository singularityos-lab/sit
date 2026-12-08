/* SitPrinterOptionWidget 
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

#include <sit/sit.h>
#include "sitprinteroptionprivate.h"

G_BEGIN_DECLS

#define SIT_TYPE_PRINTER_OPTION_WIDGET                  (sit_printer_option_widget_get_type ())
#define SIT_PRINTER_OPTION_WIDGET(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINTER_OPTION_WIDGET, SitPrinterOptionWidget))
#define SIT_PRINTER_OPTION_WIDGET_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PRINTER_OPTION_WIDGET, SitPrinterOptionWidgetClass))
#define SIT_IS_PRINTER_OPTION_WIDGET(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINTER_OPTION_WIDGET))
#define SIT_IS_PRINTER_OPTION_WIDGET_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PRINTER_OPTION_WIDGET))
#define SIT_PRINTER_OPTION_WIDGET_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PRINTER_OPTION_WIDGET, SitPrinterOptionWidgetClass))


typedef struct _SitPrinterOptionWidget         SitPrinterOptionWidget;
typedef struct _SitPrinterOptionWidgetClass    SitPrinterOptionWidgetClass;
typedef struct SitPrinterOptionWidgetPrivate   SitPrinterOptionWidgetPrivate;

struct _SitPrinterOptionWidget
{
  SitBox parent_instance;

  SitPrinterOptionWidgetPrivate *priv;
};

struct _SitPrinterOptionWidgetClass
{
  SitBoxClass parent_class;

  void (*changed) (SitPrinterOptionWidget *widget);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

SIT_AVAILABLE_IN_ALL
GType	     sit_printer_option_widget_get_type           (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget   *sit_printer_option_widget_new                (SitPrinterOption       *source);
SIT_AVAILABLE_IN_ALL
void         sit_printer_option_widget_set_source         (SitPrinterOptionWidget *setting,
		 					   SitPrinterOption       *source);
SIT_AVAILABLE_IN_ALL
gboolean     sit_printer_option_widget_has_external_label (SitPrinterOptionWidget *setting);
SIT_AVAILABLE_IN_ALL
SitWidget   *sit_printer_option_widget_get_external_label (SitPrinterOptionWidget *setting);
SIT_AVAILABLE_IN_ALL
const char *sit_printer_option_widget_get_value          (SitPrinterOptionWidget *setting);

G_END_DECLS

