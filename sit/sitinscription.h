/*
 * Copyright © 2022 Benjamin Otte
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
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_INSCRIPTION         (sit_inscription_get_type ())

/**
 * SitInscriptionOverflow:
 * @SIT_INSCRIPTION_OVERFLOW_CLIP: Clip the remaining text
 * @SIT_INSCRIPTION_OVERFLOW_ELLIPSIZE_START: Omit characters at the start of the text
 * @SIT_INSCRIPTION_OVERFLOW_ELLIPSIZE_MIDDLE: Omit characters at the middle of the text
 * @SIT_INSCRIPTION_OVERFLOW_ELLIPSIZE_END: Omit characters at the end of the text
 *
 * The different methods to handle text in #SitInscription when it doesn't
 * fit the available space.
 *
 * Since: 4.8
 */
typedef enum {
  SIT_INSCRIPTION_OVERFLOW_CLIP,
  SIT_INSCRIPTION_OVERFLOW_ELLIPSIZE_START,
  SIT_INSCRIPTION_OVERFLOW_ELLIPSIZE_MIDDLE,
  SIT_INSCRIPTION_OVERFLOW_ELLIPSIZE_END
} SitInscriptionOverflow;

GDK_AVAILABLE_IN_4_8
G_DECLARE_FINAL_TYPE (SitInscription, sit_inscription, SIT, INSCRIPTION, SitWidget)

GDK_AVAILABLE_IN_4_8
SitWidget *             sit_inscription_new                     (const char             *text);

GDK_AVAILABLE_IN_4_8
const char *            sit_inscription_get_text                (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_text                (SitInscription         *self,
                                                                 const char             *text);
GDK_AVAILABLE_IN_4_8
PangoAttrList *         sit_inscription_get_attributes          (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_attributes          (SitInscription         *self,
                                                                 PangoAttrList          *attrs);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_markup              (SitInscription         *self,
                                                                 const char             *markup);
GDK_AVAILABLE_IN_4_8
SitInscriptionOverflow  sit_inscription_get_text_overflow       (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_text_overflow       (SitInscription         *self,
                                                                 SitInscriptionOverflow  overflow);
GDK_AVAILABLE_IN_4_8
PangoWrapMode           sit_inscription_get_wrap_mode           (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_wrap_mode           (SitInscription         *self,
                                                                 PangoWrapMode           wrap_mode);

GDK_AVAILABLE_IN_4_8
guint                   sit_inscription_get_min_chars           (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_min_chars           (SitInscription         *self,
                                                                 guint                   min_chars);
GDK_AVAILABLE_IN_4_8
guint                   sit_inscription_get_nat_chars           (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_nat_chars           (SitInscription         *self,
                                                                 guint                   nat_chars);
GDK_AVAILABLE_IN_4_8
guint                   sit_inscription_get_min_lines           (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_min_lines           (SitInscription         *self,
                                                                 guint                   min_lines);
GDK_AVAILABLE_IN_4_8
guint                   sit_inscription_get_nat_lines           (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_nat_lines           (SitInscription         *self,
                                                                 guint                   nat_lines);

GDK_AVAILABLE_IN_4_8
float                   sit_inscription_get_xalign              (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_xalign              (SitInscription         *self,
                                                                 float                   xalign);
GDK_AVAILABLE_IN_4_8
float                   sit_inscription_get_yalign              (SitInscription         *self);
GDK_AVAILABLE_IN_4_8
void                    sit_inscription_set_yalign              (SitInscription         *self,
                                                                 float                   yalign);

G_END_DECLS

