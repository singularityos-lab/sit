/* GTK - The GIMP Toolkit
 * Copyright (C) 2019 Red Hat, Inc.
 *
 * Authors:
 * - MAtthias Clasen <mclasen@redhat.com>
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

#include <sit/sitentry.h>

G_BEGIN_DECLS

#define SIT_TYPE_PASSWORD_ENTRY                 (sit_password_entry_get_type ())
#define SIT_PASSWORD_ENTRY(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PASSWORD_ENTRY, SitPasswordEntry))
#define SIT_IS_PASSWORD_ENTRY(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PASSWORD_ENTRY))

typedef struct _SitPasswordEntry       SitPasswordEntry;
typedef struct _SitPasswordEntryClass  SitPasswordEntryClass;

SIT_AVAILABLE_IN_ALL
GType           sit_password_entry_get_type (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitWidget *     sit_password_entry_new      (void);

SIT_AVAILABLE_IN_ALL
void            sit_password_entry_set_show_peek_icon (SitPasswordEntry *entry,
                                                       gboolean          show_peek_icon);
SIT_AVAILABLE_IN_ALL
gboolean        sit_password_entry_get_show_peek_icon (SitPasswordEntry *entry);

SIT_AVAILABLE_IN_ALL
void            sit_password_entry_set_extra_menu     (SitPasswordEntry *entry,
                                                       GMenuModel       *model);
SIT_AVAILABLE_IN_ALL
GMenuModel *    sit_password_entry_get_extra_menu     (SitPasswordEntry *entry);

G_END_DECLS

