/* SIT - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sitdisplaydisplayprivate.h"
#include "sitdragprivate.h"
#include "sitdisplaydropprivate.h"
#include "siteventsprivate.h"
#include <glib/gi18n-lib.h>
#include "sitkeysprivate.h"
#include "sitkeysyms.h"
#include "sitdisplayprivate.h"

#include <gobject/gvaluecollector.h>

#include <string.h>
#include <math.h>

/**
 * SitEvent: (ref-func sit_event_ref) (unref-func sit_event_unref)
 *
 * Represents windowing system events.
 *
 * In SIT applications the events are handled automatically by toplevel
 * widgets and passed on to the event controllers of appropriate widgets,
 * so using `SitEvent` and its related API is rarely needed.
 *
 * `SitEvent` structs are immutable.
 */

/**
 * SitEventSequence:
 *
 * An opaque type representing a sequence of related events.
 */

static void
value_event_init (GValue *value)
{
  value->data[0].v_pointer = NULL;
}

static void
value_event_free_value (GValue *value)
{
  if (value->data[0].v_pointer != NULL)
    sit_event_unref (value->data[0].v_pointer);
}

static void
value_event_copy_value (const GValue *src,
                        GValue       *dst)
{
  if (src->data[0].v_pointer != NULL)
    dst->data[0].v_pointer = sit_event_ref (src->data[0].v_pointer);
  else
    dst->data[0].v_pointer = NULL;
}

static gpointer
value_event_peek_pointer (const GValue *value)
{
  return value->data[0].v_pointer;
}

static char *
value_event_collect_value (GValue      *value,
                           guint        n_collect_values,
                           GTypeCValue *collect_values,
                           guint        collect_flags)
{
  SitEvent *event = collect_values[0].v_pointer;

  if (event == NULL)
    {
      value->data[0].v_pointer = NULL;
      return NULL;
    }

  if (event->parent_instance.g_class == NULL)
    return g_strconcat ("invalid unclassed SitEvent pointer for "
                        "value type '",
                        G_VALUE_TYPE_NAME (value),
                        "'",
                        NULL);

  value->data[0].v_pointer = sit_event_ref (event);

  return NULL;
}

static char *
value_event_lcopy_value (const GValue *value,
                         guint         n_collect_values,
                         GTypeCValue  *collect_values,
                         guint         collect_flags)
{
  SitEvent **event_p = collect_values[0].v_pointer;

  if (event_p == NULL)
    return g_strconcat ("value location for '",
                        G_VALUE_TYPE_NAME (value),
                        "' passed as NULL",
                        NULL);

  if (value->data[0].v_pointer == NULL)
    *event_p = NULL;
  else if (collect_flags & G_VALUE_NOCOPY_CONTENTS)
    *event_p = value->data[0].v_pointer;
  else
    *event_p = sit_event_ref (value->data[0].v_pointer);

  return NULL;
}

static void
sit_event_finalize (SitEvent *self)
{
  g_clear_object (&self->surface);
  g_clear_object (&self->device);

  g_type_free_instance ((GTypeInstance *) self);
}

static SitModifierType
sit_event_real_get_state (SitEvent *self)
{
  return 0;
}

static gboolean
sit_event_real_get_position (SitEvent *self,
                             double   *x,
                             double   *y)
{
  *x = NAN;
  *y = NAN;

  return FALSE;
}

static SitEventSequence *
sit_event_real_get_sequence (SitEvent *self)
{
  return NULL;
}

static SitDeviceTool *
sit_event_real_get_tool (SitEvent *self)
{
  return NULL;
}

static gboolean
sit_event_real_get_axes (SitEvent  *self,
                         double   **axes,
                         guint     *n_axes)
{
  return FALSE;
}

static void
sit_event_class_init (SitEventClass *klass)
{
  klass->finalize = sit_event_finalize;
  klass->get_state = sit_event_real_get_state;
  klass->get_position = sit_event_real_get_position;
  klass->get_sequence = sit_event_real_get_sequence;
  klass->get_tool = sit_event_real_get_tool;
  klass->get_axes = sit_event_real_get_axes;
}

static void
sit_event_init (SitEvent *self)
{
  g_ref_count_init (&self->ref_count);
}

GType
sit_event_get_type (void)
{
  static gsize event_type__volatile;

  if (g_once_init_enter (&event_type__volatile))
    {
      static const GTypeFundamentalInfo finfo = {
        (G_TYPE_FLAG_CLASSED |
         G_TYPE_FLAG_INSTANTIATABLE |
         G_TYPE_FLAG_DERIVABLE |
         G_TYPE_FLAG_DEEP_DERIVABLE),
      };

      static const GTypeValueTable value_table = {
        value_event_init,
        value_event_free_value,
        value_event_copy_value,
        value_event_peek_pointer,
        "p",
        value_event_collect_value,
        "p",
        value_event_lcopy_value,
      };

      const GTypeInfo event_info = {
        /* Class */
        sizeof (SitEventClass),
        (GBaseInitFunc) NULL,
        (GBaseFinalizeFunc) NULL,
        (GClassInitFunc) sit_event_class_init,
        (GClassFinalizeFunc) NULL,
        NULL,

        /* Instance */
        sizeof (SitEvent),
        0,
        (GInstanceInitFunc) sit_event_init,

        /* GValue */
        &value_table,
      };

      GType event_type =
        g_type_register_fundamental (g_type_fundamental_next (),
                                     g_intern_static_string ("SitEvent"),
                                     &event_info, &finfo,
                                     G_TYPE_FLAG_ABSTRACT);

      g_once_init_leave (&event_type__volatile, event_type);
    }

  return event_type__volatile;
}

/*< private >
 * SitEventTypeInfo:
 * @instance_size: the size of the instance of a SitEvent subclass
 * @instance_init: (nullable): the function to initialize the instance data
 * @finalize: (nullable): the function to free the instance data
 * @get_state: (nullable): the function to retrieve the `SitModifierType`:w
 *   associated to the event
 * @get_position: (nullable): the function to retrieve the event coordinates
 * @get_sequence: (nullable): the function to retrieve the event sequence
 * @get_tool: (nullable): the function to retrieve the event's device tool
 * @get_axes: (nullable): the function to retrieve the event's axes
 *
 * A structure used when registering a new SitEvent type.
 */
typedef struct {
  gsize instance_size;

  void (* instance_init) (SitEvent *event);
  void (* finalize) (SitEvent *event);

  SitModifierType (* get_state) (SitEvent *event);

  gboolean (* get_position) (SitEvent *event,
                             double *x,
                             double *y);

  SitEventSequence *(* get_sequence) (SitEvent *event);

  SitDeviceTool *(* get_tool) (SitEvent *event);

  gboolean (* get_axes) (SitEvent  *event,
                         double   **axes,
                         guint     *n_axes);
} SitEventTypeInfo;

static void
sit_event_generic_class_init (gpointer g_class,
                              gpointer class_data)
{
  SitEventTypeInfo *info = class_data;
  SitEventClass *event_class = g_class;

  /* Optional */
  if (info->finalize != NULL)
    event_class->finalize = info->finalize;
  if (info->get_state != NULL)
    event_class->get_state = info->get_state;
  if (info->get_position != NULL)
    event_class->get_position = info->get_position;
  if (info->get_sequence != NULL)
    event_class->get_sequence = info->get_sequence;
  if (info->get_tool != NULL)
    event_class->get_tool = info->get_tool;
  if (info->get_axes != NULL)
    event_class->get_axes = info->get_axes;

  g_free (info);
}

static GType
sit_event_type_register_static (const char             *type_name,
                                const SitEventTypeInfo *type_info)
{
  GTypeInfo info;

  info.class_size = sizeof (SitEventClass);
  info.base_init = NULL;
  info.base_finalize = NULL;
  info.class_init = sit_event_generic_class_init;
  info.class_finalize = NULL;
  info.class_data = g_memdup2 (type_info, sizeof (SitEventTypeInfo));

  info.instance_size = type_info->instance_size;
  info.n_preallocs = 0;
  info.instance_init = (GInstanceInitFunc) type_info->instance_init;
  info.value_table = NULL;

  return g_type_register_static (SIT_TYPE_EVENT, type_name, &info, 0);
}

/* Map SitEventType to the appropriate GType */
static GType sit_event_types[SIT_EVENT_LAST];

/*< private >
 * SIT_EVENT_TYPE_SLOT:
 * @ETYPE: a `SitEvent`Type
 *
 * Associates a `SitEvent` type with the given `SitEvent`Type enumeration.
 *
 * This macro can only be used with %SIT_DEFINE_EVENT_TYPE.
 */
#define SIT_EVENT_TYPE_SLOT(ETYPE) { sit_event_types[ETYPE] = sit_define_event_type_id; }

/*< private >
 * SIT_DEFINE_EVENT_TYPE:
 * @TypeName: the type name, in camel case
 * @type_name: the type name, in snake case
 * @type_info: the address of the `SitEvent`TypeInfo for the event type
 * @_C_: custom code to call after registering the event type
 *
 * Registers a new `SitEvent` subclass with the given @TypeName and @type_info.
 *
 * Similarly to %G_DEFINE_TYPE_WITH_CODE, this macro will generate a `get_type()`
 * function that registers the event type.
 *
 * You can specify code to be run after the type registration; the `GType` of
 * the event is available in the `sit_define_event_type_id` variable.
 */
#define SIT_DEFINE_EVENT_TYPE(TypeName, type_name, type_info, _C_) \
GType \
type_name ## _get_type (void) \
{ \
  static gsize sit_define_event_type_id__volatile; \
  if (g_once_init_enter (&sit_define_event_type_id__volatile)) \
    { \
      GType sit_define_event_type_id = \
        sit_event_type_register_static (g_intern_static_string (#TypeName), type_info); \
      { _C_ } \
      g_once_init_leave (&sit_define_event_type_id__volatile, sit_define_event_type_id); \
    } \
  return sit_define_event_type_id__volatile; \
}

#define SIT_EVENT_SUPER(event) \
  ((SitEventClass *) g_type_class_peek (g_type_parent (G_TYPE_FROM_INSTANCE (event))))

/*< private >
 * sit_event_alloc:
 * @event_type: the `SitEvent`Type to allocate
 * @surface: (nullable): the `SitSurface` of the event
 * @device: (nullable): the `SitDevice` of the event
 * @time_: the event serial
 *
 * Allocates a `SitEvent` for the given @event_type, and sets its
 * common fields with the given parameters.
 *
 * Returns: (transfer full): the newly allocated `SitEvent` instance
 */
static gpointer
sit_event_alloc (SitEventType event_type,
                 SitSurface   *surface,
                 SitDevice    *device,
                 guint32       time_)
{
  g_assert (event_type >= SIT_DELETE && event_type < SIT_EVENT_LAST);
  g_assert (sit_event_types[event_type] != G_TYPE_INVALID);

  SitEvent *event = (SitEvent *) g_type_create_instance (sit_event_types[event_type]);

  if (SIT_DISPLAY_NOTE_ENABLED (EVENTS))
    {
      char *str = g_enum_to_string (SIT_TYPE_EVENT_TYPE, event_type);
      sit_debug_message ("Allocating a new %s for event type %s",
                         g_type_name (sit_event_types[event_type]), str);
      g_free (str);
    }

  event->event_type = event_type;
  event->surface = surface != NULL ? g_object_ref (surface) : NULL;
  event->device = device != NULL ? g_object_ref (device) : NULL;
  event->time = time_;

  if (device != NULL && time_ != SIT_CURRENT_TIME)
    sit_device_set_timestamp (device, time_);

  return event;
}

static void
sit_event_init_types_once (void)
{
  g_type_ensure (SIT_TYPE_BUTTON_EVENT);
  g_type_ensure (SIT_TYPE_CROSSING_EVENT);
  g_type_ensure (SIT_TYPE_DELETE_EVENT);
  g_type_ensure (SIT_TYPE_DND_EVENT);
  g_type_ensure (SIT_TYPE_FOCUS_EVENT);
  g_type_ensure (SIT_TYPE_GRAB_BROKEN_EVENT);
  g_type_ensure (SIT_TYPE_KEY_EVENT);
  g_type_ensure (SIT_TYPE_MOTION_EVENT);
  g_type_ensure (SIT_TYPE_PAD_EVENT);
  g_type_ensure (SIT_TYPE_PROXIMITY_EVENT);
  g_type_ensure (SIT_TYPE_SCROLL_EVENT);
  g_type_ensure (SIT_TYPE_TOUCH_EVENT);
  g_type_ensure (SIT_TYPE_TOUCHPAD_EVENT);
}

/*< private >
 * sit_event_init_types:
 *
 * Initializes all SitEvent types.
 */
void
sit_event_init_types (void)
{
  static gsize event_types__volatile;

  if (g_once_init_enter (&event_types__volatile))
    {
      gboolean initialized = FALSE;

      sit_event_init_types_once ();
      initialized = TRUE;

      g_once_init_leave (&event_types__volatile, initialized);
    }
}

#ifdef G_ENABLE_DEBUG
static gboolean
check_event_sanity (SitEvent *event)
{
  if (event->device != NULL &&
      sit_surface_get_display (event->surface) != sit_device_get_display (event->device))
    {
      char *type = g_enum_to_string (SIT_TYPE_EVENT_TYPE, event->event_type);
      g_warning ("Event of type %s with mismatched device display", type);
      g_free (type);
      return FALSE;
    }

  return TRUE;
}
#endif

gboolean
_sit_event_emit (SitEvent *event)
{
#ifdef G_ENABLE_DEBUG
  if (!check_event_sanity (event))
    return FALSE;
#endif

  if (sit_drag_operation_handle_source_event (event))
    return TRUE;

  return sit_surface_handle_event (event);
}

/*********************************************
 * Functions for maintaining the event queue *
 *********************************************/

/**
 * _sit_event_queue_find_first:
 * @display: a `SitDisplay`
 *
 * Find the first event on the queue that is not still
 * being filled in.
 *
 * Returns: (nullable): Pointer to the list node for that event
 */
GList*
_sit_event_queue_find_first (SitDisplay *display)
{
  GList *tmp_list;
  GList *pending_motion = NULL;

  gboolean paused = display->event_pause_count > 0;

  tmp_list = g_queue_peek_head_link (&display->queued_events);
  while (tmp_list)
    {
      SitEvent *event = tmp_list->data;

      if ((event->flags & SIT_EVENT_PENDING) == 0 &&
	  (!paused || (event->flags & SIT_EVENT_FLUSHED) != 0))
        {
          if (pending_motion)
            return pending_motion;

          if ((event->event_type == SIT_MOTION_NOTIFY ||
               (event->event_type == SIT_SCROLL && sit_scroll_event_get_direction (event) == SIT_SCROLL_SMOOTH)) &&
              (event->flags & SIT_EVENT_FLUSHED) == 0)
            pending_motion = tmp_list;
          else
            return tmp_list;
        }

      tmp_list = tmp_list->next;
    }

  return NULL;
}

/**
 * _sit_event_queue_append:
 * @display: a `SitDisplay`
 * @event: Event to append
 *
 * Appends an event onto the tail of the event queue.
 *
 * Returns: the newly appended list node.
 */
GList *
_sit_event_queue_append (SitDisplay *display,
			 SitEvent   *event)
{
  g_queue_push_tail (&display->queued_events, event);

  return g_queue_peek_tail_link (&display->queued_events);
}

/*
 * _sit_event_queue_remove_link:
 * @display: a `SitDisplay`
 * @node: node to remove
 *
 * Removes a specified list node from the event queue.
 */
void
_sit_event_queue_remove_link (SitDisplay *display,
			      GList      *node)
{
  g_queue_unlink (&display->queued_events, node);
}

/*
 * _sit_event_unqueue:
 * @display: a `SitDisplay`
 *
 * Removes and returns the first event from the event
 * queue that is not still being filled in.
 *
 * Returns: (nullable): the event
 */
SitEvent*
_sit_event_unqueue (SitDisplay *display)
{
  SitEvent *event = NULL;
  GList *tmp_list;

  tmp_list = _sit_event_queue_find_first (display);

  if (tmp_list)
    {
      event = tmp_list->data;
      _sit_event_queue_remove_link (display, tmp_list);
      g_list_free_1 (tmp_list);
    }

  return event;
}

/*
 * If the last N events in the event queue are smooth scroll events
 * for the same surface, the same device and the same scroll unit,
 * combine them into one.
 *
 * We give the remaining event a history with N items, and deltas
 * that are the sum over the history entries.
 */
void
sit_event_queue_handle_scroll_compression (SitDisplay *display)
{
  GList *l;
  SitSurface *surface = NULL;
  SitDevice *device = NULL;
  GList *scrolls = NULL;
  GArray *history = NULL;
  SitScrollUnit scroll_unit = SIT_SCROLL_UNIT_WHEEL;
  gboolean scroll_unit_defined = FALSE;
  SitTimeCoord hist;

  l = g_queue_peek_tail_link (&display->queued_events);

  while (l)
    {
      SitEvent *event = l->data;
      SitScrollEvent *scroll_event = (SitScrollEvent *) event;

      if (event->flags & SIT_EVENT_PENDING)
        break;

      if (event->event_type != SIT_SCROLL ||
          sit_scroll_event_get_direction (event) != SIT_SCROLL_SMOOTH)
        break;

      if (surface != NULL &&
          surface != event->surface)
        break;

      if (device != NULL &&
          device != event->device)
        break;

      if (scroll_unit_defined &&
          scroll_unit != scroll_event->unit)
        break;

      surface = event->surface;
      device = event->device;
      scroll_unit = scroll_event->unit;
      scroll_unit_defined = TRUE;
      scrolls = l;

      l = l->prev;
    }

  while (scrolls && scrolls->next != NULL)
    {
      SitEvent *event = scrolls->data;
      GList *next = scrolls->next;
      double dx, dy;
      gboolean inherited = FALSE;

      if (!history && ((SitScrollEvent *)event)->history)
        {
          history = ((SitScrollEvent *)event)->history;
          ((SitScrollEvent *)event)->history = NULL;
          inherited = TRUE;
        }

      if (!history)
        history = g_array_new (FALSE, TRUE, sizeof (SitTimeCoord));

      if (!inherited)
        {
          sit_scroll_event_get_deltas (event, &dx, &dy);

          memset (&hist, 0, sizeof (SitTimeCoord));
          hist.time = sit_event_get_time (event);
          hist.flags = SIT_AXIS_FLAG_DELTA_X | SIT_AXIS_FLAG_DELTA_Y;
          hist.axes[SIT_AXIS_DELTA_X] = dx;
          hist.axes[SIT_AXIS_DELTA_Y] = dy;

          g_array_append_val (history, hist);
       }

      sit_event_unref (event);
      g_queue_delete_link (&display->queued_events, scrolls);
      scrolls = next;
    }

  if (scrolls && history)
    {
      SitEvent *old_event, *event;
      double dx, dy;

      old_event = scrolls->data;

      sit_scroll_event_get_deltas (old_event, &dx, &dy);

      memset (&hist, 0, sizeof (SitTimeCoord));
      hist.time = sit_event_get_time (old_event);
      hist.flags = SIT_AXIS_FLAG_DELTA_X | SIT_AXIS_FLAG_DELTA_Y;
      hist.axes[SIT_AXIS_DELTA_X] = dx;
      hist.axes[SIT_AXIS_DELTA_Y] = dy;
      g_array_append_val (history, hist);

      dx = dy = 0;
      for (int i = 0; i < history->len; i++)
        {
          SitTimeCoord *val = &g_array_index (history, SitTimeCoord, i);
          dx += val->axes[SIT_AXIS_DELTA_X];
          dy += val->axes[SIT_AXIS_DELTA_Y];
        }

      event = sit_scroll_event_new (surface,
                                    device,
                                    sit_event_get_device_tool (old_event),
                                    sit_event_get_time (old_event),
                                    sit_event_get_modifier_state (old_event),
                                    dx,
                                    dy,
                                    sit_scroll_event_is_stop (old_event),
                                    scroll_unit,
                                    sit_scroll_event_get_relative_direction (old_event));

      ((SitScrollEvent *)event)->history = history;

      g_queue_delete_link (&display->queued_events, scrolls);
      g_queue_push_tail (&display->queued_events, event);

      sit_event_unref (old_event);
    }
}

static void
sit_motion_event_push_history (SitEvent *event,
                               SitEvent *history_event)
{
  SitMotionEvent *self = (SitMotionEvent *) event;
  SitDeviceTool *tool;
  SitTimeCoord hist;
  int i;

  g_assert (SIT_IS_EVENT_TYPE (event, SIT_MOTION_NOTIFY));
  g_assert (SIT_IS_EVENT_TYPE (history_event, SIT_MOTION_NOTIFY));

  if (G_UNLIKELY (!self->history))
    self->history = g_array_new (FALSE, TRUE, sizeof (SitTimeCoord));

  if (((SitMotionEvent *)history_event)->history)
    {
      GArray *history = ((SitMotionEvent *)history_event)->history;
      g_array_append_vals (self->history, history->data, history->len);
    }

  tool = sit_event_get_device_tool (history_event);

  memset (&hist, 0, sizeof (SitTimeCoord));
  hist.time = sit_event_get_time (history_event);

  if (tool)
    {
      hist.flags = sit_device_tool_get_axes (tool);
      for (i = SIT_AXIS_X; i < SIT_AXIS_LAST; i++)
        sit_event_get_axis (history_event, i, &hist.axes[i]);
    }

  /* SitTimeCoord has no dedicated fields to record event position. For plain
   * pointer events, and for tools which don't report SIT_AXIS_X/SIT_AXIS_Y
   * on their own, we surface the position using the X and Y input axes.
   */
  if (!(hist.flags & SIT_AXIS_FLAG_X) || !(hist.flags & SIT_AXIS_FLAG_Y))
    {
      hist.flags |= SIT_AXIS_FLAG_X | SIT_AXIS_FLAG_Y;
      sit_event_get_position (history_event, &hist.axes[SIT_AXIS_X], &hist.axes[SIT_AXIS_Y]);
    }

  g_array_append_val (self->history, hist);
}

/* If the last N events in the event queue are motion notify
 * events for the same surface, drop all but the last.
 *
 * If a button is held down or the device has a tool, then
 * we give the remaining events a history containing the N-1
 * dropped events.
 */
void
_sit_event_queue_handle_motion_compression (SitDisplay *display)
{
  GList *tmp_list;
  GList *pending_motions = NULL;
  SitSurface *pending_motion_surface = NULL;
  SitDevice *pending_motion_device = NULL;
  SitEvent *last_motion = NULL;

  tmp_list = g_queue_peek_tail_link (&display->queued_events);

  while (tmp_list)
    {
      SitEvent *event = tmp_list->data;

      if (event->flags & SIT_EVENT_PENDING)
        break;

      if (event->event_type != SIT_MOTION_NOTIFY)
        break;

      if (pending_motion_surface != NULL &&
          pending_motion_surface != event->surface)
        break;

      if (pending_motion_device != NULL &&
          pending_motion_device != event->device)
        break;

      if (!last_motion)
        last_motion = event;

      pending_motion_surface = event->surface;
      pending_motion_device = event->device;
      pending_motions = tmp_list;

      tmp_list = tmp_list->prev;
    }

  while (pending_motions && pending_motions->next != NULL)
    {
      GList *next = pending_motions->next;

      if (last_motion != NULL)
        {
          if ((sit_event_get_modifier_state (last_motion) &
               (SIT_BUTTON1_MASK | SIT_BUTTON2_MASK | SIT_BUTTON3_MASK |
                SIT_BUTTON4_MASK | SIT_BUTTON5_MASK)) ||
               sit_event_get_device_tool (last_motion) != NULL)
            sit_motion_event_push_history (last_motion, pending_motions->data);
        }

      sit_event_unref (pending_motions->data);
      g_queue_delete_link (&display->queued_events, pending_motions);
      pending_motions = next;
    }
}

void
_sit_event_queue_flush (SitDisplay *display)
{
  while (TRUE)
    {
      SitEvent *event;

      event = (SitEvent *)g_queue_pop_head (&display->queued_events);
      if (!event)
        return;

      event->flags |= SIT_EVENT_FLUSHED;
      _sit_event_emit (event);
      sit_event_unref (event);
    }
}

/**
 * sit_event_ref:
 * @event: a `SitEvent`
 *
 * Increase the ref count of @event.
 *
 * Returns: (transfer full): @event
 */
SitEvent *
sit_event_ref (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);

  g_ref_count_inc (&event->ref_count);

  return event;
}

/**
 * sit_event_unref:
 * @event: (transfer full): a `SitEvent`
 *
 * Decrease the ref count of @event.
 *
 * If the last reference is dropped, the structure is freed.
 */
void
sit_event_unref (SitEvent *event)
{
  g_return_if_fail (SIT_IS_EVENT (event));

  if (g_ref_count_dec (&event->ref_count))
    SIT_EVENT_GET_CLASS (event)->finalize (event);
}

/**
 * sit_event_get_pointer_emulated:
 * @event: a `SitEvent`
 *
 * Returns whether this event is an 'emulated' pointer event.
 *
 * Emulated pointer events typically originate from a touch events.
 *
 * Returns: %TRUE if this event is emulated
 */
gboolean
sit_event_get_pointer_emulated (SitEvent *event)
{
  switch ((int) event->event_type)
    {
    case SIT_TOUCH_BEGIN:
    case SIT_TOUCH_END:
    case SIT_TOUCH_UPDATE:
    case SIT_TOUCH_CANCEL:
      {
        SitTouchEvent *tevent = (SitTouchEvent *) event;

        return tevent->pointer_emulated;
      }

    default:
      break;
    }

  return FALSE;
}

/**
 * sit_event_get_axis:
 * @event: a `SitEvent`
 * @axis_use: the axis use to look for
 * @value: (out): location to store the value found
 *
 * Extract the axis value for a particular axis use from
 * an event structure.
 *
 * To find out which axes are used, use [method@Sit.DeviceTool.get_axes]
 * on the device tool returned by [method@Sit.Event.get_device_tool].
 *
 * Returns: %TRUE if the specified axis was found, otherwise %FALSE
 */
gboolean
sit_event_get_axis (SitEvent   *event,
		    SitAxisUse  axis_use,
		    double     *value)
{
  double *axes;
  guint n_axes;

  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);

  if (axis_use == SIT_AXIS_X || axis_use == SIT_AXIS_Y)
    {
      double x, y;

      if (!sit_event_get_position (event, &x, &y))
        return FALSE;

      if (axis_use == SIT_AXIS_X && value != NULL)
	*value = x;
      if (axis_use == SIT_AXIS_Y && value != NULL)
	*value = y;

      return TRUE;
    }

  if (!sit_event_get_axes (event, &axes, &n_axes))
    return FALSE;

  *value = axes[axis_use];
  return TRUE;
}

/**
 * sit_event_triggers_context_menu:
 * @event: a `SitEvent`, currently only button events are meaningful values
 *
 * Returns whether a `SitEvent` should trigger a context menu,
 * according to platform conventions.
 *
 * The right mouse button typically triggers context menus.
 * On macOS, Control+left mouse button also triggers.
 *
 * This function should always be used instead of simply checking for
 *
 * ```c
 * event->button == SIT_BUTTON_SECONDARY
 * ```
 *
 * Returns: %TRUE if the event should trigger a context menu.
 */
gboolean
sit_event_triggers_context_menu (SitEvent *event)
{
  g_return_val_if_fail (event != NULL, FALSE);

  if (event->event_type == SIT_BUTTON_PRESS)
    {
      SitButtonEvent *bevent = (SitButtonEvent *) event;

      g_return_val_if_fail (SIT_IS_SURFACE (event->surface), FALSE);

      if (bevent->button == SIT_BUTTON_SECONDARY &&
          ! (bevent->state & (SIT_BUTTON1_MASK | SIT_BUTTON2_MASK)))
        return TRUE;

    }

  return FALSE;
}

static gboolean
sit_events_get_axis_distances (SitEvent *event1,
                               SitEvent *event2,
                               double   *x_distance,
                               double   *y_distance,
                               double   *distance)
{
  double x1, x2, y1, y2;
  double xd, yd;

  if (!sit_event_get_position (event1, &x1, &y1) ||
      !sit_event_get_position (event2, &x2, &y2))
    return FALSE;

  xd = x2 - x1;
  yd = y2 - y1;

  if (x_distance)
    *x_distance = xd;

  if (y_distance)
    *y_distance = yd;

  if (distance)
    *distance = sqrt ((xd * xd) + (yd * yd));

  return TRUE;
}

/**
 * sit_events_get_distance:
 * @event1: first `SitEvent`
 * @event2: second `SitEvent`
 * @distance: (out): return location for the distance
 *
 * Returns the distance between the event locations.
 *
 * This assumes that both events have X/Y information.
 * If not, this function returns %FALSE.
 *
 * Returns: %TRUE if the distance could be calculated.
 **/
gboolean
sit_events_get_distance (SitEvent *event1,
                         SitEvent *event2,
                         double   *distance)
{
  return sit_events_get_axis_distances (event1, event2,
                                        NULL, NULL,
                                        distance);
}

/**
 * sit_events_get_angle:
 * @event1: first `SitEvent`
 * @event2: second `SitEvent`
 * @angle: (out): return location for the relative angle between both events
 *
 * Returns the relative angle from @event1 to @event2.
 *
 * The relative angle is the angle between the X axis and the line
 * through both events' positions. The rotation direction for positive
 * angles is from the positive X axis towards the positive Y axis.
 *
 * This assumes that both events have X/Y information.
 * If not, this function returns %FALSE.
 *
 * Returns: %TRUE if the angle could be calculated.
 */
gboolean
sit_events_get_angle (SitEvent *event1,
                      SitEvent *event2,
                      double   *angle)
{
  double x_distance, y_distance, distance;

  if (!sit_events_get_axis_distances (event1, event2,
                                      &x_distance, &y_distance,
                                      &distance))
    return FALSE;

  if (angle)
    {
      *angle = atan2 (x_distance, y_distance);

      /* Invert angle */
      *angle = (2 * G_PI) - *angle;

      /* Shift it 90° */
      *angle += G_PI / 2;

      /* And constraint it to 0°-360° */
      *angle = fmod (*angle, 2 * G_PI);
    }

  return TRUE;
}

/**
 * sit_events_get_center:
 * @event1: first `SitEvent`
 * @event2: second `SitEvent`
 * @x: (out): return location for the X coordinate of the center
 * @y: (out): return location for the Y coordinate of the center
 *
 * Returns the point halfway between the events' positions.
 *
 * This assumes that both events have X/Y information.
 * If not, this function returns %FALSE.
 *
 * Returns: %TRUE if the center could be calculated.
 */
gboolean
sit_events_get_center (SitEvent *event1,
                       SitEvent *event2,
                       double   *x,
                       double   *y)
{
  double x1, x2, y1, y2;

  if (!sit_event_get_position (event1, &x1, &y1) ||
      !sit_event_get_position (event2, &x2, &y2))
    return FALSE;

  if (x)
    *x = (x2 + x1) / 2;

  if (y)
    *y = (y2 + y1) / 2;

  return TRUE;
}

static SitEventSequence *
sit_event_sequence_copy (SitEventSequence *sequence)
{
  return sequence;
}

static void
sit_event_sequence_free (SitEventSequence *sequence)
{
  /* Nothing to free here */
}

G_DEFINE_BOXED_TYPE (SitEventSequence, sit_event_sequence,
                     sit_event_sequence_copy,
                     sit_event_sequence_free)



/**
 * sit_event_get_axes:
 * @event: a `SitEvent`
 * @axes: (transfer none) (out) (array length=n_axes): the array of values for all axes
 * @n_axes: (out): the length of array
 *
 * Extracts all axis values from an event.
 *
 * To find out which axes are used, use [method@Sit.DeviceTool.get_axes]
 * on the device tool returned by [method@Sit.Event.get_device_tool].
 *
 * Returns: %TRUE on success, otherwise %FALSE
 */
gboolean
sit_event_get_axes (SitEvent  *event,
                    double   **axes,
                    guint     *n_axes)
{
  gboolean ret;

  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);

  ret = SIT_EVENT_GET_CLASS (event)->get_axes (event, axes, n_axes);

  if (*axes == NULL)
    return FALSE;

  return ret;
}

double *
sit_event_dup_axes (SitEvent *event)
{
  double *axes;
  guint n_axes;

  if (sit_event_get_axes (event, &axes, &n_axes))
    {
      double *axes_copy = g_memdup2 (axes, n_axes * sizeof (double));

      return axes_copy;
    }

  return NULL;
}

/**
 * sit_event_get_event_type:
 * @event: a `SitEvent`
 *
 * Retrieves the type of the event.
 *
 * Returns: a `SitEvent`Type
 */
SitEventType
sit_event_get_event_type (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), 0);

  return event->event_type;
}

/**
 * sit_event_get_surface:
 * @event: a `SitEvent`
 *
 * Extracts the surface associated with an event.
 *
 * Returns: (transfer none) (nullable): The `SitSurface` associated with the event
 */
SitSurface *
sit_event_get_surface (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);

  return event->surface;
}

/**
 * sit_event_get_seat:
 * @event: a `SitEvent`
 *
 * Returns the seat that originated the event.
 *
 * Returns: (nullable) (transfer none): a `SitSeat`.
 */
SitSeat *
sit_event_get_seat (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);

  return event->device ? sit_device_get_seat (event->device) : NULL;
}

/**
 * sit_event_get_device:
 * @event: a `SitEvent`.
 *
 * Returns the device of an event.
 *
 * Returns: (nullable) (transfer none): a `SitDevice`
 */
SitDevice *
sit_event_get_device (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);

  return event->device;
}

/**
 * sit_event_get_device_tool:
 * @event: a `SitEvent`
 *
 * Returns a `SitDeviceTool` representing the tool that
 * caused the event.
 *
 * If the was not generated by a device that supports
 * different tools (such as a tablet), this function will
 * return %NULL.
 *
 * Note: the `SitDeviceTool` will be constant during
 * the application lifetime, if settings must be stored
 * persistently across runs, see [method@Sit.DeviceTool.get_serial].
 *
 * Returns: (transfer none) (nullable): The current device tool
 */
SitDeviceTool *
sit_event_get_device_tool (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);

  return SIT_EVENT_GET_CLASS (event)->get_tool (event);
}

/**
 * sit_event_get_time:
 * @event: a `SitEvent`
 *
 * Returns the timestamp of @event.
 *
 * Not all events have timestamps. In that case, this function
 * returns %SIT_CURRENT_TIME.
 *
 * Returns: timestamp field from @event
 */
guint32
sit_event_get_time (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), SIT_CURRENT_TIME);

  return event->time;
}

/**
 * sit_event_get_display:
 * @event: a `SitEvent`
 *
 * Retrieves the display associated to the @event.
 *
 * Returns: (transfer none) (nullable): a `SitDisplay`
 */
SitDisplay *
sit_event_get_display (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);

  if (event->surface)
    return sit_surface_get_display (event->surface);

  return NULL;
}

/**
 * sit_event_get_event_sequence:
 * @event: a `SitEvent`
 *
 * Returns the event sequence to which the event belongs.
 *
 * Related touch events are connected in a sequence. Other
 * events typically don't have event sequence information.
 *
 * Returns: (transfer none): the event sequence that the event belongs to
 */
SitEventSequence *
sit_event_get_event_sequence (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);

  return SIT_EVENT_GET_CLASS (event)->get_sequence (event);
}

/**
 * sit_event_get_modifier_state:
 * @event: a `SitEvent`
 *
 * Returns the modifier state field of an event.
 *
 * Returns: the modifier state of @event
 */
SitModifierType
sit_event_get_modifier_state (SitEvent *event)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), 0);

  return SIT_EVENT_GET_CLASS (event)->get_state (event);
}

/**
 * sit_event_get_position:
 * @event: a `SitEvent`
 * @x: (out): location to put event surface x coordinate
 * @y: (out): location to put event surface y coordinate
 *
 * Extract the event surface relative x/y coordinates from an event.
 *
 * This position is in [surface coordinates](coordinates.html).
 *
 * Returns: whether the positions were set
 */
gboolean
sit_event_get_position (SitEvent *event,
                        double   *x,
                        double   *y)
{
  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);

  return SIT_EVENT_GET_CLASS (event)->get_position (event, x, y);
}

/* {{{ SitButtonEvent */

/**
 * SitButtonEvent:
 *
 * An event related to a button on a pointer device.
 */

static void
sit_button_event_finalize (SitEvent *event)
{
  SitButtonEvent *self = (SitButtonEvent *) event;

  g_clear_object (&self->tool);
  g_clear_pointer (&self->axes, g_free);

  SIT_EVENT_SUPER (event)->finalize (event);
}

static SitModifierType
sit_button_event_get_state (SitEvent *event)
{
  SitButtonEvent *self = (SitButtonEvent *) event;

  return self->state;
}

static gboolean
sit_button_event_get_position (SitEvent *event,
                               double   *x,
                               double   *y)
{
  SitButtonEvent *self = (SitButtonEvent *) event;

  *x = self->x;
  *y = self->y;

  return TRUE;
}

static SitDeviceTool *
sit_button_event_get_tool (SitEvent *event)
{
  SitButtonEvent *self = (SitButtonEvent *) event;

  return self->tool;
}

static gboolean
sit_button_event_get_axes (SitEvent  *event,
                           double   **axes,
                           guint     *n_axes)
{
  SitButtonEvent *self = (SitButtonEvent *) event;
  SitDevice *source_device = sit_event_get_device (event);

  if (source_device == NULL)
    return FALSE;

  *axes = self->axes;
  *n_axes = SIT_AXIS_LAST;

  return TRUE;
}

static const SitEventTypeInfo sit_button_event_info = {
  sizeof (SitButtonEvent),
  NULL,
  sit_button_event_finalize,
  sit_button_event_get_state,
  sit_button_event_get_position,
  NULL,
  sit_button_event_get_tool,
  sit_button_event_get_axes,
};

SIT_DEFINE_EVENT_TYPE (SitButtonEvent, sit_button_event,
                       &sit_button_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_BUTTON_PRESS)
                       SIT_EVENT_TYPE_SLOT (SIT_BUTTON_RELEASE))

SitEvent *
sit_button_event_new (SitEventType     type,
                      SitSurface      *surface,
                      SitDevice       *device,
                      SitDeviceTool   *tool,
                      guint32          time,
                      SitModifierType  state,
                      guint            button,
                      double           x,
                      double           y,
                      double          *axes)
{
  g_return_val_if_fail (type == SIT_BUTTON_PRESS ||
                        type == SIT_BUTTON_RELEASE, NULL);

  SitButtonEvent *self = sit_event_alloc (type, surface, device, time);

  self->tool = tool != NULL ? g_object_ref (tool) : NULL;
  self->axes = axes;
  self->state = state;
  self->button = button;
  self->x = x;
  self->y = y;

  return (SitEvent *) self;
}

/**
 * sit_button_event_get_button:
 * @event: (type SitButtonEvent): a button event
 *
 * Extract the button number from a button event.
 *
 * Returns: the button of @event
 **/
guint
sit_button_event_get_button (SitEvent *event)
{
  SitButtonEvent *self = (SitButtonEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_BUTTON_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_BUTTON_RELEASE), 0);

  return self->button;
}

/* }}} */
/* {{{ SitKeyEvent */

/**
 * SitKeyEvent:
 *
 * An event related to a key-based device.
 */

static void
sit_key_event_finalize (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_free (self->compose_sequence);

  SIT_EVENT_SUPER (event)->finalize (event);
}

static SitModifierType
sit_key_event_get_state (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  return self->state;
}

static const SitEventTypeInfo sit_key_event_info = {
  sizeof (SitKeyEvent),
  NULL,
  sit_key_event_finalize,
  sit_key_event_get_state,
  NULL,
  NULL,
  NULL,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitKeyEvent, sit_key_event,
                       &sit_key_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_KEY_PRESS)
                       SIT_EVENT_TYPE_SLOT (SIT_KEY_RELEASE))

/*< private >
 * sit_key_event_new:
 * @type: the event type, either %SIT_KEY_PRESS or %SIT_KEY_RELEASE
 * @surface: the surface of the event
 * @device: the device related to the event
 * @time: the event's timestamp
 * @keycode: the keycode of the event
 * @state: the modifiers state
 * @is_modifier: whether the event is a modifiers only event
 * @translated: the translated key data for the given @state
 * @no_lock: the translated key data without the given @state
 * @compose_sequence: (transfer none) (nullable):
 *   The compose sequence string, either partial or only the
 *   final composed string, if that can be determined at event
 *   creation time. Used by selected IM modules.
 *
 * Creates a new `SitKeyEvent`.
 *
 * Returns: (transfer full) (type SitKeyEvent): the newly created `SitEvent`
 */
SitEvent *
sit_key_event_new (SitEventType      type,
                   SitSurface       *surface,
                   SitDevice        *device,
                   guint32           time,
                   guint             keycode,
                   SitModifierType   state,
                   gboolean          is_modifier,
                   SitTranslatedKey *translated,
                   SitTranslatedKey *no_lock,
                   char             *compose_sequence)
{
  g_return_val_if_fail (type == SIT_KEY_PRESS ||
                        type == SIT_KEY_RELEASE, NULL);

  SitKeyEvent *self = sit_event_alloc (type, surface, device, time);
  SitEvent *event = (SitEvent *) self;

  self->keycode = keycode;
  self->state = state;
  self->key_is_modifier = is_modifier;
  self->translated[0] = *translated;
  self->translated[1] = *no_lock;
  self->compose_sequence = g_strdup (compose_sequence);

  return event;
}

/*< private >
 * sit_key_event_get_translated_key:
 * @event: (type SitKeyEvent): a key event
 * @no_lock: whether the translated key should take the event
 *   state into account
 *
 * Extracts the translated key from a key event.
 *
 * Returns: (transfer none): the translated key
 */
SitTranslatedKey *
sit_key_event_get_translated_key (SitEvent *event,
                                  gboolean  no_lock)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), NULL);

  if (no_lock)
    return &(self->translated[1]);

  return &(self->translated[0]);
}

/*< private >
 * sit_key_event_get_compose_sequence:
 * @event: (type SitKeyEvent): a key event
 *
 * Extracts the compose sequence string from a key event.
 *
 * Returns: (transfer none): the compose sequence string
 */
char *
sit_key_event_get_compose_sequence (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), FALSE);

  return self->compose_sequence;
}

/**
 * sit_key_event_get_keyval:
 * @event: (type SitKeyEvent): a key event
 *
 * Extracts the keyval from a key event.
 *
 * Returns: the keyval of @event
 */
guint
sit_key_event_get_keyval (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), 0);

  return self->translated[0].keyval;
}

/**
 * sit_key_event_get_keycode:
 * @event: (type SitKeyEvent): a key event
 *
 * Extracts the keycode from a key event.
 *
 * Returns: the keycode of @event
 */
guint
sit_key_event_get_keycode (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), 0);

  return self->keycode;
}

/**
 * sit_key_event_get_level:
 * @event: (type SitKeyEvent): a key event
 *
 * Extracts the shift level from a key event.
 *
 * Returns: the shift level of @event
 */
guint
sit_key_event_get_level (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), 0);

  return self->translated[0].level;
}

/**
 * sit_key_event_get_layout:
 * @event: (type SitKeyEvent): a key event
 *
 * Extracts the layout from a key event.
 *
 * Returns: the layout of @event
 */
guint
sit_key_event_get_layout (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), 0);

  return self->translated[0].layout;
}

/**
 * sit_key_event_get_consumed_modifiers:
 * @event: (type SitKeyEvent): a key event
 *
 * Extracts the consumed modifiers from a key event.
 *
 * Returns: the consumed modifiers or @event
 */
SitModifierType
sit_key_event_get_consumed_modifiers (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), 0);

  return self->translated[0].consumed;
}

/**
 * sit_key_event_is_modifier:
 * @event: (type SitKeyEvent): a key event
 *
 * Extracts whether the key event is for a modifier key.
 *
 * Returns: %TRUE if the @event is for a modifier key
 */
gboolean
sit_key_event_is_modifier (SitEvent *event)
{
  SitKeyEvent *self = (SitKeyEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), FALSE);

  return self->key_is_modifier;
}

static gboolean
keyval_in_group (SitKeymap *keymap,
                 guint      keyval,
                 int        group)
{
  SitKeymapKey *keys;
  guint n_keys;

  sit_keymap_get_cached_entries_for_keyval (keymap, keyval, &keys, &n_keys);
  for (int i = 0; i < n_keys; i++)
    {
      if (keys[i].group == group)
        return TRUE;
    }

  return FALSE;
}

/**
 * sit_key_event_matches:
 * @event: (type SitKeyEvent): a key `SitEvent`
 * @keyval: the keyval to match
 * @modifiers: the modifiers to match
 *
 * Matches a key event against a keyval and modifiers.
 *
 * This is typically used to trigger keyboard shortcuts such as Ctrl-C.
 *
 * Partial matches are possible where the combination matches
 * if the currently active group is ignored.
 *
 * Note that we ignore Caps Lock for matching.
 *
 * Returns: a `SitKeyMatch` value describing whether @event matches
 */
SitKeyMatch
sit_key_event_matches (SitEvent        *event,
                       guint            keyval,
                       SitModifierType  modifiers)
{
  SitKeyEvent *self = (SitKeyEvent *) event;
  SitKeymap *keymap;
  guint keycode;
  SitModifierType state;
  guint ev_keyval;
  int layout;
  int level;
  SitModifierType ignored_modifiers;
  SitModifierType shift_group_mask;
  gboolean group_mod_is_accel_mod = FALSE;
  const SitModifierType mask = SIT_CONTROL_MASK |
                               SIT_SHIFT_MASK |
                               SIT_ALT_MASK |
                               SIT_SUPER_MASK |
                               SIT_HYPER_MASK |
                               SIT_META_MASK;

  g_return_val_if_fail (SIT_IS_EVENT (event), SIT_KEY_MATCH_NONE);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), SIT_KEY_MATCH_NONE);

  keycode = self->keycode;
  state = self->state & ~SIT_LOCK_MASK;
  ev_keyval = self->translated[1].keyval;
  layout = self->translated[1].layout;
  level = self->translated[1].level;

  /*
   * If a modifier is currently active (e.g. Shift is pressed) and was marked
   * as consumed, we ignore it for the purposes of matching shortcuts.
   * For example, when Ctrl+Shift+[plus/equals key] is translated into
   * Ctrl+plus on a keyboard where Shift+equals is the plus sign, we want
   * shortcuts for either <Control><Shift>plus or <Control>plus to match.
   * (See https://bugzilla.gnome.org/show_bug.cgi?id=100439)
   *
   * If a modifier is *not* currently active, the X11 backend can sometimes
   * mark it as consumed where the Wayland and Windows backends do not.
   * In this case, we still want to pay attention to its state.
   * For example, when Ctrl+x is translated into Ctrl+x, we only want to
   * trigger shortcuts for <Control>x, not for <Control><Shift>x.
   * (See https://gitlab.gnome.org/GNOME/gtk/-/issues/5095)
   */
  ignored_modifiers = (self->translated[1].consumed & state);

  /* if the group-toggling modifier is part of the default accel mod
   * mask, and it is active, disable it for matching
   *
   * FIXME: get shift group mask from backends
   */
  shift_group_mask = 0;

  if (mask & shift_group_mask)
    group_mod_is_accel_mod = TRUE;

  if ((modifiers & ~ignored_modifiers & mask) == (state & ~ignored_modifiers & mask))
    {
      /* modifier match */
      SitKeymapKey *keys;
      guint n_keys;
      int i;
      guint key;

      /* Shift gets consumed and applied for the event,
       * so apply it to our keyval to match
       */
      key = keyval;
      if (modifiers & SIT_SHIFT_MASK)
        {
          if (key == SIT_KEY_Tab)
            key = SIT_KEY_ISO_Left_Tab;
          else
            key = sit_keyval_to_upper (key);
        }

      if (ev_keyval == key && /* exact match */
          (!group_mod_is_accel_mod ||
           (state & shift_group_mask) == (modifiers & shift_group_mask)))
        {
          return SIT_KEY_MATCH_EXACT;
        }

      keymap = sit_display_get_keymap (sit_event_get_display (event));
      sit_keymap_get_cached_entries_for_keyval (keymap, keyval, &keys, &n_keys);

      for (i = 0; i < n_keys; i++)
        {
          if (keys[i].keycode == keycode &&
              keys[i].level == level &&
              /* Only match for group if it's an accel mod */
              (keys[i].group == layout ||
               (!group_mod_is_accel_mod && !keyval_in_group (keymap, keyval, layout))))
            return SIT_KEY_MATCH_PARTIAL;
        }
    }

  return SIT_KEY_MATCH_NONE;
}

/**
 * sit_key_event_get_match:
 * @event: (type SitKeyEvent): a key `SitEvent`
 * @keyval: (out): return location for a keyval
 * @modifiers: (out): return location for modifiers
 *
 * Gets a keyval and modifier combination that will match
 * the event.
 *
 * See [method@Sit.KeyEvent.matches].
 *
 * Returns: %TRUE on success
 */
gboolean
sit_key_event_get_match (SitEvent        *event,
                         guint           *keyval,
                         SitModifierType *modifiers)
{
  SitKeyEvent *self = (SitKeyEvent *) event;
  guint key;
  guint accel_key;
  SitModifierType accel_mods;
  SitModifierType consumed_modifiers;
  const SitModifierType mask = SIT_CONTROL_MASK |
                               SIT_SHIFT_MASK |
                               SIT_ALT_MASK |
                               SIT_SUPER_MASK |
                               SIT_HYPER_MASK |
                               SIT_META_MASK;

  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_KEY_RELEASE), FALSE);

  accel_key = self->translated[1].keyval;
  accel_mods = self->state;
  consumed_modifiers = self->translated[1].consumed;

  if (accel_key == SIT_KEY_Sys_Req &&
      (accel_mods & SIT_ALT_MASK) != 0)
    {
      /* HACK: we don't want to use SysRq as a keybinding (but we do
       * want Alt+Print), so we avoid translation from Alt+Print to SysRq
       */
      *keyval = SIT_KEY_Print;
      *modifiers = accel_mods & mask;
      return TRUE;
    }

  key = sit_keyval_to_lower (accel_key);

  if (key == SIT_KEY_ISO_Left_Tab)
    key = SIT_KEY_Tab;

  accel_mods &= mask & ~consumed_modifiers;

  if (accel_key != key)
    accel_mods |= SIT_SHIFT_MASK;

  *keyval = key;
  *modifiers = accel_mods;

  return TRUE;
}

/* }}} */
/* {{{ SitTouchEvent */

/**
 * SitTouchEvent:
 *
 * An event related to a touch-based device.
 */

static void
sit_touch_event_finalize (SitEvent *event)
{
  SitTouchEvent *self = (SitTouchEvent *) event;

  g_clear_pointer (&self->axes, g_free);

  SIT_EVENT_SUPER (event)->finalize (event);
}

static SitModifierType
sit_touch_event_get_state (SitEvent *event)
{
  SitTouchEvent *self = (SitTouchEvent *) event;

  return self->state;
}

static gboolean
sit_touch_event_get_position (SitEvent *event,
                              double   *x,
                              double   *y)
{
  SitTouchEvent *self = (SitTouchEvent *) event;

  *x = self->x;
  *y = self->y;

  return TRUE;
}

static SitEventSequence *
sit_touch_event_get_sequence (SitEvent *event)
{
  SitTouchEvent *self = (SitTouchEvent *) event;

  return self->sequence;
}

static gboolean
sit_touch_event_get_axes (SitEvent  *event,
                          double   **axes,
                          guint     *n_axes)
{
  SitTouchEvent *self = (SitTouchEvent *) event;
  SitDevice *source_device = sit_event_get_device (event);

  if (source_device == NULL)
    return FALSE;

  *axes = self->axes;
  *n_axes = SIT_AXIS_LAST;

  return TRUE;
}

static const SitEventTypeInfo sit_touch_event_info = {
  sizeof (SitTouchEvent),
  NULL,
  sit_touch_event_finalize,
  sit_touch_event_get_state,
  sit_touch_event_get_position,
  sit_touch_event_get_sequence,
  NULL,
  sit_touch_event_get_axes,
};

SIT_DEFINE_EVENT_TYPE (SitTouchEvent, sit_touch_event,
                       &sit_touch_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_TOUCH_BEGIN)
                       SIT_EVENT_TYPE_SLOT (SIT_TOUCH_END)
                       SIT_EVENT_TYPE_SLOT (SIT_TOUCH_UPDATE)
                       SIT_EVENT_TYPE_SLOT (SIT_TOUCH_CANCEL))

SitEvent *
sit_touch_event_new (SitEventType      type,
                     SitEventSequence *sequence,
                     SitSurface       *surface,
                     SitDevice        *device,
                     guint32           time,
                     SitModifierType   state,
                     double            x,
                     double            y,
                     double           *axes,
                     gboolean          emulating)
{
  SitTouchEvent *self;

  g_return_val_if_fail (type == SIT_TOUCH_BEGIN ||
                        type == SIT_TOUCH_END ||
                        type == SIT_TOUCH_UPDATE ||
                        type == SIT_TOUCH_CANCEL, NULL);

  self = sit_event_alloc (type, surface, device, time);
  self->sequence = sequence;
  self->state = state;
  self->x = x;
  self->y = y;
  self->axes = axes;
  self->touch_emulating = emulating;
  self->pointer_emulated = emulating;

  return (SitEvent *) self;
}

/**
 * sit_touch_event_get_emulating_pointer:
 * @event: (type SitTouchEvent): a touch event
 *
 * Extracts whether a touch event is emulating a pointer event.
 *
 * Returns: %TRUE if @event is emulating
 **/
gboolean
sit_touch_event_get_emulating_pointer (SitEvent *event)
{
  SitTouchEvent *self = (SitTouchEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_TOUCH_BEGIN) ||
                        SIT_IS_EVENT_TYPE (event, SIT_TOUCH_UPDATE) ||
                        SIT_IS_EVENT_TYPE (event, SIT_TOUCH_END) ||
                        SIT_IS_EVENT_TYPE (event, SIT_TOUCH_CANCEL), FALSE);

  return self->touch_emulating;
}

/* }}} */
/* {{{ SitCrossingEvent */

/**
 * SitCrossingEvent:
 *
 * An event caused by a pointing device moving between surfaces.
 */

static void
sit_crossing_event_finalize (SitEvent *event)
{
  SitCrossingEvent *self = (SitCrossingEvent *) event;

  g_clear_object (&self->child_surface);

  SIT_EVENT_SUPER (self)->finalize (event);
}

static SitModifierType
sit_crossing_event_get_state (SitEvent *event)
{
  SitCrossingEvent *self = (SitCrossingEvent *) event;

  return self->state;
}

static gboolean
sit_crossing_event_get_position (SitEvent *event,
                                 double   *x,
                                 double   *y)
{
  SitCrossingEvent *self = (SitCrossingEvent *) event;

  *x = self->x;
  *y = self->y;

  return TRUE;
}

static const SitEventTypeInfo sit_crossing_event_info = {
  sizeof (SitCrossingEvent),
  NULL,
  sit_crossing_event_finalize,
  sit_crossing_event_get_state,
  sit_crossing_event_get_position,
  NULL,
  NULL,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitCrossingEvent, sit_crossing_event,
                       &sit_crossing_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_ENTER_NOTIFY)
                       SIT_EVENT_TYPE_SLOT (SIT_LEAVE_NOTIFY))

SitEvent *
sit_crossing_event_new (SitEventType     type,
                        SitSurface      *surface,
                        SitDevice       *device,
                        guint32          time,
                        SitModifierType  state,
                        double           x,
                        double           y,
                        SitCrossingMode  mode,
                        SitNotifyType    detail)
{
  SitCrossingEvent *self;

  g_return_val_if_fail (type == SIT_ENTER_NOTIFY ||
                        type == SIT_LEAVE_NOTIFY, NULL);

  self = sit_event_alloc (type, surface, device, time);

  self->state = state;
  self->x = x;
  self->y = y;
  self->mode = mode;
  self->detail = detail;

  return (SitEvent *) self;
}

/**
 * sit_crossing_event_get_mode:
 * @event: (type SitCrossingEvent): a crossing event
 *
 * Extracts the crossing mode from a crossing event.
 *
 * Returns: the mode of @event
 */
SitCrossingMode
sit_crossing_event_get_mode (SitEvent *event)
{
  SitCrossingEvent *self = (SitCrossingEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_ENTER_NOTIFY) ||
                        SIT_IS_EVENT_TYPE (event, SIT_LEAVE_NOTIFY), 0);

  return self->mode;
}

/**
 * sit_crossing_event_get_focus:
 * @event: (type SitCrossingEvent): a crossing event
 *
 * Checks if the @event surface is the focus surface.
 *
 * Returns: %TRUE if the surface is the focus surface
 */
gboolean
sit_crossing_event_get_focus (SitEvent *event)
{
  SitCrossingEvent *self = (SitCrossingEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_ENTER_NOTIFY) ||
                        SIT_IS_EVENT_TYPE (event, SIT_LEAVE_NOTIFY), FALSE);

  return self->focus;
}

/**
 * sit_crossing_event_get_detail:
 * @event: (type SitCrossingEvent): a crossing event
 *
 * Extracts the notify detail from a crossing event.
 *
 * Returns: the notify detail of @event
 */
SitNotifyType
sit_crossing_event_get_detail (SitEvent *event)
{
  SitCrossingEvent *self = (SitCrossingEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_ENTER_NOTIFY) ||
                        SIT_IS_EVENT_TYPE (event, SIT_LEAVE_NOTIFY), 0);

  return self->detail;
}

/* }}} */
/* {{{ SitDeleteEvent */

/**
 * SitDeleteEvent:
 *
 * An event related to closing a top-level surface.
 */

static const SitEventTypeInfo sit_delete_event_info = {
  sizeof (SitDeleteEvent),
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitDeleteEvent, sit_delete_event,
                       &sit_delete_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_DELETE))

SitEvent *
sit_delete_event_new (SitSurface *surface)
{
  return sit_event_alloc (SIT_DELETE, surface, NULL, SIT_CURRENT_TIME);
}

/* }}} */
/* {{{ SitFocusEvent */

/**
 * SitFocusEvent:
 *
 * An event related to a keyboard focus change.
 */

static const SitEventTypeInfo sit_focus_event_info = {
  sizeof (SitFocusEvent),
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitFocusEvent, sit_focus_event,
                       &sit_focus_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_FOCUS_CHANGE))

SitEvent *
sit_focus_event_new (SitSurface *surface,
                     SitDevice  *device,
                     gboolean    focus_in)
{
  SitFocusEvent *self = sit_event_alloc (SIT_FOCUS_CHANGE, surface, device, SIT_CURRENT_TIME);

  self->focus_in = focus_in;

  return (SitEvent *) self;
}

/**
 * sit_focus_event_get_in:
 * @event: (type SitFocusEvent): a focus change event
 *
 * Extracts whether this event is about focus entering or
 * leaving the surface.
 *
 * Returns: %TRUE of the focus is entering
 */
gboolean
sit_focus_event_get_in (SitEvent *event)
{
  SitFocusEvent *self = (SitFocusEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_FOCUS_CHANGE), FALSE);

  return self->focus_in;
}

/* }}} */
/* {{{ SitScrollEvent */

/**
 * SitScrollEvent:
 *
 * An event related to a scrolling motion.
 */

static void
sit_scroll_event_finalize (SitEvent *event)
{
  SitScrollEvent *self = (SitScrollEvent *) event;

  g_clear_object (&self->tool);
  if (self->history)
    g_array_free (self->history, TRUE);

  SIT_EVENT_SUPER (self)->finalize (event);
}

static SitModifierType
sit_scroll_event_get_state (SitEvent *event)
{
  SitScrollEvent *self = (SitScrollEvent *) event;

  return self->state;
}

static SitDeviceTool *
sit_scroll_event_get_tool (SitEvent *event)
{
  SitScrollEvent *self = (SitScrollEvent *) event;

  return self->tool;
}

static const SitEventTypeInfo sit_scroll_event_info = {
  sizeof (SitScrollEvent),
  NULL,
  sit_scroll_event_finalize,
  sit_scroll_event_get_state,
  NULL,
  NULL,
  sit_scroll_event_get_tool,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitScrollEvent, sit_scroll_event,
                       &sit_scroll_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_SCROLL))

SitEvent *
sit_scroll_event_new (SitSurface                 *surface,
                      SitDevice                  *device,
                      SitDeviceTool              *tool,
                      guint32                     time,
                      SitModifierType             state,
                      double                      delta_x,
                      double                      delta_y,
                      gboolean                    is_stop,
                      SitScrollUnit               unit,
                      SitScrollRelativeDirection  rel_dir)
{
  SitScrollEvent *self = sit_event_alloc (SIT_SCROLL, surface, device, time);

  self->tool = tool != NULL ? g_object_ref (tool) : NULL;
  self->state = state;
  self->direction = SIT_SCROLL_SMOOTH;
  self->delta_x = delta_x;
  self->delta_y = delta_y;
  self->is_stop = is_stop;
  self->unit = unit;
  self->relative_direction = rel_dir;

  return (SitEvent *) self;
}

SitEvent *
sit_scroll_event_new_discrete (SitSurface                 *surface,
                               SitDevice                  *device,
                               SitDeviceTool              *tool,
                               guint32                     time,
                               SitModifierType             state,
                               SitScrollDirection          direction,
                               SitScrollRelativeDirection  rel_dir)
{
  SitScrollEvent *self = sit_event_alloc (SIT_SCROLL, surface, device, time);
  double delta_x = 0, delta_y = 0;

  switch (direction)
    {
    case SIT_SCROLL_UP:
      delta_y = -1;
      break;
    case SIT_SCROLL_DOWN:
      delta_y = 1;
      break;
    case SIT_SCROLL_LEFT:
      delta_x = -1;
      break;
    case SIT_SCROLL_RIGHT:
      delta_x = 1;
      break;
    case SIT_SCROLL_SMOOTH:
    default:
      g_assert_not_reached ();
      break;
    }

  self->tool = tool != NULL ? g_object_ref (tool) : NULL;
  self->state = state;
  self->direction = direction;
  self->delta_x = delta_x;
  self->delta_y = delta_y;
  self->unit = SIT_SCROLL_UNIT_WHEEL;
  self->relative_direction = rel_dir;

  return (SitEvent *) self;
}

/*< private >
 * sit_scroll_event_new_value120:
 * @surface: the `SitSurface` of the event
 * @device: the `SitDevice` of the event
 * @tool: (nullable): the tool that generated to event
 * @time: the event serial
 * @state: Flags to indicate the state of modifier keys and mouse buttons
 *   in events.
 * @direction: scroll direction.
 * @delta_x: delta on the X axis in the 120.0 scale
 * @delta_x: delta on the Y axis in the 120.0 scale
 * @rel_dir: relative direction hints about the deltas
 *
 * Creates a new discrete SitScrollEvent for high resolution mouse wheels.
 *
 * Both axes send data in fractions of 120 where each multiple of 120
 * amounts to one logical scroll event. Fractions of 120 indicate a wheel
 * movement less than one detent.
 *
 * Returns: the newly created scroll event
 */
SitEvent *
sit_scroll_event_new_value120 (SitSurface                 *surface,
                               SitDevice                  *device,
                               SitDeviceTool              *tool,
                               guint32                     time,
                               SitModifierType             state,
                               SitScrollDirection          direction,
                               double                      delta_x,
                               double                      delta_y,
                               SitScrollRelativeDirection  rel_dir)
{
  SitScrollEvent *self = sit_event_alloc (SIT_SCROLL, surface, device, time);

  self->tool = tool != NULL ? g_object_ref (tool) : NULL;
  self->state = state;
  self->direction = direction;
  self->delta_x = delta_x / 120.0;
  self->delta_y = delta_y / 120.0;
  self->unit = SIT_SCROLL_UNIT_WHEEL;
  self->relative_direction = rel_dir;

  return (SitEvent *) self;
}

/**
 * sit_scroll_event_get_direction:
 * @event: (type SitScrollEvent): a scroll event
 *
 * Extracts the direction of a scroll event.
 *
 * Returns: the scroll direction of @event
 */
SitScrollDirection
sit_scroll_event_get_direction (SitEvent *event)
{
  SitScrollEvent *self = (SitScrollEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_SCROLL), 0);

  return self->direction;
}

/**
 * sit_scroll_event_get_deltas:
 * @event: (type SitScrollEvent): a scroll event
 * @delta_x: (out): return location for x scroll delta
 * @delta_y: (out): return location for y scroll delta
 *
 * Extracts the scroll deltas of a scroll event.
 *
 * The deltas will be zero unless the scroll direction
 * is %SIT_SCROLL_SMOOTH.
 *
 * For the representation unit of these deltas, see
 * [method@Sit.ScrollEvent.get_unit].
 */
void
sit_scroll_event_get_deltas (SitEvent *event,
                             double   *delta_x,
                             double   *delta_y)
{
  SitScrollEvent *self = (SitScrollEvent *) event;

  g_return_if_fail (SIT_IS_EVENT (event));
  g_return_if_fail (SIT_IS_EVENT_TYPE (event, SIT_SCROLL));

  *delta_x = self->delta_x;
  *delta_y = self->delta_y;
}

/**
 * sit_scroll_event_is_stop:
 * @event: (type SitScrollEvent): a scroll event
 *
 * Check whether a scroll event is a stop scroll event.
 *
 * Scroll sequences with smooth scroll information may provide
 * a stop scroll event once the interaction with the device finishes,
 * e.g. by lifting a finger. This stop scroll event is the signal
 * that a widget may trigger kinetic scrolling based on the current
 * velocity.
 *
 * Stop scroll events always have a delta of 0/0.
 *
 * Returns: %TRUE if the event is a scroll stop event
 */
gboolean
sit_scroll_event_is_stop (SitEvent *event)
{
  SitScrollEvent *self = (SitScrollEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_SCROLL), FALSE);

  return self->is_stop;
}

/**
 * sit_scroll_event_get_unit:
 * @event: (type SitScrollEvent): a scroll event.
 *
 * Extracts the scroll delta unit of a scroll event.
 *
 * The unit will always be %SIT_SCROLL_UNIT_WHEEL if the scroll direction is not
 * %SIT_SCROLL_SMOOTH.
 *
 * Returns: the scroll unit.
 *
 * Since: 4.8
 */
SitScrollUnit
sit_scroll_event_get_unit (SitEvent *event)
{
  SitScrollEvent *self = (SitScrollEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), SIT_SCROLL_UNIT_WHEEL);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_SCROLL),
                        SIT_SCROLL_UNIT_WHEEL);

  return self->unit;
}

/**
 * sit_scroll_event_get_relative_direction:
 * @event: (type SitScrollEvent): a relative scroll direction.
 *
 * Extracts the scroll direction relative to the physical motion.
 *
 * Returns: the relative scroll direction.
 *
 * Since: 4.20
 */
SitScrollRelativeDirection
sit_scroll_event_get_relative_direction (SitEvent *event)
{
  SitScrollEvent *self = (SitScrollEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event),
                        SIT_SCROLL_RELATIVE_DIRECTION_UNKNOWN);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_SCROLL),
                        SIT_SCROLL_RELATIVE_DIRECTION_UNKNOWN);

  return self->relative_direction;
}

/* }}} */
/* {{{ SitTouchpadEvent */

/**
 * SitTouchpadEvent:
 *
 * An event related to a gesture on a touchpad device.
 *
 * Unlike touchscreens, where the windowing system sends basic
 * sequences of begin, update, end events, and leaves gesture
 * recognition to the clients, touchpad gestures are typically
 * processed by the system, resulting in these events.
 */

static SitModifierType
sit_touchpad_event_get_state (SitEvent *event)
{
  SitTouchpadEvent *self = (SitTouchpadEvent *) event;

  return self->state;
}

static SitEventSequence *
sit_touchpad_event_get_sequence (SitEvent *event)
{
  SitTouchpadEvent *self = (SitTouchpadEvent *) event;

  return self->sequence;
}

static gboolean
sit_touchpad_event_get_position (SitEvent *event,
                                 double   *x,
                                 double   *y)
{
  SitTouchpadEvent *self = (SitTouchpadEvent *) event;

  *x = self->x;
  *y = self->y;

  return TRUE;
}

static const SitEventTypeInfo sit_touchpad_event_info = {
  sizeof (SitTouchpadEvent),
  NULL,
  NULL,
  sit_touchpad_event_get_state,
  sit_touchpad_event_get_position,
  sit_touchpad_event_get_sequence,
  NULL,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitTouchpadEvent, sit_touchpad_event,
                       &sit_touchpad_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_TOUCHPAD_SWIPE)
                       SIT_EVENT_TYPE_SLOT (SIT_TOUCHPAD_PINCH)
                       SIT_EVENT_TYPE_SLOT (SIT_TOUCHPAD_HOLD))

SitEvent *
sit_touchpad_event_new_swipe (SitSurface              *surface,
                              SitEventSequence        *sequence,
                              SitDevice               *device,
                              guint32                  time,
                              SitModifierType          state,
                              SitTouchpadGesturePhase  phase,
                              double                   x,
                              double                   y,
                              int                      n_fingers,
                              double                   dx,
                              double                   dy)
{
  SitTouchpadEvent *self;

  g_return_val_if_fail (phase == SIT_TOUCHPAD_GESTURE_PHASE_BEGIN ||
                        phase == SIT_TOUCHPAD_GESTURE_PHASE_END ||
                        phase == SIT_TOUCHPAD_GESTURE_PHASE_UPDATE ||
                        phase == SIT_TOUCHPAD_GESTURE_PHASE_CANCEL, NULL);

  self = sit_event_alloc (SIT_TOUCHPAD_SWIPE, surface, device, time);

  self->sequence = sequence;
  self->state = state;
  self->phase = phase;
  self->x = x;
  self->y = y;
  self->dx = dx;
  self->dy = dy;
  self->n_fingers = n_fingers;

  return (SitEvent *) self;
}

SitEvent *
sit_touchpad_event_new_pinch (SitSurface              *surface,
                              SitEventSequence        *sequence,
                              SitDevice               *device,
                              guint32                  time,
                              SitModifierType          state,
                              SitTouchpadGesturePhase  phase,
                              double                   x,
                              double                   y,
                              int                      n_fingers,
                              double                   dx,
                              double                   dy,
                              double                   scale,
                              double                   angle_delta)
{
  SitTouchpadEvent *self;

  g_return_val_if_fail (phase == SIT_TOUCHPAD_GESTURE_PHASE_BEGIN ||
                        phase == SIT_TOUCHPAD_GESTURE_PHASE_END ||
                        phase == SIT_TOUCHPAD_GESTURE_PHASE_UPDATE ||
                        phase == SIT_TOUCHPAD_GESTURE_PHASE_CANCEL, NULL);

  self = sit_event_alloc (SIT_TOUCHPAD_PINCH, surface, device, time);

  self->sequence = sequence;
  self->state = state;
  self->phase = phase;
  self->x = x;
  self->y = y;
  self->dx = dx;
  self->dy = dy;
  self->n_fingers = n_fingers;
  self->scale = scale;
  self->angle_delta = angle_delta;

  return (SitEvent *) self;
}

SitEvent *
sit_touchpad_event_new_hold (SitSurface              *surface,
                             SitEventSequence        *sequence,
                             SitDevice               *device,
                             guint32                  time,
                             SitModifierType          state,
                             SitTouchpadGesturePhase  phase,
                             double                   x,
                             double                   y,
                             int                      n_fingers)
{
  SitTouchpadEvent *self = sit_event_alloc (SIT_TOUCHPAD_HOLD, surface, device, time);

  self->state = state;
  self->phase = phase;
  self->sequence = sequence;
  self->x = x;
  self->y = y;
  self->n_fingers = n_fingers;

  return (SitEvent *) self;
}

/**
 * sit_touchpad_event_get_gesture_phase:
 * @event: (type SitTouchpadEvent): a touchpad event
 *
 * Extracts the touchpad gesture phase from a touchpad event.
 *
 * Returns: the gesture phase of @event
 **/
SitTouchpadGesturePhase
sit_touchpad_event_get_gesture_phase (SitEvent *event)
{
  SitTouchpadEvent *self = (SitTouchpadEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_PINCH) ||
                        SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_SWIPE) ||
                        SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_HOLD), 0);

  return self->phase;
}

/**
 * sit_touchpad_event_get_n_fingers:
 * @event: (type SitTouchpadEvent): a touchpad event
 *
 * Extracts the number of fingers from a touchpad event.
 *
 * Returns: the number of fingers for @event
 **/
guint
sit_touchpad_event_get_n_fingers (SitEvent *event)
{
  SitTouchpadEvent *self = (SitTouchpadEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_PINCH) ||
                        SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_SWIPE) ||
                        SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_HOLD), 0);

  return self->n_fingers;
}

/**
 * sit_touchpad_event_get_deltas:
 * @event: (type SitTouchpadEvent): a touchpad event
 * @dx: (out): return location for x
 * @dy: (out): return location for y
 *
 * Extracts delta information from a touchpad event.
 */
void
sit_touchpad_event_get_deltas (SitEvent *event,
                               double   *dx,
                               double   *dy)
{
  SitTouchpadEvent *self = (SitTouchpadEvent *) event;

  g_return_if_fail (SIT_IS_EVENT (event));
  g_return_if_fail (SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_PINCH) ||
                    SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_SWIPE));

  *dx = self->dx;
  *dy = self->dy;
}

/**
 * sit_touchpad_event_get_pinch_angle_delta:
 * @event: (type SitTouchpadEvent): a touchpad pinch event
 *
 * Extracts the angle delta from a touchpad pinch event.
 *
 * Returns: the angle delta of @event
 */
double
sit_touchpad_event_get_pinch_angle_delta (SitEvent *event)
{
  SitTouchpadEvent *self = (SitTouchpadEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0.0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_PINCH), 0.0);

  return self->angle_delta;
}

/**
 * sit_touchpad_event_get_pinch_scale:
 * @event: (type SitTouchpadEvent): a touchpad pinch event
 *
 * Extracts the scale from a touchpad pinch event.
 *
 * Returns: the scale of @event
 **/
double
sit_touchpad_event_get_pinch_scale (SitEvent *event)
{
  SitTouchpadEvent *self = (SitTouchpadEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0.0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_TOUCHPAD_PINCH), 0.0);

  return self->scale;
}

/* }}} */
/* {{{ SitPadEvent */

/**
 * SitPadEvent:
 *
 * An event related to a pad-based device.
 */

static const SitEventTypeInfo sit_pad_event_info = {
  sizeof (SitPadEvent),
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitPadEvent, sit_pad_event,
                       &sit_pad_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_PAD_BUTTON_PRESS)
                       SIT_EVENT_TYPE_SLOT (SIT_PAD_BUTTON_RELEASE)
                       SIT_EVENT_TYPE_SLOT (SIT_PAD_RING)
                       SIT_EVENT_TYPE_SLOT (SIT_PAD_STRIP)
                       SIT_EVENT_TYPE_SLOT (SIT_PAD_DIAL)
                       SIT_EVENT_TYPE_SLOT (SIT_PAD_GROUP_MODE))

SitEvent *
sit_pad_event_new_ring (SitSurface *surface,
                        SitDevice  *device,
                        guint32     time,
                        guint       group,
                        guint       index,
                        guint       mode,
                        double      value)
{
  SitPadEvent *self = sit_event_alloc (SIT_PAD_RING, surface, device, time);

  self->group = group;
  self->index = index;
  self->mode = mode;
  self->value = value;

  return (SitEvent *) self;
}

SitEvent *
sit_pad_event_new_strip (SitSurface *surface,
                         SitDevice  *device,
                         guint32     time,
                         guint       group,
                         guint       index,
                         guint       mode,
                         double      value)
{
  SitPadEvent *self = sit_event_alloc (SIT_PAD_STRIP, surface, device, time);

  self->group = group;
  self->index = index;
  self->mode = mode;
  self->value = value;

  return (SitEvent *) self;
}

SitEvent *
sit_pad_event_new_dial (SitSurface *surface,
                        SitDevice  *device,
                        guint32     time,
                        guint       group,
                        guint       index,
                        guint       mode,
                        double      value)
{
  SitPadEvent *self = sit_event_alloc (SIT_PAD_DIAL, surface, device, time);

  self->group = group;
  self->index = index;
  self->mode = mode;
  self->value = value;

  return (SitEvent *) self;
}

SitEvent *
sit_pad_event_new_button (SitEventType  type,
                          SitSurface   *surface,
                          SitDevice    *device,
                          guint32       time,
                          guint         group,
                          guint         button,
                          guint         mode)
{
  SitPadEvent *self;

  g_return_val_if_fail (type == SIT_PAD_BUTTON_PRESS ||
                        type == SIT_PAD_BUTTON_RELEASE, NULL);

  self = sit_event_alloc (type, surface, device, time);

  self->group = group;
  self->button = button;
  self->mode = mode;

  return (SitEvent *) self;
}

SitEvent *
sit_pad_event_new_group_mode (SitSurface *surface,
                              SitDevice  *device,
                              guint32     time,
                              guint       group,
                              guint       mode)
{
  SitPadEvent *self = sit_event_alloc (SIT_PAD_GROUP_MODE, surface, device, time);

  self->group = group;
  self->mode = mode;

  return (SitEvent *) self;
}
/**
 * sit_pad_event_get_button:
 * @event: (type SitPadEvent): a pad button event
 *
 * Extracts information about the pressed button from
 * a pad event.
 *
 * Returns: the button of @event
 */
guint
sit_pad_event_get_button (SitEvent *event)
{
  SitPadEvent *self = (SitPadEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), 0);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_PAD_BUTTON_PRESS) ||
                        SIT_IS_EVENT_TYPE (event, SIT_PAD_BUTTON_RELEASE), 0);

  return self->button;
}

/**
 * sit_pad_event_get_axis_value:
 * @event: (type SitPadEvent): a pad strip or ring event
 * @index: (out): Return location for the axis index
 * @value: (out): Return location for the axis value
 *
 * Extracts the information from a pad strip or ring event.
 */
void
sit_pad_event_get_axis_value (SitEvent *event,
                              guint    *index,
                              double   *value)
{
  SitPadEvent *self = (SitPadEvent *) event;

  g_return_if_fail (SIT_IS_EVENT (event));
  g_return_if_fail (SIT_IS_EVENT_TYPE (event, SIT_PAD_RING) ||
                    SIT_IS_EVENT_TYPE (event, SIT_PAD_STRIP) ||
                    SIT_IS_EVENT_TYPE (event, SIT_PAD_DIAL));

  *index = self->index;
  *value = self->value;
}

/**
 * sit_pad_event_get_group_mode:
 * @event: (type SitPadEvent): a pad event
 * @group: (out): return location for the group
 * @mode: (out): return location for the mode
 *
 * Extracts group and mode information from a pad event.
 */
void
sit_pad_event_get_group_mode (SitEvent *event,
                              guint    *group,
                              guint    *mode)
{
  SitPadEvent *self = (SitPadEvent *) event;

  g_return_if_fail (SIT_IS_EVENT (event));
  g_return_if_fail (SIT_IS_EVENT_TYPE (event, SIT_PAD_GROUP_MODE) ||
                    SIT_IS_EVENT_TYPE (event, SIT_PAD_BUTTON_PRESS) ||
                    SIT_IS_EVENT_TYPE (event, SIT_PAD_BUTTON_RELEASE) ||
                    SIT_IS_EVENT_TYPE (event, SIT_PAD_RING) ||
                    SIT_IS_EVENT_TYPE (event, SIT_PAD_STRIP) ||
                    SIT_IS_EVENT_TYPE (event, SIT_PAD_DIAL));

  *group = self->group;
  *mode = self->mode;
}

/* }}} */
/* {{{ SitMotionEvent */

/**
 * SitMotionEvent:
 *
 * An event related to a pointer or touch device motion.
 */

static void
sit_motion_event_finalize (SitEvent *event)
{
  SitMotionEvent *self = (SitMotionEvent *) event;

  g_clear_object (&self->tool);
  g_clear_pointer (&self->axes, g_free);
  if (self->history)
    g_array_free (self->history, TRUE);

  SIT_EVENT_SUPER (event)->finalize (event);
}

static SitModifierType
sit_motion_event_get_state (SitEvent *event)
{
  SitMotionEvent *self = (SitMotionEvent *) event;

  return self->state;
}

static gboolean
sit_motion_event_get_position (SitEvent *event,
                               double   *x,
                               double   *y)
{
  SitMotionEvent *self = (SitMotionEvent *) event;

  *x = self->x;
  *y = self->y;

  return TRUE;
}

static SitDeviceTool *
sit_motion_event_get_tool (SitEvent *event)
{
  SitMotionEvent *self = (SitMotionEvent *) event;

  return self->tool;
}

static gboolean
sit_motion_event_get_axes (SitEvent  *event,
                           double   **axes,
                           guint     *n_axes)
{
  SitMotionEvent *self = (SitMotionEvent *) event;
  SitDevice *source_device = sit_event_get_device (event);

  if (source_device == NULL)
    return FALSE;

  *axes = self->axes;
  *n_axes = SIT_AXIS_LAST;

  return TRUE;
}

static const SitEventTypeInfo sit_motion_event_info = {
  sizeof (SitMotionEvent),
  NULL,
  sit_motion_event_finalize,
  sit_motion_event_get_state,
  sit_motion_event_get_position,
  NULL,
  sit_motion_event_get_tool,
  sit_motion_event_get_axes,
};

SIT_DEFINE_EVENT_TYPE (SitMotionEvent, sit_motion_event,
                       &sit_motion_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_MOTION_NOTIFY))

SitEvent *
sit_motion_event_new (SitSurface      *surface,
                      SitDevice       *device,
                      SitDeviceTool   *tool,
                      guint32          time,
                      SitModifierType  state,
                      double           x,
                      double           y,
                      double          *axes)
{
  SitMotionEvent *self = sit_event_alloc (SIT_MOTION_NOTIFY, surface, device, time);

  self->tool = tool ? g_object_ref (tool) : NULL;
  self->state = state;
  self->x = x;
  self->y = y;
  self->axes = axes;
  self->state = state;

  return (SitEvent *) self;
}

/**
 * sit_event_get_history:
 * @event: a motion or scroll event
 * @out_n_coords: (out): Return location for the length of the returned array
 *
 * Retrieves the history of the device that @event is for, as a list of
 * time and coordinates.
 *
 * The history includes positions that are not delivered as separate events
 * to the application because they occurred in the same frame as @event.
 *
 * Note that only motion and scroll events record history, and motion
 * events do it only if one of the mouse buttons is down, or the device
 * has a tool.
 *
 * Returns: (transfer container) (array length=out_n_coords) (nullable): an
 *   array of time and coordinates
 */
SitTimeCoord *
sit_event_get_history (SitEvent *event,
                       guint    *out_n_coords)
{
  GArray *history;

  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_MOTION_NOTIFY) ||
                        SIT_IS_EVENT_TYPE (event, SIT_SCROLL), NULL);
  g_return_val_if_fail (out_n_coords != NULL, NULL);

  if (SIT_IS_EVENT_TYPE (event, SIT_MOTION_NOTIFY))
    {
      SitMotionEvent *self = (SitMotionEvent *) event;
      history = self->history;
    }
  else
    {
      SitScrollEvent *self = (SitScrollEvent *) event;
      history = self->history;
    }

  if (history && history->len > 0)
    {
      SitTimeCoord *result;

      *out_n_coords = history->len;

      result = g_malloc (sizeof (SitTimeCoord) * history->len);
      memcpy (result, history->data, sizeof (SitTimeCoord) * history->len);

      return result;
    }

  *out_n_coords = 0;
  return NULL;
}

/* }}} */
/* {{{ SitProximityEvent */

/**
 * SitProximityEvent:
 *
 * An event related to the proximity of a tool to a device.
 */

static void
sit_proximity_event_finalize (SitEvent *event)
{
  SitProximityEvent *self = (SitProximityEvent *) event;

  g_clear_object (&self->tool);

  SIT_EVENT_SUPER (event)->finalize (event);
}

static SitDeviceTool *
sit_proximity_event_get_tool (SitEvent *event)
{
  SitProximityEvent *self = (SitProximityEvent *) event;

  return self->tool;
}

static const SitEventTypeInfo sit_proximity_event_info = {
  sizeof (SitProximityEvent),
  NULL,
  sit_proximity_event_finalize,
  NULL,
  NULL,
  NULL,
  sit_proximity_event_get_tool,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitProximityEvent, sit_proximity_event,
                       &sit_proximity_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_PROXIMITY_IN)
                       SIT_EVENT_TYPE_SLOT (SIT_PROXIMITY_OUT))

SitEvent *
sit_proximity_event_new (SitEventType   type,
                         SitSurface    *surface,
                         SitDevice     *device,
                         SitDeviceTool *tool,
                         guint32        time)
{
  SitProximityEvent *self;

  g_return_val_if_fail (type == SIT_PROXIMITY_IN ||
                        type == SIT_PROXIMITY_OUT, NULL);

  self = sit_event_alloc (type, surface, device, time);

  self->tool = tool ? g_object_ref (tool) : NULL;

  return (SitEvent *) self;
}

/* }}} */
/* {{{ SitDNDEvent */

/**
 * SitDNDEvent:
 *
 * An event related to drag and drop operations.
 */

static void
sit_dnd_event_finalize (SitEvent *event)
{
  SitDNDEvent *self = (SitDNDEvent *) event;

  g_clear_object (&self->drop);

  SIT_EVENT_SUPER (event)->finalize (event);
}

static gboolean
sit_dnd_event_get_position (SitEvent *event,
                            double   *x,
                            double   *y)
{
  SitDNDEvent *self = (SitDNDEvent *) event;

  *x = self->x;
  *y = self->y;

  return TRUE;
}

static SitEventSequence *
sit_dnd_event_get_sequence (SitEvent *event)
{
  SitDNDEvent *self = (SitDNDEvent *) event;

  return (SitEventSequence *) self->drop;
}

static const SitEventTypeInfo sit_dnd_event_info = {
  sizeof (SitDNDEvent),
  NULL,
  sit_dnd_event_finalize,
  NULL,
  sit_dnd_event_get_position,
  sit_dnd_event_get_sequence,
  NULL,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitDNDEvent, sit_dnd_event,
                       &sit_dnd_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_DRAG_ENTER)
                       SIT_EVENT_TYPE_SLOT (SIT_DRAG_MOTION)
                       SIT_EVENT_TYPE_SLOT (SIT_DRAG_LEAVE)
                       SIT_EVENT_TYPE_SLOT (SIT_DROP_START))

SitEvent *
sit_dnd_event_new (SitEventType  type,
                   SitSurface   *surface,
                   SitDevice    *device,
                   SitDropOperation      *drop,
                   guint32       time,
                   double        x,
                   double        y)
{
  SitDNDEvent *self;

  g_return_val_if_fail (type == SIT_DRAG_ENTER ||
                        type == SIT_DRAG_MOTION ||
                        type == SIT_DRAG_LEAVE ||
                        type == SIT_DROP_START, NULL);

  self = sit_event_alloc (type, surface, device, time);

  self->drop = drop != NULL ? g_object_ref (drop) : NULL;
  self->x = x;
  self->y = y;

  return (SitEvent *) self;
}

/**
 * sit_dnd_event_get_drop:
 * @event: (type SitDNDEvent): a DND event
 *
 * Gets the `SitDropOperation` object from a DND event.
 *
 * Returns: (transfer none) (nullable): the drop
 **/
SitDropOperation *
sit_dnd_event_get_drop (SitEvent *event)
{
  SitDNDEvent *self = (SitDNDEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_DRAG_ENTER) ||
                        SIT_IS_EVENT_TYPE (event, SIT_DRAG_MOTION) ||
                        SIT_IS_EVENT_TYPE (event, SIT_DRAG_LEAVE) ||
                        SIT_IS_EVENT_TYPE (event, SIT_DROP_START), NULL);

  return self->drop;
}

/* }}} */
/* {{{ SitGrabBrokenEvent */

/**
 * SitGrabBrokenEvent:
 *
 * An event related to a broken windowing system grab.
 */

static const SitEventTypeInfo sit_grab_broken_event_info = {
  sizeof (SitGrabBrokenEvent),
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
  NULL,
};

SIT_DEFINE_EVENT_TYPE (SitGrabBrokenEvent, sit_grab_broken_event,
                       &sit_grab_broken_event_info,
                       SIT_EVENT_TYPE_SLOT (SIT_GRAB_BROKEN))

SitEvent *
sit_grab_broken_event_new (SitSurface *surface,
                           SitDevice  *device,
                           SitSurface *grab_surface,
                           gboolean    implicit)
{
  SitGrabBrokenEvent *self = sit_event_alloc (SIT_GRAB_BROKEN, surface, device, SIT_CURRENT_TIME);

  self->grab_surface = grab_surface;
  self->implicit = implicit;
  self->keyboard = sit_device_get_source (device) == SIT_SOURCE_KEYBOARD;

  return (SitEvent *) self;
}

/**
 * sit_grab_broken_event_get_grab_surface:
 * @event: (type SitGrabBrokenEvent): a grab broken event
 *
 * Extracts the grab surface from a grab broken event.
 *
 * Returns: (transfer none): the grab surface of @event
 **/
SitSurface *
sit_grab_broken_event_get_grab_surface (SitEvent *event)
{
  SitGrabBrokenEvent *self = (SitGrabBrokenEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), NULL);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_GRAB_BROKEN), NULL);

  return self->grab_surface;
}

/**
 * sit_grab_broken_event_get_implicit:
 * @event: (type SitGrabBrokenEvent): a grab broken event
 *
 * Checks whether the grab broken event is for an implicit grab.
 *
 * Returns: %TRUE if the an implicit grab was broken
 */
gboolean
sit_grab_broken_event_get_implicit (SitEvent *event)
{
  SitGrabBrokenEvent *self = (SitGrabBrokenEvent *) event;

  g_return_val_if_fail (SIT_IS_EVENT (event), FALSE);
  g_return_val_if_fail (SIT_IS_EVENT_TYPE (event, SIT_GRAB_BROKEN), FALSE);

  return self->implicit;
}

/* }}} */

/* vim:set foldmethod=marker: */
