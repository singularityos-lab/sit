/* GTK - The GIMP Toolkit
 * Copyright (C) 2012 Benjamin Otte <otte@gnome.org>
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

#include <sit/display.h>
#include <sit/sitstyleproviderprivate.h>

G_BEGIN_DECLS

#define SIT_TYPE_STYLE_CASCADE           (_sit_style_cascade_get_type ())
#define SIT_STYLE_CASCADE(obj)           (G_TYPE_CHECK_INSTANCE_CAST (obj, SIT_TYPE_STYLE_CASCADE, SitStyleCascade))
#define SIT_STYLE_CASCADE_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST (cls, SIT_TYPE_STYLE_CASCADE, SitStyleCascadeClass))
#define SIT_IS_STYLE_CASCADE(obj)        (G_TYPE_CHECK_INSTANCE_TYPE (obj, SIT_TYPE_STYLE_CASCADE))
#define SIT_IS_STYLE_CASCADE_CLASS(obj)  (G_TYPE_CHECK_CLASS_TYPE (obj, SIT_TYPE_STYLE_CASCADE))
#define SIT_STYLE_CASCADE_GET_CLASS(obj) (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_STYLE_CASCADE, SitStyleCascadeClass))

typedef struct _SitStyleCascade           SitStyleCascade;
typedef struct _SitStyleCascadeClass      SitStyleCascadeClass;

struct _SitStyleCascade
{
  GObject object;

  SitStyleCascade *parent;
  GArray *providers;
  int scale;
};

struct _SitStyleCascadeClass
{
  GObjectClass  parent_class;
};

GType                 _sit_style_cascade_get_type               (void) G_GNUC_CONST;

SitStyleCascade *     _sit_style_cascade_new                    (void);

void                  _sit_style_cascade_set_parent             (SitStyleCascade     *cascade,
                                                                 SitStyleCascade     *parent);
void                  _sit_style_cascade_set_scale              (SitStyleCascade     *cascade,
                                                                 int                  scale);
int                   _sit_style_cascade_get_scale              (SitStyleCascade     *cascade);

void                  _sit_style_cascade_add_provider           (SitStyleCascade     *cascade,
                                                                 SitStyleProvider    *provider,
                                                                 guint                priority);
void                  _sit_style_cascade_remove_provider        (SitStyleCascade     *cascade,
                                                                 SitStyleProvider    *provider);


G_END_DECLS

