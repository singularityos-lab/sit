#pragma once

#include "sitfractionalscale-private.h"
#include "sitwaylanddevice.h"
#include "sitwaylandseat.h"

#include <sit/display/sitdeviceprivate.h>
#include <sit/display/sitkeysprivate.h>

#include <xkbcommon/xkbcommon.h>

struct _SitWaylandDevice
{
  SitDevice parent_instance;
};

struct _SitWaylandDeviceClass
{
  SitDeviceClass parent_class;
};

typedef struct _SitWaylandTouchData SitWaylandTouchData;
typedef struct _SitWaylandPointerFrameData SitWaylandPointerFrameData;
typedef struct _SitWaylandPointerData SitWaylandPointerData;
typedef struct _SitWaylandTabletPadGroupData SitWaylandTabletPadGroupData;
typedef struct _SitWaylandTabletPadData SitWaylandTabletPadData;
typedef struct _SitWaylandTabletData SitWaylandTabletData;
typedef struct _SitWaylandTabletToolData SitWaylandTabletToolData;

struct _SitWaylandTouchData
{
  uint32_t id;
  double x;
  double y;
  SitSurface *surface;
  uint32_t touch_down_serial;
  uint32_t initial_touch : 1;
};

struct _SitWaylandPointerFrameData
{
  SitEvent *event;

  /* Specific to the scroll event */
  double delta_x, delta_y;
  int32_t value120_x, value120_y;
  gint8 is_scroll_stop;
  SitScrollRelativeDirection relative_direction;
  enum wl_pointer_axis_source source;
};

struct _SitWaylandPointerData {
  SitSurface *focus;

  double surface_x, surface_y;

  SitModifierType button_modifiers;

  uint32_t time;
  uint32_t enter_serial;
  uint32_t press_serial;

  SitSurface *grab_surface;
  uint32_t grab_time;

  struct wl_surface *pointer_surface;
  struct wp_viewport *pointer_surface_viewport;
  struct wp_cursor_shape_device_v1 *shape_device;

  uint32_t cursor_is_default: 1;
  uint32_t has_cursor_surface : 1;

  uint32_t cursor_shape;

  SitCursor *cursor;
  uint32_t touchpad_event_sequence;

  int32_t cursor_hotspot_x;
  int32_t cursor_hotspot_y;

  SitFractionalScale preferred_scale;
  struct wp_fractional_scale_v1 *fractional_scale;

  /* Accumulated event data for a pointer frame */
  SitWaylandPointerFrameData frame;
};

struct _SitWaylandTabletPadGroupData
{
  SitWaylandTabletPadData *pad;
  struct zwp_tablet_pad_group_v2 *wp_tablet_pad_group;
  GList *rings;
  GList *strips;
  GList *dials;
  GList *buttons;

  uint32_t mode_switch_serial;
  uint32_t n_modes;
  uint32_t current_mode;

  struct {
    uint32_t source;
    gboolean is_stop;
    double value;
  } axis_tmp_info;
};

struct _SitWaylandTabletPadData
{
  SitSeat *seat;
  struct zwp_tablet_pad_v2 *wp_tablet_pad;
  SitDevice *device;

  SitWaylandTabletData *current_tablet;

  uint32_t enter_serial;
  uint32_t n_buttons;
  char *path;

  GList *rings;
  GList *strips;
  GList *dials;
  GList *mode_groups;

  SitSurface *focus;
};

struct _SitWaylandTabletToolData
{
  SitSeat *seat;
  struct zwp_tablet_tool_v2 *wp_tablet_tool;
  struct wp_cursor_shape_device_v1 *shape_device;
  SitAxisFlags axes;
  SitDeviceToolType type;
  uint64_t hardware_serial;
  uint64_t hardware_id_wacom;

  SitDeviceTool *tool;
  SitWaylandTabletData *current_tablet;
};

struct _SitWaylandTabletData
{
  struct zwp_tablet_v2 *wp_tablet;
  char *name;
  char *path;
  uint32_t vid;
  uint32_t pid;
  uint32_t bustype;

  SitDevice *logical_device;
  SitDevice *stylus_device;
  SitSeat *seat;
  SitWaylandPointerData pointer_info;
  GList *events;

  GList *pads;

  SitWaylandTabletToolData *current_tool;

  int axis_indices[SIT_AXIS_LAST];
  double axes[SIT_AXIS_LAST];
};

struct _SitWaylandSeat
{
  SitSeat parent_instance;

  uint32_t id;
  struct wl_seat *wl_seat;
  struct wl_pointer *wl_pointer;
  struct wl_keyboard *wl_keyboard;
  struct wl_touch *wl_touch;
  struct zwp_pointer_gesture_swipe_v1 *wp_pointer_gesture_swipe;
  struct zwp_pointer_gesture_pinch_v1 *wp_pointer_gesture_pinch;
  struct zwp_pointer_gesture_hold_v1 *wp_pointer_gesture_hold;
  struct zwp_tablet_seat_v2 *wp_tablet_seat;

  SitDisplay *display;

  SitDevice *logical_pointer;
  SitDevice *logical_keyboard;
  SitDevice *pointer;
  SitDevice *wheel_scrolling;
  SitDevice *finger_scrolling;
  SitDevice *continuous_scrolling;
  SitDevice *keyboard;
  SitDevice *logical_touch;
  SitDevice *touch;
  SitCursor *cursor;
  SitKeymap *keymap;

  GHashTable *touches;
  GList *tablets;
  GList *tablet_tools;
  GList *tablet_pads;

  SitWaylandPointerData pointer_info;
  SitWaylandPointerData touch_info;

  uint32_t latest_touch_down_serial;

  SitModifierType key_modifiers;
  SitSurface *keyboard_focus;
  SitSurface *grab_surface;
  uint32_t grab_time;
  gboolean have_server_repeat;
  uint32_t server_repeat_rate;
  uint32_t server_repeat_delay;

  struct wl_data_offer *pending_offer;
  SitContentFormatsBuilder *pending_builder;
  SitDragAction pending_source_actions;
  SitDragAction pending_action;

  struct wl_callback *repeat_callback;
  uint32_t repeat_timer;
  uint32_t repeat_key;
  uint32_t repeat_count;
  int64_t repeat_deadline;
  uint32_t keyboard_time;
  uint32_t keyboard_key_serial;

  SitClipboard *clipboard;
  SitClipboard *primary_clipboard;
  struct wl_data_device *data_device;
  SitDragOperation *drag;
  SitDropOperation *drop;

  /* Some tracking on gesture events */
  uint32_t gesture_n_fingers;
  double gesture_scale;

  SitCursor *grab_cursor;
};

#define SIT_TYPE_WAYLAND_DEVICE_PAD (sit_wayland_device_pad_get_type ())
GType sit_wayland_device_pad_get_type (void);

SitWaylandPointerData * sit_wayland_device_get_pointer (SitWaylandDevice *wayland_device);

void sit_wayland_device_set_pointer (SitWaylandDevice      *wayland_device,
                                     SitWaylandPointerData *pointer);

SitWaylandTouchData * sit_wayland_device_get_emulating_touch (SitWaylandDevice *wayland_device);

void sit_wayland_device_set_emulating_touch (SitWaylandDevice    *wayland_device,
                                             SitWaylandTouchData *touch);

void sit_wayland_device_query_state (SitDevice        *device,
                                     SitSurface       *surface,
                                     double           *win_x,
                                     double           *win_y,
                                     SitModifierType  *mask);

void sit_wayland_device_pad_set_feedback (SitDevice           *device,
                                          SitDevicePadFeature  feature,
                                          uint32_t             feature_idx,
                                          const char          *label);

SitWaylandTabletPadData * sit_wayland_seat_find_pad (SitWaylandSeat *seat,
                                                     SitDevice      *device);

SitWaylandTabletData * sit_wayland_seat_find_tablet (SitWaylandSeat *seat,
                                                     SitDevice      *device);

SitWaylandTouchData * sit_wayland_seat_get_touch (SitWaylandSeat *seat,
                                                  uint32_t        id);

void sit_wayland_device_maybe_emit_grab_crossing (SitDevice  *device,
                                                  SitSurface *window,
                                                  uint32_t    time);

SitSurface * sit_wayland_device_maybe_emit_ungrab_crossing (SitDevice *device,
                                                            uint32_t   time_);

void sit_wayland_device_update_surface_cursor (SitDevice *device);

SitModifierType sit_wayland_device_get_modifiers (SitDevice *device);

SitKeymap *_sit_wayland_device_get_keymap (SitDevice *device);

SitSurface * sit_wayland_device_get_focus (SitDevice *device);

struct wl_data_device * sit_wayland_device_get_data_device (SitDevice *sit_device);
void sit_wayland_device_set_selection (SitDevice             *sit_device,
                                       struct wl_data_source *source);

SitDragOperation* sit_wayland_device_get_drop_context (SitDevice *sit_device);

void sit_wayland_device_unset_touch_grab (SitDevice        *device,
                                          SitEventSequence *sequence);

