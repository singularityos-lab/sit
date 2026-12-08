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

#include <sit/sittogglebutton.h>


G_BEGIN_DECLS

#define SIT_TYPE_CHECK_BUTTON                  (sit_check_button_get_type ())
#define SIT_CHECK_BUTTON(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_CHECK_BUTTON, SitCheckButton))
#define SIT_CHECK_BUTTON_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_CHECK_BUTTON, SitCheckButtonClass))
#define SIT_IS_CHECK_BUTTON(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_CHECK_BUTTON))
#define SIT_IS_CHECK_BUTTON_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_CHECK_BUTTON))
#define SIT_CHECK_BUTTON_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_CHECK_BUTTON, SitCheckButtonClass))


typedef struct _SitCheckButton       SitCheckButton;
typedef struct _SitCheckButtonClass  SitCheckButtonClass;

struct _SitCheckButton
{
  SitWidget parent_instance;
};

struct _SitCheckButtonClass
{
  SitWidgetClass parent_class;

  void (* toggled) (SitCheckButton *check_button);
  void (* activate) (SitCheckButton *check_button);

  /*< private >*/
  gpointer padding[7];
};


GDK_AVAILABLE_IN_ALL
GType           sit_check_button_get_type           (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_check_button_new                (void);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_check_button_new_with_label     (const char *label);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_check_button_new_with_mnemonic  (const char *label);
GDK_AVAILABLE_IN_ALL
void            sit_check_button_set_inconsistent   (SitCheckButton *check_button,
                                                     gboolean        inconsistent);
GDK_AVAILABLE_IN_ALL
gboolean        sit_check_button_get_inconsistent   (SitCheckButton *check_button);

GDK_AVAILABLE_IN_ALL
gboolean        sit_check_button_get_active         (SitCheckButton *self);
GDK_AVAILABLE_IN_ALL
void            sit_check_button_set_active         (SitCheckButton *self,
                                                     gboolean        setting);
GDK_AVAILABLE_IN_ALL
const char *    sit_check_button_get_label          (SitCheckButton *self);
GDK_AVAILABLE_IN_ALL
void            sit_check_button_set_label          (SitCheckButton *self,
                                                     const char     *label);
GDK_AVAILABLE_IN_ALL
void            sit_check_button_set_group          (SitCheckButton *self,
                                                     SitCheckButton *group);
GDK_AVAILABLE_IN_ALL
gboolean        sit_check_button_get_use_underline  (SitCheckButton *self);
GDK_AVAILABLE_IN_ALL
void            sit_check_button_set_use_underline  (SitCheckButton *self,
                                                     gboolean        setting);
GDK_AVAILABLE_IN_4_8
SitWidget *     sit_check_button_get_child          (SitCheckButton *button);
GDK_AVAILABLE_IN_4_8
void            sit_check_button_set_child          (SitCheckButton *button,
                                                     SitWidget *child);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitCheckButton, g_object_unref)

G_END_DECLS

