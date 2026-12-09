/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2009 Carlos Garnacho <carlosg@gnome.org>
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

#include <math.h>

#include "sitdeviceprivate.h"
#include "sitdevicetool.h"
#include "sitdisplaydisplayprivate.h"
#include <glib/gi18n-lib.h>
#include "sitkeysprivate.h"

/**
 * SitDevice:
 *
 * Represents an input device, such as a keyboard, mouse or touchpad.
 *
 * See the [class@Sit.Seat] documentation for more information
 * about the various kinds of devices, and their relationships.
 */

typedef struct _SitAxisInfo SitAxisInfo;

struct _SitAxisInfo
{
  SitAxisUse use;
  double min_axis;
  double max_axis;
  double min_value;
  double max_value;
  double resolution;
};

enum {
  CHANGED,
  TOOL_CHANGED,
  LAST_SIGNAL
};

static guint signals [LAST_SIGNAL] = { 0 };


static void sit_device_finalize     (GObject      *object);
static void sit_device_dispose      (GObject      *object);
static void sit_device_set_property (GObject      *object,
                                     guint         prop_id,
                                     const GValue *value,
                                     GParamSpec   *pspec);
static void sit_device_get_property (GObject      *object,
                                     guint         prop_id,
                                     GValue       *value,
                                     GParamSpec   *pspec);


G_DEFINE_ABSTRACT_TYPE (SitDevice, sit_device, G_TYPE_OBJECT)

enum {
  PROP_0,
  PROP_DISPLAY,
  PROP_NAME,
  PROP_SOURCE,
  PROP_HAS_CURSOR,
  PROP_N_AXES,
  PROP_VENDOR_ID,
  PROP_PRODUCT_ID,
  PROP_SEAT,
  PROP_NUM_TOUCHES,
  PROP_TOOL,
  PROP_DIRECTION,
  PROP_HAS_BIDI_LAYOUTS,
  PROP_CAPS_LOCK_STATE,
  PROP_NUM_LOCK_STATE,
  PROP_SCROLL_LOCK_STATE,
  PROP_MODIFIER_STATE,
  PROP_LAYOUT_NAMES,
  PROP_ACTIVE_LAYOUT_INDEX,

  LAST_PROP
};

static GParamSpec *device_props[LAST_PROP] = { NULL, };

static void
sit_device_class_init (SitDeviceClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_device_finalize;
  object_class->dispose = sit_device_dispose;
  object_class->set_property = sit_device_set_property;
  object_class->get_property = sit_device_get_property;

  /**
   * SitDevice:display:
   *
   * The `SitDisplay` the `SitDevice` pertains to.
   */
  device_props[PROP_DISPLAY] =
      g_param_spec_object ("display", NULL, NULL,
                           SIT_TYPE_DISPLAY,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:name:
   *
   * The device name.
   */
  device_props[PROP_NAME] =
      g_param_spec_string ("name", NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY |
                           G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:source:
   *
   * Source type for the device.
   */
  device_props[PROP_SOURCE] =
      g_param_spec_enum ("source", NULL, NULL,
                         SIT_TYPE_INPUT_SOURCE,
                         SIT_SOURCE_MOUSE,
                         G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitDevice:has-cursor:
   *
   * Whether the device is represented by a cursor on the screen.
   */
  device_props[PROP_HAS_CURSOR] =
      g_param_spec_boolean ("has-cursor", NULL, NULL,
                            FALSE,
                            G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY |
                            G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:n-axes:
   *
   * Number of axes in the device.
   */
  device_props[PROP_N_AXES] =
      g_param_spec_uint ("n-axes", NULL, NULL,
                         0, G_MAXUINT,
                         0,
                         G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:vendor-id:
   *
   * Vendor ID of this device.
   *
   * See [method@Sit.Device.get_vendor_id].
   */
  device_props[PROP_VENDOR_ID] =
      g_param_spec_string ("vendor-id", NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY |
                           G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:product-id:
   *
   * Product ID of this device.
   *
   * See [method@Sit.Device.get_product_id].
   */
  device_props[PROP_PRODUCT_ID] =
      g_param_spec_string ("product-id", NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY |
                           G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:seat:
   *
   * `SitSeat` of this device.
   */
  device_props[PROP_SEAT] =
      g_param_spec_object ("seat", NULL, NULL,
                           SIT_TYPE_SEAT,
                           G_PARAM_READWRITE |
                           G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:num-touches:
   *
   * The maximal number of concurrent touches on a touch device.
   *
   * Will be 0 if the device is not a touch device or if the number
   * of touches is unknown.
   */
  device_props[PROP_NUM_TOUCHES] =
      g_param_spec_uint ("num-touches", NULL, NULL,
                         0, G_MAXUINT,
                         0,
                         G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY |
                         G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:tool: (getter get_device_tool)
   *
   * The `SitDeviceTool` that is currently used with this device.
   */
  device_props[PROP_TOOL] =
    g_param_spec_object ("tool", NULL, NULL,
                         SIT_TYPE_DEVICE_TOOL,
                         G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:direction:
   *
   * The direction of the current layout.
   *
   * This is only relevant for keyboard devices.
   */
  device_props[PROP_DIRECTION] =
      g_param_spec_enum ("direction", NULL, NULL,
                         PANGO_TYPE_DIRECTION, PANGO_DIRECTION_NEUTRAL,
                         G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:has-bidi-layouts:
   *
   * Whether the device has both right-to-left and left-to-right layouts.
   *
   * This is only relevant for keyboard devices.
   */
  device_props[PROP_HAS_BIDI_LAYOUTS] =
      g_param_spec_boolean ("has-bidi-layouts", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:caps-lock-state:
   *
   * Whether Caps Lock is on.
   *
   * This is only relevant for keyboard devices.
   */
  device_props[PROP_CAPS_LOCK_STATE] =
      g_param_spec_boolean ("caps-lock-state", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:num-lock-state:
   *
   * Whether Num Lock is on.
   *
   * This is only relevant for keyboard devices.
   */
  device_props[PROP_NUM_LOCK_STATE] =
      g_param_spec_boolean ("num-lock-state", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:scroll-lock-state:
   *
   * Whether Scroll Lock is on.
   *
   * This is only relevant for keyboard devices.
   */
  device_props[PROP_SCROLL_LOCK_STATE] =
      g_param_spec_boolean ("scroll-lock-state", NULL, NULL,
                            FALSE,
                            G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:modifier-state:
   *
   * The current modifier state of the device.
   *
   * This is only relevant for keyboard devices.
   */
  device_props[PROP_MODIFIER_STATE] =
      g_param_spec_flags ("modifier-state", NULL, NULL,
                          SIT_TYPE_MODIFIER_TYPE,
                          SIT_NO_MODIFIER_MASK,
                          G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:active-layout-index:
   *
   * The index of the keyboard active layout of a `SitDevice`.
   *
   * Will be -1 if there is no valid active layout.
   *
   * This is only relevant for keyboard devices.
   *
   * Since: 4.18
   */
  device_props[PROP_ACTIVE_LAYOUT_INDEX] =
      g_param_spec_int ("active-layout-index", NULL, NULL,
                        -1, G_MAXINT, 0,
                        G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * SitDevice:layout-names:
   *
   * The names of the keyboard layouts of a `SitDevice`.
   *
   * This is only relevant for keyboard devices.
   *
   * Since: 4.18
   */
  device_props[PROP_LAYOUT_NAMES] =
      g_param_spec_boxed ("layout-names", NULL, NULL,
                          G_TYPE_STRV,
                          G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, LAST_PROP, device_props);

  /**
   * SitDevice::changed:
   * @device: the `SitDevice`
   *
   * Emitted either when the number of either axes or keys changes.
   *
   * On X11 this will normally happen when the physical device
   * routing events through the logical device changes (for
   * example, user switches from the USB mouse to a tablet); in
   * that case the logical device will change to reflect the axes
   * and keys on the new physical device.
   */
  signals[CHANGED] =
    g_signal_new (g_intern_static_string ("changed"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 0);

  /**
   * SitDevice::tool-changed:
   * @device: the `SitDevice`
   * @tool: The new current tool
   *
   * Emitted on pen/eraser devices whenever tools enter or leave proximity.
   */
  signals[TOOL_CHANGED] =
    g_signal_new (g_intern_static_string ("tool-changed"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  0, NULL, NULL,
                  NULL,
                  G_TYPE_NONE, 1, SIT_TYPE_DEVICE_TOOL);
}

static void
sit_device_init (SitDevice *device)
{
  device->axes = g_array_new (FALSE, TRUE, sizeof (SitAxisInfo));
}

static void
sit_device_finalize (GObject *object)
{
  SitDevice *device = SIT_DEVICE (object);

  if (device->axes)
    {
      g_array_free (device->axes, TRUE);
      device->axes = NULL;
    }

  g_clear_pointer (&device->name, g_free);
  g_clear_pointer (&device->vendor_id, g_free);
  g_clear_pointer (&device->product_id, g_free);

  G_OBJECT_CLASS (sit_device_parent_class)->finalize (object);
}

static void
sit_device_dispose (GObject *object)
{
  SitDevice *device = SIT_DEVICE (object);
  SitDevice *associated = device->associated;

  if (associated)
    _sit_device_remove_physical_device (associated, device);

  if (associated)
    {
      device->associated = NULL;

      if (associated->associated == device)
        _sit_device_set_associated_device (associated, NULL);

      g_object_unref (associated);
    }

  g_clear_object (&device->last_tool);

  G_OBJECT_CLASS (sit_device_parent_class)->dispose (object);
}

static void
sit_device_set_property (GObject      *object,
                         guint         prop_id,
                         const GValue *value,
                         GParamSpec   *pspec)
{
  SitDevice *device = SIT_DEVICE (object);

  switch (prop_id)
    {
    case PROP_DISPLAY:
      device->display = g_value_get_object (value);
      break;
    case PROP_NAME:
      g_free (device->name);

      device->name = g_value_dup_string (value);
      break;
    case PROP_SOURCE:
      device->source = g_value_get_enum (value);
      break;
    case PROP_HAS_CURSOR:
      device->has_cursor = g_value_get_boolean (value);
      break;
    case PROP_VENDOR_ID:
      device->vendor_id = g_value_dup_string (value);
      break;
    case PROP_PRODUCT_ID:
      device->product_id = g_value_dup_string (value);
      break;
    case PROP_SEAT:
      device->seat = g_value_get_object (value);
      break;
    case PROP_NUM_TOUCHES:
      device->num_touches = g_value_get_uint (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_device_get_property (GObject    *object,
                         guint       prop_id,
                         GValue     *value,
                         GParamSpec *pspec)
{
  SitDevice *device = SIT_DEVICE (object);

  switch (prop_id)
    {
    case PROP_DISPLAY:
      g_value_set_object (value, device->display);
      break;
    case PROP_NAME:
      g_value_set_string (value, device->name);
      break;
    case PROP_SOURCE:
      g_value_set_enum (value, device->source);
      break;
    case PROP_HAS_CURSOR:
      g_value_set_boolean (value, device->has_cursor);
      break;
    case PROP_N_AXES:
      g_value_set_uint (value, device->axes->len);
      break;
    case PROP_VENDOR_ID:
      g_value_set_string (value, device->vendor_id);
      break;
    case PROP_PRODUCT_ID:
      g_value_set_string (value, device->product_id);
      break;
    case PROP_SEAT:
      g_value_set_object (value, device->seat);
      break;
    case PROP_NUM_TOUCHES:
      g_value_set_uint (value, device->num_touches);
      break;
    case PROP_TOOL:
      g_value_set_object (value, device->last_tool);
      break;
    case PROP_DIRECTION:
      g_value_set_enum (value, sit_device_get_direction (device));
      break;
    case PROP_HAS_BIDI_LAYOUTS:
      g_value_set_boolean (value, sit_device_has_bidi_layouts (device));
      break;
    case PROP_CAPS_LOCK_STATE:
      g_value_set_boolean (value, sit_device_get_caps_lock_state (device));
      break;
    case PROP_NUM_LOCK_STATE:
      g_value_set_boolean (value, sit_device_get_num_lock_state (device));
      break;
    case PROP_SCROLL_LOCK_STATE:
      g_value_set_boolean (value, sit_device_get_scroll_lock_state (device));
      break;
    case PROP_MODIFIER_STATE:
      g_value_set_flags (value, sit_device_get_modifier_state (device));
      break;
    case PROP_ACTIVE_LAYOUT_INDEX:
      g_value_set_int (value, sit_device_get_active_layout_index (device));
      break;
    case PROP_LAYOUT_NAMES:
      g_value_set_boxed (value, sit_device_get_layout_names (device));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

/**
 * sit_device_get_surface_at_position:
 * @device: pointer `SitDevice` to query info to
 * @win_x: (out) (optional): return location for the X coordinate
 *   of the device location relative to the surface origin
 * @win_y: (out) (optional): return location for the Y coordinate
 *   of the device location relative to the surface origin
 *
 * Obtains the surface underneath @device, returning the location of the
 * device in @win_x and @win_y.
 *
 * Returns %NULL if the surface tree under @device is not known to SIT
 * (for example, belongs to another application).
 *
 * Returns: (nullable) (transfer none): the `SitSurface` under the
 *   device position
 */
SitSurface *
sit_device_get_surface_at_position (SitDevice *device,
                                    double    *win_x,
                                    double    *win_y)
{
  double tmp_x, tmp_y;
  SitSurface *surface;

  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);
  g_return_val_if_fail (device->source != SIT_SOURCE_KEYBOARD, NULL);

  surface = _sit_device_surface_at_position (device, &tmp_x, &tmp_y, NULL);

  if (win_x)
    *win_x = tmp_x;
  if (win_y)
    *win_y = tmp_y;

  return surface;
}

/**
 * sit_device_get_name:
 * @device: a SitDevice`
 *
 * The name of the device, suitable for showing in a user interface.
 *
 * Returns: a name
 */
const char *
sit_device_get_name (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);

  return device->name;
}

/**
 * sit_device_get_has_cursor:
 * @device: a `SitDevice`
 *
 * Determines whether the pointer follows device motion.
 *
 * This is not meaningful for keyboard devices, which
 * don't have a pointer.
 *
 * Returns: %TRUE if the pointer follows device motion
 */
gboolean
sit_device_get_has_cursor (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), FALSE);

  return device->has_cursor;
}

/**
 * sit_device_get_source:
 * @device: a `SitDevice`
 *
 * Determines the type of the device.
 *
 * Returns: a `SitInputSource`
 */
SitInputSource
sit_device_get_source (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), 0);

  return device->source;
}

/**
 * sit_device_get_axis_use:
 * @device: a pointer `SitDevice`
 * @index_: the index of the axi.
 *
 * Returns the axis use for @index_.
 *
 * Returns: a `SitAxisUse` specifying how the axis is used.
 */
SitAxisUse
sit_device_get_axis_use (SitDevice *device,
                         guint      index_)
{
  SitAxisInfo *info;

  g_return_val_if_fail (SIT_IS_DEVICE (device), SIT_AXIS_IGNORE);
  g_return_val_if_fail (device->source != SIT_SOURCE_KEYBOARD, SIT_AXIS_IGNORE);
  g_return_val_if_fail (index_ < device->axes->len, SIT_AXIS_IGNORE);

  info = &g_array_index (device->axes, SitAxisInfo, index_);

  return info->use;
}

/**
 * sit_device_get_display:
 * @device: a `SitDevice`
 *
 * Returns the `SitDisplay` to which @device pertains.
 *
 * Returns: (transfer none): a `SitDisplay`
 */
SitDisplay *
sit_device_get_display (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);

  return device->display;
}

void
_sit_device_set_associated_device (SitDevice *device,
                                   SitDevice *associated)
{
  g_return_if_fail (SIT_IS_DEVICE (device));
  g_return_if_fail (associated == NULL || SIT_IS_DEVICE (associated));

  g_set_object (&device->associated, associated);
}

/*
 * sit_device_list_physical_devices:
 * @device: a logical `SitDevice`
 *
 * Returns the list of physical devices attached to the given logical
 * `SitDevice`.
 *
 * Returns: (nullable) (transfer container) (element-type SitDevice):
 *   the list of physical devices attached to a logical `SitDevice`
 */
GList *
sit_device_list_physical_devices (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);

  return g_list_copy (device->physical_devices);
}

void
_sit_device_add_physical_device (SitDevice *device,
                                 SitDevice *physical)
{
  if (!g_list_find (device->physical_devices, physical))
    device->physical_devices = g_list_prepend (device->physical_devices, physical);
}

void
_sit_device_remove_physical_device (SitDevice *device,
                                    SitDevice *physical)
{
  GList *elem;

  elem = g_list_find (device->physical_devices, physical);
  if (elem == NULL)
    return;

  device->physical_devices = g_list_delete_link (device->physical_devices, elem);
}

/*
 * sit_device_get_n_axes:
 * @device: a pointer `SitDevice`
 *
 * Returns the number of axes the device currently has.
 *
 * Returns: the number of axes.
 */
int
sit_device_get_n_axes (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), 0);
  g_return_val_if_fail (device->source != SIT_SOURCE_KEYBOARD, 0);

  return device->axes->len;
}

/*
 * sit_device_get_axis: (skip)
 * @device: a `SitDevice`
 * @axes: (array): pointer to an array of axes
 * @use: the use to look for
 * @value: (out): location to store the found value
 *
 * Interprets an array of `double` as axis values and get the value
 * for a given axis use.
 *
 * Returns: %TRUE if the given axis use was found, otherwise %FALSE
 */
gboolean
sit_device_get_axis (SitDevice  *device,
                     double     *axes,
                     SitAxisUse  use,
                     double     *value)
{
  int i;

  g_return_val_if_fail (SIT_IS_DEVICE (device), FALSE);
  g_return_val_if_fail (device->source != SIT_SOURCE_KEYBOARD, FALSE);

  if (axes == NULL)
    return FALSE;

  g_return_val_if_fail (device->axes != NULL, FALSE);

  for (i = 0; i < device->axes->len; i++)
    {
      SitAxisInfo axis_info;

      axis_info = g_array_index (device->axes, SitAxisInfo, i);

      if (axis_info.use != use)
        continue;

      if (value)
        *value = axes[i];

      return TRUE;
    }

  return FALSE;
}

static SitEventMask
get_native_grab_event_mask (SitEventMask grab_mask)
{
  /* Similar to the above but for pointer events only */
  return
    SIT_POINTER_MOTION_MASK |
    SIT_BUTTON_PRESS_MASK | SIT_BUTTON_RELEASE_MASK |
    SIT_ENTER_NOTIFY_MASK | SIT_LEAVE_NOTIFY_MASK |
    SIT_SCROLL_MASK |
    (grab_mask &
     ~(SIT_BUTTON_MOTION_MASK |
       SIT_BUTTON1_MOTION_MASK |
       SIT_BUTTON2_MOTION_MASK |
       SIT_BUTTON3_MOTION_MASK));
}

SitGrabStatus
sit_device_grab (SitDevice        *device,
                 SitSurface       *surface,
                 gboolean          owner_events,
                 SitEventMask      event_mask,
                 SitCursor        *cursor,
                 guint32           time_)
{
  SitGrabStatus res;

  g_return_val_if_fail (SIT_IS_DEVICE (device), SIT_GRAB_FAILED);
  g_return_val_if_fail (SIT_IS_SURFACE (surface), SIT_GRAB_FAILED);
  g_return_val_if_fail (sit_surface_get_display (surface) == sit_device_get_display (device), SIT_GRAB_FAILED);

  if (SIT_SURFACE_DESTROYED (surface))
    return SIT_GRAB_NOT_VIEWABLE;

  res = SIT_DEVICE_GET_CLASS (device)->grab (device,
                                             surface,
                                             owner_events,
                                             get_native_grab_event_mask (event_mask),
                                             NULL,
                                             cursor,
                                             time_);

  if (res == SIT_GRAB_SUCCESS)
    {
      SitDisplay *display;
      gulong serial;

      display = sit_surface_get_display (surface);
      serial = _sit_display_get_next_serial (display);

      _sit_display_add_device_grab (display,
                                    device,
                                    surface,
                                    owner_events,
                                    event_mask,
                                    serial,
                                    time_,
                                    FALSE);
    }

  return res;
}

void
sit_device_ungrab (SitDevice  *device,
                   guint32     time_)
{
  g_return_if_fail (SIT_IS_DEVICE (device));

  SIT_DEVICE_GET_CLASS (device)->ungrab (device, time_);
}

/* Private API */
void
_sit_device_reset_axes (SitDevice *device)
{
  int i;

  for (i = device->axes->len - 1; i >= 0; i--)
    g_array_remove_index (device->axes, i);

  g_object_notify_by_pspec (G_OBJECT (device), device_props[PROP_N_AXES]);
}

guint
_sit_device_add_axis (SitDevice   *device,
                      SitAxisUse   use,
                      double       min_value,
                      double       max_value,
                      double       resolution)
{
  SitAxisInfo axis_info;
  guint pos;

  axis_info.use = use;
  axis_info.min_value = min_value;
  axis_info.max_value = max_value;
  axis_info.resolution = resolution;

  switch ((guint) use)
    {
    case SIT_AXIS_X:
    case SIT_AXIS_Y:
      axis_info.min_axis = 0;
      axis_info.max_axis = 0;
      break;
    case SIT_AXIS_XTILT:
    case SIT_AXIS_YTILT:
      axis_info.min_axis = -1;
      axis_info.max_axis = 1;
      break;
    default:
      axis_info.min_axis = 0;
      axis_info.max_axis = 1;
      break;
    }

  device->axes = g_array_append_val (device->axes, axis_info);
  pos = device->axes->len - 1;

  g_object_notify_by_pspec (G_OBJECT (device), device_props[PROP_N_AXES]);

  return pos;
}

void
_sit_device_get_axis_info (SitDevice   *device,
                           guint        index_,
                           SitAxisUse   *use,
                           double       *min_value,
                           double       *max_value,
                           double       *resolution)
{
  SitAxisInfo *info;

  g_return_if_fail (SIT_IS_DEVICE (device));
  g_return_if_fail (index_ < device->axes->len);

  info = &g_array_index (device->axes, SitAxisInfo, index_);

  *use = info->use;
  *min_value = info->min_value;
  *max_value = info->max_value;
  *resolution = info->resolution;
}

static SitAxisInfo *
find_axis_info (GArray     *array,
                SitAxisUse  use)
{
  SitAxisInfo *info;
  int i;

  for (i = 0; i < SIT_AXIS_LAST; i++)
    {
      info = &g_array_index (array, SitAxisInfo, i);

      if (info->use == use)
        return info;
    }

  return NULL;
}

gboolean
_sit_device_translate_surface_coord (SitDevice *device,
                                     SitSurface *surface,
                                     guint      index_,
                                     double     value,
                                     double    *axis_value)
{
  SitAxisInfo axis_info;
  SitAxisInfo *axis_info_x, *axis_info_y;
  double device_width, device_height;
  double x_offset, y_offset;
  double x_scale, y_scale;
  double x_min, y_min;
  double x_resolution, y_resolution;
  double device_aspect;
  int surface_width, surface_height;

  if (index_ >= device->axes->len)
    return FALSE;

  axis_info = g_array_index (device->axes, SitAxisInfo, index_);

  if (axis_info.use != SIT_AXIS_X &&
      axis_info.use != SIT_AXIS_Y)
    return FALSE;

  if (axis_info.use == SIT_AXIS_X)
    {
      axis_info_x = &axis_info;
      axis_info_y = find_axis_info (device->axes, SIT_AXIS_Y);
      if (axis_info_y == NULL)
        return FALSE;
    }
  else
    {
      axis_info_x = find_axis_info (device->axes, SIT_AXIS_X);
      axis_info_y = &axis_info;
      if (axis_info_x == NULL)
        return FALSE;
    }

  device_width = axis_info_x->max_value - axis_info_x->min_value;
  device_height = axis_info_y->max_value - axis_info_y->min_value;

  x_min = axis_info_x->min_value;
  y_min = axis_info_y->min_value;

  surface_width = sit_surface_get_width (surface);
  surface_height = sit_surface_get_height (surface);

  x_resolution = axis_info_x->resolution;
  y_resolution = axis_info_y->resolution;

  /*
   * Some drivers incorrectly report the resolution of the device
   * as zero (in particular linuxwacom < 0.5.3 with usb tablets).
   * This causes the device_aspect to become NaN and totally
   * breaks windowed mode.  If this is the case, the best we can
   * do is to assume the resolution is non-zero is equal in both
   * directions (which is true for many devices).  The absolute
   * value of the resolution doesn't matter since we only use the
   * ratio.
   */
  if (x_resolution == 0 || y_resolution == 0)
    {
      x_resolution = 1;
      y_resolution = 1;
    }

  device_aspect = (device_height * y_resolution) /
    (device_width * x_resolution);

  if (device_aspect * surface_width >= surface_height)
    {
      /* device taller than surface */
      x_scale = surface_width / device_width;
      y_scale = (x_scale * x_resolution) / y_resolution;

      x_offset = 0;
      y_offset = - (device_height * y_scale - surface_height) / 2;
    }
  else
    {
      /* surface taller than device */
      y_scale = surface_height / device_height;
      x_scale = (y_scale * y_resolution) / x_resolution;

      y_offset = 0;
      x_offset = - (device_width * x_scale - surface_width) / 2;
    }

  if (axis_value)
    {
      if (axis_info.use == SIT_AXIS_X)
        *axis_value = x_offset + x_scale * (value - x_min);
      else
        *axis_value = y_offset + y_scale * (value - y_min);
    }

  return TRUE;
}

gboolean
_sit_device_translate_screen_coord (SitDevice *device,
                                    SitSurface *surface,
                                    double     surface_root_x,
                                    double     surface_root_y,
                                    double     screen_width,
                                    double     screen_height,
                                    guint      index_,
                                    double     value,
                                    double    *axis_value)
{
  SitAxisInfo axis_info;
  double axis_width, scale, offset;

  if (index_ >= device->axes->len)
    return FALSE;

  axis_info = g_array_index (device->axes, SitAxisInfo, index_);

  if (axis_info.use != SIT_AXIS_X &&
      axis_info.use != SIT_AXIS_Y)
    return FALSE;

  axis_width = axis_info.max_value - axis_info.min_value;

  if (axis_info.use == SIT_AXIS_X)
    {
      if (axis_width > 0)
        scale = screen_width / axis_width;
      else
        scale = 1;

      offset = - surface_root_x;
    }
  else
    {
      if (axis_width > 0)
        scale = screen_height / axis_width;
      else
        scale = 1;

      offset = - surface_root_y;
    }

  if (axis_value)
    *axis_value = offset + scale * (value - axis_info.min_value);

  return TRUE;
}

gboolean
_sit_device_translate_axis (SitDevice *device,
                            guint      index_,
                            double     value,
                            double    *axis_value)
{
  SitAxisInfo axis_info;
  double axis_width, out;

  if (index_ >= device->axes->len)
    return FALSE;

  axis_info = g_array_index (device->axes, SitAxisInfo, index_);

  if (axis_info.use == SIT_AXIS_X ||
      axis_info.use == SIT_AXIS_Y)
    return FALSE;

  axis_width = axis_info.max_value - axis_info.min_value;
  out = (axis_info.max_axis * (value - axis_info.min_value) +
         axis_info.min_axis * (axis_info.max_value - value)) / axis_width;

  if (axis_value)
    *axis_value = out;

  return TRUE;
}

SitSurface *
_sit_device_surface_at_position (SitDevice       *device,
                                 double          *win_x,
                                 double          *win_y,
                                 SitModifierType *mask)
{
  return SIT_DEVICE_GET_CLASS (device)->surface_at_position (device,
                                                             win_x,
                                                             win_y,
                                                             mask);
}

/**
 * sit_device_get_vendor_id:
 * @device: a physical `SitDevice`
 *
 * Returns the vendor ID of this device.
 *
 * This ID is retrieved from the device, and does not change.
 *
 * This function, together with [method@Sit.Device.get_product_id],
 * can be used to eg. compose `GSettings` paths to store settings
 * for this device.
 *
 * ```c
 *  static GSettings *
 *  get_device_settings (SitDevice *device)
 *  {
 *    const char *vendor, *product;
 *    GSettings *settings;
 *    SitDevice *device;
 *    char *path;
 *
 *    vendor = sit_device_get_vendor_id (device);
 *    product = sit_device_get_product_id (device);
 *
 *    path = g_strdup_printf ("/org/example/app/devices/%s:%s/", vendor, product);
 *    settings = g_settings_new_with_path (DEVICE_SCHEMA, path);
 *    g_free (path);
 *
 *    return settings;
 *  }
 * ```
 *
 * Returns: (nullable): the vendor ID
 */
const char *
sit_device_get_vendor_id (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);

  return device->vendor_id;
}

/**
 * sit_device_get_product_id:
 * @device: a physical `SitDevice`
 *
 * Returns the product ID of this device.
 *
 * This ID is retrieved from the device, and does not change.
 * See [method@Sit.Device.get_vendor_id] for more information.
 *
 * Returns: (nullable): the product ID
 */
const char *
sit_device_get_product_id (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);

  return device->product_id;
}

void
sit_device_set_seat (SitDevice *device,
                     SitSeat   *seat)
{
  g_return_if_fail (SIT_IS_DEVICE (device));
  g_return_if_fail (!seat || SIT_IS_SEAT (seat));

  if (device->seat == seat)
    return;

  device->seat = seat;
  g_object_notify (G_OBJECT (device), "seat");
}

/**
 * sit_device_get_seat:
 * @device: A `SitDevice`
 *
 * Returns the `SitSeat` the device belongs to.
 *
 * Returns: (transfer none): a `SitSeat`
 */
SitSeat *
sit_device_get_seat (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);

  return device->seat;
}

void
sit_device_update_tool (SitDevice     *device,
                        SitDeviceTool *tool)
{
  g_return_if_fail (SIT_IS_DEVICE (device));

  if (g_set_object (&device->last_tool, tool))
    {
      g_object_notify (G_OBJECT (device), "tool");
      g_signal_emit (device, signals[TOOL_CHANGED], 0, tool);
    }
}

/**
 * sit_device_get_num_touches:
 * @device: a `SitDevice`
 *
 * Retrieves the number of touch points associated to @device.
 *
 * Returns: the number of touch points
 */
guint
sit_device_get_num_touches (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), 0);

  return device->num_touches;
}

/**
 * sit_device_get_device_tool: (get-property tool)
 * @device: a `SitDevice`
 *
 * Retrieves the current tool for @device.
 *
 * Returns: (transfer none) (nullable): the `SitDeviceTool`
 */
SitDeviceTool *
sit_device_get_device_tool (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), NULL);

  return device->last_tool;
}

/**
 * sit_device_get_caps_lock_state:
 * @device: a `SitDevice`
 *
 * Retrieves whether the Caps Lock modifier of the keyboard is locked.
 *
 * This is only relevant for keyboard devices.
 *
 * Returns: %TRUE if Caps Lock is on for @device
 */
gboolean
sit_device_get_caps_lock_state (SitDevice *device)
{
  SitKeymap *keymap = sit_display_get_keymap (device->display);

  if (device->source == SIT_SOURCE_KEYBOARD)
    return sit_keymap_get_caps_lock_state (keymap);

  return FALSE;
}

/**
 * sit_device_get_num_lock_state:
 * @device: a ``SitDevice`
 *
 * Retrieves whether the Num Lock modifier of the keyboard is locked.
 *
 * This is only relevant for keyboard devices.
 *
 * Returns: %TRUE if Num Lock is on for @device
 */
gboolean
sit_device_get_num_lock_state (SitDevice *device)
{
  SitKeymap *keymap = sit_display_get_keymap (device->display);

  if (device->source == SIT_SOURCE_KEYBOARD)
    return sit_keymap_get_num_lock_state (keymap);

  return FALSE;
}

/**
 * sit_device_get_scroll_lock_state:
 * @device: a `SitDevice`
 *
 * Retrieves whether the Scroll Lock modifier of the keyboard is locked.
 *
 * This is only relevant for keyboard devices.
 *
 * Returns: %TRUE if Scroll Lock is on for @device
 */
gboolean
sit_device_get_scroll_lock_state (SitDevice *device)
{
  SitKeymap *keymap = sit_display_get_keymap (device->display);

  if (device->source == SIT_SOURCE_KEYBOARD)
    return sit_keymap_get_scroll_lock_state (keymap);

  return FALSE;
}

/**
 * sit_device_get_modifier_state:
 * @device: a `SitDevice`
 *
 * Retrieves the current modifier state of the keyboard.
 *
 * This is only relevant for keyboard devices.
 *
 * Returns: the current modifier state
 */
SitModifierType
sit_device_get_modifier_state (SitDevice *device)
{
  SitKeymap *keymap = sit_display_get_keymap (device->display);

  if (device->source == SIT_SOURCE_KEYBOARD)
    return sit_keymap_get_modifier_state (keymap);

  return 0;
}

/**
 * sit_device_get_active_layout_index:
 * @device: a `SitDevice`
 *
 * Retrieves the index of the active layout of the keyboard.
 *
 * If there is no valid active layout for the `SitDevice`, this function will
 * return -1;
 *
 * This is only relevant for keyboard devices.
 *
 * Returns: The layout index of the active layout or -1.
 *
 * Since: 4.18
 */
gint
sit_device_get_active_layout_index (SitDevice *device)
{
  SitKeymap *keymap = sit_display_get_keymap (device->display);

  if (device->source == SIT_SOURCE_KEYBOARD)
    return sit_keymap_get_active_layout_index (keymap);

  return -1;
}

/**
 * sit_device_get_layout_names:
 * @device: a `SitDevice`
 *
 * Retrieves the names of the layouts of the keyboard.
 *
 * This is only relevant for keyboard devices.
 *
 * Returns: (transfer full) (nullable) (array zero-terminated=1):
 *   %NULL-terminated array of strings of layouts,
 *
 * Since: 4.18
 */
char **
sit_device_get_layout_names (SitDevice *device)
{
  SitKeymap *keymap = sit_display_get_keymap (device->display);

  if (device->source == SIT_SOURCE_KEYBOARD)
    return sit_keymap_get_layout_names (keymap);

  return NULL;
}

/**
 * sit_device_get_direction:
 * @device: a `SitDevice`
 *
 * Returns the direction of effective layout of the keyboard.
 *
 * This is only relevant for keyboard devices.
 *
 * The direction of a layout is the direction of the majority
 * of its symbols. See [func@Pango.unichar_direction].
 *
 * Returns: %PANGO_DIRECTION_LTR or %PANGO_DIRECTION_RTL
 *   if it can determine the direction. %PANGO_DIRECTION_NEUTRAL
 *   otherwise
 */
PangoDirection
sit_device_get_direction (SitDevice *device)
{
  SitKeymap *keymap = sit_display_get_keymap (device->display);

  if (device->source == SIT_SOURCE_KEYBOARD)
    return sit_keymap_get_direction (keymap);

  return PANGO_DIRECTION_NEUTRAL;
}

/**
 * sit_device_has_bidi_layouts:
 * @device: a `SitDevice`
 *
 * Determines if layouts for both right-to-left and
 * left-to-right languages are in use on the keyboard.
 *
 * This is only relevant for keyboard devices.
 *
 * Returns: %TRUE if there are layouts with both directions, %FALSE otherwise
 */
gboolean
sit_device_has_bidi_layouts (SitDevice *device)
{
  SitKeymap *keymap = sit_display_get_keymap (device->display);

  if (device->source == SIT_SOURCE_KEYBOARD)
    return sit_keymap_have_bidi_layouts (keymap);

  return FALSE;
}

void
sit_device_set_timestamp (SitDevice *device,
                          guint32    timestamp)
{
  device->timestamp = timestamp;
}

/**
 * sit_device_get_timestamp:
 * @device: a `SitDevice`
 *
 * Returns the timestamp of the last activity for this device.
 *
 * In practice, this means the timestamp of the last event that was
 * received from the OS for this device. (SIT may occasionally produce
 * events for a device that are not received from the OS, and will not
 * update the timestamp).
 *
 * Returns: the timestamp of the last activity for this device
 *
 * Since: 4.2
 */
guint32
sit_device_get_timestamp (SitDevice *device)
{
  g_return_val_if_fail (SIT_IS_DEVICE (device), SIT_CURRENT_TIME);

  return device->timestamp;
}
