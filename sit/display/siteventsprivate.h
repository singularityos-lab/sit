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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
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

#pragma once

#include <sit/display/sitdisplaytypes.h>
#include <sit/display/sitdrag.h>
#include <sit/display/sitdevice.h>
#include <sit/display/sitdevicetool.h>

G_BEGIN_DECLS

#define SIT_EVENT_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_EVENT, SitEventClass))

typedef struct _SitEventClass   SitEventClass;

/*< private >
 * SitEvent:
 * @ref_count: the reference count of the event
 * @event_type: the specialized event type
 * @surface: the surface of the event
 * @device: the device of the event
 * @time: a serial identifier of the event that can be used to order
 *   two events
 * @flags: event flags
 *
 * The abstract type for all windowing system events.
 */
struct _SitEvent
{
  GTypeInstance parent_instance;

  grefcount ref_count;

  /* Specialised event type */
  SitEventType event_type;

  /* The surface of the event */
  SitSurface *surface;

  /* The devices associated to the event */
  SitDevice *device;

  guint32 time;
  guint16 flags;
};

/*< private >
 * SitEventClass:
 * @finalize: a function called when the last reference held on an event is
 *   released; implementations of SitEvent must chain up to the parent class
 *
 * The base class for events.
 */
struct _SitEventClass
{
  GTypeClass parent_class;

  void                  (* finalize)            (SitEvent *event);

  SitModifierType       (* get_state)           (SitEvent *event);
  gboolean              (* get_position)        (SitEvent *event,
                                                 double   *x,
                                                 double   *y);
  SitEventSequence *    (* get_sequence)        (SitEvent *event);
  SitDeviceTool *       (* get_tool)            (SitEvent *event);
  gboolean              (* get_axes)            (SitEvent *event,
                                                 double  **axes,
                                                 guint    *n_axes);
};

/*
 * SitDeleteEvent:
 *
 * Generated when a surface is deleted.
 */
struct _SitDeleteEvent
{
  SitEvent parent_instance;
};

/*
 * SitMotionEvent:
 * @state: (type SitModifierType): a bit-mask representing the state of
 *   the modifier keys (e.g. Control, Shift and Alt) set during the motion
 *   event. See [flags@Sit.ModifierType]
 * @x: the x coordinate of the pointer relative to the surface.
 * @y: the y coordinate of the pointer relative to the surface.
 * @axes: @x, @y translated to the axes of @device, or %NULL if @device is
 *   the mouse.
 * @history: (element-type SitTimeCoord): a list of time and coordinates
 *   for other motion events that were compressed before delivering the
 *   current event
 *
 * Generated when the pointer moves.
 */
struct _SitMotionEvent
{
  SitEvent parent_instance;

  SitModifierType state;
  double x;
  double y;
  double *axes;
  SitDeviceTool *tool;
  GArray *history; /* <SitTimeCoord> */
};

/*
 * SitButtonEvent:
 * @state: (type SitModifierType): a bit-mask representing the state of
 *   the modifier keys (e.g. Control, Shift and Alt) and the pointer
 *   buttons. See [flags@Sit.ModifierType]
 * @button: the button which was pressed or released, numbered from 1 to 5.
 *   Normally button 1 is the left mouse button, 2 is the middle button,
 *   and 3 is the right button. On 2-button mice, the middle button can
 *   often be simulated by pressing both mouse buttons together.
 * @x: the x coordinate of the pointer relative to the surface.
 * @y: the y coordinate of the pointer relative to the surface.
 * @axes: @x, @y translated to the axes of @device, or %NULL if @device is
 *   the mouse.
 * @tool: a `SitDeviceTool`
 *
 * Used for button press and button release events. The
 * @type field will be one of %SIT_BUTTON_PRESS or %SIT_BUTTON_RELEASE,
 */
struct _SitButtonEvent
{
  SitEvent parent_instance;

  SitModifierType state;
  guint button;
  double x;
  double y;
  double *axes;
  SitDeviceTool *tool;
};

/*
 * SitTouchEvent:
 * @state: (type SitModifierType): a bit-mask representing the state of
 *   the modifier keys (e.g. Control, Shift and Alt) and the pointer
 *   buttons. See [flags@Sit.ModifierType]
 * @x: the x coordinate of the pointer relative to the surface
 * @y: the y coordinate of the pointer relative to the surface
 * @axes: @x, @y translated to the axes of the event's device, or %NULL
 *   if @device is the mouse
 * @sequence: the event sequence that the event belongs to
 * @emulated: whether the event is the result of a pointer emulation
 *
 * Used for touch events.
 * @type field will be one of %SIT_TOUCH_BEGIN, %SIT_TOUCH_UPDATE,
 * %SIT_TOUCH_END or %SIT_TOUCH_CANCEL.
 *
 * Touch events are grouped into sequences by means of the @sequence
 * field, which can also be obtained with sit_event_get_event_sequence().
 * Each sequence begins with a %SIT_TOUCH_BEGIN event, followed by
 * any number of %SIT_TOUCH_UPDATE events, and ends with a %SIT_TOUCH_END
 * (or %SIT_TOUCH_CANCEL) event. With multitouch devices, there may be
 * several active sequences at the same time.
 */
struct _SitTouchEvent
{
  SitEvent parent_instance;

  SitModifierType state;
  double x;
  double y;
  double *axes;
  SitEventSequence *sequence;
  gboolean touch_emulating;
  gboolean pointer_emulated;
};

/*
 * SitScrollEvent:
 * @x: the x coordinate of the pointer relative to the surface.
 * @y: the y coordinate of the pointer relative to the surface.
 * @state: (type SitModifierType): a bit-mask representing the state of
 *   the modifier keys (e.g. Control, Shift and Alt) and the pointer
 *   buttons. See [flags@Sit.ModifierType]
 * @direction: the direction to scroll to (one of %SIT_SCROLL_UP,
 *   %SIT_SCROLL_DOWN, %SIT_SCROLL_LEFT, %SIT_SCROLL_RIGHT or
 *   %SIT_SCROLL_SMOOTH).
 * @delta_x: the x coordinate of the scroll delta
 * @delta_y: the y coordinate of the scroll delta
 * @tool: a `SitDeviceTool`
 * @history: (element-type SitTimeCoord): array of times and deltas
 *   for other scroll events that were compressed before delivering the
 *   current event
 * @unit: The scroll unit in which delta_x and delta_y are represented.
 *
 * Generated from button presses for the buttons 4 to 7. Wheel mice are
 * usually configured to generate button press events for buttons 4 and 5
 * when the wheel is turned.
 *
 * Some SIT backends can also generate “smooth” scroll events, which
 * can be recognized by the %SIT_SCROLL_SMOOTH scroll direction. For
 * these, the scroll deltas can be obtained with
 * sit_event_get_scroll_deltas().
 */
struct _SitScrollEvent
{
  SitEvent parent_instance;

  SitModifierType state;
  SitScrollDirection direction;
  double delta_x;
  double delta_y;
  gboolean is_stop;
  SitDeviceTool *tool;
  GArray *history; /* <SitTimeCoord> */
  SitScrollUnit unit;
  SitScrollRelativeDirection relative_direction;
};

/*
 * SitTranslatedKey:
 * @keyval: the translated key symbol
 * @consumed: the consumed modifiers
 * @layout: the keyboard layout
 * @level: the layout level
 *
 * Describes a translated key code.
 */
typedef struct {
  guint keyval;
  SitModifierType consumed;
  guint layout;
  guint level;
} SitTranslatedKey;

/*
 * SitKeyEvent:
 * @state: (type SitModifierType): a bit-mask representing the state of
 *   the modifier keys (e.g. Control, Shift and Alt) and the pointer
 *   buttons. See [flags@Sit.ModifierType]
 * @keycode: the raw code of the key that was pressed or released.
 * @translated: the result of translating @keycode. First with the full
 *   @state, then while ignoring Caps Lock.
 * @compose_sequence: optional string for use by selected IM modules.
 *   Contains either partial compose sequences or the final composed
 *   string of the keystroke sequence.
 *
 * Describes a key press or key release event.
 */
struct _SitKeyEvent
{
  SitEvent parent_instance;

  SitModifierType state;
  guint32 keycode;
  gboolean key_is_modifier;
  SitTranslatedKey translated[2];
  char *compose_sequence;
};

/*
 * SitCrossingEvent:
 * @state: (type SitModifierType): a bit-mask representing the state of
 *   the modifier keys (e.g. Control, Shift and Alt) and the pointer
 *   buttons. See [flags@Sit.ModifierType]
 * @mode: the crossing mode (%SIT_CROSSING_NORMAL, %SIT_CROSSING_GRAB,
 *  %SIT_CROSSING_UNGRAB, %SIT_CROSSING_SIT_GRAB, %SIT_CROSSING_SIT_UNGRAB or
 *  %SIT_CROSSING_STATE_CHANGED).  %SIT_CROSSING_SIT_GRAB, %SIT_CROSSING_SIT_UNGRAB,
 *  and %SIT_CROSSING_STATE_CHANGED were added in 2.14 and are always synthesized,
 *  never native.
 * @x: the x coordinate of the pointer relative to the surface.
 * @y: the y coordinate of the pointer relative to the surface.
 * @detail: the kind of crossing that happened (%SIT_NOTIFY_INFERIOR,
 *  %SIT_NOTIFY_ANCESTOR, %SIT_NOTIFY_VIRTUAL, %SIT_NOTIFY_NONLINEAR or
 *  %SIT_NOTIFY_NONLINEAR_VIRTUAL).
 * @focus: %TRUE if @surface is the focus surface or an inferior.
 * @child_surface: the surface that was entered or left.
 *
 * Generated when the pointer enters or leaves a surface.
 */
struct _SitCrossingEvent
{
  SitEvent parent_instance;

  SitModifierType state;
  SitCrossingMode mode;
  double x;
  double y;
  SitNotifyType detail;
  gboolean focus;
  SitSurface *child_surface;
};

/*
 * SitFocusEvent:
 * @in: %TRUE if the surface has gained the keyboard focus, %FALSE if
 *   it has lost the focus.
 * @mode: the crossing mode
 * @detail: the kind of crossing that happened
 *
 * Describes a change of keyboard focus.
 */
struct _SitFocusEvent
{
  SitEvent parent_instance;

  gboolean focus_in;
};

/*
 * SitProximityEvent:
 * @tool: the `SitDeviceTool` associated to the event
 *
 * A proximity event indicates that a tool of a graphic tablet, or similar
 * devices that report proximity, has moved in or out of contact with the
 * tablet, or perhaps that the user’s finger has moved in or out of contact
 * with a touch screen.
 */
struct _SitProximityEvent
{
  SitEvent parent_instance;

  SitDeviceTool *tool;
};

/*
 * SitGrabBrokenEvent:
 * @keyboard: %TRUE if a keyboard grab was broken, %FALSE if a pointer
 *   grab was broken
 * @implicit: %TRUE if the broken grab was implicit
 * @grab_surface: If this event is caused by another grab in the same
 *   application, @grab_surface contains the new grab surface. Otherwise
 *   @grab_surface is %NULL.
 *
 * Generated when a pointer or keyboard grab is broken. On X11, this happens
 * when the grab surface becomes unviewable (i.e. it or one of its ancestors
 * is unmapped), or if the same application grabs the pointer or keyboard
 * again. Note that implicit grabs (which are initiated by button presses)
 * can also cause `SitGrabBrokenEvent` events.
 */
struct _SitGrabBrokenEvent
{
  SitEvent parent_instance;

  gboolean keyboard;
  gboolean implicit;
  SitSurface *grab_surface;
};

/*
 * SitDNDEvent:
 * @drop: the `SitDropOperation` for the current DND operation.
 * @x: the X coordinate of the pointer
 * @y: the Y coordinate of the pointer
 *
 * Generated during DND operations.
 */
struct _SitDNDEvent
{
  SitEvent parent_instance;

  SitDropOperation *drop;
  double x;
  double y;
};

/*
 * SitTouchpadEvent:
 * @state: (type SitModifierType): a bit-mask representing the state of
 *   the modifier keys (e.g. Control, Shift and Alt) and the pointer
 *   buttons. See [flags@Sit.ModifierType]
 * @phase: (type SitTouchpadGesturePhase): the current phase of the gesture
 * @n_fingers: The number of fingers triggering the pinch
 * @time: the time of the event in milliseconds
 * @x: The X coordinate of the pointer
 * @y: The Y coordinate of the pointer
 * @dx: Movement delta in the X axis of the swipe focal point
 * @dy: Movement delta in the Y axis of the swipe focal point
 * @angle_delta: For pinch events, the angle change in radians, negative angles
 *   denote counter-clockwise movements
 * @scale: For pinch events, the current scale, relative to that at the time of
 *   the corresponding %SIT_TOUCHPAD_GESTURE_PHASE_BEGIN event
 *
 * Generated during touchpad gestures.
 */
struct _SitTouchpadEvent
{
  SitEvent parent_instance;

  SitEventSequence *sequence;
  SitModifierType state;
  gint8 phase;
  gint8 n_fingers;
  double x;
  double y;
  double dx;
  double dy;
  double angle_delta;
  double scale;
};

struct _SitPadEvent
{
  SitEvent parent_instance;

  guint group;
  guint mode;
  guint button;
  guint index;
  double value;
};

void sit_event_init_types (void);

SitEvent * sit_button_event_new         (SitEventType     type,
                                         SitSurface      *surface,
                                         SitDevice       *device,
                                         SitDeviceTool   *tool,
                                         guint32          time,
                                         SitModifierType  state,
                                         guint            button,
                                         double           x,
                                         double           y,
                                         double          *axes);

SitEvent * sit_motion_event_new         (SitSurface      *surface,
                                         SitDevice       *device,
                                         SitDeviceTool   *tool,
                                         guint32          time,
                                         SitModifierType  state,
                                         double           x,
                                         double           y,
                                         double          *axes);

SitEvent * sit_crossing_event_new       (SitEventType     type,
                                         SitSurface      *surface,
                                         SitDevice       *device,
                                         guint32          time,
                                         SitModifierType  state,
                                         double           x,
                                         double           y,
                                         SitCrossingMode  mode,
                                         SitNotifyType    notify);

SitEvent * sit_proximity_event_new      (SitEventType     type,
                                         SitSurface      *surface,
                                         SitDevice       *device,
                                         SitDeviceTool   *tool,
                                         guint32          time);

SitEvent * sit_key_event_new            (SitEventType      type,
                                         SitSurface       *surface,
                                         SitDevice        *device,
                                         guint32           time,
                                         guint             keycode,
                                         SitModifierType   modifiers,
                                         gboolean          is_modifier,
                                         SitTranslatedKey *translated,
                                         SitTranslatedKey *no_lock,
                                         char             *compose_sequence);

SitEvent * sit_focus_event_new          (SitSurface      *surface,
                                         SitDevice       *device,
                                         gboolean         focus_in);

SitEvent * sit_delete_event_new         (SitSurface      *surface);

SitEvent * sit_scroll_event_new         (SitSurface                 *surface,
                                         SitDevice                  *device,
                                         SitDeviceTool              *tool,
                                         guint32                     time,
                                         SitModifierType             state,
                                         double                      delta_x,
                                         double                      delta_y,
                                         gboolean                    is_stop,
                                         SitScrollUnit               unit,
                                         SitScrollRelativeDirection  rel_dir);

SitEvent * sit_scroll_event_new_discrete (SitSurface                 *surface,
                                          SitDevice                  *device,
                                          SitDeviceTool              *tool,
                                          guint32                     time,
                                          SitModifierType             state,
                                          SitScrollDirection          direction,
                                          SitScrollRelativeDirection  rel_dir);

SitEvent * sit_scroll_event_new_value120 (SitSurface                 *surface,
                                          SitDevice                  *device,
                                          SitDeviceTool              *tool,
                                          guint32                     time,
                                          SitModifierType             state,
                                          SitScrollDirection          direction,
                                          double                      delta_x,
                                          double                      delta_y,
                                          SitScrollRelativeDirection  rel_dir);

SitEvent * sit_touch_event_new          (SitEventType      type,
                                         SitEventSequence *sequence,
                                         SitSurface       *surface,
                                         SitDevice        *device,
                                         guint32           time,
                                         SitModifierType   state,
                                         double            x,
                                         double            y,
                                         double           *axes,
                                         gboolean          emulating);

SitEvent * sit_touchpad_event_new_swipe (SitSurface              *surface,
                                         SitEventSequence        *sequence,
                                         SitDevice               *device,
                                         guint32                  time,
                                         SitModifierType          state,
                                         SitTouchpadGesturePhase  phase,
                                         double                   x,
                                         double                   y,
                                         int                      n_fingers,
                                         double                   dx,
                                         double                   dy);

SitEvent * sit_touchpad_event_new_pinch (SitSurface              *surface,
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
                                         double                   angle_delta);

SitEvent * sit_touchpad_event_new_hold  (SitSurface              *surface,
                                         SitEventSequence        *sequence,
                                         SitDevice               *device,
                                         guint32                  time,
                                         SitModifierType          state,
                                         SitTouchpadGesturePhase  phase,
                                         double                   x,
                                         double                   y,
                                         int                      n_fingers);

SitEvent * sit_pad_event_new_ring       (SitSurface      *surface,
                                         SitDevice       *device,
                                         guint32          time,
                                         guint            group,
                                         guint            index,
                                         guint            mode,
                                         double           value);

SitEvent * sit_pad_event_new_strip      (SitSurface      *surface,
                                         SitDevice       *device,
                                         guint32          time,
                                         guint            group,
                                         guint            index,
                                         guint            mode,
                                         double           value);

SitEvent * sit_pad_event_new_dial       (SitSurface      *surface,
                                         SitDevice       *device,
                                         guint32          time,
                                         guint            group,
                                         guint            index,
                                         guint            mode,
                                         double           value);

SitEvent * sit_pad_event_new_button     (SitEventType     type,
                                         SitSurface      *surface,
                                         SitDevice       *device,
                                         guint32          time,
                                         guint            group,
                                         guint            button,
                                         guint            mode);

SitEvent * sit_pad_event_new_group_mode (SitSurface      *surface,
                                         SitDevice       *device,
                                         guint32          time,
                                         guint            group,
                                         guint            mode);

SitEvent * sit_dnd_event_new            (SitEventType     type,
                                         SitSurface      *surface,
                                         SitDevice       *device,
                                         SitDropOperation         *drop,
                                         guint32          time,
                                         double           x,
                                         double           y);

SitEvent * sit_grab_broken_event_new    (SitSurface      *surface,
                                         SitDevice       *device,
                                         SitSurface      *grab_surface,
                                         gboolean         implicit);

SitTranslatedKey *      sit_key_event_get_translated_key        (SitEvent *event,
                                                                 gboolean  no_lock);

char *                  sit_key_event_get_compose_sequence      (SitEvent *event);

typedef enum
{
  /* Following flag is set for events on the event queue during
   * translation and cleared afterwards.
   */
  SIT_EVENT_PENDING = 1 << 0,

  /* When we are ready to draw a frame, we pause event delivery,
   * mark all events in the queue with this flag, and deliver
   * only those events until we finish the frame.
   */
  SIT_EVENT_FLUSHED = 1 << 2
} SitEventFlags;

SitEvent* _sit_event_unqueue (SitDisplay *display);

gboolean _sit_event_emit              (SitEvent   *event);
GList*   _sit_event_queue_find_first  (SitDisplay *display);
void     _sit_event_queue_remove_link (SitDisplay *display,
                                       GList      *node);
GList*   _sit_event_queue_append      (SitDisplay *display,
                                       SitEvent   *event);

void     _sit_event_queue_handle_motion_compression (SitDisplay *display);
void     sit_event_queue_handle_scroll_compression  (SitDisplay *display);
void     _sit_event_queue_flush                     (SitDisplay       *display);

double * sit_event_dup_axes (SitEvent *event);

G_END_DECLS

