/* GTK - The GIMP Toolkit
 * Copyright (C) 2017 Benjamin Otte <otte@gnome.org>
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

#include "config.h"

#include "gtkfishbowl.h"

typedef struct _SitFishbowlPrivate       SitFishbowlPrivate;
typedef struct _SitFishbowlChild         SitFishbowlChild;

struct _SitFishbowlPrivate
{
  SitFishCreationFunc creation_func;
  GHashTable *children;
  guint count;

  gint64 last_frame_time;
  gint64 update_delay;
  guint tick_id;

  double framerate;
  int last_benchmark_change;

  guint benchmark : 1;
};

struct _SitFishbowlChild
{
  SitWidget *widget;
  double x;
  double y;
  double dx;
  double dy;
};

enum {
   PROP_0,
   PROP_ANIMATING,
   PROP_BENCHMARK,
   PROP_COUNT,
   PROP_FRAMERATE,
   PROP_UPDATE_DELAY,
   NUM_PROPERTIES
};

static GParamSpec *props[NUM_PROPERTIES] = { NULL, };

G_DEFINE_TYPE_WITH_PRIVATE (SitFishbowl, sit_fishbowl, SIT_TYPE_WIDGET)

static void
sit_fishbowl_init (SitFishbowl *fishbowl)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  priv->update_delay = G_USEC_PER_SEC;
  priv->children = g_hash_table_new_full (NULL, NULL,
                                          NULL, (GDestroyNotify) g_free);
}

/**
 * sit_fishbowl_new:
 *
 * Creates a new `SitFishbowl`.
 *
 * Returns: a new `SitFishbowl`.
 */
SitWidget*
sit_fishbowl_new (void)
{
  return g_object_new (SIT_TYPE_FISHBOWL, NULL);
}

static void
sit_fishbowl_measure (SitWidget      *widget,
                      SitOrientation  orientation,
                      int             for_size,
                      int            *minimum,
                      int            *natural,
                      int            *minimum_baseline,
                      int            *natural_baseline)
{
  SitFishbowl *fishbowl = SIT_FISHBOWL (widget);
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);
  GHashTableIter iter;
  gpointer key, value;
  SitFishbowlChild *child;
  int child_min, child_nat;

  *minimum = 0;
  *natural = 0;

  g_hash_table_iter_init (&iter, priv->children);
  while (g_hash_table_iter_next (&iter, &key, &value))
    {
      child = value;

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          sit_widget_measure (child->widget, orientation, -1, &child_min, &child_nat, NULL, NULL);
        }
      else
        {
          int min_width;

          sit_widget_measure (child->widget, SIT_ORIENTATION_HORIZONTAL, -1, &min_width, NULL, NULL, NULL);
          sit_widget_measure (child->widget, orientation, min_width, &child_min, &child_nat, NULL, NULL);
        }

      *minimum = MAX (*minimum, child_min);
      *natural = MAX (*natural, child_nat);
    }
}

static void
sit_fishbowl_size_allocate (SitWidget *widget,
                            int        width,
                            int        height,
                            int        baseline)
{
  SitFishbowl *fishbowl = SIT_FISHBOWL (widget);
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);
  SitFishbowlChild *child;
  SitAllocation child_allocation;
  SitRequisition child_requisition;
  GHashTableIter iter;
  gpointer key, value;

  g_hash_table_iter_init (&iter, priv->children);
  while (g_hash_table_iter_next (&iter, &key, &value))
    {
      child = value;

      sit_widget_get_preferred_size (child->widget, &child_requisition, NULL);
      child_allocation.x = round (child->x * (width - child_requisition.width));
      child_allocation.y = round (child->y * (height - child_requisition.height));
      child_allocation.width = child_requisition.width;
      child_allocation.height = child_requisition.height;

      sit_widget_size_allocate (child->widget, &child_allocation, -1);
    }
}

static double
new_speed (void)
{
  /* 5s to 50s to cross screen seems fair */
  return g_random_double_range (0.02, 0.2);
}

static void
sit_fishbowl_add (SitFishbowl *fishbowl,
                  SitWidget   *widget)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);
  SitFishbowlChild *child_info;

  g_return_if_fail (SIT_IS_FISHBOWL (fishbowl));
  g_return_if_fail (SIT_IS_WIDGET (widget));

  child_info = g_new0 (SitFishbowlChild, 1);
  child_info->widget = widget;
  child_info->x = 0;
  child_info->y = 0;
  child_info->dx = new_speed ();
  child_info->dy = new_speed ();

  sit_widget_set_parent (widget, SIT_WIDGET (fishbowl));
  sit_accessible_update_state (SIT_ACCESSIBLE (widget),
                               SIT_ACCESSIBLE_STATE_HIDDEN, TRUE,
                               -1);

  g_hash_table_insert (priv->children, widget, child_info);
  priv->count++;
  g_object_notify_by_pspec (G_OBJECT (fishbowl), props[PROP_COUNT]);
}

static void
sit_fishbowl_remove (SitFishbowl *fishbowl,
                     SitWidget   *widget)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  if (g_hash_table_remove (priv->children, widget))
    {
      sit_widget_unparent (widget);

      priv->count--;
      g_object_notify_by_pspec (G_OBJECT (fishbowl), props[PROP_COUNT]);
    }
}

static void
sit_fishbowl_finalize (GObject *object)
{
  SitFishbowl *fishbowl = SIT_FISHBOWL (object);
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  g_hash_table_destroy (priv->children);
  priv->children = NULL;
}

static void
sit_fishbowl_dispose (GObject *object)
{
  SitFishbowl *fishbowl = SIT_FISHBOWL (object);

  sit_fishbowl_set_animating (fishbowl, FALSE);
  sit_fishbowl_set_count (fishbowl, 0);

  G_OBJECT_CLASS (sit_fishbowl_parent_class)->dispose (object);
}

static void
sit_fishbowl_set_property (GObject         *object,
                           guint            prop_id,
                           const GValue    *value,
                           GParamSpec      *pspec)
{
  SitFishbowl *fishbowl = SIT_FISHBOWL (object);

  switch (prop_id)
    {
    case PROP_ANIMATING:
      sit_fishbowl_set_animating (fishbowl, g_value_get_boolean (value));
      break;

    case PROP_BENCHMARK:
      sit_fishbowl_set_benchmark (fishbowl, g_value_get_boolean (value));
      break;

    case PROP_COUNT:
      sit_fishbowl_set_count (fishbowl, g_value_get_uint (value));
      break;

    case PROP_UPDATE_DELAY:
      sit_fishbowl_set_update_delay (fishbowl, g_value_get_int64 (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_fishbowl_get_property (GObject         *object,
                           guint            prop_id,
                           GValue          *value,
                           GParamSpec      *pspec)
{
  SitFishbowl *fishbowl = SIT_FISHBOWL (object);

  switch (prop_id)
    {
    case PROP_ANIMATING:
      g_value_set_boolean (value, sit_fishbowl_get_animating (fishbowl));
      break;

    case PROP_BENCHMARK:
      g_value_set_boolean (value, sit_fishbowl_get_benchmark (fishbowl));
      break;

    case PROP_COUNT:
      g_value_set_uint (value, sit_fishbowl_get_count (fishbowl));
      break;

    case PROP_FRAMERATE:
      g_value_set_double (value, sit_fishbowl_get_framerate (fishbowl));
      break;

    case PROP_UPDATE_DELAY:
      g_value_set_int64 (value, sit_fishbowl_get_update_delay (fishbowl));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_fishbowl_class_init (SitFishbowlClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_fishbowl_finalize;
  object_class->dispose = sit_fishbowl_dispose;
  object_class->set_property = sit_fishbowl_set_property;
  object_class->get_property = sit_fishbowl_get_property;

  widget_class->measure = sit_fishbowl_measure;
  widget_class->size_allocate = sit_fishbowl_size_allocate;

  props[PROP_ANIMATING] =
      g_param_spec_boolean ("animating",
                            "animating",
                            "Whether children are moving around",
                            FALSE,
                            G_PARAM_READWRITE);

  props[PROP_BENCHMARK] =
      g_param_spec_boolean ("benchmark",
                            "Benchmark",
                            "Adapt the count property to hit the maximum framerate",
                            FALSE,
                            G_PARAM_READWRITE);

  props[PROP_COUNT] =
      g_param_spec_uint ("count",
                         "Count",
                         "Number of widgets",
                         0, G_MAXUINT,
                         0,
                         G_PARAM_READWRITE);

  props[PROP_FRAMERATE] =
      g_param_spec_double ("framerate",
                           "Framerate",
                           "Framerate of this widget in frames per second",
                           0, G_MAXDOUBLE,
                           0,
                           G_PARAM_READABLE);

  props[PROP_UPDATE_DELAY] =
      g_param_spec_int64 ("update-delay",
                          "Update delay",
                          "Number of usecs between updates",
                          0, G_MAXINT64,
                          G_USEC_PER_SEC,
                          G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, props);

  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_PRESENTATION);
}

guint
sit_fishbowl_get_count (SitFishbowl *fishbowl)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  return priv->count;
}

void
sit_fishbowl_set_count (SitFishbowl *fishbowl,
                        guint        count)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  if (priv->count == count)
    return;

  g_object_freeze_notify (G_OBJECT (fishbowl));

  while (priv->count > count)
    {
      sit_fishbowl_remove (fishbowl, sit_widget_get_first_child (SIT_WIDGET (fishbowl)));
    }

  while (priv->count < count)
    {
      SitWidget *new_widget;

      new_widget = priv->creation_func ();

      sit_fishbowl_add (fishbowl, new_widget);
    }

  g_object_thaw_notify (G_OBJECT (fishbowl));
}

gboolean
sit_fishbowl_get_benchmark (SitFishbowl *fishbowl)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  return priv->benchmark;
}

void
sit_fishbowl_set_benchmark (SitFishbowl *fishbowl,
                            gboolean     benchmark)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  if (priv->benchmark == benchmark)
    return;

  priv->benchmark = benchmark;
  if (!benchmark)
    priv->last_benchmark_change = 0;

  g_object_notify_by_pspec (G_OBJECT (fishbowl), props[PROP_BENCHMARK]);
}

gboolean
sit_fishbowl_get_animating (SitFishbowl *fishbowl)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  return priv->tick_id != 0;
}

static gint64
guess_refresh_interval (GdkFrameClock *frame_clock)
{
  gint64 interval;
  gint64 i;

  interval = G_MAXINT64;

  for (i = gdk_frame_clock_get_history_start (frame_clock);
       i < gdk_frame_clock_get_frame_counter (frame_clock);
       i++)
    {
      GdkFrameTimings *t, *before;
      gint64 ts, before_ts;

      t = gdk_frame_clock_get_timings (frame_clock, i);
      before = gdk_frame_clock_get_timings (frame_clock, i - 1);
      if (t == NULL || before == NULL)
        continue;

      ts = gdk_frame_timings_get_frame_time (t);
      before_ts = gdk_frame_timings_get_frame_time (before);
      if (ts == 0 || before_ts == 0)
        continue;

      interval = MIN (interval, ts - before_ts);
    }

  if (interval == G_MAXINT64)
    return 0;

  return interval;
}

static void
sit_fishbowl_do_update (SitFishbowl *fishbowl)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);
  GdkFrameClock *frame_clock;
  GdkFrameTimings *end;
  gint64 end_counter;
  double fps, expected_fps;
  gint64 interval;

  frame_clock = sit_widget_get_frame_clock (SIT_WIDGET (fishbowl));
  if (frame_clock == NULL)
    return;

  fps = gdk_frame_clock_get_fps (frame_clock);
  if (fps <= 0.0)
    return;

  priv->framerate = fps;
  g_object_notify_by_pspec (G_OBJECT (fishbowl), props[PROP_FRAMERATE]);

  if (!priv->benchmark)
    return;

  end_counter = gdk_frame_clock_get_frame_counter (frame_clock);
  for (end = gdk_frame_clock_get_timings (frame_clock, end_counter);
       end != NULL && !gdk_frame_timings_get_complete (end);
       end = gdk_frame_clock_get_timings (frame_clock, end_counter))
    end_counter--;
  if (end == NULL)
    return;

  interval = gdk_frame_timings_get_refresh_interval (end);
  if (interval == 0)
    {
      interval = guess_refresh_interval (frame_clock);
      if (interval == 0)
        return;
    }
  expected_fps = (double) G_USEC_PER_SEC / interval;

  if (fps > (expected_fps - 1))
    {
      if (priv->last_benchmark_change > 0)
        priv->last_benchmark_change *= 2;
      else
        priv->last_benchmark_change = 1;
    }
  else if (0.95 * fps < expected_fps)
    {
      if (priv->last_benchmark_change < 0)
        priv->last_benchmark_change--;
      else
        priv->last_benchmark_change = -1;
    }
  else
    {
      priv->last_benchmark_change = 0;
    }

  sit_fishbowl_set_count (fishbowl, MAX (1, (int) priv->count + priv->last_benchmark_change));
}

static gboolean
sit_fishbowl_tick (SitWidget     *widget,
                   GdkFrameClock *frame_clock,
                   gpointer       unused)
{
  SitFishbowl *fishbowl = SIT_FISHBOWL (widget);
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);
  SitFishbowlChild *child;
  gint64 frame_time, elapsed;
  GHashTableIter iter;
  gpointer key, value;
  gboolean do_update;

  frame_time = gdk_frame_clock_get_frame_time (sit_widget_get_frame_clock (widget));
  elapsed = frame_time - priv->last_frame_time;
  do_update = frame_time / priv->update_delay != priv->last_frame_time / priv->update_delay;
  priv->last_frame_time = frame_time;

  /* last frame was 0, so we're just starting to animate */
  if (elapsed == frame_time)
    return G_SOURCE_CONTINUE;

  g_hash_table_iter_init (&iter, priv->children);
  while (g_hash_table_iter_next (&iter, &key, &value))
    {
      child = value;

      child->x += child->dx * ((double) elapsed / G_USEC_PER_SEC);
      child->y += child->dy * ((double) elapsed / G_USEC_PER_SEC);

      if (child->x <= 0)
        {
          child->x = 0;
          child->dx = new_speed ();
        }
      else if (child->x >= 1)
        {
          child->x = 1;
          child->dx =  - new_speed ();
        }

      if (child->y <= 0)
        {
          child->y = 0;
          child->dy = new_speed ();
        }
      else if (child->y >= 1)
        {
          child->y = 1;
          child->dy =  - new_speed ();
        }
    }

  sit_widget_queue_allocate (widget);

  if (do_update)
    sit_fishbowl_do_update (fishbowl);

  return G_SOURCE_CONTINUE;
}

void
sit_fishbowl_set_animating (SitFishbowl *fishbowl,
                            gboolean     animating)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  if (sit_fishbowl_get_animating (fishbowl) == animating)
    return;

  if (animating)
    {
      priv->tick_id = sit_widget_add_tick_callback (SIT_WIDGET (fishbowl),
                                                    sit_fishbowl_tick,
                                                    NULL,
                                                    NULL);
    }
  else
    {
      priv->last_frame_time = 0;
      sit_widget_remove_tick_callback (SIT_WIDGET (fishbowl), priv->tick_id);
      priv->tick_id = 0;
      priv->framerate = 0;
      g_object_notify_by_pspec (G_OBJECT (fishbowl), props[PROP_FRAMERATE]);
    }

  g_object_notify_by_pspec (G_OBJECT (fishbowl), props[PROP_ANIMATING]);
}

double
sit_fishbowl_get_framerate (SitFishbowl *fishbowl)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  return priv->framerate;
}

gint64
sit_fishbowl_get_update_delay (SitFishbowl *fishbowl)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  return priv->update_delay;
}

void
sit_fishbowl_set_update_delay (SitFishbowl *fishbowl,
                               gint64       update_delay)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  if (priv->update_delay == update_delay)
    return;

  priv->update_delay = update_delay;

  g_object_notify_by_pspec (G_OBJECT (fishbowl), props[PROP_UPDATE_DELAY]);
}

void
sit_fishbowl_set_creation_func (SitFishbowl         *fishbowl,
                                SitFishCreationFunc  creation_func)
{
  SitFishbowlPrivate *priv = sit_fishbowl_get_instance_private (fishbowl);

  g_object_freeze_notify (G_OBJECT (fishbowl));

  sit_fishbowl_set_count (fishbowl, 0);
  priv->last_benchmark_change = 0;

  priv->creation_func = creation_func;

  sit_fishbowl_set_count (fishbowl, 1);

  g_object_thaw_notify (G_OBJECT (fishbowl));
}
