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

#include "sitcsskeyframesprivate.h"
#include "sitprogresstrackerprivate.h"

G_BEGIN_DECLS

typedef struct _SitCssAnimation           SitCssAnimation;
typedef struct _SitCssAnimationClass      SitCssAnimationClass;

struct _SitCssAnimation
{
  SitStyleAnimation parent;

  char            *name;
  SitCssKeyframes *keyframes;
  SitCssValue     *ease;
  SitCssDirection  direction;
  SitCssPlayState  play_state;
  SitCssFillMode   fill_mode;
  SitProgressTracker tracker;
};

struct _SitCssAnimationClass
{
  SitStyleAnimationClass parent_class;
};

GType                   _sit_css_animation_get_type        (void) G_GNUC_CONST;

SitStyleAnimation *     _sit_css_animation_new             (const char         *name,
                                                            SitCssKeyframes    *keyframes,
                                                            gint64              timestamp,
                                                            gint64              delay_us,
                                                            gint64              duration_us,
                                                            SitCssValue        *ease,
                                                            SitCssDirection     direction,
                                                            SitCssPlayState     play_state,
                                                            SitCssFillMode      fill_mode,
                                                            double              iteration_count);

SitStyleAnimation *     _sit_css_animation_advance_with_play_state (SitCssAnimation   *animation,
                                                                    gint64             timestamp,
                                                                    SitCssPlayState    play_state);

const char *            _sit_css_animation_get_name        (SitCssAnimation   *animation);
gboolean                _sit_css_animation_is_animation    (SitStyleAnimation *animation);

G_END_DECLS

