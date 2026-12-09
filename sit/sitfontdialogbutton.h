/*
 * GTK - The GIMP Toolkit
 * Copyright (C) 2022 Red Hat, Inc.
 * All rights reserved.
 *
 * This Library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This Library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitbutton.h>
#include <sit/sitfontdialog.h>

G_BEGIN_DECLS

#define SIT_TYPE_FONT_DIALOG_BUTTON (sit_font_dialog_button_get_type ())

SIT_AVAILABLE_IN_4_10
G_DECLARE_FINAL_TYPE (SitFontDialogButton, sit_font_dialog_button, SIT, FONT_DIALOG_BUTTON, SitWidget)

SIT_AVAILABLE_IN_4_10
SitWidget *      sit_font_dialog_button_new              (SitFontDialog       *dialog);

SIT_AVAILABLE_IN_4_10
SitFontDialog *  sit_font_dialog_button_get_dialog       (SitFontDialogButton *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_button_set_dialog       (SitFontDialogButton *self,
                                                          SitFontDialog       *dialog);

/**
 * SitFontLevel:
 * @SIT_FONT_LEVEL_FAMILY: Select a font family
 * @SIT_FONT_LEVEL_FACE: Select a font face (i.e. a family and a style)
 * @SIT_FONT_LEVEL_FONT: Select a font (i.e. a face with a size, and possibly font variations)
 * @SIT_FONT_LEVEL_FEATURES: Select a font and font features
 *
 * The level of granularity for the font selection.
 *
 * Depending on this value, the `PangoFontDescription` that
 * is returned by [method@Sit.FontDialogButton.get_font_desc]
 * will have more or less fields set.
 *
 * Since: 4.10
 */
typedef enum
{
  SIT_FONT_LEVEL_FAMILY,
  SIT_FONT_LEVEL_FACE,
  SIT_FONT_LEVEL_FONT,
  SIT_FONT_LEVEL_FEATURES
} SitFontLevel;

SIT_AVAILABLE_IN_4_10
SitFontLevel     sit_font_dialog_button_get_level        (SitFontDialogButton *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_button_set_level        (SitFontDialogButton *self,
                                                          SitFontLevel         level);

SIT_AVAILABLE_IN_4_10
PangoFontDescription *
                 sit_font_dialog_button_get_font_desc    (SitFontDialogButton *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_button_set_font_desc    (SitFontDialogButton        *self,
                                                          const PangoFontDescription *font_desc);

SIT_AVAILABLE_IN_4_10
const char *     sit_font_dialog_button_get_font_features
                                                         (SitFontDialogButton *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_button_set_font_features
                                                         (SitFontDialogButton  *self,
                                                          const char           *font_features);

SIT_AVAILABLE_IN_4_10
PangoLanguage *  sit_font_dialog_button_get_language     (SitFontDialogButton *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_button_set_language     (SitFontDialogButton  *self,
                                                          PangoLanguage        *language);

SIT_AVAILABLE_IN_4_10
gboolean         sit_font_dialog_button_get_use_font     (SitFontDialogButton *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_button_set_use_font     (SitFontDialogButton  *self,
                                                          gboolean              use_font);

SIT_AVAILABLE_IN_4_10
gboolean         sit_font_dialog_button_get_use_size     (SitFontDialogButton *self);

SIT_AVAILABLE_IN_4_10
void             sit_font_dialog_button_set_use_size     (SitFontDialogButton  *self,
                                                          gboolean              use_size);

G_END_DECLS
