/* -*- Mode: C; tab-width: 8; indent-tabs-mode: nil; c-basic-offset: 2 -*- */
/*
 * Copyright 2013, 2015 Red Hat, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Author: Alexander Larsson <alexl@redhat.com>
 *         Carlos Soriano <csoriano@gnome.org>
 */

#include "config.h"

#include "sitrevealer.h"

#include "sitprivate.h"
#include "sitprogresstrackerprivate.h"
#include "sitsettingsprivate.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sit/render/sitrendersnapshotprivate.h"

/**
 * SitRevealer:
 *
 * Animates the transition of its child from invisible to visible.
 *
 * The style of transition can be controlled with
 * [method@Sit.Revealer.set_transition_type].
 *
 * These animations respect the [property@Sit.Settings:sit-enable-animations]
 * setting.
 *
 * # CSS nodes
 *
 * `SitRevealer` has a single CSS node with name revealer.
 * When styling `SitRevealer` using CSS, remember that it only hides its contents,
 * not itself. That means applied margin, padding and borders will be visible even
 * when the [property@Sit.Revealer:reveal-child] property is set to %FALSE.
 *
 * # Accessibility
 *
 * `SitRevealer` uses the [enum@Sit.AccessibleRole.group] role.
 *
 * The child of `SitRevealer`, if set, is always available in the accessibility
 * tree, regardless of the state of the revealer widget.
 */

/**
 * SitRevealerTransitionType:
 * @SIT_REVEALER_TRANSITION_TYPE_NONE: No transition
 * @SIT_REVEALER_TRANSITION_TYPE_CROSSFADE: Fade in
 * @SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT: Slide in from the left
 * @SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT: Slide in from the right
 * @SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP: Slide in from the bottom
 * @SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN: Slide in from the top
 * @SIT_REVEALER_TRANSITION_TYPE_SWING_RIGHT: Floop in from the left
 * @SIT_REVEALER_TRANSITION_TYPE_SWING_LEFT: Floop in from the right
 * @SIT_REVEALER_TRANSITION_TYPE_SWING_UP: Floop in from the bottom
 * @SIT_REVEALER_TRANSITION_TYPE_SWING_DOWN: Floop in from the top
 *
 * These enumeration values describe the possible transitions
 * when the child of a `SitRevealer` widget is shown or hidden.
 */

struct _SitRevealer
{
  SitWidget parent_instance;

  SitWidget *child;

  SitRevealerTransitionType transition_type;
  guint transition_duration;

  double current_pos;
  double source_pos;
  double target_pos;

  guint tick_id;
  SitProgressTracker tracker;
};

typedef struct
{
  SitWidgetClass parent_class;
} SitRevealerClass;

enum  {
  PROP_0,
  PROP_TRANSITION_TYPE,
  PROP_TRANSITION_DURATION,
  PROP_REVEAL_CHILD,
  PROP_CHILD_REVEALED,
  PROP_CHILD,
  LAST_PROP
};

static GParamSpec *props[LAST_PROP] = { NULL, };

static void sit_revealer_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitRevealer, sit_revealer, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_revealer_buildable_iface_init))

static SitBuildableIface *parent_buildable_iface;

static SitRevealerTransitionType
effective_transition (SitRevealer *revealer)
{
  if (sit_widget_get_direction (SIT_WIDGET (revealer)) == SIT_TEXT_DIR_RTL)
    {
      if (revealer->transition_type == SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT)
        return SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT;
      else if (revealer->transition_type == SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT)
        return SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT;
      if (revealer->transition_type == SIT_REVEALER_TRANSITION_TYPE_SWING_LEFT)
        return SIT_REVEALER_TRANSITION_TYPE_SWING_RIGHT;
      else if (revealer->transition_type == SIT_REVEALER_TRANSITION_TYPE_SWING_RIGHT)
        return SIT_REVEALER_TRANSITION_TYPE_SWING_LEFT;
      else if (revealer->transition_type == SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_LEFT)
        return SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_RIGHT;
      else if (revealer->transition_type == SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_RIGHT)
        return SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_LEFT;
    }

  return revealer->transition_type;
}

static double
get_child_size_scale (SitRevealer    *revealer,
                      SitOrientation  orientation)
{
  switch (effective_transition (revealer))
    {
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT:
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_RIGHT:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_LEFT:
      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        return revealer->current_pos;
      else
        return 1.0;

    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN:
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_DOWN:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_UP:
      if (orientation == SIT_ORIENTATION_VERTICAL)
        return revealer->current_pos;
      else
        return 1.0;

    case SIT_REVEALER_TRANSITION_TYPE_SWING_RIGHT:
    case SIT_REVEALER_TRANSITION_TYPE_SWING_LEFT:
      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        return sin (G_PI * revealer->current_pos / 2);
      else
        return 1.0;

    case SIT_REVEALER_TRANSITION_TYPE_SWING_DOWN:
    case SIT_REVEALER_TRANSITION_TYPE_SWING_UP:
      if (orientation == SIT_ORIENTATION_VERTICAL)
        return sin (G_PI * revealer->current_pos / 2);
      else
        return 1.0;

    case SIT_REVEALER_TRANSITION_TYPE_NONE:
    case SIT_REVEALER_TRANSITION_TYPE_CROSSFADE:
    default:
      return 1.0;
    }
}

static gboolean
get_is_fading_type (SitRevealerTransitionType transition_type)
{
  switch (transition_type)
    {
    case SIT_REVEALER_TRANSITION_TYPE_CROSSFADE:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_RIGHT:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_LEFT:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_UP:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_DOWN:
      return TRUE;

    case SIT_REVEALER_TRANSITION_TYPE_NONE:
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT:
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT:
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP:
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN:
    case SIT_REVEALER_TRANSITION_TYPE_SWING_RIGHT:
    case SIT_REVEALER_TRANSITION_TYPE_SWING_LEFT:
    case SIT_REVEALER_TRANSITION_TYPE_SWING_UP:
    case SIT_REVEALER_TRANSITION_TYPE_SWING_DOWN:
    default:
      return FALSE;
    }
}

static void
sit_revealer_set_position (SitRevealer *revealer,
                           double       pos)
{
  gboolean new_visible;
  SitRevealerTransitionType transition;

  revealer->current_pos = pos;

  new_visible = revealer->current_pos != 0.0;

  if (revealer->child != NULL &&
      new_visible != sit_widget_get_child_visible (revealer->child))
    {
      sit_widget_set_child_visible (revealer->child, new_visible);
      sit_widget_queue_resize (SIT_WIDGET (revealer));
    }

  transition = effective_transition (revealer);
  if (transition == SIT_REVEALER_TRANSITION_TYPE_NONE ||
      transition == SIT_REVEALER_TRANSITION_TYPE_CROSSFADE)
    sit_widget_queue_draw (SIT_WIDGET (revealer));
  else
    sit_widget_queue_resize (SIT_WIDGET (revealer));

  if (revealer->current_pos == revealer->target_pos)
    {
      if (transition == SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP ||
          transition == SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN ||
          transition == SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT ||
          transition == SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT)
        sit_widget_set_overflow (SIT_WIDGET (revealer), SIT_OVERFLOW_VISIBLE);

      g_object_notify_by_pspec (G_OBJECT (revealer), props[PROP_CHILD_REVEALED]);
    }
}

static gboolean
sit_revealer_animate_cb (SitWidget     *widget,
                         SitFrameClock *frame_clock,
                         gpointer       user_data)
{
  SitRevealer *revealer = SIT_REVEALER (widget);
  double ease;

  sit_progress_tracker_advance_frame (&revealer->tracker,
                                      sit_frame_clock_get_frame_time (frame_clock));
  ease = sit_progress_tracker_get_ease_out_cubic (&revealer->tracker, FALSE);
  sit_revealer_set_position (revealer,
                             revealer->source_pos + (ease * (revealer->target_pos - revealer->source_pos)));

  if (sit_progress_tracker_get_state (&revealer->tracker) == SIT_PROGRESS_STATE_AFTER)
    {
      revealer->tick_id = 0;
      return FALSE;
    }

  return TRUE;
}

static void
sit_revealer_start_animation (SitRevealer *revealer,
                              double       target)
{
  SitWidget *widget = SIT_WIDGET (revealer);
  SitRevealerTransitionType transition;

  if (revealer->target_pos == target)
    return;

  revealer->target_pos = target;
  g_object_notify_by_pspec (G_OBJECT (revealer), props[PROP_REVEAL_CHILD]);

  transition = effective_transition (revealer);
  if (sit_widget_get_mapped (widget) &&
      revealer->transition_duration != 0 &&
      transition != SIT_REVEALER_TRANSITION_TYPE_NONE &&
      sit_settings_get_enable_animations (sit_widget_get_settings (widget)))
    {
      if (transition == SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP ||
          transition == SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN ||
          transition == SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT ||
          transition == SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT)
        sit_widget_set_overflow (SIT_WIDGET (revealer), SIT_OVERFLOW_HIDDEN);

      revealer->source_pos = revealer->current_pos;
      if (revealer->tick_id == 0)
        revealer->tick_id =
          sit_widget_add_tick_callback (widget, sit_revealer_animate_cb, revealer, NULL);
      sit_progress_tracker_start (&revealer->tracker,
                                  revealer->transition_duration * 1000,
                                  0,
                                  1.0);
    }
  else
    {
      sit_revealer_set_position (revealer, target);
    }
}

static void
sit_revealer_dispose (GObject *obj)
{
  SitRevealer *revealer = SIT_REVEALER (obj);

  g_clear_pointer (&revealer->child, sit_widget_unparent);

  G_OBJECT_CLASS (sit_revealer_parent_class)->dispose (obj);
}

static void
sit_revealer_finalize (GObject *obj)
{
  SitRevealer *revealer = SIT_REVEALER (obj);

  if (revealer->tick_id != 0)
    sit_widget_remove_tick_callback (SIT_WIDGET (revealer), revealer->tick_id);
  revealer->tick_id = 0;

  G_OBJECT_CLASS (sit_revealer_parent_class)->finalize (obj);
}

static void
sit_revealer_get_property (GObject    *object,
                           guint       property_id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  SitRevealer *revealer = SIT_REVEALER (object);

  switch (property_id)
   {
    case PROP_TRANSITION_TYPE:
      g_value_set_enum (value, sit_revealer_get_transition_type (revealer));
      break;
    case PROP_TRANSITION_DURATION:
      g_value_set_uint (value, sit_revealer_get_transition_duration (revealer));
      break;
    case PROP_REVEAL_CHILD:
      g_value_set_boolean (value, sit_revealer_get_reveal_child (revealer));
      break;
    case PROP_CHILD_REVEALED:
      g_value_set_boolean (value, sit_revealer_get_child_revealed (revealer));
      break;
    case PROP_CHILD:
      g_value_set_object (value, sit_revealer_get_child (revealer));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_revealer_set_property (GObject      *object,
                           guint         property_id,
                           const GValue *value,
                           GParamSpec   *pspec)
{
  SitRevealer *revealer = SIT_REVEALER (object);

  switch (property_id)
    {
    case PROP_TRANSITION_TYPE:
      sit_revealer_set_transition_type (revealer, g_value_get_enum (value));
      break;
    case PROP_TRANSITION_DURATION:
      sit_revealer_set_transition_duration (revealer, g_value_get_uint (value));
      break;
    case PROP_REVEAL_CHILD:
      sit_revealer_set_reveal_child (revealer, g_value_get_boolean (value));
      break;
    case PROP_CHILD:
      sit_revealer_set_child (revealer, g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_revealer_unmap (SitWidget *widget)
{
  SitRevealer *revealer = SIT_REVEALER (widget);

  SIT_WIDGET_CLASS (sit_revealer_parent_class)->unmap (widget);

  /* Finish & stop the animation */
  if (revealer->current_pos != revealer->target_pos)
    sit_revealer_set_position (revealer, revealer->target_pos);

  if (revealer->tick_id != 0)
    {
      sit_widget_remove_tick_callback (SIT_WIDGET (revealer), revealer->tick_id);
      revealer->tick_id = 0;
    }
}

static void
sit_revealer_compute_expand (SitWidget *widget,
                             gboolean  *hexpand,
                             gboolean  *vexpand)
{
  SitRevealer *revealer = SIT_REVEALER (widget);

  if (revealer->child)
    {
      *hexpand = sit_widget_compute_expand (revealer->child, SIT_ORIENTATION_HORIZONTAL);
      *vexpand = sit_widget_compute_expand (revealer->child, SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      *hexpand = FALSE;
      *vexpand = FALSE;
    }
}

static SitSizeRequestMode
sit_revealer_get_request_mode (SitWidget *widget)
{
  SitRevealer *revealer = SIT_REVEALER (widget);

  if (revealer->child)
    return sit_widget_get_request_mode (revealer->child);
  else
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_revealer_size_allocate (SitWidget *widget,
                            int        width,
                            int        height,
                            int        baseline)
{
  SitRevealer *revealer = SIT_REVEALER (widget);
  SitTransform *transform;
  double hscale, vscale;
  int child_width, child_height;

  if (revealer->child == NULL || !sit_widget_get_visible (revealer->child))
    return;

  if (revealer->current_pos >= 1.0)
    {
      sit_widget_allocate (revealer->child, width, height, baseline, NULL);
      return;
    }

  hscale = get_child_size_scale (revealer, SIT_ORIENTATION_HORIZONTAL);
  vscale = get_child_size_scale (revealer, SIT_ORIENTATION_VERTICAL);
  if (hscale <= 0 || vscale <= 0)
    {
      /* don't allocate anything, the child is invisible and the numbers
       * don't make sense. */
      return;
    }

  /* We request a different size than the child requested scaled by
   * this scale as it will render smaller from the transition.
   * However, we still want to allocate the child widget with its
   * unscaled size so it renders right instead of e.g. ellipsizing or
   * some other form of clipping. We do this by reverse-applying
   * the scale when size allocating the child.
   *
   * Unfortunately this causes precision issues.
   *
   * So we assume that the fully expanded revealer will likely get
   * an allocation that matches the child's minimum or natural allocation,
   * so we special-case these two values.
   * So when - due to the precision loss - multiple sizes would match
   * the current allocation, we don't pick one at random, we prefer the
   * min and nat size.
   *
   * On top, the scaled size request is always rounded up to an integer.
   * For instance if natural with is 100, and scale is 0.001, we would
   * request a natural size of ceil(0.1) == 1, but reversing this would
   * result in 1 / 0.001 == 1000 (rather than 100).
   * In the swing case we can get the scale arbitrarily near 0 causing
   * arbitrary large problems.
   * These also get avoided by the preference.
   */

  if (hscale < 1.0)
    {
      int min, nat;
      g_assert (vscale == 1.0);
      sit_widget_measure (revealer->child, SIT_ORIENTATION_HORIZONTAL, height, &min, &nat, NULL, NULL);
      if (ceil (nat * hscale) == width)
        child_width = nat;
      else if (ceil (min * hscale) == width)
        child_width = min;
      else
        {
          double d = floor (width / hscale);
          child_width = MIN (d, G_MAXINT);
        }
      child_height = height;
    }
  else if (vscale < 1.0)
    {
      int min, nat;
      child_width = width;
      sit_widget_measure (revealer->child, SIT_ORIENTATION_VERTICAL, width, &min, &nat, NULL, NULL);
      if (ceil (nat * vscale) == height)
        child_height = nat;
      else if (ceil (min * vscale) == height)
        child_height = min;
      else
        {
          double d = floor (height / vscale);
          child_height = MIN (d, G_MAXINT);
        }
    }
  else
    {
      child_width = width;
      child_height = height;
    }

  transform = NULL;
  switch (effective_transition (revealer))
    {
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_RIGHT:
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (width - child_width, 0));
      break;

    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_DOWN:
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (0, height - child_height));
      break;

    case SIT_REVEALER_TRANSITION_TYPE_SWING_LEFT:
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (width, height / 2));
      transform = sit_transform_perspective (transform, 2 * MAX (width, height));
      transform = sit_transform_rotate_3d (transform, -90 * (1.0 - revealer->current_pos), graphene_vec3_y_axis ());
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (- child_width, - child_height / 2));
      break;

    case SIT_REVEALER_TRANSITION_TYPE_SWING_RIGHT:
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (0, height / 2));
      transform = sit_transform_perspective (transform, 2 * MAX (width, height));
      transform = sit_transform_rotate_3d (transform, 90 * (1.0 - revealer->current_pos), graphene_vec3_y_axis ());
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (0, - child_height / 2));
      break;

    case SIT_REVEALER_TRANSITION_TYPE_SWING_DOWN:
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (width / 2, 0));
      transform = sit_transform_perspective (transform, 2 * MAX (width, height));
      transform = sit_transform_rotate_3d (transform, -90 * (1.0 - revealer->current_pos), graphene_vec3_x_axis ());
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (- child_width / 2, 0));
      break;

    case SIT_REVEALER_TRANSITION_TYPE_SWING_UP:
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (width / 2, height));
      transform = sit_transform_perspective (transform, 2 * MAX (width, height));
      transform = sit_transform_rotate_3d (transform, 90 * (1.0 - revealer->current_pos), graphene_vec3_x_axis ());
      transform = sit_transform_translate (transform, &GRAPHENE_POINT_INIT (- child_width / 2, - child_height));
      break;

    case SIT_REVEALER_TRANSITION_TYPE_NONE:
    case SIT_REVEALER_TRANSITION_TYPE_CROSSFADE:
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_LEFT:
    case SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_LEFT:
    case SIT_REVEALER_TRANSITION_TYPE_FADE_SLIDE_UP:
    default:
      break;
    }

  sit_widget_allocate (revealer->child, child_width, child_height, -1, transform);
}

static void
sit_revealer_measure (SitWidget      *widget,
                      SitOrientation  orientation,
                      int             for_size,
                      int            *minimum,
                      int            *natural,
                      int            *minimum_baseline,
                      int            *natural_baseline)
{
  SitRevealer *revealer = SIT_REVEALER (widget);
  double scale, opposite_scale;

  if (revealer->child == NULL || !_sit_widget_get_visible (revealer->child))
    {
      *minimum = *natural = 0;
      return;
    }

  scale = get_child_size_scale (revealer, orientation);
  opposite_scale = get_child_size_scale (revealer, OPPOSITE_ORIENTATION (orientation));
  if (scale == 0)
    {
      *minimum = *natural = 0;
      return;
    }
  else if (opposite_scale == 0)
    {
      for_size = -1;
    }
  else if (for_size >= 0)
    {
      double d = floor (for_size / opposite_scale);
      for_size = MIN (G_MAXINT, d);
    }

  sit_widget_measure (revealer->child,
                      orientation,
                      for_size,
                      minimum, natural,
                      NULL, NULL);

  *minimum = ceil (*minimum * scale);
  *natural = ceil (*natural * scale);
}

static void
sit_revealer_snapshot (SitWidget   *widget,
                       SitSnapshot *snapshot)
{
  SitRevealer *revealer = SIT_REVEALER (widget);
  gboolean animation_running = (revealer->target_pos != revealer->current_pos);
  SitWidget *child;
  gboolean is_fade;

  if (animation_running)
    is_fade = get_is_fading_type (revealer->transition_type);
  else
    is_fade = FALSE;

  if (is_fade)
    sit_snapshot_push_opacity (snapshot, revealer->current_pos);

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    sit_widget_snapshot_child (widget, child, snapshot);

  if (is_fade)
    sit_snapshot_pop (snapshot);
}

static void
sit_revealer_buildable_add_child (SitBuildable *buildable,
                                  SitBuilder   *builder,
                                  GObject      *child,
                                  const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_revealer_set_child (SIT_REVEALER (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_revealer_class_init (SitRevealerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS(klass);

  object_class->dispose = sit_revealer_dispose;
  object_class->finalize = sit_revealer_finalize;
  object_class->get_property = sit_revealer_get_property;
  object_class->set_property = sit_revealer_set_property;

  widget_class->unmap = sit_revealer_unmap;
  widget_class->size_allocate = sit_revealer_size_allocate;
  widget_class->measure = sit_revealer_measure;
  widget_class->compute_expand = sit_revealer_compute_expand;
  widget_class->get_request_mode = sit_revealer_get_request_mode;
  widget_class->snapshot = sit_revealer_snapshot;

  /**
   * SitRevealer:transition-type:
   *
   * The type of animation used to transition.
   */
  props[PROP_TRANSITION_TYPE] =
    g_param_spec_enum ("transition-type", NULL, NULL,
                       SIT_TYPE_REVEALER_TRANSITION_TYPE,
                       SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN,
                       SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitRevealer:transition-duration:
   *
   * The animation duration, in milliseconds.
   */
  props[PROP_TRANSITION_DURATION] =
    g_param_spec_uint ("transition-duration", NULL, NULL,
                       0, G_MAXUINT, 250,
                       SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitRevealer:reveal-child:
   *
   * Whether the revealer should reveal the child.
   */
  props[PROP_REVEAL_CHILD] =
    g_param_spec_boolean ("reveal-child", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE | G_PARAM_CONSTRUCT | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitRevealer:child-revealed:
   *
   * Whether the child is revealed and the animation target reached.
   */
  props[PROP_CHILD_REVEALED] =
    g_param_spec_boolean ("child-revealed", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READABLE);

  /**
   * SitRevealer:child:
   *
   * The child widget.
   */
  props[PROP_CHILD] =
    g_param_spec_object ("child", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);


  g_object_class_install_properties (object_class, LAST_PROP, props);

  sit_widget_class_set_css_name (widget_class, I_("revealer"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

static void
sit_revealer_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_revealer_buildable_add_child;
}

static void
sit_revealer_init (SitRevealer *revealer)
{
  revealer->transition_type = SIT_REVEALER_TRANSITION_TYPE_SLIDE_DOWN;
  revealer->transition_duration = 250;
  revealer->current_pos = 0.0;
  revealer->target_pos = 0.0;
}

/**
 * sit_revealer_new:
 *
 * Creates a new `SitRevealer`.
 *
 * Returns: a newly created `SitRevealer`
 */
SitWidget *
sit_revealer_new (void)
{
  return g_object_new (SIT_TYPE_REVEALER, NULL);
}

/**
 * sit_revealer_set_reveal_child:
 * @revealer: a `SitRevealer`
 * @reveal_child: %TRUE to reveal the child
 *
 * Tells the `SitRevealer` to reveal or conceal its child.
 *
 * The transition will be animated with the current
 * transition type of @revealer.
 */
void
sit_revealer_set_reveal_child (SitRevealer *revealer,
                               gboolean     reveal_child)
{
  g_return_if_fail (SIT_IS_REVEALER (revealer));

  if (reveal_child)
    sit_revealer_start_animation (revealer, 1.0);
  else
    sit_revealer_start_animation (revealer, 0.0);
}

/**
 * sit_revealer_get_reveal_child:
 * @revealer: a `SitRevealer`
 *
 * Returns whether the child is currently revealed.
 *
 * This function returns %TRUE as soon as the transition
 * is to the revealed state is started. To learn whether
 * the child is fully revealed (ie the transition is completed),
 * use [method@Sit.Revealer.get_child_revealed].
 *
 * Returns: %TRUE if the child is revealed.
 */
gboolean
sit_revealer_get_reveal_child (SitRevealer *revealer)
{
  g_return_val_if_fail (SIT_IS_REVEALER (revealer), FALSE);

  return revealer->target_pos != 0.0;
}

/**
 * sit_revealer_get_child_revealed:
 * @revealer: a `SitRevealer`
 *
 * Returns whether the child is fully revealed.
 *
 * In other words, this returns whether the transition
 * to the revealed state is completed.
 *
 * Returns: %TRUE if the child is fully revealed
 */
gboolean
sit_revealer_get_child_revealed (SitRevealer *revealer)
{
  gboolean animation_finished = (revealer->target_pos == revealer->current_pos);
  gboolean reveal_child = sit_revealer_get_reveal_child (revealer);

  if (animation_finished)
    return reveal_child;
  else
    return !reveal_child;
}

/**
 * sit_revealer_get_transition_duration:
 * @revealer: a `SitRevealer`
 *
 * Returns the amount of time (in milliseconds) that
 * transitions will take.
 *
 * Returns: the transition duration
 */
guint
sit_revealer_get_transition_duration (SitRevealer *revealer)
{
  g_return_val_if_fail (SIT_IS_REVEALER (revealer), 0);

  return revealer->transition_duration;
}

/**
 * sit_revealer_set_transition_duration:
 * @revealer: a `SitRevealer`
 * @duration: the new duration, in milliseconds
 *
 * Sets the duration that transitions will take.
 */
void
sit_revealer_set_transition_duration (SitRevealer *revealer,
                                      guint        value)
{
  g_return_if_fail (SIT_IS_REVEALER (revealer));

  if (revealer->transition_duration == value)
    return;

  revealer->transition_duration = value;
  g_object_notify_by_pspec (G_OBJECT (revealer), props[PROP_TRANSITION_DURATION]);
}

/**
 * sit_revealer_get_transition_type:
 * @revealer: a `SitRevealer`
 *
 * Gets the type of animation that will be used
 * for transitions in @revealer.
 *
 * Returns: the current transition type of @revealer
 */
SitRevealerTransitionType
sit_revealer_get_transition_type (SitRevealer *revealer)
{
  g_return_val_if_fail (SIT_IS_REVEALER (revealer), SIT_REVEALER_TRANSITION_TYPE_NONE);

  return revealer->transition_type;
}

/**
 * sit_revealer_set_transition_type:
 * @revealer: a `SitRevealer`
 * @transition: the new transition type
 *
 * Sets the type of animation that will be used for
 * transitions in @revealer.
 *
 * Available types include various kinds of fades and slides.
 */
void
sit_revealer_set_transition_type (SitRevealer               *revealer,
                                  SitRevealerTransitionType  transition)
{
  g_return_if_fail (SIT_IS_REVEALER (revealer));

  if (revealer->transition_type == transition)
    return;

  revealer->transition_type = transition;
  sit_widget_queue_resize (SIT_WIDGET (revealer));
  g_object_notify_by_pspec (G_OBJECT (revealer), props[PROP_TRANSITION_TYPE]);
}

/**
 * sit_revealer_set_child:
 * @revealer: a `SitRevealer`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @revealer.
 */
void
sit_revealer_set_child (SitRevealer *revealer,
                        SitWidget   *child)
{
  g_return_if_fail (SIT_IS_REVEALER (revealer));
  g_return_if_fail (child == NULL || revealer->child == child || sit_widget_get_parent (child) == NULL);

  if (revealer->child == child)
    return;

  g_clear_pointer (&revealer->child, sit_widget_unparent);

  if (child)
    {
      sit_widget_set_parent (child, SIT_WIDGET (revealer));
      sit_widget_set_child_visible (child, revealer->current_pos != 0.0);
      revealer->child = child;
   }

  g_object_notify_by_pspec (G_OBJECT (revealer), props[PROP_CHILD]);
}

/**
 * sit_revealer_get_child:
 * @revealer: a `SitRevealer`
 *
 * Gets the child widget of @revealer.
 *
 * Returns: (nullable) (transfer none): the child widget of @revealer
 */
SitWidget *
sit_revealer_get_child (SitRevealer *revealer)
{
  g_return_val_if_fail (SIT_IS_REVEALER (revealer), NULL);

  return revealer->child;
}
