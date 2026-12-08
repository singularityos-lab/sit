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

#include "config.h"

#include "sitcsstransitionprivate.h"

#include "sitcsseasevalueprivate.h"
#include "sitprogresstrackerprivate.h"

struct _SitCssTransition
{
  SitStyleAnimation parent;

  guint               property;
  guint               finished;
  SitCssValue        *start;
  SitCssValue        *ease;
  SitProgressTracker  tracker;
};


static SitStyleAnimation *   sit_css_transition_advance  (SitStyleAnimation    *style_animation,
                                                          gint64                timestamp);



static void
sit_css_transition_apply_values (SitStyleAnimation   *style_animation,
                                 SitCssAnimatedStyle *style)
{
  SitCssTransition *transition = (SitCssTransition *)style_animation;
  SitCssValue *value, *end;
  double progress;
  SitProgressState state;

  if (transition->finished)
    return;

  end = sit_css_animated_style_get_intrinsic_value (style, transition->property);
  state = sit_progress_tracker_get_state (&transition->tracker);

  if (state == SIT_PROGRESS_STATE_BEFORE)
    value = sit_css_value_ref (transition->start);
  else if (state == SIT_PROGRESS_STATE_DURING)
    {
      progress = sit_progress_tracker_get_progress (&transition->tracker, FALSE);
      progress = _sit_css_ease_value_transform (transition->ease, progress);

      value = sit_css_value_transition (transition->start,
                                        end,
                                        transition->property,
                                        progress);
    }
  else
    return;

  if (value == NULL)
    value = sit_css_value_ref (end);

  sit_css_animated_style_set_animated_value (style, transition->property, value);
}

static gboolean
sit_css_transition_is_finished (SitStyleAnimation *animation)
{
  SitCssTransition *transition = (SitCssTransition *)animation;

  return transition->finished;
}

static gboolean
sit_css_transition_is_static (SitStyleAnimation *animation)
{
  SitCssTransition *transition = (SitCssTransition *)animation;

  return transition->finished;
}

static void
sit_css_transition_free (SitStyleAnimation *animation)
{
  SitCssTransition *self = (SitCssTransition *)animation;

  sit_css_value_unref (self->start);
  sit_css_value_unref (self->ease);
  g_free (self);
}

static const SitStyleAnimationClass SIT_CSS_TRANSITION_CLASS = {
  "SitCssTransition",
  sit_css_transition_free,
  sit_css_transition_is_finished,
  sit_css_transition_is_static,
  sit_css_transition_apply_values,
  sit_css_transition_advance,
};

static SitStyleAnimation *
sit_css_transition_advance (SitStyleAnimation    *style_animation,
                            gint64                timestamp)
{
  SitCssTransition *source = (SitCssTransition *)style_animation;
  SitCssTransition *transition;

  transition = g_new (SitCssTransition, 1);
  transition->parent.class = &SIT_CSS_TRANSITION_CLASS;
  transition->parent.ref_count = 1;

  transition->property = source->property;
  transition->start = sit_css_value_ref (source->start);
  transition->ease = sit_css_value_ref (source->ease);

  sit_progress_tracker_init_copy (&source->tracker, &transition->tracker);
  sit_progress_tracker_advance_frame (&transition->tracker, timestamp);
  transition->finished = sit_progress_tracker_get_state (&transition->tracker) == SIT_PROGRESS_STATE_AFTER;

  return (SitStyleAnimation *)transition;
}
SitStyleAnimation *
_sit_css_transition_new (guint        property,
                         SitCssValue *start,
                         SitCssValue *ease,
                         gint64       timestamp,
                         gint64       duration_us,
                         gint64       delay_us)
{
  SitCssTransition *transition;

  g_return_val_if_fail (start != NULL, NULL);
  g_return_val_if_fail (ease != NULL, NULL);

  transition = g_new (SitCssTransition, 1);
  transition->parent.class = &SIT_CSS_TRANSITION_CLASS;
  transition->parent.ref_count = 1;

  transition->property = property;
  transition->start = sit_css_value_ref (start);
  transition->ease = sit_css_value_ref (ease);
  sit_progress_tracker_start (&transition->tracker, duration_us, delay_us, 1.0);
  sit_progress_tracker_advance_frame (&transition->tracker, timestamp);
  transition->finished = sit_progress_tracker_get_state (&transition->tracker) == SIT_PROGRESS_STATE_AFTER;

  return (SitStyleAnimation*)transition;
}

guint
_sit_css_transition_get_property (SitCssTransition *transition)
{
  return transition->property;
}

gboolean
_sit_css_transition_is_transition (SitStyleAnimation  *animation)
{
  return animation->class == &SIT_CSS_TRANSITION_CLASS;
}
