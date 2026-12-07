/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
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

#include <sit/css/sitcss.h>

#include <sit/sitborder.h>
#include <sit/sitstyleprovider.h>
#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_STYLE_CONTEXT         (sit_style_context_get_type ())
#define SIT_STYLE_CONTEXT(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_STYLE_CONTEXT, SitStyleContext))
#define SIT_STYLE_CONTEXT_CLASS(c)     (G_TYPE_CHECK_CLASS_CAST    ((c), SIT_TYPE_STYLE_CONTEXT, SitStyleContextClass))
#define SIT_IS_STYLE_CONTEXT(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_STYLE_CONTEXT))
#define SIT_IS_STYLE_CONTEXT_CLASS(c)  (G_TYPE_CHECK_CLASS_TYPE    ((c), SIT_TYPE_STYLE_CONTEXT))
#define SIT_STYLE_CONTEXT_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS  ((o), SIT_TYPE_STYLE_CONTEXT, SitStyleContextClass))

typedef struct _SitStyleContextClass SitStyleContextClass;

struct _SitStyleContext
{
  GObject parent_object;
};

struct _SitStyleContextClass
{
  GObjectClass parent_class;

  void (* changed) (SitStyleContext *context);

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};


GDK_AVAILABLE_IN_ALL
GType sit_style_context_get_type (void) G_GNUC_CONST;

GDK_DEPRECATED_IN_4_10
void sit_style_context_add_provider    (SitStyleContext  *context,
                                        SitStyleProvider *provider,
                                        guint             priority);

GDK_DEPRECATED_IN_4_10
void sit_style_context_remove_provider (SitStyleContext  *context,
                                        SitStyleProvider *provider);

GDK_DEPRECATED_IN_4_10
void sit_style_context_save    (SitStyleContext *context);
GDK_DEPRECATED_IN_4_10
void sit_style_context_restore (SitStyleContext *context);

GDK_DEPRECATED_IN_4_10
void          sit_style_context_set_state    (SitStyleContext *context,
                                              SitStateFlags    flags);
GDK_DEPRECATED_IN_4_10
SitStateFlags sit_style_context_get_state    (SitStyleContext *context);

GDK_DEPRECATED_IN_4_10
void          sit_style_context_set_scale    (SitStyleContext *context,
                                              int              scale);
GDK_DEPRECATED_IN_4_10
int           sit_style_context_get_scale    (SitStyleContext *context);

GDK_DEPRECATED_IN_4_10
void     sit_style_context_add_class    (SitStyleContext *context,
                                         const char      *class_name);
GDK_DEPRECATED_IN_4_10
void     sit_style_context_remove_class (SitStyleContext *context,
                                         const char      *class_name);
GDK_DEPRECATED_IN_4_10
gboolean sit_style_context_has_class    (SitStyleContext *context,
                                         const char      *class_name);

GDK_DEPRECATED_IN_4_10
void        sit_style_context_set_display (SitStyleContext *context,
                                           GdkDisplay      *display);
GDK_DEPRECATED_IN_4_10
GdkDisplay *sit_style_context_get_display (SitStyleContext *context);

GDK_DEPRECATED_IN_4_10
gboolean sit_style_context_lookup_color (SitStyleContext *context,
                                         const char      *color_name,
                                         GdkRGBA         *color);

/* Some helper functions to retrieve most common properties */
GDK_DEPRECATED_IN_4_10
void sit_style_context_get_color            (SitStyleContext *context,
                                             GdkRGBA         *color);
GDK_DEPRECATED_IN_4_10
void sit_style_context_get_border           (SitStyleContext *context,
                                             SitBorder       *border);
GDK_DEPRECATED_IN_4_10
void sit_style_context_get_padding          (SitStyleContext *context,
                                             SitBorder       *padding);
GDK_DEPRECATED_IN_4_10
void sit_style_context_get_margin           (SitStyleContext *context,
                                             SitBorder       *margin);

typedef enum {
  SIT_STYLE_CONTEXT_PRINT_NONE         = 0,
  SIT_STYLE_CONTEXT_PRINT_RECURSE      = 1 << 0,
  SIT_STYLE_CONTEXT_PRINT_SHOW_STYLE   = 1 << 1,
  SIT_STYLE_CONTEXT_PRINT_SHOW_CHANGE  = 1 << 2
} SitStyleContextPrintFlags;

GDK_DEPRECATED_IN_4_10
char * sit_style_context_to_string (SitStyleContext           *context,
                                    SitStyleContextPrintFlags  flags);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitStyleContext, g_object_unref)

G_END_DECLS

