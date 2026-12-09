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

#include "sitwaylanddevice.h"
#include "sitdevice-wayland-private.h"

#include "tablet-v2-client-protocol.h"

#include <sit/display/sitdevicepadprivate.h>

typedef struct _SitWaylandDevicePad SitWaylandDevicePad;
typedef struct _SitWaylandDevicePadClass SitWaylandDevicePadClass;

struct _SitWaylandDevicePad
{
  SitWaylandDevice parent_instance;
};

struct _SitWaylandDevicePadClass
{
  SitWaylandDeviceClass parent_class;
};

static void sit_wayland_device_pad_iface_init (SitDevicePadInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitWaylandDevicePad, sit_wayland_device_pad,
                         SIT_TYPE_WAYLAND_DEVICE,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_DEVICE_PAD,
                                                sit_wayland_device_pad_iface_init))

static int
sit_wayland_device_pad_get_n_groups (SitDevicePad *pad)
{
  SitSeat *seat = sit_device_get_seat (SIT_DEVICE (pad));
  SitWaylandTabletPadData *data;

  data = sit_wayland_seat_find_pad (SIT_WAYLAND_SEAT (seat),
                                    SIT_DEVICE (pad));
#ifdef G_DISABLE_ASSERT
  if (data == NULL)
    return 0;
#else
  g_assert (data != NULL);
#endif

  return g_list_length (data->mode_groups);
}

static int
sit_wayland_device_pad_get_group_n_modes (SitDevicePad *pad,
                                          int           n_group)
{
  SitSeat *seat = sit_device_get_seat (SIT_DEVICE (pad));
  SitWaylandTabletPadGroupData *group;
  SitWaylandTabletPadData *data;

  data = sit_wayland_seat_find_pad (SIT_WAYLAND_SEAT (seat),
                                    SIT_DEVICE (pad));
#ifdef G_DISABLE_ASSERT
  if (data == NULL)
    return 0;
#else
  g_assert (data != NULL);
#endif

  group = g_list_nth_data (data->mode_groups, n_group);
  if (!group)
    return -1;

  return group->n_modes;
}

static int
sit_wayland_device_pad_get_n_features (SitDevicePad        *pad,
                                       SitDevicePadFeature  feature)
{
  SitSeat *seat = sit_device_get_seat (SIT_DEVICE (pad));
  SitWaylandTabletPadData *data;

  data = sit_wayland_seat_find_pad (SIT_WAYLAND_SEAT (seat),
                                    SIT_DEVICE (pad));
  g_assert (data != NULL);

  switch (feature)
    {
    case SIT_DEVICE_PAD_FEATURE_BUTTON:
      return data->n_buttons;
    case SIT_DEVICE_PAD_FEATURE_RING:
      return g_list_length (data->rings);
    case SIT_DEVICE_PAD_FEATURE_STRIP:
      return g_list_length (data->strips);
    default:
      return -1;
    }
}

static int
sit_wayland_device_pad_get_feature_group (SitDevicePad        *pad,
                                          SitDevicePadFeature  feature,
                                          int                  idx)
{
  SitSeat *seat = sit_device_get_seat (SIT_DEVICE (pad));
  SitWaylandTabletPadGroupData *group;
  SitWaylandTabletPadData *data;
  GList *l;
  int i;

  data = sit_wayland_seat_find_pad (SIT_WAYLAND_SEAT (seat),
                                    SIT_DEVICE (pad));
#ifdef G_DISABLE_ASSERT
  if (data == NULL)
    return -1;
#else
  g_assert (data != NULL);
#endif

  for (l = data->mode_groups, i = 0; l; l = l->next, i++)
    {
      group = l->data;

      switch (feature)
        {
        case SIT_DEVICE_PAD_FEATURE_BUTTON:
          if (g_list_find (group->buttons, GINT_TO_POINTER (idx)))
            return i;
          break;
        case SIT_DEVICE_PAD_FEATURE_RING:
          {
            gpointer ring;

            ring = g_list_nth_data (data->rings, idx);
            if (ring && g_list_find (group->rings, ring))
              return i;
            break;
          }
        case SIT_DEVICE_PAD_FEATURE_STRIP:
          {
            gpointer strip;
            strip = g_list_nth_data (data->strips, idx);
            if (strip && g_list_find (group->strips, strip))
              return i;
            break;
          }
        default:
          break;
        }
    }

  return -1;
}

static void
sit_wayland_device_pad_iface_init (SitDevicePadInterface *iface)
{
  iface->get_n_groups = sit_wayland_device_pad_get_n_groups;
  iface->get_group_n_modes = sit_wayland_device_pad_get_group_n_modes;
  iface->get_n_features = sit_wayland_device_pad_get_n_features;
  iface->get_feature_group = sit_wayland_device_pad_get_feature_group;
}

static void
sit_wayland_device_pad_class_init (SitWaylandDevicePadClass *klass)
{
}

static void
sit_wayland_device_pad_init (SitWaylandDevicePad *pad)
{
}

static SitWaylandTabletPadGroupData *
tablet_pad_lookup_button_group (SitWaylandTabletPadData *pad,
                                uint32_t                 button)
{
  SitWaylandTabletPadGroupData *group;
  GList *l;

  for (l = pad->mode_groups; l; l = l->next)
    {
      group = l->data;

      if (g_list_find (group->buttons, GUINT_TO_POINTER (button)))
        return group;
    }

  return NULL;
}

/*<private>
 * sit_wayland_device_pad_set_feedback:
 * @device: (type SitWaylandDevice): a %SIT_SOURCE_TABLET_PAD device
 * @feature: Feature to set the feedback label for
 * @feature_idx: 0-indexed index of the feature to set the feedback label for
 * @label: Feedback label
 *
 * Sets the feedback label for the given feature/index.
 *
 * This may be used by the compositor to provide user feedback
 * of the actions available/performed.
 */
void
sit_wayland_device_pad_set_feedback (SitDevice           *device,
                                     SitDevicePadFeature  feature,
                                     uint32_t             feature_idx,
                                     const char          *label)
{
  SitWaylandTabletPadData *pad;
  SitWaylandTabletPadGroupData *group;
  SitSeat *seat;

  seat = sit_device_get_seat (device);
  pad = sit_wayland_seat_find_pad (SIT_WAYLAND_SEAT (seat), device);
  if (!pad)
    return;

  if (feature == SIT_DEVICE_PAD_FEATURE_BUTTON)
    {
      group = tablet_pad_lookup_button_group (pad, feature_idx);
      if (!group)
        return;

      zwp_tablet_pad_v2_set_feedback (pad->wp_tablet_pad, feature_idx, label,
                                      group->mode_switch_serial);
    }
  else if (feature == SIT_DEVICE_PAD_FEATURE_RING)
    {
      struct zwp_tablet_pad_ring_v2 *wp_pad_ring;

      wp_pad_ring = g_list_nth_data (pad->rings, feature_idx);
      if (!wp_pad_ring)
        return;

      group = zwp_tablet_pad_ring_v2_get_user_data (wp_pad_ring);
      zwp_tablet_pad_ring_v2_set_feedback (wp_pad_ring, label,
                                           group->mode_switch_serial);

    }
  else if (feature == SIT_DEVICE_PAD_FEATURE_STRIP)
    {
      struct zwp_tablet_pad_strip_v2 *wp_pad_strip;

      wp_pad_strip = g_list_nth_data (pad->strips, feature_idx);
      if (!wp_pad_strip)
        return;

      group = zwp_tablet_pad_strip_v2_get_user_data (wp_pad_strip);
      zwp_tablet_pad_strip_v2_set_feedback (wp_pad_strip, label,
                                            group->mode_switch_serial);
    }
}
