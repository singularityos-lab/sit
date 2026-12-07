/* GTK - The GIMP Toolkit
 * Copyright (C) 2000 Red Hat Software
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

#include <sit/sitimcontext.h>

G_BEGIN_DECLS

#define SIT_TYPE_IM_MULTICONTEXT              (sit_im_multicontext_get_type ())
#define SIT_IM_MULTICONTEXT(obj)              (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_IM_MULTICONTEXT, SitIMMulticontext))
#define SIT_IM_MULTICONTEXT_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_IM_MULTICONTEXT, SitIMMulticontextClass))
#define SIT_IS_IM_MULTICONTEXT(obj)           (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_IM_MULTICONTEXT))
#define SIT_IS_IM_MULTICONTEXT_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_IM_MULTICONTEXT))
#define SIT_IM_MULTICONTEXT_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_IM_MULTICONTEXT, SitIMMulticontextClass))


typedef struct _SitIMMulticontext        SitIMMulticontext;
typedef struct _SitIMMulticontextClass   SitIMMulticontextClass;
typedef struct _SitIMMulticontextPrivate SitIMMulticontextPrivate;

struct _SitIMMulticontext
{
  SitIMContext object;

  /*< private >*/
  SitIMMulticontextPrivate *priv;
};

struct _SitIMMulticontextClass
{
  SitIMContextClass parent_class;

  /* Padding for future expansion */
  void (*_sit_reserved1) (void);
  void (*_sit_reserved2) (void);
  void (*_sit_reserved3) (void);
  void (*_sit_reserved4) (void);
};

GDK_AVAILABLE_IN_ALL
GType         sit_im_multicontext_get_type (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitIMContext *sit_im_multicontext_new      (void);

GDK_AVAILABLE_IN_ALL
const char  * sit_im_multicontext_get_context_id   (SitIMMulticontext *context);

GDK_AVAILABLE_IN_ALL
void          sit_im_multicontext_set_context_id   (SitIMMulticontext *context,
                                                    const char        *context_id);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitIMMulticontext, g_object_unref)

G_END_DECLS

