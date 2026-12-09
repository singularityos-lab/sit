/* GTK - The GIMP Toolkit
 * sitprintoperationpreview.h: Abstract print preview interface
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

#include <cairo.h>
#include <sit/print/sitprintcontext.h>

G_BEGIN_DECLS

#define SIT_TYPE_PRINT_OPERATION_PREVIEW                  (sit_print_operation_preview_get_type ())
#define SIT_PRINT_OPERATION_PREVIEW(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PRINT_OPERATION_PREVIEW, SitPrintOperationPreview))
#define SIT_IS_PRINT_OPERATION_PREVIEW(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PRINT_OPERATION_PREVIEW))
#define SIT_PRINT_OPERATION_PREVIEW_GET_IFACE(obj)        (G_TYPE_INSTANCE_GET_INTERFACE ((obj), SIT_TYPE_PRINT_OPERATION_PREVIEW, SitPrintOperationPreviewIface))

typedef struct _SitPrintOperationPreview      SitPrintOperationPreview;      /*dummy typedef */
typedef struct _SitPrintOperationPreviewIface SitPrintOperationPreviewIface;


struct _SitPrintOperationPreviewIface
{
  GTypeInterface g_iface;

  /* signals */
  void              (*ready)          (SitPrintOperationPreview *preview,
				       SitPrintContext          *context);
  void              (*got_page_size)  (SitPrintOperationPreview *preview,
				       SitPrintContext          *context,
				       SitPageSetup             *page_setup);

  /* methods */
  void              (*render_page)    (SitPrintOperationPreview *preview,
				       int                       page_nr);
  gboolean          (*is_selected)    (SitPrintOperationPreview *preview,
				       int                       page_nr);
  void              (*end_preview)    (SitPrintOperationPreview *preview);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
  void (*_sit_reserved5) (void);
  void (*_sit_reserved6) (void);
  void (*_sit_reserved7) (void);
  void (*_sit_reserved8) (void);
};

SIT_AVAILABLE_IN_ALL
GType   sit_print_operation_preview_get_type       (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
void     sit_print_operation_preview_render_page (SitPrintOperationPreview *preview,
						  int                       page_nr);
SIT_AVAILABLE_IN_ALL
void     sit_print_operation_preview_end_preview (SitPrintOperationPreview *preview);
SIT_AVAILABLE_IN_ALL
gboolean sit_print_operation_preview_is_selected (SitPrintOperationPreview *preview,
						  int                       page_nr);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPrintOperationPreview, g_object_unref)

G_END_DECLS

