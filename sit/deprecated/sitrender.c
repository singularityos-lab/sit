/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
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

#include "sitrender.h"

#include <math.h>

#include "sitcsscornervalueprivate.h"
#include "sitcssimagevalueprivate.h"
#include "sitcssnumbervalueprivate.h"
#include "sitcsscolorvalueprivate.h"
#include "sitcssshadowvalueprivate.h"
#include "sitcsstransformvalueprivate.h"
#include "sitrendericonprivate.h"
#include "sitrenderborderprivate.h"
#include "sitrenderbackgroundprivate.h"
#include "sitrenderlayoutprivate.h"
#include "sitstylecontextprivate.h"
#include "sitsettings.h"

#include "sit/render/sitroundedrectprivate.h"
#include <sit/display/sittextureprivate.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
sit_do_render_icon (SitStyleContext        *context,
                    cairo_t                *cr,
                    double                  x,
                    double                  y,
                    double                  width,
                    double                  height)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;

  snapshot = sit_snapshot_new ();
  sit_css_style_snapshot_icon (sit_style_context_lookup_style (context), snapshot, width, height);
  node = sit_snapshot_free_to_node (snapshot);
  if (node == NULL)
    return;

  cairo_save (cr);
  cairo_translate (cr, x, y);
  sit_render_node_draw (node, cr);
  cairo_restore (cr);

  sit_render_node_unref (node);
}

/**
 * sit_render_check:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Renders a checkmark (as in a `SitCheckButton`).
 *
 * The %SIT_STATE_FLAG_CHECKED state determines whether the check is
 * on or off, and %SIT_STATE_FLAG_INCONSISTENT determines whether it
 * should be marked as undefined.
 *
 * Typical checkmark rendering:
 *
 * ![](checks.png)
 *
 * Deprecated: 4.10
 **/
void
sit_render_check (SitStyleContext *context,
                  cairo_t         *cr,
                  double           x,
                  double           y,
                  double           width,
                  double           height)
{
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (width <= 0 || height <= 0)
    return;

  sit_do_render_icon (context, cr, x, y, width, height);
}

/**
 * sit_render_option:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Renders an option mark (as in a radio button), the %SIT_STATE_FLAG_CHECKED
 * state will determine whether the option is on or off, and
 * %SIT_STATE_FLAG_INCONSISTENT whether it should be marked as undefined.
 *
 * Typical option mark rendering:
 *
 * ![](options.png)
 *
 * Deprecated: 4.10
 **/
void
sit_render_option (SitStyleContext *context,
                   cairo_t         *cr,
                   double           x,
                   double           y,
                   double           width,
                   double           height)
{
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (width <= 0 || height <= 0)
    return;

  sit_do_render_icon (context, cr, x, y, width, height);
}

/**
 * sit_render_arrow:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @angle: arrow angle from 0 to 2 * %G_PI, being 0 the arrow pointing to the north
 * @x: X origin of the render area
 * @y: Y origin of the render area
 * @size: square side for render area
 *
 * Renders an arrow pointing to @angle.
 *
 * Typical arrow rendering at 0, 1⁄2 π;, π; and 3⁄2 π:
 *
 * ![](arrows.png)
 *
 * Deprecated: 4.10
 **/
void
sit_render_arrow (SitStyleContext *context,
                  cairo_t         *cr,
                  double           angle,
                  double           x,
                  double           y,
                  double           size)
{
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (size <= 0)
    return;

  sit_do_render_icon (context, cr, x, y, size, size);
}

/**
 * sit_render_background:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Renders the background of an element.
 *
 * Typical background rendering, showing the effect of
 * `background-image`, `border-width` and `border-radius`:
 *
 * ![](background.png)
 *
 * Deprecated: 4.10
 **/
void
sit_render_background (SitStyleContext *context,
                       cairo_t         *cr,
                       double           x,
                       double           y,
                       double           width,
                       double           height)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;

  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (width <= 0 || height <= 0)
    return;

  snapshot = sit_snapshot_new ();
  sit_snapshot_render_background (snapshot, context, x, y, width, height);
  node = sit_snapshot_free_to_node (snapshot);
  if (node == NULL)
    return;

  cairo_save (cr);
  sit_render_node_draw (node, cr);
  cairo_restore (cr);

  sit_render_node_unref (node);
}

/**
 * sit_render_frame:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Renders a frame around the rectangle defined by @x, @y, @width, @height.
 *
 * Examples of frame rendering, showing the effect of `border-image`,
 * `border-color`, `border-width`, `border-radius` and junctions:
 *
 * ![](frames.png)
 *
 * Deprecated: 4.10
 **/
void
sit_render_frame (SitStyleContext *context,
                  cairo_t         *cr,
                  double           x,
                  double           y,
                  double           width,
                  double           height)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;

  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (width <= 0 || height <= 0)
    return;

  snapshot = sit_snapshot_new ();
  sit_snapshot_render_frame (snapshot, context, x, y, width, height);
  node = sit_snapshot_free_to_node (snapshot);
  if (node == NULL)
    return;

  cairo_save (cr);
  sit_render_node_draw (node, cr);
  cairo_restore (cr);

  sit_render_node_unref (node);
}

/**
 * sit_render_expander:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Renders an expander (as used in `SitTreeView` and `SitExpander`) in the area
 * defined by @x, @y, @width, @height. The state %SIT_STATE_FLAG_CHECKED
 * determines whether the expander is collapsed or expanded.
 *
 * Typical expander rendering:
 *
 * ![](expanders.png)
 *
 * Deprecated: 4.10
 **/
void
sit_render_expander (SitStyleContext *context,
                     cairo_t         *cr,
                     double           x,
                     double           y,
                     double           width,
                     double           height)
{
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (width <= 0 || height <= 0)
    return;

  sit_do_render_icon (context, cr, x, y, width, height);
}

/**
 * sit_render_focus:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Renders a focus indicator on the rectangle determined by @x, @y, @width, @height.
 *
 * Typical focus rendering:
 *
 * ![](focus.png)
 *
 * Deprecated: 4.10
 **/
void
sit_render_focus (SitStyleContext *context,
                  cairo_t         *cr,
                  double           x,
                  double           y,
                  double           width,
                  double           height)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;

  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (width <= 0 || height <= 0)
    return;

  snapshot = sit_snapshot_new ();
  sit_snapshot_render_frame (snapshot, context, x, y, width, height);
  node = sit_snapshot_free_to_node (snapshot);
  if (node == NULL)
    return;

  cairo_save (cr);
  sit_render_node_draw (node, cr);
  cairo_restore (cr);

  sit_render_node_unref (node);
}

/**
 * sit_render_layout:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin
 * @y: Y origin
 * @layout: the `PangoLayout` to render
 *
 * Renders @layout on the coordinates @x, @y
 *
 * Deprecated: 4.10
 **/
void
sit_render_layout (SitStyleContext *context,
                   cairo_t         *cr,
                   double           x,
                   double           y,
                   PangoLayout     *layout)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;

  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (PANGO_IS_LAYOUT (layout));
  g_return_if_fail (cr != NULL);

  snapshot = sit_snapshot_new ();
  sit_snapshot_render_layout (snapshot, context, x, y, layout); 
  node = sit_snapshot_free_to_node (snapshot);
  if (node == NULL)
    return;

  cairo_save (cr);
  sit_render_node_draw (node, cr);
  cairo_restore (cr);

  sit_render_node_unref (node);
}

/**
 * sit_render_line:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x0: X coordinate for the origin of the line
 * @y0: Y coordinate for the origin of the line
 * @x1: X coordinate for the end of the line
 * @y1: Y coordinate for the end of the line
 *
 * Renders a line from (x0, y0) to (x1, y1).
 *
 * Deprecated: 4.10
 **/
void
sit_render_line (SitStyleContext *context,
                 cairo_t         *cr,
                 double           x0,
                 double           y0,
                 double           x1,
                 double           y1)
{
  const SitRGBA *color;

  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  cairo_save (cr);

  color = sit_css_color_value_get_rgba (_sit_style_context_peek_property (context, SIT_CSS_PROPERTY_COLOR));

  cairo_set_line_cap (cr, CAIRO_LINE_CAP_SQUARE);
  cairo_set_line_width (cr, 1);

  cairo_move_to (cr, x0 + 0.5, y0 + 0.5);
  cairo_line_to (cr, x1 + 0.5, y1 + 0.5);

  sit_cairo_set_source_rgba (cr, color);
  cairo_stroke (cr);

  cairo_restore (cr);
}

/**
 * sit_render_handle:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Renders a handle (as in `SitPaned` and `SitWindow`’s resize grip),
 * in the rectangle determined by @x, @y, @width, @height.
 *
 * Handles rendered for the paned and grip classes:
 *
 * ![](handles.png)
 *
 * Deprecated: 4.10
 **/
void
sit_render_handle (SitStyleContext *context,
                   cairo_t         *cr,
                   double           x,
                   double           y,
                   double           width,
                   double           height)
{
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (width <= 0 || height <= 0)
    return;

  sit_render_background (context, cr, x, y, width, height);
  sit_render_frame (context, cr, x, y, width, height);

  sit_do_render_icon (context, cr, x, y, width, height);
}

/**
 * sit_render_activity:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Renders an activity indicator (such as in `SitSpinner`).
 * The state %SIT_STATE_FLAG_CHECKED determines whether there is
 * activity going on.
 *
 * Deprecated: 4.10
 **/
void
sit_render_activity (SitStyleContext *context,
                     cairo_t         *cr,
                     double           x,
                     double           y,
                     double           width,
                     double           height)
{
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (cr != NULL);

  if (width <= 0 || height <= 0)
    return;

  sit_do_render_icon (context, cr, x, y, width, height);
}

/**
 * sit_render_icon:
 * @context: a `SitStyleContext`
 * @cr: a `cairo_t`
 * @texture: a `SitTexture` containing the icon to draw
 * @x: X position for the @texture
 * @y: Y position for the @texture
 *
 * Renders the icon in @texture at the specified @x and @y coordinates.
 *
 * This function will render the icon in @texture at exactly its size,
 * regardless of scaling factors, which may not be appropriate when
 * drawing on displays with high pixel densities.
 *
 * Deprecated: 4.10
 **/
void
sit_render_icon (SitStyleContext *context,
                 cairo_t         *cr,
                 SitTexture      *texture,
                 double           x,
                 double           y)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;

  snapshot = sit_snapshot_new ();
  sit_css_style_snapshot_icon_paintable (sit_style_context_lookup_style (context),
                                         snapshot,
                                         SIT_PAINTABLE (texture),
                                         sit_texture_get_width (texture),
                                         sit_texture_get_height (texture));
  node = sit_snapshot_free_to_node (snapshot);
  if (node == NULL)
    return;

  cairo_save (cr);
  cairo_translate (cr, x, y);
  sit_render_node_draw (node, cr);
  cairo_restore (cr);
}


/**
 * sit_snapshot_render_background:
 * @snapshot: a `SitSnapshot`
 * @context: the style context that defines the background
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Creates a render node for the CSS background according to @context,
 * and appends it to the current node of @snapshot, without changing
 * the current node.
 *
 * Deprecated: 4.10
 */
void
sit_snapshot_render_background (SitSnapshot     *snapshot,
                                SitStyleContext *context,
                                double           x,
                                double           y,
                                double           width,
                                double           height)
{
  SitCssBoxes boxes;

  g_return_if_fail (snapshot != NULL);
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));

  sit_css_boxes_init_border_box (&boxes,
                                 sit_style_context_lookup_style (context),
                                 x, y, width, height);
  sit_css_style_snapshot_background (&boxes, snapshot);
}

/**
 * sit_snapshot_render_frame:
 * @snapshot: a `SitSnapshot`
 * @context: the style context that defines the frame
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Creates a render node for the CSS border according to @context,
 * and appends it to the current node of @snapshot, without changing
 * the current node.
 *
 * Deprecated: 4.10
 */
void
sit_snapshot_render_frame (SitSnapshot     *snapshot,
                           SitStyleContext *context,
                           double           x,
                           double           y,
                           double           width,
                           double           height)
{
  SitCssBoxes boxes;

  g_return_if_fail (snapshot != NULL);
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));

  sit_css_boxes_init_border_box (&boxes,
                                 sit_style_context_lookup_style (context),
                                 x, y, width, height);
  sit_css_style_snapshot_border (&boxes, snapshot);
}

/**
 * sit_snapshot_render_focus:
 * @snapshot: a `SitSnapshot`
 * @context: the style context that defines the focus ring
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @width: rectangle width
 * @height: rectangle height
 *
 * Creates a render node for the focus outline according to @context,
 * and appends it to the current node of @snapshot, without changing
 * the current node.
 *
 * Deprecated: 4.10
 */
void
sit_snapshot_render_focus (SitSnapshot     *snapshot,
                           SitStyleContext *context,
                           double           x,
                           double           y,
                           double           width,
                           double           height)
{
  SitCssBoxes boxes;

  g_return_if_fail (snapshot != NULL);
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));

  sit_css_boxes_init_border_box (&boxes,
                                 sit_style_context_lookup_style (context),
                                 x, y, width, height);
  sit_css_style_snapshot_outline (&boxes, snapshot);
}

/**
 * sit_snapshot_render_layout:
 * @snapshot: a `SitSnapshot`
 * @context: the style context that defines the text
 * @x: X origin of the rectangle
 * @y: Y origin of the rectangle
 * @layout: the `PangoLayout` to render
 *
 * Creates a render node for rendering @layout according to the style
 * information in @context, and appends it to the current node of @snapshot,
 * without changing the current node.
 *
 * Deprecated: 4.10
 */
void
sit_snapshot_render_layout (SitSnapshot     *snapshot,
                            SitStyleContext *context,
                            double           x,
                            double           y,
                            PangoLayout     *layout)
{
  SitCssBoxes boxes;

  g_return_if_fail (snapshot != NULL);
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (PANGO_IS_LAYOUT (layout));

  sit_css_boxes_init_border_box (&boxes,
                                 sit_style_context_lookup_style (context),
                                 x, y, 0, 0);
  sit_css_style_snapshot_layout (&boxes, snapshot, x, y, layout);
}

/**
 * sit_snapshot_render_insertion_cursor:
 * @snapshot: snapshot to render to
 * @context: a `SitStyleContext`
 * @x: X origin
 * @y: Y origin
 * @layout: the `PangoLayout` of the text
 * @index: the index in the `PangoLayout`
 * @direction: the `PangoDirection` of the text
 *
 * Draws a text caret using @snapshot at the specified index of @layout.
 *
 * Deprecated: 4.10
 */
void
sit_snapshot_render_insertion_cursor (SitSnapshot     *snapshot,
                                      SitStyleContext *context,
                                      double           x,
                                      double           y,
                                      PangoLayout     *layout,
                                      int              index,
                                      PangoDirection   direction)
{
  SitCssBoxes boxes;
  SitDisplay *display;

  g_return_if_fail (snapshot != NULL);
  g_return_if_fail (SIT_IS_STYLE_CONTEXT (context));
  g_return_if_fail (PANGO_IS_LAYOUT (layout));
  g_return_if_fail (index >= 0);

  sit_css_boxes_init_border_box (&boxes,
                                 sit_style_context_lookup_style (context),
                                 x, y, 0, 0);

  display = sit_style_context_get_display (context);
  sit_css_style_snapshot_caret (&boxes, display, snapshot, x, y, layout, index, direction);
}
