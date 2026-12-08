/* GTK - The GIMP Toolkit
 * sitpagesetup.h: Page Setup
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

#include <sit/print/sitpapersize.h>


G_BEGIN_DECLS

typedef struct _SitPageSetup SitPageSetup;

#define SIT_TYPE_PAGE_SETUP    (sit_page_setup_get_type ())
#define SIT_PAGE_SETUP(obj)    (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PAGE_SETUP, SitPageSetup))
#define SIT_IS_PAGE_SETUP(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PAGE_SETUP))

SIT_AVAILABLE_IN_ALL
GType              sit_page_setup_get_type          (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitPageSetup *     sit_page_setup_new               (void);
SIT_AVAILABLE_IN_ALL
SitPageSetup *     sit_page_setup_copy              (SitPageSetup       *other);
SIT_AVAILABLE_IN_ALL
SitPageOrientation sit_page_setup_get_orientation   (SitPageSetup       *setup);
SIT_AVAILABLE_IN_ALL
void               sit_page_setup_set_orientation   (SitPageSetup       *setup,
						     SitPageOrientation  orientation);
SIT_AVAILABLE_IN_ALL
SitPaperSize *     sit_page_setup_get_paper_size    (SitPageSetup       *setup);
SIT_AVAILABLE_IN_ALL
void               sit_page_setup_set_paper_size    (SitPageSetup       *setup,
						     SitPaperSize       *size);
SIT_AVAILABLE_IN_ALL
double             sit_page_setup_get_top_margin    (SitPageSetup       *setup,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
void               sit_page_setup_set_top_margin    (SitPageSetup       *setup,
						     double              margin,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
double             sit_page_setup_get_bottom_margin (SitPageSetup       *setup,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
void               sit_page_setup_set_bottom_margin (SitPageSetup       *setup,
						     double              margin,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
double             sit_page_setup_get_left_margin   (SitPageSetup       *setup,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
void               sit_page_setup_set_left_margin   (SitPageSetup       *setup,
						     double              margin,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
double             sit_page_setup_get_right_margin  (SitPageSetup       *setup,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
void               sit_page_setup_set_right_margin  (SitPageSetup       *setup,
						     double              margin,
						     SitUnit             unit);

SIT_AVAILABLE_IN_ALL
void sit_page_setup_set_paper_size_and_default_margins (SitPageSetup    *setup,
							SitPaperSize    *size);

/* These take orientation, but not margins into consideration */
SIT_AVAILABLE_IN_ALL
double             sit_page_setup_get_paper_width   (SitPageSetup       *setup,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
double             sit_page_setup_get_paper_height  (SitPageSetup       *setup,
						     SitUnit             unit);


/* These take orientation, and margins into consideration */
SIT_AVAILABLE_IN_ALL
double             sit_page_setup_get_page_width    (SitPageSetup       *setup,
						     SitUnit             unit);
SIT_AVAILABLE_IN_ALL
double             sit_page_setup_get_page_height   (SitPageSetup       *setup,
						     SitUnit             unit);

/* Saving and restoring page setup */
SIT_AVAILABLE_IN_ALL
SitPageSetup	  *sit_page_setup_new_from_file	    (const char          *file_name,
						     GError              **error);
SIT_AVAILABLE_IN_ALL
gboolean	   sit_page_setup_load_file	    (SitPageSetup        *setup,
						     const char          *file_name,
						     GError             **error);
SIT_AVAILABLE_IN_ALL
gboolean	   sit_page_setup_to_file	    (SitPageSetup        *setup,
						     const char          *file_name,
						     GError             **error);
SIT_AVAILABLE_IN_ALL
SitPageSetup	  *sit_page_setup_new_from_key_file (GKeyFile            *key_file,
						     const char          *group_name,
						     GError             **error);
SIT_AVAILABLE_IN_ALL
gboolean           sit_page_setup_load_key_file     (SitPageSetup        *setup,
				                     GKeyFile            *key_file,
				                     const char          *group_name,
				                     GError             **error);
SIT_AVAILABLE_IN_ALL
void		   sit_page_setup_to_key_file	    (SitPageSetup        *setup,
						     GKeyFile            *key_file,
						     const char          *group_name);

SIT_AVAILABLE_IN_ALL
GVariant          *sit_page_setup_to_gvariant       (SitPageSetup        *setup);
SIT_AVAILABLE_IN_ALL
SitPageSetup      *sit_page_setup_new_from_gvariant (GVariant            *variant);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPageSetup, g_object_unref)

G_END_DECLS

