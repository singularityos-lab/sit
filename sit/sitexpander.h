/* GTK - The GIMP Toolkit
 *
 * Copyright (C) 2003 Sun Microsystems, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors:
 *      Mark McLoughlin <mark@skynet.ie>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwidget.h>

G_BEGIN_DECLS

#define SIT_TYPE_EXPANDER            (sit_expander_get_type ())
#define SIT_EXPANDER(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_EXPANDER, SitExpander))
#define SIT_IS_EXPANDER(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_EXPANDER))

typedef struct _SitExpander        SitExpander;

GDK_AVAILABLE_IN_ALL
GType                 sit_expander_get_type            (void) G_GNUC_CONST;

GDK_AVAILABLE_IN_ALL
SitWidget            *sit_expander_new                 (const char *label);
GDK_AVAILABLE_IN_ALL
SitWidget            *sit_expander_new_with_mnemonic   (const char *label);

GDK_AVAILABLE_IN_ALL
void                  sit_expander_set_expanded        (SitExpander *expander,
                                                        gboolean     expanded);
GDK_AVAILABLE_IN_ALL
gboolean              sit_expander_get_expanded        (SitExpander *expander);

GDK_AVAILABLE_IN_ALL
void                  sit_expander_set_label           (SitExpander *expander,
                                                        const char *label);
GDK_AVAILABLE_IN_ALL
const char *         sit_expander_get_label           (SitExpander *expander);

GDK_AVAILABLE_IN_ALL
void                  sit_expander_set_use_underline   (SitExpander *expander,
                                                        gboolean     use_underline);
GDK_AVAILABLE_IN_ALL
gboolean              sit_expander_get_use_underline   (SitExpander *expander);

GDK_AVAILABLE_IN_ALL
void                  sit_expander_set_use_markup      (SitExpander *expander,
                                                        gboolean    use_markup);
GDK_AVAILABLE_IN_ALL
gboolean              sit_expander_get_use_markup      (SitExpander *expander);

GDK_AVAILABLE_IN_ALL
void                  sit_expander_set_label_widget    (SitExpander *expander,
                                                        SitWidget   *label_widget);
GDK_AVAILABLE_IN_ALL
SitWidget            *sit_expander_get_label_widget    (SitExpander *expander);
GDK_AVAILABLE_IN_ALL
void                  sit_expander_set_resize_toplevel (SitExpander *expander,
                                                        gboolean     resize_toplevel);
GDK_AVAILABLE_IN_ALL
gboolean              sit_expander_get_resize_toplevel (SitExpander *expander);

GDK_AVAILABLE_IN_ALL
void                  sit_expander_set_child           (SitExpander *expander,
                                                        SitWidget      *child);
GDK_AVAILABLE_IN_ALL
SitWidget *           sit_expander_get_child           (SitExpander *expander);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitExpander, g_object_unref)

G_END_DECLS

