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

/*
 * No longer used by GTK, just left here on the off chance that some
 * 3rd party code used this define.
 */
/**
 * SIT_MAX_COMPOSE_LEN:
 *
 * Evaluates to the maximum length of a compose sequence.
 *
 * This macro is longer used by GTK.
 */
#define SIT_MAX_COMPOSE_LEN 7

#define SIT_TYPE_IM_CONTEXT_SIMPLE              (sit_im_context_simple_get_type ())
#define SIT_IM_CONTEXT_SIMPLE(obj)              (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_IM_CONTEXT_SIMPLE, SitIMContextSimple))
#define SIT_IM_CONTEXT_SIMPLE_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_IM_CONTEXT_SIMPLE, SitIMContextSimpleClass))
#define SIT_IS_IM_CONTEXT_SIMPLE(obj)           (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_IM_CONTEXT_SIMPLE))
#define SIT_IS_IM_CONTEXT_SIMPLE_CLASS(klass)   (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_IM_CONTEXT_SIMPLE))
#define SIT_IM_CONTEXT_SIMPLE_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_IM_CONTEXT_SIMPLE, SitIMContextSimpleClass))


typedef struct _SitIMContextSimple              SitIMContextSimple;
typedef struct _SitIMContextSimplePrivate       SitIMContextSimplePrivate;
typedef struct _SitIMContextSimpleClass         SitIMContextSimpleClass;

struct _SitIMContextSimple
{
  SitIMContext object;

  /*< private >*/
  SitIMContextSimplePrivate *priv;
};

struct _SitIMContextSimpleClass
{
  SitIMContextClass parent_class;
};

GDK_AVAILABLE_IN_ALL
GType         sit_im_context_simple_get_type  (void) G_GNUC_CONST;
GDK_AVAILABLE_IN_ALL
SitIMContext *sit_im_context_simple_new       (void);

GDK_DEPRECATED_IN_4_4_FOR(sit_im_context_simple_add_compose_file)
void          sit_im_context_simple_add_table (SitIMContextSimple *context_simple,
                                               guint16            *data,
                                               int                 max_seq_len,
                                               int                 n_seqs);
GDK_AVAILABLE_IN_ALL
void          sit_im_context_simple_add_compose_file (SitIMContextSimple *context_simple,
                                                      const char         *compose_file);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitIMContextSimple, g_object_unref)

G_END_DECLS


