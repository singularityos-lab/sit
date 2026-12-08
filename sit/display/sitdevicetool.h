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

#pragma once

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <sit/display/sitdisplaytypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_DEVICE_TOOL    (sit_device_tool_get_type ())
#define SIT_DEVICE_TOOL(o)      (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_DEVICE_TOOL, SitDeviceTool))
#define SIT_IS_DEVICE_TOOL(o)   (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_DEVICE_TOOL))

typedef struct _SitDeviceTool SitDeviceTool;

/**
 * SitDeviceToolType:
 * @SIT_DEVICE_TOOL_TYPE_UNKNOWN: Tool is of an unknown type.
 * @SIT_DEVICE_TOOL_TYPE_PEN: Tool is a standard tablet stylus.
 * @SIT_DEVICE_TOOL_TYPE_ERASER: Tool is standard tablet eraser.
 * @SIT_DEVICE_TOOL_TYPE_BRUSH: Tool is a brush stylus.
 * @SIT_DEVICE_TOOL_TYPE_PENCIL: Tool is a pencil stylus.
 * @SIT_DEVICE_TOOL_TYPE_AIRBRUSH: Tool is an airbrush stylus.
 * @SIT_DEVICE_TOOL_TYPE_MOUSE: Tool is a mouse.
 * @SIT_DEVICE_TOOL_TYPE_LENS: Tool is a lens cursor.
 *
 * Indicates the specific type of tool being used being a tablet. Such as an
 * airbrush, pencil, etc.
 */
typedef enum {
  SIT_DEVICE_TOOL_TYPE_UNKNOWN,
  SIT_DEVICE_TOOL_TYPE_PEN,
  SIT_DEVICE_TOOL_TYPE_ERASER,
  SIT_DEVICE_TOOL_TYPE_BRUSH,
  SIT_DEVICE_TOOL_TYPE_PENCIL,
  SIT_DEVICE_TOOL_TYPE_AIRBRUSH,
  SIT_DEVICE_TOOL_TYPE_MOUSE,
  SIT_DEVICE_TOOL_TYPE_LENS,
} SitDeviceToolType;

SIT_AVAILABLE_IN_ALL
GType               sit_device_tool_get_type        (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
guint64             sit_device_tool_get_serial      (SitDeviceTool *tool);

SIT_AVAILABLE_IN_ALL
guint64             sit_device_tool_get_hardware_id (SitDeviceTool *tool);

SIT_AVAILABLE_IN_ALL
SitDeviceToolType   sit_device_tool_get_tool_type   (SitDeviceTool *tool);

SIT_AVAILABLE_IN_ALL
SitAxisFlags        sit_device_tool_get_axes        (SitDeviceTool *tool);

G_END_DECLS

