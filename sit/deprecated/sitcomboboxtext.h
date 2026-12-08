/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2010 Christian Dywan
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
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

#include <sit/deprecated/sitcombobox.h>

G_BEGIN_DECLS

#define SIT_TYPE_COMBO_BOX_TEXT                 (sit_combo_box_text_get_type ())
#define SIT_COMBO_BOX_TEXT(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_COMBO_BOX_TEXT, SitComboBoxText))
#define SIT_IS_COMBO_BOX_TEXT(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_COMBO_BOX_TEXT))

typedef struct _SitComboBoxText SitComboBoxText;

GDK_AVAILABLE_IN_ALL
GType         sit_combo_box_text_get_type        (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
SitWidget*    sit_combo_box_text_new             (void);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
SitWidget*    sit_combo_box_text_new_with_entry  (void);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
void          sit_combo_box_text_append_text     (SitComboBoxText     *combo_box,
                                                  const char          *text);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
void          sit_combo_box_text_insert_text     (SitComboBoxText     *combo_box,
                                                  int                  position,
                                                  const char          *text);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
void          sit_combo_box_text_prepend_text    (SitComboBoxText     *combo_box,
                                                  const char          *text);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
void          sit_combo_box_text_remove          (SitComboBoxText     *combo_box,
                                                  int                  position);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
void          sit_combo_box_text_remove_all      (SitComboBoxText     *combo_box);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
char         *sit_combo_box_text_get_active_text (SitComboBoxText     *combo_box);

GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
void          sit_combo_box_text_insert          (SitComboBoxText     *combo_box,
                                                  int                  position,
                                                  const char          *id,
                                                  const char          *text);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
void          sit_combo_box_text_append          (SitComboBoxText     *combo_box,
                                                  const char          *id,
                                                  const char          *text);
GDK_DEPRECATED_IN_4_10_FOR(SitDropDown and SitStringList)
void          sit_combo_box_text_prepend         (SitComboBoxText     *combo_box,
                                                  const char          *id,
                                                  const char          *text);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitComboBoxText, g_object_unref)

G_END_DECLS

