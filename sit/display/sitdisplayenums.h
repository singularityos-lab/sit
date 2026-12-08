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

#if !defined (__SIT_DISPLAY_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/display.h> can be included directly."
#endif

#include <glib.h>

#include <sit/display/version/sitversionmacros.h>

G_BEGIN_DECLS

/**
 * SitColorChannel:
 * @SIT_COLOR_CHANNEL_RED: The red color channel, aka 0
 * @SIT_COLOR_CHANNEL_GREEN: The green color channel, aka 1
 * @SIT_COLOR_CHANNEL_BLUE: The blue color channel, aka 2
 * @SIT_COLOR_CHANNEL_ALPHA: The alpha color channel, aka 3
 *
 * Enumerates the color channels of RGBA values as used in
 * `SitColor` and OpenGL/Vulkan shaders.
 *
 * Note that this is not the order of pixel values in Cairo
 * and `SitMemoryFormat` can have many different orders.
 *
 * Since: 4.22
 */
typedef enum {
  SIT_COLOR_CHANNEL_RED SIT_AVAILABLE_ENUMERATOR_IN_4_22 = 0,
  SIT_COLOR_CHANNEL_GREEN SIT_AVAILABLE_ENUMERATOR_IN_4_22 = 1,
  SIT_COLOR_CHANNEL_BLUE SIT_AVAILABLE_ENUMERATOR_IN_4_22 = 2,
  SIT_COLOR_CHANNEL_ALPHA SIT_AVAILABLE_ENUMERATOR_IN_4_22 = 3
} SitColorChannel;

/**
 * SitGLAPI:
 * @SIT_GL_API_GL: The OpenGL API
 * @SIT_GL_API_GLES: The OpenGL ES API
 *
 * The list of the different APIs that SitGLContext can potentially support.
 *
 * Since: 4.6
 */
typedef enum { /*< underscore_name=SIT_GL_API >*/
  SIT_GL_API_GL   = 1 << 0,
  SIT_GL_API_GLES = 1 << 1
} SitGLAPI;

/* Currently, these are the same values numerically as in the
 * X protocol. If you change that, sitsurface-x11.c/sit_surface_set_geometry_hints()
 * will need fixing.
 */
/**
 * SitGravity:
 * @SIT_GRAVITY_NORTH_WEST: the reference point is at the top left corner.
 * @SIT_GRAVITY_NORTH: the reference point is in the middle of the top edge.
 * @SIT_GRAVITY_NORTH_EAST: the reference point is at the top right corner.
 * @SIT_GRAVITY_WEST: the reference point is at the middle of the left edge.
 * @SIT_GRAVITY_CENTER: the reference point is at the center of the surface.
 * @SIT_GRAVITY_EAST: the reference point is at the middle of the right edge.
 * @SIT_GRAVITY_SOUTH_WEST: the reference point is at the lower left corner.
 * @SIT_GRAVITY_SOUTH: the reference point is at the middle of the lower edge.
 * @SIT_GRAVITY_SOUTH_EAST: the reference point is at the lower right corner.
 * @SIT_GRAVITY_STATIC: the reference point is at the top left corner of the
 *  surface itself, ignoring window manager decorations.
 *
 * Defines the reference point of a surface and is used in `SitPopupLayout`.
 */
typedef enum
{
  SIT_GRAVITY_NORTH_WEST = 1,
  SIT_GRAVITY_NORTH,
  SIT_GRAVITY_NORTH_EAST,
  SIT_GRAVITY_WEST,
  SIT_GRAVITY_CENTER,
  SIT_GRAVITY_EAST,
  SIT_GRAVITY_SOUTH_WEST,
  SIT_GRAVITY_SOUTH,
  SIT_GRAVITY_SOUTH_EAST,
  SIT_GRAVITY_STATIC
} SitGravity;

/* Types of modifiers.
 */
/**
 * SitModifierType:
 * @SIT_SHIFT_MASK: the Shift key.
 * @SIT_LOCK_MASK: a Lock key (depending on the Windowing System configuration,
 *    this may either be <kbd>CapsLock</kbd> or <kbd>ShiftLock</kbd>).
 * @SIT_CONTROL_MASK: the Control key.
 * @SIT_ALT_MASK: the fourth modifier key (it depends on the Windowing System
 *    configuration which key is interpreted as this modifier, but normally it
 *    is the <kbd>Alt</kbd> key).
 * @SIT_BUTTON1_MASK: the first mouse button.
 * @SIT_BUTTON2_MASK: the second mouse button.
 * @SIT_BUTTON3_MASK: the third mouse button.
 * @SIT_BUTTON4_MASK: the fourth mouse button.
 * @SIT_BUTTON5_MASK: the fifth mouse button.
 * @SIT_SUPER_MASK: the Super modifier.
 * @SIT_HYPER_MASK: the Hyper modifier.
 * @SIT_META_MASK: the Meta modifier. Maps to Command on macOS.
 *
 * Flags to indicate the state of modifier keys and mouse buttons
 * in events.
 *
 * Typical modifier keys are Shift, Control, Meta, Super, Hyper, Alt, Compose,
 * Apple, CapsLock or ShiftLock.
 *
 * Note that SIT may add internal values to events which include values outside
 * of this enumeration. Your code should preserve and ignore them. You can use
 * %SIT_MODIFIER_MASK to remove all private values.
 */
typedef enum
{
  /**
   * SIT_NO_MODIFIER_MASK:
   *
   * No modifier.
   *
   * Since: 4.14
   */
  SIT_NO_MODIFIER_MASK SIT_AVAILABLE_ENUMERATOR_IN_4_14 = 0,

  SIT_SHIFT_MASK    = 1 << 0,
  SIT_LOCK_MASK     = 1 << 1,
  SIT_CONTROL_MASK  = 1 << 2,
  SIT_ALT_MASK      = 1 << 3,

  SIT_BUTTON1_MASK  = 1 << 8,
  SIT_BUTTON2_MASK  = 1 << 9,
  SIT_BUTTON3_MASK  = 1 << 10,
  SIT_BUTTON4_MASK  = 1 << 11,
  SIT_BUTTON5_MASK  = 1 << 12,

  SIT_SUPER_MASK    = 1 << 26,
  SIT_HYPER_MASK    = 1 << 27,
  SIT_META_MASK     = 1 << 28,
} SitModifierType;


/**
 * SIT_MODIFIER_MASK:
 *
 * A mask covering all entries in `SitModifierType`.
 */
#define SIT_MODIFIER_MASK (SIT_SHIFT_MASK|SIT_LOCK_MASK|SIT_CONTROL_MASK| \
                           SIT_ALT_MASK|SIT_SUPER_MASK|SIT_HYPER_MASK|SIT_META_MASK| \
                           SIT_BUTTON1_MASK|SIT_BUTTON2_MASK|SIT_BUTTON3_MASK| \
                           SIT_BUTTON4_MASK|SIT_BUTTON5_MASK)


/**
 * SitDmabufError:
 * @SIT_DMABUF_ERROR_NOT_AVAILABLE: Dmabuf support is not available, because the OS
 *   is not Linux, or it was explicitly disabled at compile- or runtime
 * @SIT_DMABUF_ERROR_UNSUPPORTED_FORMAT: The requested format is not supported
 * @SIT_DMABUF_ERROR_CREATION_FAILED: SIT failed to create the resource for other
 *   reasons
 *
 * Error enumeration for `SitDmabufTexture`.
 *
 * Since: 4.14
 */
typedef enum {
  SIT_DMABUF_ERROR_NOT_AVAILABLE,
  SIT_DMABUF_ERROR_UNSUPPORTED_FORMAT,
  SIT_DMABUF_ERROR_CREATION_FAILED,
} SitDmabufError;

/**
 * SitGLError:
 * @SIT_GL_ERROR_NOT_AVAILABLE: OpenGL support is not available
 * @SIT_GL_ERROR_UNSUPPORTED_FORMAT: The requested visual format is not supported
 * @SIT_GL_ERROR_UNSUPPORTED_PROFILE: The requested profile is not supported
 * @SIT_GL_ERROR_COMPILATION_FAILED: The shader compilation failed
 * @SIT_GL_ERROR_LINK_FAILED: The shader linking failed
 *
 * Error enumeration for `SitGLContext`.
 */
typedef enum {
  SIT_GL_ERROR_NOT_AVAILABLE,
  SIT_GL_ERROR_UNSUPPORTED_FORMAT,
  SIT_GL_ERROR_UNSUPPORTED_PROFILE,
  SIT_GL_ERROR_COMPILATION_FAILED,
  SIT_GL_ERROR_LINK_FAILED
} SitGLError;

/**
 * SitVulkanError:
 * @SIT_VULKAN_ERROR_UNSUPPORTED: Vulkan is not supported on this backend or has not been
 *   compiled in.
 * @SIT_VULKAN_ERROR_NOT_AVAILABLE: Vulkan support is not available on this Surface
 *
 * Error enumeration for `SitVulkanContext`.
 */
typedef enum {
  SIT_VULKAN_ERROR_UNSUPPORTED,
  SIT_VULKAN_ERROR_NOT_AVAILABLE,
} SitVulkanError;

/**
 * SitAxisUse:
 * @SIT_AXIS_IGNORE: the axis is ignored.
 * @SIT_AXIS_X: the axis is used as the x axis.
 * @SIT_AXIS_Y: the axis is used as the y axis.
 * @SIT_AXIS_DELTA_X: the axis is used as the scroll x delta
 * @SIT_AXIS_DELTA_Y: the axis is used as the scroll y delta
 * @SIT_AXIS_PRESSURE: the axis is used for pressure information.
 * @SIT_AXIS_XTILT: the axis is used for x tilt information.
 * @SIT_AXIS_YTILT: the axis is used for y tilt information.
 * @SIT_AXIS_WHEEL: the axis is used for wheel information.
 * @SIT_AXIS_DISTANCE: the axis is used for pen/tablet distance information
 * @SIT_AXIS_ROTATION: the axis is used for pen rotation information
 * @SIT_AXIS_SLIDER: the axis is used for pen slider information
 * @SIT_AXIS_LAST: a constant equal to the numerically highest axis value.
 *
 * Defines how device axes are interpreted by SIT.
 *
 * Note that the X and Y axes are not really needed; pointer devices
 * report their location via the x/y members of events regardless. Whether
 * X and Y are present as axes depends on the SIT backend.
 */
typedef enum
{
  SIT_AXIS_IGNORE,
  SIT_AXIS_X,
  SIT_AXIS_Y,
  SIT_AXIS_DELTA_X,
  SIT_AXIS_DELTA_Y,
  SIT_AXIS_PRESSURE,
  SIT_AXIS_XTILT,
  SIT_AXIS_YTILT,
  SIT_AXIS_WHEEL,
  SIT_AXIS_DISTANCE,
  SIT_AXIS_ROTATION,
  SIT_AXIS_SLIDER,
  SIT_AXIS_LAST
} SitAxisUse;

/**
 * SitAxisFlags:
 * @SIT_AXIS_FLAG_X: X axis is present
 * @SIT_AXIS_FLAG_Y: Y axis is present
 * @SIT_AXIS_FLAG_DELTA_X: Scroll X delta axis is present
 * @SIT_AXIS_FLAG_DELTA_Y: Scroll Y delta axis is present
 * @SIT_AXIS_FLAG_PRESSURE: Pressure axis is present
 * @SIT_AXIS_FLAG_XTILT: X tilt axis is present
 * @SIT_AXIS_FLAG_YTILT: Y tilt axis is present
 * @SIT_AXIS_FLAG_WHEEL: Wheel axis is present
 * @SIT_AXIS_FLAG_DISTANCE: Distance axis is present
 * @SIT_AXIS_FLAG_ROTATION: Z-axis rotation is present
 * @SIT_AXIS_FLAG_SLIDER: Slider axis is present
 *
 * Flags describing the current capabilities of a device/tool.
 */
typedef enum
{
  SIT_AXIS_FLAG_X        = 1 << SIT_AXIS_X,
  SIT_AXIS_FLAG_Y        = 1 << SIT_AXIS_Y,
  SIT_AXIS_FLAG_DELTA_X  = 1 << SIT_AXIS_DELTA_X,
  SIT_AXIS_FLAG_DELTA_Y  = 1 << SIT_AXIS_DELTA_Y,
  SIT_AXIS_FLAG_PRESSURE = 1 << SIT_AXIS_PRESSURE,
  SIT_AXIS_FLAG_XTILT    = 1 << SIT_AXIS_XTILT,
  SIT_AXIS_FLAG_YTILT    = 1 << SIT_AXIS_YTILT,
  SIT_AXIS_FLAG_WHEEL    = 1 << SIT_AXIS_WHEEL,
  SIT_AXIS_FLAG_DISTANCE = 1 << SIT_AXIS_DISTANCE,
  SIT_AXIS_FLAG_ROTATION = 1 << SIT_AXIS_ROTATION,
  SIT_AXIS_FLAG_SLIDER   = 1 << SIT_AXIS_SLIDER,
} SitAxisFlags;

/**
 * SitDragAction:
 * @SIT_ACTION_COPY: Copy the data.
 * @SIT_ACTION_MOVE: Move the data, i.e. first copy it, then delete
 *   it from the source using the DELETE target of the X selection protocol.
 * @SIT_ACTION_LINK: Add a link to the data. Note that this is only
 *   useful if source and destination agree on what it means, and is not
 *   supported on all platforms.
 * @SIT_ACTION_ASK: Ask the user what to do with the data.
 *
 * Used in `SitDropOperation` and `SitDragOperation` to indicate the actions that the
 * destination can and should do with the dropped data.
 */
typedef enum
{
  /**
   * SIT_ACTION_NONE:
   *
   * No action.
   *
   * Since: 4.20
   */
  SIT_ACTION_NONE SIT_AVAILABLE_ENUMERATOR_IN_4_20 = 0,
  SIT_ACTION_COPY    = 1 << 0,
  SIT_ACTION_MOVE    = 1 << 1,
  SIT_ACTION_LINK    = 1 << 2,
  SIT_ACTION_ASK     = 1 << 3
} SitDragAction;

/**
 * SitScrollRelativeDirection:
 * @SIT_SCROLL_RELATIVE_DIRECTION_IDENTICAL: Physical motion and event motion are the same
 * @SIT_SCROLL_RELATIVE_DIRECTION_INVERTED: Physical motion is inverted relative to event motion
 * @SIT_SCROLL_RELATIVE_DIRECTION_UNKNOWN: Relative motion is unknown on this device or backend
 *
 * Used in scroll events, to announce the direction relative
 * to physical motion.
 *
 * Since: 4.20
 */
typedef enum
{
  SIT_SCROLL_RELATIVE_DIRECTION_IDENTICAL,
  SIT_SCROLL_RELATIVE_DIRECTION_INVERTED,
  SIT_SCROLL_RELATIVE_DIRECTION_UNKNOWN,
} SitScrollRelativeDirection;

/**
 * SIT_ACTION_ALL:
 *
 * Defines all possible DND actions.
 *
 * This can be used in [method@Sit.Drop.status] messages when any drop
 * can be accepted or a more specific drop method is not yet known.
 */
#define SIT_ACTION_ALL (SIT_ACTION_COPY | SIT_ACTION_MOVE | SIT_ACTION_LINK)

/**
 * SitMemoryFormat:
 * @SIT_MEMORY_B8G8R8A8_PREMULTIPLIED: 4 bytes; for blue, green, red, alpha.
 *   The color values are premultiplied with the alpha value.
 * @SIT_MEMORY_A8R8G8B8_PREMULTIPLIED: 4 bytes; for alpha, red, green, blue.
 *   The color values are premultiplied with the alpha value.
 * @SIT_MEMORY_R8G8B8A8_PREMULTIPLIED: 4 bytes; for red, green, blue, alpha
 *   The color values are premultiplied with the alpha value.
 * @SIT_MEMORY_B8G8R8A8: 4 bytes; for blue, green, red, alpha.
 * @SIT_MEMORY_A8R8G8B8: 4 bytes; for alpha, red, green, blue.
 * @SIT_MEMORY_R8G8B8A8: 4 bytes; for red, green, blue, alpha.
 * @SIT_MEMORY_A8B8G8R8: 4 bytes; for alpha, blue, green, red.
 * @SIT_MEMORY_R8G8B8: 3 bytes; for red, green, blue. The data is opaque.
 * @SIT_MEMORY_B8G8R8: 3 bytes; for blue, green, red. The data is opaque.
 * @SIT_MEMORY_N_FORMATS: The number of formats. This value will change as
 *   more formats get added, so do not rely on its concrete integer.
 * @SIT_MEMORY_R32G32B32_FLOAT: 3 float values; for red, green, blue.
 *
 * Describes formats that image data can have in memory.
 *
 * It describes formats by listing the contents of the memory passed to it.
 * So `SIT_MEMORY_A8R8G8B8` will be 1 byte (8 bits) of alpha, followed by a
 * byte each of red, green and blue. It is not endian-dependent, so
 * `CAIRO_FORMAT_ARGB32` is represented by different `SitMemoryFormats`
 * on architectures with different endiannesses.
 *
 * Its naming is modelled after
 * [VkFormat](https://www.khronos.org/registry/vulkan/specs/1.0/html/vkspec.html#VkFormat)
 * for details).
 */
/**
 * SIT_MEMORY_A8B8G8R8_PREMULTIPLIED:
 *
 * 4 bytes; for alpha, blue, green, red, The color values are premultiplied with
 * the alpha value.
 *
 * Since: 4.14
 */
/**
 * SIT_MEMORY_B8G8R8X8:
 *
 * 4 bytes; for blue, green, red, unused.
 *
 * Since: 4.14
 */
/**
 * SIT_MEMORY_X8R8G8B8:
 *
 * 4 bytes; for unused, red, green, blue.
 *
 * Since: 4.14
 */
/**
 * SIT_MEMORY_R8G8B8X8:
 *
 * 4 bytes; for red, green, blue, unused.
 *
 * Since: 4.14
 */
/**
 * SIT_MEMORY_X8B8G8R8:
 *
 * 4 bytes; for unused, blue, green, red.
 *
 * Since: 4.14
 */
/**
 * SIT_MEMORY_R16G16B16:
 *
 * 3 guint16 values; for red, green, blue.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_R16G16B16A16_PREMULTIPLIED:
 *
 * 4 guint16 values; for red, green, blue, alpha. The color values are
 * premultiplied with the alpha value.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_R16G16B16A16:
 *
 * 4 guint16 values; for red, green, blue, alpha.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_R16G16B16_FLOAT:
 *
 * 3 half-float values; for red, green, blue. The data is opaque.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_R16G16B16A16_FLOAT_PREMULTIPLIED:
 *
 * 4 half-float values; for red, green, blue and alpha. The color values are
 * premultiplied with the alpha value.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_R16G16B16A16_FLOAT:
 *
 * 4 half-float values; for red, green, blue and alpha.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_B32G32R32_FLOAT:
 *
 * 3 float values; for blue, green, red. The data is opaque.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_R32G32B32A32_FLOAT_PREMULTIPLIED:
 *
 * 4 float values; for red, green, blue and alpha. The color values are
 * premultiplied with the alpha value.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_R32G32B32A32_FLOAT:
 *
 * 4 float values; for red, green, blue and alpha.
 *
 * Since: 4.6
 */
/**
 * SIT_MEMORY_G8A8_PREMULTIPLIED:
 *
 * 2 bytes; for grayscale, alpha. The color values are premultiplied with the
 * alpha value.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_G8A8:
 *
 * 2 bytes; for grayscale, alpha.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_G8:
 *
 * One byte; for grayscale. The data is opaque.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_G16A16_PREMULTIPLIED:
 *
 * 2 guint16 values; for grayscale, alpha. The color values are premultiplied
 * with the alpha value.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_G16A16:
 *
 * 2 guint16 values; for grayscale, alpha.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_G16:
 *
 * One guint16 value; for grayscale. The data is opaque.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_A8:
 *
 * One byte; for alpha.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_A16:
 *
 * One guint16 value; for alpha.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_A16_FLOAT:
 *
 * One half-float value; for alpha.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_A32_FLOAT:
 *
 * One float value; for alpha.
 *
 * Since: 4.12
 */
/**
 * SIT_MEMORY_G8_B8R8_420:
 *
 * Multiplane format with 2 planes.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cb followed by Cr.
 * Subsampled in both the X and Y direction.
 *
 * Commonly known by the fourcc "NV12".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_R8B8_420:
 *
 * Multiplane format with 2 planes.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cr followed by Cb.
 * Subsampled in both the X and Y direction.
 *
 * Commonly known by the fourcc "NV21".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_B8R8_422:
 *
 * Multiplane format with 2 planes.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cb followed by Cr.
 * Subsampled in the X direction.
 *
 * Commonly known by the fourcc "NV16".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_R8B8_422:
 *
 * Multiplane format with 2 planes.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cr followed by Cb.
 * Subsampled in the X direction.
 *
 * Commonly known by the fourcc "NV61".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_B8R8_444:
 *
 * Multiplane format with 2 planes.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cb followed by Cr.
 * This format is not subsampled.
 *
 * Commonly known by the fourcc "NV24".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_R8B8_444:
 *
 * Multiplane format with 2 planes.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cr followed by Cb.
 * This format is not subsampled.
 *
 * Commonly known by the fourcc "NV42".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G10X6_B10X6R10X6_420:
 *
 * Multiplane format with 2 planes.
 *
 * Each channel is a 16 bit integer, but only the highest 10 bits are used.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cr followed by Cb.
 * This format is not subsampled.
 *
 * Commonly known by the fourcc "P010".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G12X4_B12X4R12X4_420:
 *
 * Multiplane format with 2 planes.
 *
 * Each channel is a 16 bit integer, but only the highest 10 bits are used.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cr followed by Cb.
 * This format is not subsampled.
 *
 * Commonly known by the fourcc "P012".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G16_B16R16_420:
 *
 * Multiplane format with 2 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * The first plane contains the first channel, usually containing
 * luma values.
 * The second plane with interleaved chroma values, Cr followed by Cb.
 * This format is not subsampled.
 *
 * Commonly known by the fourcc "P016".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_B8_R8_410:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in both the X and Y direction with 4:1 ratio. It is
 * mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in both the X and Y direction with 4:1 ratio. It is
 * mapped into the 1st channel.
 *
 * Commonly known by the fourcc "YUV410".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_R8_B8_410:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the second chroma chanel.
 * Subsampled in both the X and Y direction with 4:1 ratio. It is
 * mapped into the 1st channel.
 *
 * The third plane usually contains the first chroma channel.
 * Subsampled in both the X and Y direction with 4:1 ratio. It is
 * mapped into the 3rd channel.
 *
 * Commonly known by the fourcc "YVU410".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_B8_R8_411:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in the X direction with 4:1 ratio. It is
 * mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in the X direction with 4:1 ratio. It is
 * mapped into the 1st channel.
 *
 * Commonly known by the fourcc "YUV411".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_R8_B8_411:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the second chroma chanel.
 * Subsampled in the X direction with 4:1 ratio. It is
 * mapped into the 1st channel.
 *
 * The third plane usually contains the first chroma channel.
 * Subsampled in the X direction with 4:1 ratio. It is
 * mapped into the 3rd channel.
 *
 * Commonly known by the fourcc "YVU411".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_B8_R8_420:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 1st channel.
 *
 * Commonly known by the fourcc "YUV420".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_R8_B8_420:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the second chroma chanel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 1st channel.
 *
 * The third plane usually contains the first chroma channel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 3rd channel.
 *
 * Commonly known by the fourcc "YVU420".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_B8_R8_422:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in the X direction. It is mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in the X direction. It is mapped into the 1st channel.
 *
 * Commonly known by the fourcc "YUV422".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_R8_B8_422:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the second chroma chanel.
 * Subsampled in the X direction. It is mapped into the 1st channel.
 *
 * The third plane usually contains the first chroma channel.
 * Subsampled in the X direction. It is mapped into the 3rd channel.
 *
 * Commonly known by the fourcc "YVU422".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_B8_R8_444:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel. It is
 * mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel. It is
 * mapped into the 1st channel.
 *
 * Commonly known by the fourcc "YUV444".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8_R8_B8_444:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 8 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the second chroma chanel.
 * Subsampled in the X direction. It is mapped into the 1st channel.
 *
 * The third plane usually contains the first chroma channel.
 * Subsampled in the X direction. It is mapped into the 3rd channel.
 *
 * Commonly known by the fourcc "YVU444".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8B8G8R8_422:
 *
 * Packed format with subsampled channels.
 *
 * Each channel is a 8 bit integer. The red and blue/chroma channels
 * are subsampled and interleaved with the green/luma channel.
 *
 * Each block contains 2 pixels, so the width must be a multiple of
 * 2.
 *
 * Commonly known by the fourcc "YUYV".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G8R8G8B8_422:
 *
 * Packed format with subsampled channels.
 *
 * Each channel is a 8 bit integer. The red and blue/chroma channels
 * are subsampled and interleaved with the green/luma channel.
 *
 * Each block contains 2 pixels, so the width must be a multiple of
 * 2.
 *
 * Commonly known by the fourcc "YVYU".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_R8G8B8G8_422:
 *
 * Packed format with subsampled channels.
 *
 * Each channel is a 8 bit integer. The red and blue/chroma channels
 * are subsampled and interleaved with the green/luma channel.
 *
 * Each block contains 2 pixels, so the width must be a multiple of
 * 2.
 *
 * Commonly known by the fourcc "VYUY".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_B8G8R8G8_422:
 *
 * Packed format with subsampled channels.
 *
 * Each channel is a 8 bit integer. The red and blue/chroma channels
 * are subsampled and interleaved with the green/luma channel.
 *
 * Each block contains 2 pixels, so the width must be a multiple of
 * 2.
 *
 * Commonly known by the fourcc "UYVY".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_X6G10_X6B10_X6R10_420:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * Only the 10 lower bits are used. The remaining ones must be set to 0 by the
 * producer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 1st channel.
 *
 * Commonly known by the fourcc "S010".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_X6G10_X6B10_X6R10_422:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * Only the 10 lower bits are used. The remaining ones must be set to 0 by the
 * producer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in the X direction. It is mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in the X direction. It is mapped into the 1st channel.
 *
 * Commonly known by the fourcc "S210".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_X6G10_X6B10_X6R10_444:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * Only the 10 lower bits are used. The remaining ones must be set to 0 by the
 * producer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel. It is
 * mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel. It is
 * mapped into the 1st channel.
 *
 * Commonly known by the fourcc "S410".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_X4G12_X4B12_X4R12_420:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * Only the 12 lower bits are used. The remaining ones must be set to 0 by the
 * producer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 1st channel.
 *
 * Commonly known by the fourcc "S012".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_X4G12_X4B12_X4R12_422:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * Only the 12 lower bits are used. The remaining ones must be set to 0 by the
 * producer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in the X direction. It is mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in the X direction. It is mapped into the 1st channel.
 *
 * Commonly known by the fourcc "S212".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_X4G12_X4B12_X4R12_444:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * Only the 12 lower bits are used. The remaining ones must be set to 0 by the
 * producer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel. It is
 * mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel. It is
 * mapped into the 1st channel.
 *
 * Commonly known by the fourcc "S412".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G16_B16_R16_420:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in both the X and Y direction. It is mapped into the
 * 1st channel.
 *
 * Commonly known by the fourcc "S016".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G16_B16_R16_422:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel.
 * Subsampled in the X direction. It is mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel.
 * Subsampled in the X direction. It is mapped into the 1st channel.
 *
 * Commonly known by the fourcc "S216".
 *
 * Since: 4.20
 */
/**
 * SIT_MEMORY_G16_B16_R16_444:
 *
 * Multiplane format with 3 planes.
 *
 * Each channel is a 16 bit integer.
 *
 * The first plane usually contains the luma channel. It is mapped
 * into the 2nd channel.
 *
 * The second plane usually contains the first chroma chanel. It is
 * mapped into the 3rd channel.
 *
 * The third plane usually contains the second chroma channel. It is
 * mapped into the 1st channel.
 *
 * Commonly known by the fourcc "S416".
 *
 * Since: 4.20
 */
typedef enum {
  SIT_MEMORY_B8G8R8A8_PREMULTIPLIED,
  SIT_MEMORY_A8R8G8B8_PREMULTIPLIED,
  SIT_MEMORY_R8G8B8A8_PREMULTIPLIED,
  SIT_MEMORY_B8G8R8A8,
  SIT_MEMORY_A8R8G8B8,
  SIT_MEMORY_R8G8B8A8,
  SIT_MEMORY_A8B8G8R8,
  SIT_MEMORY_R8G8B8,
  SIT_MEMORY_B8G8R8,
  SIT_MEMORY_R16G16B16,
  SIT_MEMORY_R16G16B16A16_PREMULTIPLIED,
  SIT_MEMORY_R16G16B16A16,
  SIT_MEMORY_R16G16B16_FLOAT,
  SIT_MEMORY_R16G16B16A16_FLOAT_PREMULTIPLIED,
  SIT_MEMORY_R16G16B16A16_FLOAT,
  SIT_MEMORY_R32G32B32_FLOAT,
  SIT_MEMORY_R32G32B32A32_FLOAT_PREMULTIPLIED,
  SIT_MEMORY_R32G32B32A32_FLOAT,
  SIT_MEMORY_G8A8_PREMULTIPLIED SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_G8A8 SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_G8 SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_G16A16_PREMULTIPLIED SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_G16A16 SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_G16 SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_A8 SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_A16 SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_A16_FLOAT SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_A32_FLOAT SIT_AVAILABLE_ENUMERATOR_IN_4_12,
  SIT_MEMORY_A8B8G8R8_PREMULTIPLIED SIT_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_MEMORY_B8G8R8X8 SIT_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_MEMORY_X8R8G8B8 SIT_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_MEMORY_R8G8B8X8 SIT_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_MEMORY_X8B8G8R8 SIT_AVAILABLE_ENUMERATOR_IN_4_14,
  SIT_MEMORY_G8_B8R8_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_R8B8_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_B8R8_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_R8B8_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_B8R8_444 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_R8B8_444 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G10X6_B10X6R10X6_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G12X4_B12X4R12X4_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G16_B16R16_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_B8_R8_410 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_R8_B8_410 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_B8_R8_411 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_R8_B8_411 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_B8_R8_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_R8_B8_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_B8_R8_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_R8_B8_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_B8_R8_444 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8_R8_B8_444 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8B8G8R8_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G8R8G8B8_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_R8G8B8G8_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_B8G8R8G8_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_X6G10_X6B10_X6R10_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_X6G10_X6B10_X6R10_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_X6G10_X6B10_X6R10_444 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_X4G12_X4B12_X4R12_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_X4G12_X4B12_X4R12_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_X4G12_X4B12_X4R12_444 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G16_B16_R16_420 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G16_B16_R16_422 SIT_AVAILABLE_ENUMERATOR_IN_4_20,
  SIT_MEMORY_G16_B16_R16_444 SIT_AVAILABLE_ENUMERATOR_IN_4_20,

  SIT_MEMORY_N_FORMATS
} SitMemoryFormat;

G_END_DECLS
