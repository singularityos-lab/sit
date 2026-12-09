/* GTK - The GIMP Toolkit
 * sitpapersize.h: Paper Size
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

#include <sit/display.h>
#include <sit/sitenums.h>


G_BEGIN_DECLS

typedef struct _SitPaperSize SitPaperSize;

#define SIT_TYPE_PAPER_SIZE    (sit_paper_size_get_type ())

/* Common names, from PWG 5101.1-2002 PWG: Standard for Media Standardized Names */
/**
 * SIT_PAPER_NAME_A3:
 *
 * Name for the A3 paper size.
 */
#define SIT_PAPER_NAME_A3 "iso_a3"

/**
 * SIT_PAPER_NAME_A4:
 *
 * Name for the A4 paper size.
 */
#define SIT_PAPER_NAME_A4 "iso_a4"

/**
 * SIT_PAPER_NAME_A5:
 *
 * Name for the A5 paper size.
 */
#define SIT_PAPER_NAME_A5 "iso_a5"

/**
 * SIT_PAPER_NAME_B5:
 *
 * Name for the B5 paper size.
 */
#define SIT_PAPER_NAME_B5 "iso_b5"

/**
 * SIT_PAPER_NAME_LETTER:
 *
 * Name for the Letter paper size.
 */
#define SIT_PAPER_NAME_LETTER "na_letter"

/**
 * SIT_PAPER_NAME_EXECUTIVE:
 *
 * Name for the Executive paper size.
 */
#define SIT_PAPER_NAME_EXECUTIVE "na_executive"

/**
 * SIT_PAPER_NAME_LEGAL:
 *
 * Name for the Legal paper size.
 */
#define SIT_PAPER_NAME_LEGAL "na_legal"

SIT_AVAILABLE_IN_ALL
GType sit_paper_size_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitPaperSize *sit_paper_size_new          (const char   *name);
SIT_AVAILABLE_IN_ALL
SitPaperSize *sit_paper_size_new_from_ppd (const char   *ppd_name,
					   const char   *ppd_display_name,
					   double        width,
					   double        height);
SIT_AVAILABLE_IN_ALL
SitPaperSize *sit_paper_size_new_from_ipp (const char   *ipp_name,
					   double        width,
					   double        height);
SIT_AVAILABLE_IN_ALL
SitPaperSize *sit_paper_size_new_custom   (const char   *name,
					   const char   *display_name,
					   double        width,
					   double        height,
					   SitUnit       unit);
SIT_AVAILABLE_IN_ALL
SitPaperSize *sit_paper_size_copy         (SitPaperSize *other);
SIT_AVAILABLE_IN_ALL
void          sit_paper_size_free         (SitPaperSize *size);
SIT_AVAILABLE_IN_ALL
gboolean      sit_paper_size_is_equal     (SitPaperSize *size1,
					   SitPaperSize *size2);

SIT_AVAILABLE_IN_ALL
GList        *sit_paper_size_get_paper_sizes (gboolean include_custom);

/* The width is always the shortest side, measure in mm */
SIT_AVAILABLE_IN_ALL
const char *sit_paper_size_get_name         (SitPaperSize *size);
SIT_AVAILABLE_IN_ALL
const char *sit_paper_size_get_display_name (SitPaperSize *size);
SIT_AVAILABLE_IN_ALL
const char *sit_paper_size_get_ppd_name     (SitPaperSize *size);

SIT_AVAILABLE_IN_ALL
double   sit_paper_size_get_width        (SitPaperSize *size, SitUnit unit);
SIT_AVAILABLE_IN_ALL
double   sit_paper_size_get_height       (SitPaperSize *size, SitUnit unit);
SIT_AVAILABLE_IN_ALL
gboolean sit_paper_size_is_custom        (SitPaperSize *size);
SIT_AVAILABLE_IN_ALL
gboolean sit_paper_size_is_ipp           (SitPaperSize *size);

/* Only for custom sizes: */
SIT_AVAILABLE_IN_ALL
void    sit_paper_size_set_size                  (SitPaperSize *size, 
                                                  double        width, 
                                                  double        height, 
                                                  SitUnit       unit);

SIT_AVAILABLE_IN_ALL
double sit_paper_size_get_default_top_margin     (SitPaperSize *size,
						  SitUnit       unit);
SIT_AVAILABLE_IN_ALL
double sit_paper_size_get_default_bottom_margin  (SitPaperSize *size,
						  SitUnit       unit);
SIT_AVAILABLE_IN_ALL
double sit_paper_size_get_default_left_margin    (SitPaperSize *size,
						  SitUnit       unit);
SIT_AVAILABLE_IN_ALL
double sit_paper_size_get_default_right_margin   (SitPaperSize *size,
						  SitUnit       unit);

SIT_AVAILABLE_IN_ALL
const char *sit_paper_size_get_default (void);

SIT_AVAILABLE_IN_ALL
SitPaperSize *sit_paper_size_new_from_key_file (GKeyFile    *key_file,
					        const char *group_name,
					        GError     **error);
SIT_AVAILABLE_IN_ALL
void     sit_paper_size_to_key_file            (SitPaperSize *size,
					        GKeyFile     *key_file,
					        const char   *group_name);

SIT_AVAILABLE_IN_ALL
SitPaperSize *sit_paper_size_new_from_gvariant (GVariant     *variant);
SIT_AVAILABLE_IN_ALL
GVariant     *sit_paper_size_to_gvariant       (SitPaperSize *paper_size);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitPaperSize, sit_paper_size_free)

G_END_DECLS

