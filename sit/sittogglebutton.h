/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitbutton.h>


G_BEGIN_DECLS

#define SIT_TYPE_TOGGLE_BUTTON                  (sit_toggle_button_get_type ())
#define SIT_TOGGLE_BUTTON(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TOGGLE_BUTTON, SitToggleButton))
#define SIT_TOGGLE_BUTTON_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_TOGGLE_BUTTON, SitToggleButtonClass))
#define SIT_IS_TOGGLE_BUTTON(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TOGGLE_BUTTON))
#define SIT_IS_TOGGLE_BUTTON_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_TOGGLE_BUTTON))
#define SIT_TOGGLE_BUTTON_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_TOGGLE_BUTTON, SitToggleButtonClass))

typedef struct _SitToggleButton              SitToggleButton;
typedef struct _SitToggleButtonClass         SitToggleButtonClass;

struct _SitToggleButton
{
  /*< private >*/
  SitButton button;
};

struct _SitToggleButtonClass
{
  SitButtonClass parent_class;

  void (* toggled) (SitToggleButton *toggle_button);

  /*< private >*/

  gpointer padding[8];
};


GDK_AVAILABLE_IN_ALL
GType      sit_toggle_button_get_type          (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget* sit_toggle_button_new               (void);
GDK_AVAILABLE_IN_ALL
SitWidget* sit_toggle_button_new_with_label    (const char      *label);
GDK_AVAILABLE_IN_ALL
SitWidget* sit_toggle_button_new_with_mnemonic (const char      *label);
GDK_AVAILABLE_IN_ALL
void       sit_toggle_button_set_active        (SitToggleButton *toggle_button,
                                                gboolean         is_active);
GDK_AVAILABLE_IN_ALL
gboolean   sit_toggle_button_get_active        (SitToggleButton *toggle_button);
GDK_DEPRECATED_IN_4_10
void       sit_toggle_button_toggled           (SitToggleButton *toggle_button);
GDK_AVAILABLE_IN_ALL
void       sit_toggle_button_set_group         (SitToggleButton *toggle_button,
                                                SitToggleButton *group);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitToggleButton, g_object_unref)

G_END_DECLS

