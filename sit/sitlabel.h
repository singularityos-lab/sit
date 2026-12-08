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
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_LABEL		  (sit_label_get_type ())
#define SIT_LABEL(obj)		  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_LABEL, SitLabel))
#define SIT_IS_LABEL(obj)	  (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_LABEL))

typedef struct _SitLabel SitLabel;

SIT_AVAILABLE_IN_ALL
GType                 sit_label_get_type          (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
SitWidget*            sit_label_new               (const char    *str);
SIT_AVAILABLE_IN_ALL
SitWidget*            sit_label_new_with_mnemonic (const char    *str);
SIT_AVAILABLE_IN_ALL
void                  sit_label_set_text          (SitLabel      *self,
						   const char    *str);
SIT_AVAILABLE_IN_ALL
const char *          sit_label_get_text          (SitLabel      *self);
SIT_AVAILABLE_IN_ALL
void                  sit_label_set_attributes    (SitLabel      *self,
						   PangoAttrList *attrs);
SIT_AVAILABLE_IN_ALL
PangoAttrList        *sit_label_get_attributes    (SitLabel      *self);
SIT_AVAILABLE_IN_ALL
void                  sit_label_set_label         (SitLabel      *self,
						   const char    *str);
SIT_AVAILABLE_IN_ALL
const char *         sit_label_get_label         (SitLabel      *self);
SIT_AVAILABLE_IN_ALL
void                  sit_label_set_markup        (SitLabel      *self,
						   const char    *str);
SIT_AVAILABLE_IN_ALL
void                  sit_label_set_use_markup    (SitLabel      *self,
						   gboolean       setting);
SIT_AVAILABLE_IN_ALL
gboolean              sit_label_get_use_markup    (SitLabel      *self);
SIT_AVAILABLE_IN_ALL
void                  sit_label_set_use_underline (SitLabel      *self,
						   gboolean       setting);
SIT_AVAILABLE_IN_ALL
gboolean              sit_label_get_use_underline (SitLabel      *self);

SIT_AVAILABLE_IN_ALL
void     sit_label_set_markup_with_mnemonic       (SitLabel         *self,
						   const char       *str);
SIT_AVAILABLE_IN_ALL
guint    sit_label_get_mnemonic_keyval            (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_mnemonic_widget            (SitLabel         *self,
						   SitWidget        *widget);
SIT_AVAILABLE_IN_ALL
SitWidget *sit_label_get_mnemonic_widget          (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_text_with_mnemonic         (SitLabel         *self,
						   const char       *str);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_justify                    (SitLabel         *self,
						   SitJustification  jtype);
SIT_AVAILABLE_IN_ALL
SitJustification sit_label_get_justify            (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_ellipsize                  (SitLabel         *self,
                                                   PangoEllipsizeMode mode);
SIT_AVAILABLE_IN_ALL
PangoEllipsizeMode sit_label_get_ellipsize        (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_width_chars                (SitLabel         *self,
                                                   int               n_chars);
SIT_AVAILABLE_IN_ALL
int      sit_label_get_width_chars                (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_max_width_chars            (SitLabel         *self,
                                                   int               n_chars);
SIT_AVAILABLE_IN_ALL
int      sit_label_get_max_width_chars            (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_lines                      (SitLabel         *self,
                                                   int               lines);
SIT_AVAILABLE_IN_ALL
int      sit_label_get_lines                      (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_wrap                       (SitLabel         *self,
                                                   gboolean          wrap);
SIT_AVAILABLE_IN_ALL
gboolean sit_label_get_wrap                       (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_wrap_mode                  (SitLabel         *self,
                                                   PangoWrapMode     wrap_mode);
SIT_AVAILABLE_IN_ALL
PangoWrapMode sit_label_get_wrap_mode             (SitLabel         *self);
SIT_AVAILABLE_IN_4_6
void          sit_label_set_natural_wrap_mode     (SitLabel         *self,
                                                   SitNaturalWrapMode wrap_mode);
SIT_AVAILABLE_IN_4_6
SitNaturalWrapMode sit_label_get_natural_wrap_mode(SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_set_selectable                 (SitLabel         *self,
						   gboolean          setting);
SIT_AVAILABLE_IN_ALL
gboolean sit_label_get_selectable                 (SitLabel         *self);
SIT_AVAILABLE_IN_ALL
void     sit_label_select_region                  (SitLabel         *self,
						   int               start_offset,
						   int               end_offset);
SIT_AVAILABLE_IN_ALL
gboolean sit_label_get_selection_bounds           (SitLabel         *self,
                                                   int              *start,
                                                   int              *end);

SIT_AVAILABLE_IN_ALL
PangoLayout *sit_label_get_layout         (SitLabel *self);
SIT_AVAILABLE_IN_ALL
void         sit_label_get_layout_offsets (SitLabel *self,
                                           int      *x,
                                           int      *y);

SIT_AVAILABLE_IN_ALL
void         sit_label_set_single_line_mode  (SitLabel *self,
                                              gboolean single_line_mode);
SIT_AVAILABLE_IN_ALL
gboolean     sit_label_get_single_line_mode  (SitLabel *self);

SIT_AVAILABLE_IN_ALL
const char *sit_label_get_current_uri (SitLabel *self);

SIT_AVAILABLE_IN_ALL
void         sit_label_set_xalign (SitLabel *self,
                                   float     xalign);

SIT_AVAILABLE_IN_ALL
float        sit_label_get_xalign (SitLabel *self);

SIT_AVAILABLE_IN_ALL
void         sit_label_set_yalign (SitLabel *self,
                                   float     yalign);

SIT_AVAILABLE_IN_ALL
float        sit_label_get_yalign (SitLabel *self);

SIT_AVAILABLE_IN_ALL
void         sit_label_set_extra_menu (SitLabel   *self,
                                       GMenuModel *model);
SIT_AVAILABLE_IN_ALL
GMenuModel * sit_label_get_extra_menu (SitLabel   *self);

SIT_AVAILABLE_IN_4_8
void             sit_label_set_tabs (SitLabel      *self,
                                     PangoTabArray *tabs);

SIT_AVAILABLE_IN_4_8
PangoTabArray * sit_label_get_tabs  (SitLabel      *self);



G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitLabel, g_object_unref)

G_END_DECLS

