/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2016 Red Hat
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
 *
 * Author: Carlos Garnacho <carlosg@gnome.org>
 */

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_DEVICE_PAD         (sit_device_pad_get_type ())
#define SIT_DEVICE_PAD(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_DEVICE_PAD, SitDevicePad))
#define SIT_IS_DEVICE_PAD(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_DEVICE_PAD))

typedef struct _SitDevicePad SitDevicePad;
typedef struct _SitDevicePadInterface SitDevicePadInterface;

/**
 * SitDevicePadFeature:
 * @SIT_DEVICE_PAD_FEATURE_BUTTON: a button
 * @SIT_DEVICE_PAD_FEATURE_RING: a ring-shaped interactive area
 * @SIT_DEVICE_PAD_FEATURE_STRIP: a straight interactive area
 *
 * A pad feature.
 */
typedef enum {
  SIT_DEVICE_PAD_FEATURE_BUTTON,
  SIT_DEVICE_PAD_FEATURE_RING,
  SIT_DEVICE_PAD_FEATURE_STRIP
} SitDevicePadFeature;

SIT_AVAILABLE_IN_ALL
GType sit_device_pad_get_type          (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
int   sit_device_pad_get_n_groups      (SitDevicePad *pad);

SIT_AVAILABLE_IN_ALL
int   sit_device_pad_get_group_n_modes (SitDevicePad *pad,
                                        int           group_idx);

SIT_AVAILABLE_IN_ALL
int   sit_device_pad_get_n_features    (SitDevicePad        *pad,
                                        SitDevicePadFeature  feature);

SIT_AVAILABLE_IN_ALL
int   sit_device_pad_get_feature_group (SitDevicePad        *pad,
                                        SitDevicePadFeature  feature,
                                        int                  feature_idx);

G_END_DECLS

