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

#include "sitcssanimationprivate.h"

#include "sitcsseasevalueprivate.h"
#include "sitprogresstrackerprivate.h"

#include <math.h>

static gboolean
sit_css_animation_is_executing (SitCssAnimation *animation)
{
  SitProgressState state = sit_progress_tracker_get_state (&animation->tracker);

  switch (animation->fill_mode)
    {
    case SIT_CSS_FILL_NONE:
      return state == SIT_PROGRESS_STATE_DURING;
    case SIT_CSS_FILL_FORWARDS:
      return state != SIT_PROGRESS_STATE_BEFORE;
    case SIT_CSS_FILL_BACKWARDS:
      return state != SIT_PROGRESS_STATE_AFTER;
    case SIT_CSS_FILL_BOTH:
      return TRUE;
    default:
      g_return_val_if_reached (FALSE);
    }
}

static double
sit_css_animation_get_progress (SitCssAnimation *animation)
{
  gboolean reverse, odd_iteration;
  int cycle = sit_progress_tracker_get_iteration_cycle (&animation->tracker);
  odd_iteration = cycle % 2 > 0;

  switch (animation->direction)
    {
    case SIT_CSS_DIRECTION_NORMAL:
      reverse = FALSE;
      break;
    case SIT_CSS_DIRECTION_REVERSE:
      reverse = TRUE;
      break;
    case SIT_CSS_DIRECTION_ALTERNATE:
      reverse = odd_iteration;
      break;
    case SIT_CSS_DIRECTION_ALTERNATE_REVERSE:
      reverse = !odd_iteration;
      break;
    default:
      g_return_val_if_reached (0.0);
    }

  return sit_progress_tracker_get_progress (&animation->tracker, reverse);
}

static SitStyleAnimation *
sit_css_animation_advance (SitStyleAnimation    *style_animation,
                           gint64                timestamp)
{
  SitCssAnimation *animation = (SitCssAnimation *)style_animation;

  return _sit_css_animation_advance_with_play_state (animation,
                                                     timestamp,
                                                     animation->play_state);
}

static void
sit_css_animation_apply_values (SitStyleAnimation    *style_animation,
                                SitCssAnimatedStyle  *style)
{
  SitCssAnimation *animation = (SitCssAnimation *)style_animation;
  SitCssStyle *base_style, *parent_style;
  SitStyleProvider *provider;
  SitCssKeyframes *resolved_keyframes;
  double progress;
  guint i;
  gboolean needs_recompute = FALSE;

  if (!sit_css_animation_is_executing (animation))
    return;

  progress = sit_css_animation_get_progress (animation);
  progress = _sit_css_ease_value_transform (animation->ease, progress);

  base_style = sit_css_animated_style_get_base_style (style);
  parent_style = sit_css_animated_style_get_parent_style (style);
  provider = sit_css_animated_style_get_provider (style);
  resolved_keyframes = _sit_css_keyframes_compute (animation->keyframes,
                                                   provider,
                                                   base_style,
                                                   parent_style);

  for (i = 0; i < _sit_css_keyframes_get_n_variables (resolved_keyframes); i++)
    {
      SitCssVariableValue *value;
      int variable_id;

      variable_id = _sit_css_keyframes_get_variable_id (resolved_keyframes, i);

      value = _sit_css_keyframes_get_variable (resolved_keyframes,
                                               i,
                                               progress,
                                               sit_css_animated_style_get_intrinsic_custom_value (style, variable_id));

      if (!value)
        continue;

      if (sit_css_animated_style_set_animated_custom_value (style, variable_id, value))
        needs_recompute = TRUE;

      sit_css_variable_value_unref (value);
    }

  if (needs_recompute)
    sit_css_animated_style_recompute (style);

  for (i = 0; i < _sit_css_keyframes_get_n_properties (resolved_keyframes); i++)
    {
      SitCssValue *value;
      guint property_id;

      property_id = _sit_css_keyframes_get_property_id (resolved_keyframes, i);

      value = _sit_css_keyframes_get_value (resolved_keyframes,
                                            i,
                                            progress,
                                            sit_css_animated_style_get_intrinsic_value (style, property_id));
      sit_css_animated_style_set_animated_value (style, property_id, value);
    }

  _sit_css_keyframes_unref (resolved_keyframes);
}

static gboolean
sit_css_animation_is_finished (SitStyleAnimation *style_animation)
{
  return FALSE;
}

static gboolean
sit_css_animation_is_static (SitStyleAnimation *style_animation)
{
  SitCssAnimation *animation = (SitCssAnimation *)style_animation;

  if (animation->play_state == SIT_CSS_PLAY_STATE_PAUSED)
    return TRUE;

  return sit_progress_tracker_get_state (&animation->tracker) == SIT_PROGRESS_STATE_AFTER;
}

static void
sit_css_animation_free (SitStyleAnimation *animation)
{
  SitCssAnimation *self = (SitCssAnimation *)animation;

  g_free (self->name);
  _sit_css_keyframes_unref (self->keyframes);
  sit_css_value_unref (self->ease);

  g_free (self);
}

static const SitStyleAnimationClass SIT_CSS_ANIMATION_CLASS = {
  "SitCssAnimation",
  sit_css_animation_free,
  sit_css_animation_is_finished,
  sit_css_animation_is_static,
  sit_css_animation_apply_values,
  sit_css_animation_advance,
};


SitStyleAnimation *
_sit_css_animation_new (const char      *name,
                        SitCssKeyframes *keyframes,
                        gint64           timestamp,
                        gint64           delay_us,
                        gint64           duration_us,
                        SitCssValue     *ease,
                        SitCssDirection  direction,
                        SitCssPlayState  play_state,
                        SitCssFillMode   fill_mode,
                        double           iteration_count)
{
  SitCssAnimation *animation;

  g_return_val_if_fail (name != NULL, NULL);
  g_return_val_if_fail (keyframes != NULL, NULL);
  g_return_val_if_fail (ease != NULL, NULL);
  g_return_val_if_fail (iteration_count >= 0, NULL);

  animation = g_new (SitCssAnimation, 1);
  animation->parent.class = &SIT_CSS_ANIMATION_CLASS;
  animation->parent.ref_count = 1;

  animation->name = g_strdup (name);
  animation->keyframes = _sit_css_keyframes_ref (keyframes);
  animation->ease = sit_css_value_ref (ease);
  animation->direction = direction;
  animation->play_state = play_state;
  animation->fill_mode = fill_mode;

  sit_progress_tracker_start (&animation->tracker, duration_us, delay_us, iteration_count);
  if (animation->play_state == SIT_CSS_PLAY_STATE_PAUSED)
    sit_progress_tracker_skip_frame (&animation->tracker, timestamp);
  else
    sit_progress_tracker_advance_frame (&animation->tracker, timestamp);

  return (SitStyleAnimation *)animation;
}

const char *
_sit_css_animation_get_name (SitCssAnimation *animation)
{
  return animation->name;
}

SitStyleAnimation *
_sit_css_animation_advance_with_play_state (SitCssAnimation *source,
                                            gint64           timestamp,
                                            SitCssPlayState  play_state)
{
  SitCssAnimation *animation = g_new (SitCssAnimation, 1);
  animation->parent.class = &SIT_CSS_ANIMATION_CLASS;
  animation->parent.ref_count = 1;

  animation->name = g_strdup (source->name);
  animation->keyframes = _sit_css_keyframes_ref (source->keyframes);
  animation->ease = sit_css_value_ref (source->ease);
  animation->direction = source->direction;
  animation->play_state = play_state;
  animation->fill_mode = source->fill_mode;

  sit_progress_tracker_init_copy (&source->tracker, &animation->tracker);
  if (animation->play_state == SIT_CSS_PLAY_STATE_PAUSED)
    sit_progress_tracker_skip_frame (&animation->tracker, timestamp);
  else
    sit_progress_tracker_advance_frame (&animation->tracker, timestamp);

  return (SitStyleAnimation *)animation;
}

gboolean
_sit_css_animation_is_animation (SitStyleAnimation *animation)
{
  return animation->class == &SIT_CSS_ANIMATION_CLASS;
}
