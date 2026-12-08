/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2003 Ricardo Fernandez Pascual
 * Copyright (C) 2004 Paolo Borelli
 * Copyright (C) 2012 Bastien Nocera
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

#include <sit/sittogglebutton.h>
#include <sit/sitpopover.h>

G_BEGIN_DECLS

#define SIT_TYPE_MENU_BUTTON            (sit_menu_button_get_type ())
#define SIT_MENU_BUTTON(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_MENU_BUTTON, SitMenuButton))
#define SIT_IS_MENU_BUTTON(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_MENU_BUTTON))

typedef struct _SitMenuButton        SitMenuButton;

/**
 * SitMenuButtonCreatePopupFunc:
 * @menu_button: the `SitMenuButton`
 * @user_data: User data passed to sit_menu_button_set_create_popup_func()
 *
 * User-provided callback function to create a popup for a
 * `SitMenuButton` on demand.
 *
 * This function is called when the popup of @menu_button is shown,
 * but none has been provided via [method@Sit.MenuButton.set_popover]
 * or [method@Sit.MenuButton.set_menu_model].
 */
typedef void  (*SitMenuButtonCreatePopupFunc) (SitMenuButton *menu_button,
                                               gpointer       user_data);

GDK_AVAILABLE_IN_ALL
GType        sit_menu_button_get_type       (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitWidget   *sit_menu_button_new            (void);

GDK_AVAILABLE_IN_ALL
void         sit_menu_button_set_popover    (SitMenuButton *menu_button,
                                             SitWidget     *popover);
GDK_AVAILABLE_IN_ALL
SitPopover  *sit_menu_button_get_popover    (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_ALL
void         sit_menu_button_set_direction  (SitMenuButton *menu_button,
                                             SitArrowType   direction);
GDK_AVAILABLE_IN_ALL
SitArrowType sit_menu_button_get_direction  (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_ALL
void         sit_menu_button_set_menu_model (SitMenuButton *menu_button,
                                             GMenuModel    *menu_model);
GDK_AVAILABLE_IN_ALL
GMenuModel  *sit_menu_button_get_menu_model (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_ALL
void         sit_menu_button_set_icon_name (SitMenuButton *menu_button,
                                            const char    *icon_name);
GDK_AVAILABLE_IN_ALL
const char * sit_menu_button_get_icon_name (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_4_4
void         sit_menu_button_set_always_show_arrow (SitMenuButton *menu_button,
                                                    gboolean       always_show_arrow);
GDK_AVAILABLE_IN_4_4
gboolean     sit_menu_button_get_always_show_arrow (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_ALL
void         sit_menu_button_set_label (SitMenuButton *menu_button,
                                        const char    *label);
GDK_AVAILABLE_IN_ALL
const char * sit_menu_button_get_label (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_ALL
void         sit_menu_button_set_use_underline (SitMenuButton *menu_button,
                                                gboolean       use_underline);
GDK_AVAILABLE_IN_ALL
gboolean     sit_menu_button_get_use_underline (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_ALL
void           sit_menu_button_set_has_frame (SitMenuButton  *menu_button,
                                              gboolean        has_frame);
GDK_AVAILABLE_IN_ALL
gboolean       sit_menu_button_get_has_frame (SitMenuButton  *menu_button);

GDK_AVAILABLE_IN_ALL
void          sit_menu_button_popup (SitMenuButton *menu_button);
GDK_AVAILABLE_IN_ALL
void          sit_menu_button_popdown (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_ALL
void          sit_menu_button_set_create_popup_func (SitMenuButton                *menu_button,
                                                     SitMenuButtonCreatePopupFunc  func,
                                                     gpointer                      user_data,
                                                     GDestroyNotify                destroy_notify);

GDK_AVAILABLE_IN_4_4
void          sit_menu_button_set_primary (SitMenuButton *menu_button,
                                           gboolean       primary);
GDK_AVAILABLE_IN_4_4
gboolean      sit_menu_button_get_primary (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_4_6
void          sit_menu_button_set_child   (SitMenuButton *menu_button,
                                           SitWidget     *child);
GDK_AVAILABLE_IN_4_6
SitWidget *   sit_menu_button_get_child   (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_4_10
void          sit_menu_button_set_active (SitMenuButton *menu_button,
                                       gboolean       active);
GDK_AVAILABLE_IN_4_10
gboolean      sit_menu_button_get_active (SitMenuButton *menu_button);

GDK_AVAILABLE_IN_4_12
void          sit_menu_button_set_can_shrink  (SitMenuButton *menu_button,
                                               gboolean       can_shrink);
GDK_AVAILABLE_IN_4_12
gboolean      sit_menu_button_get_can_shrink  (SitMenuButton *menu_button);


G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitMenuButton, g_object_unref)

G_END_DECLS

