/* GTK - The GIMP Toolkit
 * Copyright (C) 2000 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2003.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/deprecated/sitdialog.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS


#define SIT_TYPE_MESSAGE_DIALOG                  (sit_message_dialog_get_type ())
#define SIT_MESSAGE_DIALOG(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_MESSAGE_DIALOG, SitMessageDialog))
#define SIT_IS_MESSAGE_DIALOG(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_MESSAGE_DIALOG))

typedef struct _SitMessageDialog              SitMessageDialog;
typedef struct _SitMessageDialogClass         SitMessageDialogClass;

struct _SitMessageDialog
{
  SitDialog parent_instance;
};

/**
 * SitButtonsType:
 * @SIT_BUTTONS_NONE: no buttons at all
 * @SIT_BUTTONS_OK: an OK button
 * @SIT_BUTTONS_CLOSE: a Close button
 * @SIT_BUTTONS_CANCEL: a Cancel button
 * @SIT_BUTTONS_YES_NO: Yes and No buttons
 * @SIT_BUTTONS_OK_CANCEL: OK and Cancel buttons
 *
 * Prebuilt sets of buttons for `SitDialog`.
 *
 * If none of these choices are appropriate, simply use
 * %SIT_BUTTONS_NONE and call [method@Sit.Dialog.add_buttons].
 *
 * > Please note that %SIT_BUTTONS_OK, %SIT_BUTTONS_YES_NO
 * > and %SIT_BUTTONS_OK_CANCEL are discouraged by the
 * > [GNOME Human Interface Guidelines](https://developer.gnome.org/hig/).
 */
typedef enum
{
  SIT_BUTTONS_NONE,
  SIT_BUTTONS_OK,
  SIT_BUTTONS_CLOSE,
  SIT_BUTTONS_CANCEL,
  SIT_BUTTONS_YES_NO,
  SIT_BUTTONS_OK_CANCEL
} SitButtonsType;

GDK_AVAILABLE_IN_ALL
GType      sit_message_dialog_get_type (void) G_GNUC_CONST;

GDK_DEPRECATED_IN_4_10
SitWidget* sit_message_dialog_new      (SitWindow      *parent,
                                        SitDialogFlags  flags,
                                        SitMessageType  type,
                                        SitButtonsType  buttons,
                                        const char     *message_format,
                                        ...) G_GNUC_PRINTF (5, 6);

GDK_DEPRECATED_IN_4_10
SitWidget* sit_message_dialog_new_with_markup   (SitWindow      *parent,
                                                 SitDialogFlags  flags,
                                                 SitMessageType  type,
                                                 SitButtonsType  buttons,
                                                 const char     *message_format,
                                                 ...) G_GNUC_PRINTF (5, 6);

GDK_DEPRECATED_IN_4_10
void       sit_message_dialog_set_markup  (SitMessageDialog *message_dialog,
                                           const char       *str);

GDK_DEPRECATED_IN_4_10
void       sit_message_dialog_format_secondary_text (SitMessageDialog *message_dialog,
                                                     const char       *message_format,
                                                     ...) G_GNUC_PRINTF (2, 3);

GDK_DEPRECATED_IN_4_10
void       sit_message_dialog_format_secondary_markup (SitMessageDialog *message_dialog,
                                                       const char       *message_format,
                                                       ...) G_GNUC_PRINTF (2, 3);

GDK_DEPRECATED_IN_4_10
SitWidget *sit_message_dialog_get_message_area (SitMessageDialog *message_dialog);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitMessageDialog, g_object_unref)

G_END_DECLS

