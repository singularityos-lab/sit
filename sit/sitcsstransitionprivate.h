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

#include "sitstyleanimationprivate.h"
#include "sitprogresstrackerprivate.h"

G_BEGIN_DECLS

typedef struct _SitCssTransitionClass      SitCssTransitionClass;
typedef struct _SitCssTransition           SitCssTransition;

struct _SitCssTransitionClass
{
  SitStyleAnimationClass parent_class;
};

GType                   _sit_css_transition_get_type        (void) G_GNUC_CONST;

SitStyleAnimation *     _sit_css_transition_new             (guint               property,
                                                             SitCssValue        *start,
                                                             SitCssValue        *ease,
                                                             gint64              timestamp,
                                                             gint64              duration_us,
                                                             gint64              delay_us);

guint                   _sit_css_transition_get_property    (SitCssTransition   *transition);
gboolean                _sit_css_transition_is_transition   (SitStyleAnimation  *animation);

G_END_DECLS

