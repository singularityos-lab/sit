/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Red Hat, Inc.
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

#if !defined (__SIT_CSS_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/css/sitcss.h> can be included directly."
#endif

#include <gio/gio.h>
#include <sit/display/version/sitversionmacros.h>
#include <sit/css/sitcsslocation.h>

G_BEGIN_DECLS

#define SIT_TYPE_CSS_SECTION         (sit_css_section_get_type ())

/**
 * SitCssSection:
 *
 * Defines a part of a CSS document.
 *
 * Because sections are nested into one another, you can use
 * [method@CssSection.get_parent] to get the containing region.
 */
typedef struct _SitCssSection SitCssSection;

SIT_AVAILABLE_IN_ALL
GType              sit_css_section_get_type            (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitCssSection *    sit_css_section_new                 (GFile                *file,
                                                        const SitCssLocation *start,
                                                        const SitCssLocation *end);
SIT_AVAILABLE_IN_4_16
SitCssSection *    sit_css_section_new_with_bytes      (GFile                *file,
                                                        GBytes               *bytes,
                                                        const SitCssLocation *start,
                                                        const SitCssLocation *end);
SIT_AVAILABLE_IN_ALL
SitCssSection *    sit_css_section_ref                 (SitCssSection        *section);
SIT_AVAILABLE_IN_ALL
void               sit_css_section_unref               (SitCssSection        *section);

SIT_AVAILABLE_IN_ALL
void               sit_css_section_print               (const SitCssSection  *section,
                                                        GString              *string);
SIT_AVAILABLE_IN_ALL
char *             sit_css_section_to_string           (const SitCssSection  *section);

SIT_AVAILABLE_IN_ALL
SitCssSection *    sit_css_section_get_parent          (const SitCssSection  *section);
SIT_AVAILABLE_IN_ALL
GFile *            sit_css_section_get_file            (const SitCssSection  *section);
SIT_AVAILABLE_IN_4_16
GBytes *           sit_css_section_get_bytes           (const SitCssSection  *section);
SIT_AVAILABLE_IN_ALL
const SitCssLocation *
                   sit_css_section_get_start_location  (const SitCssSection  *section);
SIT_AVAILABLE_IN_ALL
const SitCssLocation *
                   sit_css_section_get_end_location    (const SitCssSection  *section);

G_END_DECLS

