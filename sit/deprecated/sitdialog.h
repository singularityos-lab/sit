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

#include <sit/sitwindow.h>

G_BEGIN_DECLS

/**
 * SitDialogFlags:
 * @SIT_DIALOG_MODAL: Make the constructed dialog modal
 * @SIT_DIALOG_DESTROY_WITH_PARENT: Destroy the dialog when its parent is destroyed
 * @SIT_DIALOG_USE_HEADER_BAR: Create dialog with actions in header
 *   bar instead of action area
 *
 * Flags used to influence dialog construction.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef enum
{
  SIT_DIALOG_MODAL               = 1 << 0,
  SIT_DIALOG_DESTROY_WITH_PARENT = 1 << 1,
  SIT_DIALOG_USE_HEADER_BAR      = 1 << 2
} SitDialogFlags;

/**
 * SitResponseType:
 * @SIT_RESPONSE_NONE: Returned if an action widget has no response id,
 *   or if the dialog gets programmatically hidden or destroyed
 * @SIT_RESPONSE_REJECT: Generic response id, not used by GTK dialogs
 * @SIT_RESPONSE_ACCEPT: Generic response id, not used by GTK dialogs
 * @SIT_RESPONSE_DELETE_EVENT: Returned if the dialog is deleted
 * @SIT_RESPONSE_OK: Returned by OK buttons in GTK dialogs
 * @SIT_RESPONSE_CANCEL: Returned by Cancel buttons in GTK dialogs
 * @SIT_RESPONSE_CLOSE: Returned by Close buttons in GTK dialogs
 * @SIT_RESPONSE_YES: Returned by Yes buttons in GTK dialogs
 * @SIT_RESPONSE_NO: Returned by No buttons in GTK dialogs
 * @SIT_RESPONSE_APPLY: Returned by Apply buttons in GTK dialogs
 * @SIT_RESPONSE_HELP: Returned by Help buttons in GTK dialogs
 *
 * Predefined values for use as response ids in sit_dialog_add_button().
 *
 * All predefined values are negative; GTK leaves values of 0 or greater for
 * application-defined response ids.
 *
 * Deprecated: 4.20: There is no replacement.
 */
typedef enum
{
  SIT_RESPONSE_NONE         = -1,
  SIT_RESPONSE_REJECT       = -2,
  SIT_RESPONSE_ACCEPT       = -3,
  SIT_RESPONSE_DELETE_EVENT = -4,
  SIT_RESPONSE_OK           = -5,
  SIT_RESPONSE_CANCEL       = -6,
  SIT_RESPONSE_CLOSE        = -7,
  SIT_RESPONSE_YES          = -8,
  SIT_RESPONSE_NO           = -9,
  SIT_RESPONSE_APPLY        = -10,
  SIT_RESPONSE_HELP         = -11
} SitResponseType;


#define SIT_TYPE_DIALOG                  (sit_dialog_get_type ())
#define SIT_DIALOG(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_DIALOG, SitDialog))
#define SIT_DIALOG_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_DIALOG, SitDialogClass))
#define SIT_IS_DIALOG(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_DIALOG))
#define SIT_IS_DIALOG_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_DIALOG))
#define SIT_DIALOG_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_DIALOG, SitDialogClass))


typedef struct _SitDialog              SitDialog;
typedef struct _SitDialogClass         SitDialogClass;

struct _SitDialog
{
  SitWindow parent_instance;
};

/**
 * SitDialogClass:
 * @parent_class: The parent class.
 * @response: Signal emitted when an action widget is activated.
 * @close: Signal emitted when the user uses a keybinding to close the dialog.
 */
struct _SitDialogClass
{
  SitWindowClass parent_class;

  /*< public >*/

  void (* response) (SitDialog *dialog, int response_id);

  /* Keybinding signals */

  void (* close)    (SitDialog *dialog);

  /*< private >*/

  gpointer padding[8];
};


GDK_AVAILABLE_IN_ALL
GType      sit_dialog_get_type (void) G_GNUC_CONST;
GDK_DEPRECATED_IN_4_10
SitWidget* sit_dialog_new      (void);

GDK_DEPRECATED_IN_4_10
SitWidget* sit_dialog_new_with_buttons (const char      *title,
                                        SitWindow       *parent,
                                        SitDialogFlags   flags,
                                        const char      *first_button_text,
                                        ...) G_GNUC_NULL_TERMINATED;

GDK_DEPRECATED_IN_4_10
void       sit_dialog_add_action_widget (SitDialog   *dialog,
                                         SitWidget   *child,
                                         int          response_id);
GDK_DEPRECATED_IN_4_10
SitWidget* sit_dialog_add_button        (SitDialog   *dialog,
                                         const char *button_text,
                                         int          response_id);
GDK_DEPRECATED_IN_4_10
void       sit_dialog_add_buttons       (SitDialog   *dialog,
                                         const char *first_button_text,
                                         ...) G_GNUC_NULL_TERMINATED;

GDK_DEPRECATED_IN_4_10
void sit_dialog_set_response_sensitive (SitDialog *dialog,
                                        int        response_id,
                                        gboolean   setting);
GDK_DEPRECATED_IN_4_10
void sit_dialog_set_default_response   (SitDialog *dialog,
                                        int        response_id);
GDK_DEPRECATED_IN_4_10
SitWidget* sit_dialog_get_widget_for_response (SitDialog *dialog,
                                               int        response_id);
GDK_DEPRECATED_IN_4_10
int sit_dialog_get_response_for_widget (SitDialog *dialog,
                                         SitWidget *widget);

/* Emit response signal */
GDK_DEPRECATED_IN_4_10
void sit_dialog_response           (SitDialog *dialog,
                                    int        response_id);

GDK_DEPRECATED_IN_4_10
SitWidget * sit_dialog_get_content_area (SitDialog *dialog);
GDK_DEPRECATED_IN_4_10
SitWidget * sit_dialog_get_header_bar   (SitDialog *dialog);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitDialog, g_object_unref)

G_END_DECLS

