/* SIT - The SIT Scene Kit
 * Copyright 2016  Endless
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

#if !defined (__SIT_RENDER_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/render.h> can be included directly."
#endif

/**
 * SitRenderNodeType:
 * @SIT_NOT_A_RENDER_NODE: Error type. No node will ever have this type.
 * @SIT_CONTAINER_NODE: A node containing a stack of children
 * @SIT_CAIRO_NODE: A node drawing a `cairo_surface_t`
 * @SIT_COLOR_NODE: A node drawing a single color rectangle
 * @SIT_LINEAR_GRADIENT_NODE: A node drawing a linear gradient
 * @SIT_REPEATING_LINEAR_GRADIENT_NODE: A node drawing a repeating linear gradient
 * @SIT_RADIAL_GRADIENT_NODE: A node drawing a radial gradient
 * @SIT_REPEATING_RADIAL_GRADIENT_NODE: A node drawing a repeating radial gradient
 * @SIT_CONIC_GRADIENT_NODE: A node drawing a conic gradient
 * @SIT_BORDER_NODE: A node stroking a border around an area
 * @SIT_TEXTURE_NODE: A node drawing a `SitTexture`
 * @SIT_INSET_SHADOW_NODE: A node drawing an inset shadow
 * @SIT_OUTSET_SHADOW_NODE: A node drawing an outset shadow
 * @SIT_TRANSFORM_NODE: A node that renders its child after applying a matrix transform
 * @SIT_OPACITY_NODE: A node that changes the opacity of its child
 * @SIT_COLOR_MATRIX_NODE: A node that applies a color matrix to every pixel
 * @SIT_REPEAT_NODE: A node that repeats the child's contents
 * @SIT_CLIP_NODE: A node that clips its child to a rectangular area
 * @SIT_ROUNDED_CLIP_NODE: A node that clips its child to a rounded rectangle
 * @SIT_SHADOW_NODE: A node that draws a shadow below its child
 * @SIT_BLEND_NODE: A node that blends two children together
 * @SIT_CROSS_FADE_NODE: A node that cross-fades between two children
 * @SIT_TEXT_NODE: A node containing a glyph string
 * @SIT_BLUR_NODE: A node that applies a blur
 * @SIT_RENDER_DEBUG_NODE: Debug information that does not affect the rendering
 * @SIT_GL_SHADER_NODE: A node that uses OpenGL fragment shaders to render
 *
 * The type of a node determines what the node is rendering.
 */

/**
 * SIT_TEXTURE_SCALE_NODE:
 *
 * A node drawing a `SitTexture` scaled and filtered.
 *
 * Since: 4.10
 */

/**
 * SIT_MASK_NODE:
 *
 * A node that masks one child with another.
 *
 * Since: 4.10
 */

/**
 * SIT_STROKE_NODE:
 *
 * A node that strokes a path.
 *
 * Since: 4.14
 */

/**
 * SIT_FILL_NODE:
 *
 * A node that fills a path.
 *
 * Since: 4.14
 */

/**
 * SIT_SUBSURFACE_NODE:
 *
 * A node that possibly redirects part of the scene graph to a subsurface.
 *
 * Since: 4.14
 */

/**
 * SIT_COMPONENT_TRANSFER_NODE:
 *
 * A node that applies some function to each color component.
 *
 * Since: 4.20
 */

/**
 * SIT_COPY_NODE:
 *
 * A node that copies the rendering canvas to be pasted later.
 *
 * Since: 4.22
 */

/**
 * SIT_PASTE_NODE:
 *
 * A node that pastes a previously copied canvas.
 *
 * Since: 4.22
 */

/**
 * SIT_COMPOSITE_NODE:
 *
 * A node that combines a child with the background using Porter/Duff
 * operations.
 *
 * Since: 4.22
 */

/**
 * SIT_ISOLATION_NODE:
 *
 * A node that isolated content of its child from previous content.
 *
 * Since: 4.22
 */

/**
 * SIT_DISPLACEMENT_NODE:
 *
 * A node that displaces content according to some mask.
 *
 * Since: 4.22
 */

/**
 * SIT_ARITHMETIC_NODE:
 *
 * A node that combines two child nodes in an arithmetic way.
 *
 * Since: 4.22
 */

typedef enum {
  SIT_NOT_A_RENDER_NODE = 0,
  SIT_CONTAINER_NODE,
  SIT_CAIRO_NODE,
  SIT_COLOR_NODE,
  SIT_LINEAR_GRADIENT_NODE,
  SIT_REPEATING_LINEAR_GRADIENT_NODE,
  SIT_RADIAL_GRADIENT_NODE,
  SIT_REPEATING_RADIAL_GRADIENT_NODE,
  SIT_CONIC_GRADIENT_NODE,
  SIT_BORDER_NODE,
  SIT_TEXTURE_NODE,
  SIT_INSET_SHADOW_NODE,
  SIT_OUTSET_SHADOW_NODE,
  SIT_TRANSFORM_NODE,
  SIT_OPACITY_NODE,
  SIT_COLOR_MATRIX_NODE,
  SIT_REPEAT_NODE,
  SIT_CLIP_NODE,
  SIT_ROUNDED_CLIP_NODE,
  SIT_SHADOW_NODE,
  SIT_BLEND_NODE,
  SIT_CROSS_FADE_NODE,
  SIT_TEXT_NODE,
  SIT_BLUR_NODE,
  SIT_RENDER_DEBUG_NODE,
  SIT_GL_SHADER_NODE,
  SIT_TEXTURE_SCALE_NODE,
  SIT_MASK_NODE,
  SIT_FILL_NODE,
  SIT_STROKE_NODE,
  SIT_SUBSURFACE_NODE,
  SIT_COMPONENT_TRANSFER_NODE,
  SIT_COPY_NODE,
  SIT_PASTE_NODE,
  SIT_COMPOSITE_NODE,
  SIT_ISOLATION_NODE,
  SIT_DISPLACEMENT_NODE,
  SIT_ARITHMETIC_NODE,
} SitRenderNodeType;

/**
 * SitScalingFilter:
 * @SIT_SCALING_FILTER_LINEAR: linear interpolation filter
 * @SIT_SCALING_FILTER_NEAREST: nearest neighbor interpolation filter
 * @SIT_SCALING_FILTER_TRILINEAR: linear interpolation along each axis,
 *   plus mipmap generation, with linear interpolation along the mipmap
 *   levels
 *
 * The filters used when scaling texture data.
 *
 * The actual implementation of each filter is deferred to the
 * rendering pipeline.
 */
typedef enum {
  SIT_SCALING_FILTER_LINEAR,
  SIT_SCALING_FILTER_NEAREST,
  SIT_SCALING_FILTER_TRILINEAR
} SitScalingFilter;

/**
 * SitBlendMode:
 * @SIT_BLEND_MODE_DEFAULT: The default blend mode, which specifies no blending
 * @SIT_BLEND_MODE_MULTIPLY: The source color is multiplied by the destination
 *   and replaces the destination
 * @SIT_BLEND_MODE_SCREEN: Multiplies the complements of the destination and source
 *   color values, then complements the result.
 * @SIT_BLEND_MODE_OVERLAY: Multiplies or screens the colors, depending on the
 *   destination color value. This is the inverse of hard-list
 * @SIT_BLEND_MODE_DARKEN: Selects the darker of the destination and source colors
 * @SIT_BLEND_MODE_LIGHTEN: Selects the lighter of the destination and source colors
 * @SIT_BLEND_MODE_COLOR_DODGE: Brightens the destination color to reflect the source color
 * @SIT_BLEND_MODE_COLOR_BURN: Darkens the destination color to reflect the source color
 * @SIT_BLEND_MODE_HARD_LIGHT: Multiplies or screens the colors, depending on the source color value
 * @SIT_BLEND_MODE_SOFT_LIGHT: Darkens or lightens the colors, depending on the source color value
 * @SIT_BLEND_MODE_DIFFERENCE: Subtracts the darker of the two constituent colors from the lighter color
 * @SIT_BLEND_MODE_EXCLUSION: Produces an effect similar to that of the difference mode but lower in contrast
 * @SIT_BLEND_MODE_COLOR: Creates a color with the hue and saturation of the source color and the luminosity of the destination color
 * @SIT_BLEND_MODE_HUE: Creates a color with the hue of the source color and the saturation and luminosity of the destination color
 * @SIT_BLEND_MODE_SATURATION: Creates a color with the saturation of the source color and the hue and luminosity of the destination color
 * @SIT_BLEND_MODE_LUMINOSITY: Creates a color with the luminosity of the source color and the hue and saturation of the destination color
 *
 * The blend modes available for render nodes.
 *
 * The implementation of each blend mode is deferred to the
 * rendering pipeline.
 *
 * See <https://www.w3.org/TR/compositing-1/#blending> for more information
 * on blending and blend modes.
 */
typedef enum {
  SIT_BLEND_MODE_DEFAULT = 0,

  SIT_BLEND_MODE_MULTIPLY,
  SIT_BLEND_MODE_SCREEN,
  SIT_BLEND_MODE_OVERLAY,
  SIT_BLEND_MODE_DARKEN,
  SIT_BLEND_MODE_LIGHTEN,
  SIT_BLEND_MODE_COLOR_DODGE,
  SIT_BLEND_MODE_COLOR_BURN,
  SIT_BLEND_MODE_HARD_LIGHT,
  SIT_BLEND_MODE_SOFT_LIGHT,
  SIT_BLEND_MODE_DIFFERENCE,
  SIT_BLEND_MODE_EXCLUSION,
  SIT_BLEND_MODE_COLOR,
  SIT_BLEND_MODE_HUE,
  SIT_BLEND_MODE_SATURATION,
  SIT_BLEND_MODE_LUMINOSITY
} SitBlendMode;

/**
 * SitPorterDuff:
 * SIT_PORTER_DUFF_SOURCE:
 * SIT_PORTER_DUFF_DEST:
 * SIT_PORTER_DUFF_SOURCE_OVER_DEST:
 * SIT_PORTER_DUFF_DEST_OVER_SOURCE:
 * SIT_PORTER_DUFF_SOURCE_IN_DEST:
 * SIT_PORTER_DUFF_DEST_IN_SOURCE:
 * SIT_PORTER_DUFF_SOURCE_OUT_DEST:
 * SIT_PORTER_DUFF_DEST_OUT_SOURCE:
 * SIT_PORTER_DUFF_SOURCE_ATOP_DEST:
 * SIT_PORTER_DUFF_DEST_ATOP_SOURCE:
 * SIT_PORTER_DUFF_XOR:
 * SIT_PORTER_DUFF_CLEAR:
 *
 * The 12 compositing modes defined by the seminal paper
 * by Thomas Porter and Tom Duff.
 *
 * They are used in SVG, PDF and in Cairo with `cairo_operator_t`.
 *
 * Since: 4.22
 */
typedef enum
{
  SIT_PORTER_DUFF_SOURCE,
  SIT_PORTER_DUFF_DEST,
  SIT_PORTER_DUFF_SOURCE_OVER_DEST,
  SIT_PORTER_DUFF_DEST_OVER_SOURCE,
  SIT_PORTER_DUFF_SOURCE_IN_DEST,
  SIT_PORTER_DUFF_DEST_IN_SOURCE,
  SIT_PORTER_DUFF_SOURCE_OUT_DEST,
  SIT_PORTER_DUFF_DEST_OUT_SOURCE,
  SIT_PORTER_DUFF_SOURCE_ATOP_DEST,
  SIT_PORTER_DUFF_DEST_ATOP_SOURCE,
  SIT_PORTER_DUFF_XOR,
  SIT_PORTER_DUFF_CLEAR
} SitPorterDuff;

/**
 * SitRectCorner:
 * @SIT_RECT_CORNER_TOP_LEFT: The top left corner
 * @SIT_RECT_CORNER_TOP_RIGHT: The top right corner
 * @SIT_RECT_CORNER_BOTTOM_RIGHT: The bottom right corner
 * @SIT_RECT_CORNER_BOTTOM_LEFT: The bottom left corner
 *
 * The corner indices used by `SitRoundedRect`.
 */
typedef enum {
  SIT_RECT_CORNER_TOP_LEFT,
  SIT_RECT_CORNER_TOP_RIGHT,
  SIT_RECT_CORNER_BOTTOM_RIGHT,
  SIT_RECT_CORNER_BOTTOM_LEFT
} SitRectCorner;

/**
 * SitFillRule:
 * @SIT_FILL_RULE_WINDING: If the path crosses the ray from
 *   left-to-right, counts +1. If the path crosses the ray
 *   from right to left, counts -1. (Left and right are determined
 *   from the perspective of looking along the ray from the starting
 *   point.) If the total count is non-zero, the point will be filled.
 * @SIT_FILL_RULE_EVEN_ODD: Counts the total number of
 *   intersections, without regard to the orientation of the contour. If
 *   the total number of intersections is odd, the point will be
 *   filled.
 *
 * Specifies how paths are filled.
 *
 * Whether or not a point is included in the fill is determined by taking
 * a ray from that point to infinity and looking at intersections with the
 * path. The ray can be in any direction, as long as it doesn't pass through
 * the end point of a segment or have a tricky intersection such as
 * intersecting tangent to the path.
 *
 * (Note that filling is not actually implemented in this way. This
 * is just a description of the rule that is applied.)
 *
 * New entries may be added in future versions.
 *
 * Since: 4.14
 */
typedef enum {
  SIT_FILL_RULE_WINDING,
  SIT_FILL_RULE_EVEN_ODD
} SitFillRule;

/**
 * SitIsolation:
 * @SIT_ISOLATION_NONE: No isolation is defined.
 * @SIT_ISOLATION_BACKGROUND: If the background should be made available.
 *   If the background is not available, future operations will be rendered
 *   to a transparent background and added to the existing background later.
 * @SIT_ISOLATION_COPY_PASTE: If copies should be available to paste nodes.
 *   If copies are not available, paste nodes can only paste from copies that
 *   are made inside the isolated contents.
 * @SIT_ISOLATION_ALL: Isolate everything. This will include features that
 *   are added in the future.
 *
 * These flags describe the types of isolations possible with a
 * [class@Sit.IsolationNode].
 *
 * More isolation options may be added in the future.
 *
 * Since: 4.22
 */
typedef enum {
  SIT_ISOLATION_NONE       = 0,
  SIT_ISOLATION_BACKGROUND = 1 << 0,
  SIT_ISOLATION_COPY_PASTE = 1 << 1,
  SIT_ISOLATION_ALL        = -1
} SitIsolation;

/**
 * SitLineCap:
 * @SIT_LINE_CAP_BUTT: Start and stop the line exactly at the start
 *   and end point
 * @SIT_LINE_CAP_ROUND: Use a round ending, the center of the circle
 *   is the start or end point
 * @SIT_LINE_CAP_SQUARE: use squared ending, the center of the square
 *   is the start or end point
 *
 * Specifies how to render the start and end points of contours or
 * dashes when stroking.
 *
 * The default line cap style is `SIT_LINE_CAP_BUTT`.
 *
 * New entries may be added in future versions.
 *
 * <figure>
 *   <picture>
 *     <source srcset="caps-dark.png" media="(prefers-color-scheme: dark)">
 *     <img alt="Line Cap Styles" src="caps-light.png">
 *   </picture>
 *   <figcaption>SIT_LINE_CAP_BUTT, SIT_LINE_CAP_ROUND, SIT_LINE_CAP_SQUARE</figcaption>
 * </figure>
 *
 * Since: 4.14
 */
typedef enum {
  SIT_LINE_CAP_BUTT,
  SIT_LINE_CAP_ROUND,
  SIT_LINE_CAP_SQUARE
} SitLineCap;

/**
 * SitLineJoin:
 * @SIT_LINE_JOIN_MITER: Use a sharp angled corner
 * @SIT_LINE_JOIN_ROUND: Use a round join, the center of the circle is
 *   the join point
 * @SIT_LINE_JOIN_BEVEL: use a cut-off join, the join is cut off at half
 *   the line width from the joint point
 *
 * Specifies how to render the junction of two lines when stroking.
 *
 * The default line join style is `SIT_LINE_JOIN_MITER`.
 *
 * New entries may be added in future versions.
 *
 * <figure>
 *   <picture>
 *     <source srcset="join-dark.png" media="(prefers-color-scheme: dark)">
 *     <img alt="Line Join Styles" src="join-light.png">
 *   </picture>
 *   <figcaption>SIT_LINE_JOINT_MITER, SIT_LINE_JOINT_ROUND, SIT_LINE_JOIN_BEVEL</figcaption>
 * </figure>
 *
 * Since: 4.14
 */
typedef enum {
  SIT_LINE_JOIN_MITER,
  SIT_LINE_JOIN_ROUND,
  SIT_LINE_JOIN_BEVEL,
} SitLineJoin;

/**
 * SitPathOperation:
 * @SIT_PATH_MOVE: A move-to operation, with 1 point describing the target point.
 * @SIT_PATH_CLOSE: A close operation ending the current contour with a line back
 *   to the starting point. Two points describe the start and end of the line.
 * @SIT_PATH_LINE: A line-to operation, with 2 points describing the start and
 *   end point of a straight line.
 * @SIT_PATH_QUAD: A curve-to operation describing a quadratic Bézier curve
 *   with 3 points describing the start point, the control point and the end
 *   point of the curve.
 * @SIT_PATH_CUBIC: A curve-to operation describing a cubic Bézier curve with 4
 *   points describing the start point, the two control points and the end point
 *   of the curve.
 * @SIT_PATH_CONIC: A rational quadratic Bézier curve with 3 points describing
 *   the start point, control point and end point of the curve. A weight for the
 *   curve will be passed, too.
 *
 * Describes the segments of a `SitPath`.
 *
 * More values may be added in the future.
 *
 * Since: 4.14
 */
typedef enum {
  SIT_PATH_MOVE,
  SIT_PATH_CLOSE,
  SIT_PATH_LINE,
  SIT_PATH_QUAD,
  SIT_PATH_CUBIC,
  SIT_PATH_CONIC,
} SitPathOperation;

/**
 * SitPathDirection:
 * @SIT_PATH_FROM_START: The tangent in path direction of the incoming side
 *   of the path
 * @SIT_PATH_TO_START: The tangent against path direction of the incoming side
 *   of the path
 * @SIT_PATH_TO_END: The tangent in path direction of the outgoing side
 *   of the path
 * @SIT_PATH_FROM_END: The tangent against path direction of the outgoing
 *   side of the path
 *
 * Used to pick one of the four tangents at a given point on the path.
 *
 * Note that the directions for @SIT_PATH_FROM_START/@SIT_PATH_TO_END and
 * @SIT_PATH_TO_START/@SIT_PATH_FROM_END will coincide for smooth points.
 * Only sharp turns will exhibit four different directions.
 *
 * <picture>
 *   <source srcset="directions-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="Path Tangents" src="directions-light.png">
 * </picture>
 *
 * Since: 4.14
 */
typedef enum {
  SIT_PATH_FROM_START,
  SIT_PATH_TO_START,
  SIT_PATH_TO_END,
  SIT_PATH_FROM_END,
} SitPathDirection;

/**
 * SitSerializationError:
 * @SIT_SERIALIZATION_UNSUPPORTED_FORMAT: The format can not be identified
 * @SIT_SERIALIZATION_UNSUPPORTED_VERSION: The version of the data is not
 *   understood
 * @SIT_SERIALIZATION_INVALID_DATA: The given data may not exist in
 *   a proper serialization
 *
 * Errors that can happen during (de)serialization.
 */
typedef enum {
  SIT_SERIALIZATION_UNSUPPORTED_FORMAT,
  SIT_SERIALIZATION_UNSUPPORTED_VERSION,
  SIT_SERIALIZATION_INVALID_DATA
} SitSerializationError;

/**
 * SitTransformCategory:
 * @SIT_TRANSFORM_CATEGORY_UNKNOWN: The category of the matrix has not been
 *   determined.
 * @SIT_TRANSFORM_CATEGORY_ANY: Analyzing the matrix concluded that it does
 *   not fit in any other category.
 * @SIT_TRANSFORM_CATEGORY_3D: The matrix is a 3D matrix. This means that
 *   the w column (the last column) has the values (0, 0, 0, 1).
 * @SIT_TRANSFORM_CATEGORY_2D: The matrix is a 2D matrix. This is equivalent
 *   to graphene_matrix_is_2d() returning %TRUE. In particular, this
 *   means that Cairo can deal with the matrix.
 * @SIT_TRANSFORM_CATEGORY_2D_AFFINE: The matrix is a combination of 2D scale
 *   and 2D translation operations. In particular, this means that any
 *   rectangle can be transformed exactly using this matrix.
 * @SIT_TRANSFORM_CATEGORY_2D_TRANSLATE: The matrix is a 2D translation.
 * @SIT_TRANSFORM_CATEGORY_IDENTITY: The matrix is the identity matrix.
 *
 * The categories of matrices relevant for SIT and SIT.
 *
 * Note that any category includes matrices of all later categories.
 * So if you want to for example check if a matrix is a 2D matrix,
 * `category >= SIT_TRANSFORM_CATEGORY_2D` is the way to do this.
 *
 * Also keep in mind that rounding errors may cause matrices to not
 * conform to their categories. Otherwise, matrix operations done via
 * multiplication will not worsen categories. So for the matrix
 * multiplication `C = A * B`, `category(C) = MIN (category(A), category(B))`.
 */
typedef enum
{
  SIT_TRANSFORM_CATEGORY_UNKNOWN,
  SIT_TRANSFORM_CATEGORY_ANY,
  SIT_TRANSFORM_CATEGORY_3D,
  SIT_TRANSFORM_CATEGORY_2D,
  SIT_TRANSFORM_CATEGORY_2D_AFFINE,
  SIT_TRANSFORM_CATEGORY_2D_TRANSLATE,
  SIT_TRANSFORM_CATEGORY_IDENTITY
} SitTransformCategory;

/**
 * SitGLUniformType:
 * @SIT_GL_UNIFORM_TYPE_NONE: No type, used for uninitialized or unspecified values.
 * @SIT_GL_UNIFORM_TYPE_FLOAT: A float uniform
 * @SIT_GL_UNIFORM_TYPE_INT: A GLSL int / gint32 uniform
 * @SIT_GL_UNIFORM_TYPE_UINT: A GLSL uint / guint32 uniform
 * @SIT_GL_UNIFORM_TYPE_BOOL: A GLSL bool / gboolean uniform
 * @SIT_GL_UNIFORM_TYPE_VEC2: A GLSL vec2 / graphene_vec2_t uniform
 * @SIT_GL_UNIFORM_TYPE_VEC3: A GLSL vec3 / graphene_vec3_t uniform
 * @SIT_GL_UNIFORM_TYPE_VEC4: A GLSL vec4 / graphene_vec4_t uniform
 *
 * Defines the types of the uniforms that `SitGLShaders` declare.
 *
 * It defines both what the type is called in the GLSL shader
 * code, and what the corresponding C type is on the Sit side.
 *
 * Deprecated: 4.16
 */
typedef enum
{
  SIT_GL_UNIFORM_TYPE_NONE,
  SIT_GL_UNIFORM_TYPE_FLOAT,
  SIT_GL_UNIFORM_TYPE_INT,
  SIT_GL_UNIFORM_TYPE_UINT,
  SIT_GL_UNIFORM_TYPE_BOOL,
  SIT_GL_UNIFORM_TYPE_VEC2,
  SIT_GL_UNIFORM_TYPE_VEC3,
  SIT_GL_UNIFORM_TYPE_VEC4,
} SitGLUniformType;

/**
 * SitMaskMode:
 * @SIT_MASK_MODE_ALPHA: Use the alpha channel of the mask
 * @SIT_MASK_MODE_INVERTED_ALPHA: Use the inverted alpha channel of the mask
 * @SIT_MASK_MODE_LUMINANCE: Use the luminance of the mask,
 *     multiplied by mask alpha
 * @SIT_MASK_MODE_INVERTED_LUMINANCE: Use the inverted luminance of the mask,
 *     multiplied by mask alpha
 *
 * The mask modes available for mask nodes.
 *
 * Since: 4.10
 */
typedef enum
{
  SIT_MASK_MODE_ALPHA,
  SIT_MASK_MODE_INVERTED_ALPHA,
  SIT_MASK_MODE_LUMINANCE,
  SIT_MASK_MODE_INVERTED_LUMINANCE
} SitMaskMode;
