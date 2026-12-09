/* GTK - The GIMP Toolkit

   Copyright (C) 2001 CodeFactory AB
   Copyright (C) 2001 Anders Carlsson <andersca@codefactory.se>
   Copyright (C) 2003, 2004 Matthias Clasen <mclasen@redhat.com>

   This library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Library General Public License as
   published by the Free Software Foundation; either version 2 of the
   License, or (at your option) any later version.

   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Library General Public License for more details.

   You should have received a copy of the GNU Library General Public
   License along with this library. If not, see <http://www.gnu.org/licenses/>.

   Author: Anders Carlsson <andersca@codefactory.se>
*/

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwindow.h>

G_BEGIN_DECLS

#define SIT_TYPE_ABOUT_DIALOG            (sit_about_dialog_get_type ())
#define SIT_ABOUT_DIALOG(object)         (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_ABOUT_DIALOG, SitAboutDialog))
#define SIT_IS_ABOUT_DIALOG(object)      (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_ABOUT_DIALOG))

typedef struct _SitAboutDialog        SitAboutDialog;

/**
 * SitLicense:
 * @SIT_LICENSE_UNKNOWN: No license specified
 * @SIT_LICENSE_CUSTOM: A license text is going to be specified by the
 *   developer
 * @SIT_LICENSE_GPL_2_0: The GNU General Public License, version 2.0 or later
 * @SIT_LICENSE_GPL_3_0: The GNU General Public License, version 3.0 or later
 * @SIT_LICENSE_LGPL_2_1: The GNU Lesser General Public License, version 2.1 or later
 * @SIT_LICENSE_LGPL_3_0: The GNU Lesser General Public License, version 3.0 or later
 * @SIT_LICENSE_BSD: The BSD standard license
 * @SIT_LICENSE_MIT_X11: The MIT/X11 standard license
 * @SIT_LICENSE_ARTISTIC: The Artistic License, version 2.0
 * @SIT_LICENSE_GPL_2_0_ONLY: The GNU General Public License, version 2.0 only
 * @SIT_LICENSE_GPL_3_0_ONLY: The GNU General Public License, version 3.0 only
 * @SIT_LICENSE_LGPL_2_1_ONLY: The GNU Lesser General Public License, version 2.1 only
 * @SIT_LICENSE_LGPL_3_0_ONLY: The GNU Lesser General Public License, version 3.0 only
 * @SIT_LICENSE_AGPL_3_0: The GNU Affero General Public License, version 3.0 or later
 * @SIT_LICENSE_AGPL_3_0_ONLY: The GNU Affero General Public License, version 3.0 only
 * @SIT_LICENSE_BSD_3: The 3-clause BSD licence
 * @SIT_LICENSE_APACHE_2_0: The Apache License, version 2.0
 * @SIT_LICENSE_MPL_2_0: The Mozilla Public License, version 2.0
 * @SIT_LICENSE_0BSD: Zero-Clause BSD license
 *
 * The type of license for an application.
 *
 * This enumeration can be expanded at later date.
 */
typedef enum {
  SIT_LICENSE_UNKNOWN,
  SIT_LICENSE_CUSTOM,

  SIT_LICENSE_GPL_2_0,
  SIT_LICENSE_GPL_3_0,

  SIT_LICENSE_LGPL_2_1,
  SIT_LICENSE_LGPL_3_0,

  SIT_LICENSE_BSD,
  SIT_LICENSE_MIT_X11,

  SIT_LICENSE_ARTISTIC,

  SIT_LICENSE_GPL_2_0_ONLY,
  SIT_LICENSE_GPL_3_0_ONLY,
  SIT_LICENSE_LGPL_2_1_ONLY,
  SIT_LICENSE_LGPL_3_0_ONLY,

  SIT_LICENSE_AGPL_3_0,
  SIT_LICENSE_AGPL_3_0_ONLY,

  SIT_LICENSE_BSD_3,
  SIT_LICENSE_APACHE_2_0,
  SIT_LICENSE_MPL_2_0,
  SIT_LICENSE_0BSD
} SitLicense;


SIT_AVAILABLE_IN_ALL
GType                  sit_about_dialog_get_type               (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget             *sit_about_dialog_new                    (void);
SIT_AVAILABLE_IN_ALL
void                   sit_show_about_dialog                   (SitWindow       *parent,
                                                                const char      *first_property_name,
                                                                ...) G_GNUC_NULL_TERMINATED;
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_program_name       (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_program_name       (SitAboutDialog  *about,
                                                                const char      *name);
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_version            (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_version            (SitAboutDialog  *about,
                                                                const char      *version);
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_copyright          (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_copyright          (SitAboutDialog  *about,
                                                                const char      *copyright);
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_comments           (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_comments           (SitAboutDialog  *about,
                                                                const char      *comments);
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_license            (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_license            (SitAboutDialog  *about,
                                                                const char      *license);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_license_type       (SitAboutDialog  *about,
                                                                SitLicense       license_type);
SIT_AVAILABLE_IN_ALL
SitLicense             sit_about_dialog_get_license_type       (SitAboutDialog  *about);

SIT_AVAILABLE_IN_ALL
gboolean               sit_about_dialog_get_wrap_license       (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_wrap_license       (SitAboutDialog  *about,
                                                                gboolean         wrap_license);

SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_system_information (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_system_information (SitAboutDialog  *about,
                                                                const char      *system_information);
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_website            (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_website            (SitAboutDialog  *about,
                                                                const char      *website);
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_website_label      (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_website_label      (SitAboutDialog  *about,
                                                                const char      *website_label);
SIT_AVAILABLE_IN_ALL
const char * const *   sit_about_dialog_get_authors            (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_authors            (SitAboutDialog  *about,
                                                                const char     **authors);
SIT_AVAILABLE_IN_ALL
const char * const *   sit_about_dialog_get_documenters        (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_documenters        (SitAboutDialog  *about,
                                                                const char     **documenters);
SIT_AVAILABLE_IN_ALL
const char * const *   sit_about_dialog_get_artists            (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_artists            (SitAboutDialog  *about,
                                                                const char     **artists);
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_translator_credits (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_translator_credits (SitAboutDialog  *about,
                                                                const char      *translator_credits);
SIT_AVAILABLE_IN_ALL
SitPaintable          *sit_about_dialog_get_logo               (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_logo               (SitAboutDialog  *about,
                                                                SitPaintable    *logo);
SIT_AVAILABLE_IN_ALL
const char *          sit_about_dialog_get_logo_icon_name     (SitAboutDialog  *about);
SIT_AVAILABLE_IN_ALL
void                   sit_about_dialog_set_logo_icon_name     (SitAboutDialog  *about,
                                                                const char      *icon_name);
SIT_AVAILABLE_IN_ALL
void                  sit_about_dialog_add_credit_section      (SitAboutDialog  *about,
                                                                const char      *section_name,
                                                                const char     **people);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitAboutDialog, g_object_unref)

G_END_DECLS



