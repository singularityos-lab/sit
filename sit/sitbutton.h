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
 * Modified by the GTK+ Team and others 1997-2001.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_BUTTON                 (sit_button_get_type ())
#define SIT_BUTTON(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_BUTTON, SitButton))
#define SIT_BUTTON_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_BUTTON, SitButtonClass))
#define SIT_IS_BUTTON(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_BUTTON))
#define SIT_IS_BUTTON_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_BUTTON))
#define SIT_BUTTON_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_BUTTON, SitButtonClass))

typedef struct _SitButton             SitButton;
typedef struct _SitButtonPrivate      SitButtonPrivate;
typedef struct _SitButtonClass        SitButtonClass;

struct _SitButton
{
  /*< private >*/
  SitWidget parent_instance;
};

/**
 * SitButtonClass:
 * @parent_class: The parent class.
 * @clicked: Signal emitted when the button has been activated (pressed and released).
 * @activate: Signal that causes the button to animate press then
 *    release. Applications should never connect to this signal, but use
 *    the @clicked signal.
 */
struct _SitButtonClass
{
  SitWidgetClass        parent_class;

  /*< public >*/

  void (* clicked)  (SitButton *button);
  void (* activate) (SitButton *button);

  /*< private >*/

  gpointer padding[8];
};


GDK_AVAILABLE_IN_ALL
GType          sit_button_get_type          (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget*     sit_button_new               (void);
GDK_AVAILABLE_IN_ALL
SitWidget*     sit_button_new_with_label    (const char     *label);
GDK_AVAILABLE_IN_ALL
SitWidget*     sit_button_new_from_icon_name (const char     *icon_name);
GDK_AVAILABLE_IN_ALL
SitWidget*     sit_button_new_with_mnemonic (const char     *label);

GDK_AVAILABLE_IN_ALL
void                  sit_button_set_has_frame      (SitButton      *button,
						     gboolean        has_frame);
GDK_AVAILABLE_IN_ALL
gboolean              sit_button_get_has_frame      (SitButton      *button);
GDK_AVAILABLE_IN_ALL
void                  sit_button_set_label          (SitButton      *button,
						     const char     *label);
GDK_AVAILABLE_IN_ALL
const char *          sit_button_get_label          (SitButton      *button);
GDK_AVAILABLE_IN_ALL
void                  sit_button_set_use_underline  (SitButton      *button,
						     gboolean        use_underline);
GDK_AVAILABLE_IN_ALL
gboolean              sit_button_get_use_underline  (SitButton      *button);

GDK_AVAILABLE_IN_ALL
void                  sit_button_set_icon_name      (SitButton      *button,
                                                     const char     *icon_name);
GDK_AVAILABLE_IN_ALL
const char *          sit_button_get_icon_name      (SitButton      *button);

GDK_AVAILABLE_IN_ALL
void                  sit_button_set_child          (SitButton      *button,
                                                     SitWidget      *child);
GDK_AVAILABLE_IN_ALL
SitWidget *           sit_button_get_child          (SitButton      *button);

GDK_AVAILABLE_IN_4_12
void                  sit_button_set_can_shrink     (SitButton      *button,
                                                     gboolean        can_shrink);
GDK_AVAILABLE_IN_4_12
gboolean              sit_button_get_can_shrink     (SitButton      *button);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitButton, g_object_unref)

G_END_DECLS

