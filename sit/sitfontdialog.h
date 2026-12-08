/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2022 Red Hat, Inc.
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

#include <sit/display.h>
#include <sit/sitwindow.h>
#include <sit/sitfilter.h>

G_BEGIN_DECLS

#define SIT_TYPE_FONT_DIALOG (sit_font_dialog_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitFontDialog, sit_font_dialog, SIT, FONT_DIALOG, GObject)

SIT_AVAILABLE_IN_4_10
SitFontDialog *  sit_font_dialog_new           (void);

SIT_AVAILABLE_IN_4_10
const char *     sit_font_dialog_get_title     (SitFontDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_set_title     (SitFontDialog        *self,
                                                const char           *title);

SIT_AVAILABLE_IN_4_10
gboolean         sit_font_dialog_get_modal     (SitFontDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_set_modal     (SitFontDialog        *self,
                                                gboolean              modal);

SIT_AVAILABLE_IN_4_10
PangoLanguage *  sit_font_dialog_get_language  (SitFontDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_set_language  (SitFontDialog        *self,
                                                PangoLanguage        *language);

SIT_AVAILABLE_IN_4_10
PangoFontMap *   sit_font_dialog_get_font_map  (SitFontDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_set_font_map  (SitFontDialog        *self,
                                                PangoFontMap         *fontmap);

SIT_AVAILABLE_IN_4_10
SitFilter *      sit_font_dialog_get_filter    (SitFontDialog        *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_set_filter    (SitFontDialog        *self,
                                                SitFilter            *filter);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_choose_family (SitFontDialog        *self,
                                                SitWindow            *parent,
                                                PangoFontFamily      *initial_value,
                                                GCancellable         *cancellable,
                                                GAsyncReadyCallback   callback,
                                                gpointer              user_data);

SIT_AVAILABLE_IN_4_10
PangoFontFamily *
                 sit_font_dialog_choose_family_finish
                                               (SitFontDialog         *self,
                                                GAsyncResult          *result,
                                                GError               **error);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_choose_face   (SitFontDialog        *self,
                                                SitWindow            *parent,
                                                PangoFontFace        *initial_value,
                                                GCancellable         *cancellable,
                                                GAsyncReadyCallback   callback,
                                                gpointer              user_data);

SIT_AVAILABLE_IN_4_10
PangoFontFace *  sit_font_dialog_choose_face_finish
                                               (SitFontDialog         *self,
                                                GAsyncResult          *result,
                                                GError               **error);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_choose_font   (SitFontDialog        *self,
                                                SitWindow            *parent,
                                                PangoFontDescription *initial_value,
                                                GCancellable         *cancellable,
                                                GAsyncReadyCallback   callback,
                                                gpointer              user_data);

SIT_AVAILABLE_IN_4_10
PangoFontDescription *
                 sit_font_dialog_choose_font_finish
                                               (SitFontDialog         *self,
                                                GAsyncResult          *result,
                                                GError               **error);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_choose_font_and_features
                                               (SitFontDialog        *self,
                                                SitWindow            *parent,
                                                PangoFontDescription *initial_value,
                                                GCancellable         *cancellable,
                                                GAsyncReadyCallback   callback,
                                                gpointer              user_data);

SIT_AVAILABLE_IN_4_10
gboolean        sit_font_dialog_choose_font_and_features_finish
                                               (SitFontDialog         *self,
                                                GAsyncResult          *result,
                                                PangoFontDescription **font_desc,
                                                char                 **font_features,
                                                PangoLanguage        **language,
                                                GError               **error);

G_END_DECLS
