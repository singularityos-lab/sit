/*
 * Copyright © 2012 Red Hat Inc.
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

#include "sitcssanimatedstyleprivate.h"

G_BEGIN_DECLS

typedef struct _SitStyleAnimation           SitStyleAnimation;
typedef struct _SitStyleAnimationClass      SitStyleAnimationClass;

struct _SitStyleAnimation
{
  const SitStyleAnimationClass *class;
  guint ref_count;
};

struct _SitStyleAnimationClass
{
  const char *type_name;
  void          (* free)                                (SitStyleAnimation      *animation);
  gboolean      (* is_finished)                         (SitStyleAnimation      *animation);
  gboolean      (* is_static)                           (SitStyleAnimation      *animation);
  void          (* apply_values)                        (SitStyleAnimation      *animation,
                                                         SitCssAnimatedStyle    *style);
  SitStyleAnimation *  (* advance)                      (SitStyleAnimation      *animation,
                                                         gint64                  timestamp);
};

GType           _sit_style_animation_get_type           (void) G_GNUC_CONST;

SitStyleAnimation * _sit_style_animation_advance        (SitStyleAnimation      *animation,
                                                         gint64                  timestamp);
void            _sit_style_animation_apply_values       (SitStyleAnimation      *animation,
                                                         SitCssAnimatedStyle    *style);
gboolean        _sit_style_animation_is_finished        (SitStyleAnimation      *animation);
gboolean        _sit_style_animation_is_static          (SitStyleAnimation      *animation);

SitStyleAnimation * sit_style_animation_ref             (SitStyleAnimation      *animation);
SitStyleAnimation * sit_style_animation_unref           (SitStyleAnimation      *animation);


G_END_DECLS

