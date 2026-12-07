/*
 * gtkimmoduleime
 * Copyright (C) 2003 Takuro Ashie
 * Copyright (C) 2003 Kazuki IWAMOTO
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
 *
 * $Id$
 */

#include <sit/sit.h>

#define SIT_TYPE_IM_CONTEXT_IME            (sit_im_context_ime_get_type ())
#define SIT_IM_CONTEXT_IME(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_IM_CONTEXT_IME, SitIMContextIME))
#define SIT_IM_CONTEXT_IME_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_IM_CONTEXT_IME, SitIMContextIMEClass))
#define SIT_IS_IM_CONTEXT_IME(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_IM_CONTEXT_IME))
#define SIT_IS_IM_CONTEXT_IME_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_IM_CONTEXT_IME))
#define SIT_IM_CONTEXT_IME_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_IM_CONTEXT_IME, SitIMContextIMEClass))

typedef struct _SitIMContextIME SitIMContextIME;
typedef struct _SitIMContextIMEPrivate SitIMContextIMEPrivate;
typedef struct _SitIMContextIMEClass SitIMContextIMEClass;

struct _SitIMContextIME
{
  SitIMContext object;

  SitWidget *client_widget;
  GdkSurface *client_surface;
  guint use_preedit : 1;
  guint preediting : 1;
  guint opened : 1;
  guint focus : 1;
  GdkRectangle cursor_location;
  char *commit_string;

  SitIMContextIMEPrivate *priv;
};

struct _SitIMContextIMEClass
{
  SitIMContextClass parent_class;
};

GDK_AVAILABLE_IN_ALL
GType         sit_im_context_ime_get_type      (void) G_GNUC_CONST;

void          sit_im_context_ime_register_type (GTypeModule * type_module);
SitIMContext *sit_im_context_ime_new           (void);
