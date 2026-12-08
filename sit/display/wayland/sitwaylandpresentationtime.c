#include "config.h"

#include <sit/display/sitframeclockprivate.h>

#include "sitwaylandpresentationtime-private.h"

typedef struct _SitWaylandPresentationFrame
{
  SitWaylandPresentationTime *self;
  struct wp_presentation_feedback *feedback;
  SitFrameClock *frame_clock;
  gint64 frame_number;
} SitWaylandPresentationFrame;

static void
sit_wayland_presentation_frame_free (SitWaylandPresentationFrame *frame)
{
  g_clear_pointer (&frame->feedback, wp_presentation_feedback_destroy);
  g_clear_object (&frame->frame_clock);
  frame->self = NULL;
  g_free (frame);
}

struct _SitWaylandPresentationTime
{
  SitWaylandDisplay *display;
  GPtrArray *frames;
};

SitWaylandPresentationTime *
sit_wayland_presentation_time_new (SitWaylandDisplay *display)
{
  SitWaylandPresentationTime *self;

  g_return_val_if_fail (SIT_IS_WAYLAND_DISPLAY (display), NULL);

  self = g_new0 (SitWaylandPresentationTime, 1);
  self->display = g_object_ref (display);
  self->frames = g_ptr_array_new_with_free_func ((GDestroyNotify)sit_wayland_presentation_frame_free);

  return self;
}

void
sit_wayland_presentation_time_free (SitWaylandPresentationTime *self)
{
  g_clear_pointer (&self->frames, g_ptr_array_unref);
  g_clear_object (&self->display);
  g_free (self);
}

static gint64
time_from_wayland (uint32_t tv_sec_hi,
                   uint32_t tv_sec_lo,
                   uint32_t tv_nsec)
{
  uint64_t t = tv_sec_hi;
  t <<= 32;
  t |= tv_sec_lo;
  t *= G_USEC_PER_SEC;
  t += tv_nsec / 1000L;
  return (gint64)t;
}

static void
sit_wayland_presentation_feedback_sync_output (void                            *data,
                                               struct wp_presentation_feedback *feedback,
                                               struct wl_output                *output)
{
}

static void
sit_wayland_presentation_feedback_presented (void                            *data,
                                             struct wp_presentation_feedback *feedback,
                                             uint32_t                         tv_sec_hi,
                                             uint32_t                         tv_sec_lo,
                                             uint32_t                         tv_nsec,
                                             uint32_t                         refresh,
                                             uint32_t                         seq_hi,
                                             uint32_t                         seq_lo,
                                             uint32_t                         flags)
{
  SitWaylandPresentationFrame *frame = data;
  SitWaylandPresentationTime *self;
  SitFrameTimings *timings;
  uint32_t pos;

  g_assert (frame != NULL);
  g_assert (frame->self != NULL);

  self = frame->self;

  if ((timings = sit_frame_clock_get_timings (frame->frame_clock, frame->frame_number)))
    {
      timings->presentation_time = time_from_wayland (tv_sec_hi, tv_sec_lo, tv_nsec);
      timings->complete = TRUE;
    }

  if (g_ptr_array_find (self->frames, frame, &pos))
    g_ptr_array_remove_index_fast (self->frames, pos);
}

static void
sit_wayland_presentation_feedback_discarded (void                            *data,
                                             struct wp_presentation_feedback *feedback)
{
  SitWaylandPresentationFrame *frame = data;
  uint32_t pos;

  g_assert (frame != NULL);
  g_assert (frame->self != NULL);

  if (g_ptr_array_find (frame->self->frames, frame, &pos))
    g_ptr_array_remove_index_fast (frame->self->frames, pos);
}

static const struct wp_presentation_feedback_listener sit_wayland_presentation_feedback_listener = {
  sit_wayland_presentation_feedback_sync_output,
  sit_wayland_presentation_feedback_presented,
  sit_wayland_presentation_feedback_discarded,
};

void
sit_wayland_presentation_time_track (SitWaylandPresentationTime *self,
                                     SitFrameClock              *frame_clock,
                                     struct wl_surface          *surface,
                                     gint64                      frame_number)
{
  struct wp_presentation_feedback *feedback;
  SitWaylandPresentationFrame *frame;

  g_return_if_fail (self != NULL);
  g_return_if_fail (surface != NULL);

  if (self->display->presentation == NULL)
    return;

  if (!(feedback = wp_presentation_feedback (self->display->presentation, surface)))
    return;

  frame = g_new0 (SitWaylandPresentationFrame, 1);
  frame->self = self;
  frame->frame_clock = g_object_ref (frame_clock);
  frame->frame_number = frame_number;
  frame->feedback = g_steal_pointer (&feedback);

  g_ptr_array_add (self->frames, frame);

  wp_presentation_feedback_add_listener (frame->feedback,
                                         &sit_wayland_presentation_feedback_listener,
                                         frame);
}
