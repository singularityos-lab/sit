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

#include "sitprintoperation.h"

G_BEGIN_DECLS

/* Page drawing states */
typedef enum
{
  SIT_PAGE_DRAWING_STATE_READY,
  SIT_PAGE_DRAWING_STATE_DRAWING,
  SIT_PAGE_DRAWING_STATE_DEFERRED_DRAWING
} SitPageDrawingState;

struct _SitPrintOperationPrivate
{
  SitPrintOperationAction action;
  SitPrintStatus status;
  GError *error;
  char *status_string;
  SitPageSetup *default_page_setup;
  SitPrintSettings *print_settings;
  char *job_name;
  int nr_of_pages;
  int nr_of_pages_to_print;
  int page_position;
  int current_page;
  SitUnit unit;
  char *export_filename;
  guint use_full_page      : 1;
  guint track_print_status : 1;
  guint show_progress      : 1;
  guint cancelled          : 1;
  guint allow_async        : 1;
  guint is_sync            : 1;
  guint support_selection  : 1;
  guint has_selection      : 1;
  guint embed_page_setup   : 1;

  SitPageDrawingState      page_drawing_state;

  guint print_pages_idle_id;
  guint show_progress_timeout_id;

  SitPrintContext *print_context;
  
  SitPrintPages print_pages;
  SitPageRange *page_ranges;
  int num_page_ranges;
  
  int manual_num_copies;
  guint manual_collation   : 1;
  guint manual_reverse     : 1;
  guint manual_orientation : 1;
  double manual_scale;
  SitPageSet manual_page_set;
  guint manual_number_up;
  SitNumberUpLayout manual_number_up_layout;

  SitWidget *custom_widget;
  char *custom_tab_label;
  
  gpointer platform_data;
  GDestroyNotify free_platform_data;

  GMainLoop *rloop; /* recursive mainloop */

  void (*start_page) (SitPrintOperation *operation,
		      SitPrintContext   *print_context,
		      SitPageSetup      *page_setup);
  void (*end_page)   (SitPrintOperation *operation,
		      SitPrintContext   *print_context);
  void (*end_run)    (SitPrintOperation *operation,
		      gboolean           wait,
		      gboolean           cancelled);
};


typedef void (* SitPrintOperationPrintFunc) (SitPrintOperation      *op,
					     SitWindow              *parent,
					     gboolean                do_print,
					     SitPrintOperationResult result);

SitPrintOperationResult _sit_print_operation_platform_backend_run_dialog             (SitPrintOperation           *operation,
										      gboolean                     show_dialog,
										      SitWindow                   *parent,
										      gboolean                    *do_print);
void                    _sit_print_operation_platform_backend_run_dialog_async       (SitPrintOperation           *op,
										      gboolean                     show_dialog,
										      SitWindow                   *parent,
										      SitPrintOperationPrintFunc   print_cb);
void                    _sit_print_operation_platform_backend_launch_preview         (SitPrintOperation           *op,
										      cairo_surface_t             *surface,
										      SitWindow                   *parent,
										      const char                  *filename);
cairo_surface_t *       _sit_print_operation_platform_backend_create_preview_surface (SitPrintOperation           *op,
										      SitPageSetup                *page_setup,
										      double                      *dpi_x,
										      double                      *dpi_y,
										      char                        **target);
void                    _sit_print_operation_platform_backend_resize_preview_surface (SitPrintOperation           *op,
										      SitPageSetup                *page_setup,
										      cairo_surface_t             *surface);
void                    _sit_print_operation_platform_backend_preview_start_page     (SitPrintOperation *op,
										      cairo_surface_t *surface,
										      cairo_t *cr);
void                    _sit_print_operation_platform_backend_preview_end_page       (SitPrintOperation *op,
										      cairo_surface_t *surface,
										      cairo_t *cr);

void _sit_print_operation_set_status (SitPrintOperation *op,
				      SitPrintStatus     status,
				      const char        *string);

/* SitPrintContext private functions: */

SitPrintContext *_sit_print_context_new                             (SitPrintOperation *op);
void             _sit_print_context_set_page_setup                  (SitPrintContext   *context,
								     SitPageSetup      *page_setup);
void             _sit_print_context_translate_into_margin           (SitPrintContext   *context);
void             _sit_print_context_rotate_according_to_orientation (SitPrintContext   *context);
void             _sit_print_context_reverse_according_to_orientation (SitPrintContext *context);
void             _sit_print_context_set_hard_margins                (SitPrintContext   *context,
								     double             top,
								     double             bottom,
								     double             left,
								     double             right);

G_END_DECLS

