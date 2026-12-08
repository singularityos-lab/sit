/* GTK - The GIMP Toolkit
 * sitprintcontext.h: Print Context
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


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <pango/pango.h>
#include <sit/print/sitpagesetup.h>


G_BEGIN_DECLS

typedef struct _SitPrintContext SitPrintContext;

#define SIT_TYPE_PRINT_CONTEXT    (sit_print_context_get_type ())
#define SIT_PRINT_CONTEXT(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_CONTEXT, SitPrintContext))
#define SIT_IS_PRINT_CONTEXT(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_CONTEXT))

GDK_AVAILABLE_IN_ALL
GType          sit_print_context_get_type (void) G_GNUC_CONST;


/* Rendering */
GDK_AVAILABLE_IN_ALL
cairo_t      *sit_print_context_get_cairo_context    (SitPrintContext *context);

GDK_AVAILABLE_IN_ALL
SitPageSetup *sit_print_context_get_page_setup       (SitPrintContext *context);
GDK_AVAILABLE_IN_ALL
double        sit_print_context_get_width            (SitPrintContext *context);
GDK_AVAILABLE_IN_ALL
double        sit_print_context_get_height           (SitPrintContext *context);
GDK_AVAILABLE_IN_ALL
double        sit_print_context_get_dpi_x            (SitPrintContext *context);
GDK_AVAILABLE_IN_ALL
double        sit_print_context_get_dpi_y            (SitPrintContext *context);
GDK_AVAILABLE_IN_ALL
gboolean      sit_print_context_get_hard_margins     (SitPrintContext *context,
						      double          *top,
						      double          *bottom,
						      double          *left,
						      double          *right);

/* Fonts */
GDK_AVAILABLE_IN_ALL
PangoFontMap *sit_print_context_get_pango_fontmap    (SitPrintContext *context);
GDK_AVAILABLE_IN_ALL
PangoContext *sit_print_context_create_pango_context (SitPrintContext *context);
GDK_AVAILABLE_IN_ALL
PangoLayout  *sit_print_context_create_pango_layout  (SitPrintContext *context);

/* Needed for preview implementations */
GDK_AVAILABLE_IN_ALL
void         sit_print_context_set_cairo_context     (SitPrintContext *context,
						      cairo_t         *cr,
						      double           dpi_x,
						      double           dpi_y);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPrintContext, g_object_unref)

G_END_DECLS

