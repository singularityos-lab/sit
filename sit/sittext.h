/* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * Copyright (C) 2004-2006 Christian Hammond
 * Copyright (C) 2008 Cody Russell
 * Copyright (C) 2008 Red Hat, Inc.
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

#include <sit/siteditable.h>
#include <sit/sitentrybuffer.h>


G_BEGIN_DECLS

#define SIT_TYPE_TEXT                  (sit_text_get_type ())
#define SIT_TEXT(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_TEXT, SitText))
#define SIT_IS_TEXT(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_TEXT))

typedef struct _SitText              SitText;

struct _SitText
{
  /*< private >*/
  SitWidget  parent_instance;
};

GDK_AVAILABLE_IN_ALL
GType           sit_text_get_type                       (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget *     sit_text_new                            (void);
GDK_AVAILABLE_IN_ALL
SitWidget *     sit_text_new_with_buffer                (SitEntryBuffer  *buffer);

GDK_AVAILABLE_IN_ALL
SitEntryBuffer *sit_text_get_buffer                     (SitText         *self);
GDK_AVAILABLE_IN_ALL
void            sit_text_set_buffer                     (SitText         *self,
                                                         SitEntryBuffer  *buffer);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_visibility                 (SitText         *self,
                                                         gboolean         visible);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_get_visibility                 (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_invisible_char             (SitText         *self,
                                                         gunichar         ch);
GDK_AVAILABLE_IN_ALL
gunichar        sit_text_get_invisible_char             (SitText         *self);
GDK_AVAILABLE_IN_ALL
void            sit_text_unset_invisible_char           (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_overwrite_mode             (SitText         *self,
                                                         gboolean         overwrite);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_get_overwrite_mode             (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_max_length                 (SitText         *self,
                                                         int              length);
GDK_AVAILABLE_IN_ALL
int             sit_text_get_max_length                 (SitText         *self);
GDK_AVAILABLE_IN_ALL
guint16         sit_text_get_text_length                (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_activates_default          (SitText         *self,
                                                         gboolean         activates);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_get_activates_default          (SitText         *self);

GDK_AVAILABLE_IN_ALL
const char *    sit_text_get_placeholder_text           (SitText         *self);
GDK_AVAILABLE_IN_ALL
void            sit_text_set_placeholder_text           (SitText         *self,
                                                         const char      *text);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_input_purpose              (SitText         *self,
                                                         SitInputPurpose  purpose);
GDK_AVAILABLE_IN_ALL
SitInputPurpose sit_text_get_input_purpose              (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_input_hints                (SitText         *self,
                                                         SitInputHints    hints);
GDK_AVAILABLE_IN_ALL
SitInputHints   sit_text_get_input_hints                (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_attributes                 (SitText         *self,
                                                         PangoAttrList   *attrs);
GDK_AVAILABLE_IN_ALL
PangoAttrList * sit_text_get_attributes                 (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_tabs                       (SitText         *self,
                                                         PangoTabArray   *tabs);

GDK_AVAILABLE_IN_ALL
PangoTabArray * sit_text_get_tabs                       (SitText         *self);

GDK_AVAILABLE_IN_ALL
gboolean        sit_text_grab_focus_without_selecting   (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_extra_menu                 (SitText         *self,
                                                         GMenuModel      *model);
GDK_AVAILABLE_IN_ALL
GMenuModel *    sit_text_get_extra_menu                 (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_enable_emoji_completion    (SitText         *self,
                                                         gboolean         enable_emoji_completion);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_get_enable_emoji_completion    (SitText         *self);


GDK_AVAILABLE_IN_ALL
void            sit_text_set_propagate_text_width       (SitText         *self,
                                                         gboolean         propagate_text_width);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_get_propagate_text_width       (SitText         *self);

GDK_AVAILABLE_IN_ALL
void            sit_text_set_truncate_multiline         (SitText         *self,
                                                         gboolean         truncate_multiline);
GDK_AVAILABLE_IN_ALL
gboolean        sit_text_get_truncate_multiline         (SitText         *self);

GDK_AVAILABLE_IN_4_4
void            sit_text_compute_cursor_extents         (SitText         *self,
                                                         gsize            position,
                                                         graphene_rect_t *strong,
                                                         graphene_rect_t *weak);


G_END_DECLS

