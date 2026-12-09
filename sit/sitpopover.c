/* GTK - The GIMP Toolkit
 * Copyright (C) 2019 Red Hat, Inc.
 *
 * Authors:
 * - Matthias Clasen <mclasen@redhat.com>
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

/**
 * SitPopover:
 *
 * Presents a bubble-like popup.
 *
 * <picture>
 *   <source srcset="popover-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitPopover" src="popover.png">
 * </picture>
 *
 * It is primarily meant to provide context-dependent information
 * or options. Popovers are attached to a parent widget. The parent widget
 * must support popover children, as [class@Sit.MenuButton] and
 * [class@Sit.PopoverMenuBar] do. If you want to make a custom widget that
 * has an attached popover, you need to call [method@Sit.Popover.present]
 * in your [vfunc@Sit.Widget.size_allocate] vfunc, in order to update the
 * positioning of the popover.
 *
 * The position of a popover relative to the widget it is attached to
 * can also be changed with [method@Sit.Popover.set_position]. By default,
 * it points to the whole widget area, but it can be made to point to
 * a specific area using [method@Sit.Popover.set_pointing_to].
 *
 * By default, `SitPopover` performs a grab, in order to ensure input
 * events get redirected to it while it is shown, and also so the popover
 * is dismissed in the expected situations (clicks outside the popover,
 * or the Escape key being pressed). If no such modal behavior is desired
 * on a popover, [method@Sit.Popover.set_autohide] may be called on it to
 * tweak its behavior.
 *
 * ## SitPopover as menu replacement
 *
 * `SitPopover` is often used to replace menus. The best way to do this
 * is to use the [class@Sit.PopoverMenu] subclass which supports being
 * populated from a `GMenuModel` with [ctor@Sit.PopoverMenu.new_from_model].
 *
 * ```xml
 * <section>
 *   <attribute name="display-hint">horizontal-buttons</attribute>
 *   <item>
 *     <attribute name="label">Cut</attribute>
 *     <attribute name="action">app.cut</attribute>
 *     <attribute name="verb-icon">edit-cut-symbolic</attribute>
 *   </item>
 *   <item>
 *     <attribute name="label">Copy</attribute>
 *     <attribute name="action">app.copy</attribute>
 *     <attribute name="verb-icon">edit-copy-symbolic</attribute>
 *   </item>
 *   <item>
 *     <attribute name="label">Paste</attribute>
 *     <attribute name="action">app.paste</attribute>
 *     <attribute name="verb-icon">edit-paste-symbolic</attribute>
 *   </item>
 * </section>
 * ```
 *
 * # Shortcuts and Gestures
 *
 * `SitPopover` supports the following keyboard shortcuts:
 *
 * - <kbd>Escape</kbd> closes the popover.
 * - <kbd>Alt</kbd> makes the mnemonics visible.
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.Popover::activate-default]
 *
 * # CSS nodes
 *
 * ```
 * popover.background[.menu]
 * ├── arrow
 * ╰── contents
 *     ╰── <child>
 * ```
 *
 * `SitPopover` has a main node with name `popover`, an arrow with name `arrow`,
 * and another node for the content named `contents`. The `popover` node always
 * gets the `.background` style class. It also gets the `.menu` style class
 * if the popover is menu-like, e.g. is a [class@Sit.PopoverMenu].
 *
 * Particular uses of `SitPopover`, such as touch selection popups or
 * magnifiers in `SitEntry` or `SitTextView` get style classes like
 * `.touch-selection` or `.magnifier` to differentiate from plain popovers.
 *
 * When styling a popover directly, the `popover` node should usually
 * not have any background. The visible part of the popover can have
 * a shadow. To specify it in CSS, set the box-shadow of the `contents` node.
 *
 * Note that, in order to accomplish appropriate arrow visuals, `SitPopover`
 * uses custom drawing for the `arrow` node. This makes it possible for the
 * arrow to change its shape dynamically, but it also limits the possibilities
 * of styling it using CSS. In particular, the `arrow` gets drawn over the
 * `content` node's border and shadow, so they look like one shape, which
 * means that the border width of the `content` node and the `arrow` node should
 * be the same. The arrow also does not support any border shape other than
 * solid, no border-radius, only one border width (border-bottom-width is
 * used) and no box-shadow.
 */

#include "config.h"

#include "sitpopoverprivate.h"
#include "sitpopovermenuprivate.h"
#include "sitnative.h"
#include "sitwidgetprivate.h"
#include "siteventcontrollerkey.h"
#include "siteventcontrollerfocus.h"
#include "siteventcontrollerlegacy.h"
#include "sitbinlayout.h"
#include "sitenums.h"
#include "sittypebuiltins.h"
#include "sitpopovercontentprivate.h"
#include "sitprivate.h"
#include "sitmain.h"
#include "sitstack.h"
#include "sitmenusectionboxprivate.h"
#include "sit/display/siteventsprivate.h"
#include "sitpointerfocusprivate.h"
#include "sitcsscolorvalueprivate.h"
#include "sit/render/sitrendersnapshot.h"
#include "sitrenderbackgroundprivate.h"
#include "sitshortcutmanager.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sittooltipprivate.h"
#include "sitcssboxesimplprivate.h"
#include "sitnativeprivate.h"

#include "sitroundedboxprivate.h"
#include "sit/render/sitrendererprivate.h"
#include "sit/render/sitroundedrectprivate.h"
#include "sitcssshadowvalueprivate.h"
#include "sitcsscornervalueprivate.h"

#include "sit/display/sitsurfaceprivate.h"

#include <string.h> /* memset */

#define MNEMONICS_DELAY 300 /* ms */

#define TAIL_GAP_WIDTH  24
#define TAIL_HEIGHT     12

#define POS_IS_VERTICAL(p) ((p) == SIT_POS_TOP || (p) == SIT_POS_BOTTOM)

typedef struct {
  SitSurface *surface;
  SitRenderer *renderer;
  SitWidget *default_widget;

  SitRectangle pointing_to;
  gboolean has_pointing_to;
  guint surface_transform_changed_cb;
  SitPositionType position;
  gboolean autohide;
  gboolean has_arrow;
  gboolean mnemonics_visible;
  gboolean cascade_popdown;

  int x_offset;
  int y_offset;

  guint mnemonics_display_timeout_id;

  SitWidget *child;
  SitWidget *contents_widget;
  SitCssNode *arrow_node;
  SitRenderNode *arrow_render_node;

  SitPopupLayout *layout;
  SitRectangle final_rect;
  SitPositionType final_position;

  SitSurface *slide_surface;
  SitEventSequence *slide_sequence;
  SitWidget *slide_hot;
} SitPopoverPrivate;


enum {
  CLOSED,
  ACTIVATE_DEFAULT,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };

enum {
  PROP_POINTING_TO = 1,
  PROP_POSITION,
  PROP_AUTOHIDE,
  PROP_DEFAULT_WIDGET,
  PROP_HAS_ARROW,
  PROP_MNEMONICS_VISIBLE,
  PROP_CHILD,
  PROP_CASCADE_POPDOWN,
  NUM_PROPERTIES
};

static GParamSpec *properties[NUM_PROPERTIES] = { NULL };

static void sit_popover_buildable_init (SitBuildableIface *iface);

static void sit_popover_shortcut_manager_interface_init (SitShortcutManagerInterface *iface);
static void sit_popover_native_interface_init (SitNativeInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitPopover, sit_popover, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitPopover)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_popover_buildable_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_SHORTCUT_MANAGER,
                                                sit_popover_shortcut_manager_interface_init)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_NATIVE,
                                                sit_popover_native_interface_init))

static SitSurface *offered_slide_surface;
static SitEventSequence *offered_slide_sequence;

void
sit_popover_offer_touch_slide (SitSurface       *surface,
                               SitEventSequence *sequence)
{
  if (surface == NULL || sequence == NULL)
    return;

  g_set_weak_pointer (&offered_slide_surface, surface);
  offered_slide_sequence = sequence;
}

void
sit_popover_withdraw_touch_slide (SitEventSequence *sequence)
{
  if (sequence == NULL || offered_slide_sequence != sequence)
    return;

  g_clear_weak_pointer (&offered_slide_surface);
  offered_slide_sequence = NULL;
}

static void
sit_popover_set_slide_hot (SitPopover *popover,
                           SitWidget  *hot)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  if (priv->slide_hot == hot)
    return;

  if (priv->slide_hot)
    sit_widget_unset_state_flags (priv->slide_hot, SIT_STATE_FLAG_PRELIGHT);

  g_set_weak_pointer (&priv->slide_hot, hot);

  if (hot)
    sit_widget_set_state_flags (hot, SIT_STATE_FLAG_PRELIGHT, FALSE);
}

static void
sit_popover_end_slide (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  sit_popover_set_slide_hot (popover, NULL);
  g_clear_weak_pointer (&priv->slide_surface);
  priv->slide_sequence = NULL;
}

static SitWidget *
sit_popover_slide_target (SitPopover *popover,
                          SitEvent   *event)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitWidget *widget = SIT_WIDGET (popover);
  SitWidget *picked;
  double x, y, tx, ty;

  if (priv->surface == NULL || !sit_event_get_position (event, &x, &y))
    return NULL;

  x -= sit_popup_get_position_x (SIT_POPUP (priv->surface));
  y -= sit_popup_get_position_y (SIT_POPUP (priv->surface));
  sit_native_get_surface_transform (SIT_NATIVE (popover), &tx, &ty);
  x -= tx;
  y -= ty;

  for (picked = sit_widget_pick (widget, x, y, SIT_PICK_DEFAULT);
       picked != NULL && picked != widget;
       picked = sit_widget_get_parent (picked))
    {
      if (sit_widget_class_get_activate_signal (SIT_WIDGET_GET_CLASS (picked)) != 0 &&
          sit_widget_is_sensitive (picked))
        return picked;
    }

  return NULL;
}

static gboolean
sit_popover_slide_event (SitEventControllerLegacy *controller,
                         SitEvent                 *event,
                         SitPopover               *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitEventType type = sit_event_get_event_type (event);
  SitWidget *hot;

  if (priv->slide_sequence == NULL ||
      sit_event_get_event_sequence (event) != priv->slide_sequence ||
      sit_event_get_surface (event) != priv->slide_surface)
    return FALSE;

  switch ((guint) type)
    {
    case SIT_TOUCH_UPDATE:
      sit_popover_set_slide_hot (popover, sit_popover_slide_target (popover, event));
      return TRUE;

    case SIT_TOUCH_END:
      hot = sit_popover_slide_target (popover, event);
      if (hot)
        g_object_ref (hot);
      sit_popover_end_slide (popover);
      if (hot)
        {
          sit_widget_activate (hot);
          g_object_unref (hot);
        }
      return TRUE;

    case SIT_TOUCH_CANCEL:
      sit_popover_end_slide (popover);
      return TRUE;

    default:
      return FALSE;
    }
}


static SitSurface *
sit_popover_native_get_surface (SitNative *native)
{
  SitPopover *popover = SIT_POPOVER (native);

  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  return priv->surface;
}

static SitRenderer *
sit_popover_native_get_renderer (SitNative *native)
{
  SitPopover *popover = SIT_POPOVER (native);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  return priv->renderer;
}

static void
sit_popover_native_get_surface_transform (SitNative *native,
                                          double    *x,
                                          double    *y)
{
  SitCssBoxes css_boxes;
  const graphene_rect_t *margin_rect;

  sit_css_boxes_init (&css_boxes, SIT_WIDGET (native));
  margin_rect = sit_css_boxes_get_margin_rect (&css_boxes);

  *x = - margin_rect->origin.x;
  *y = - margin_rect->origin.y;
}

static gboolean
is_gravity_facing_north (SitGravity gravity)
{
  switch (gravity)
    {
    case SIT_GRAVITY_NORTH_EAST:
    case SIT_GRAVITY_NORTH:
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_STATIC:
      return TRUE;
    case SIT_GRAVITY_SOUTH_WEST:
    case SIT_GRAVITY_WEST:
    case SIT_GRAVITY_SOUTH_EAST:
    case SIT_GRAVITY_EAST:
    case SIT_GRAVITY_CENTER:
    case SIT_GRAVITY_SOUTH:
      return FALSE;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
is_gravity_facing_south (SitGravity gravity)
{
  switch (gravity)
    {
    case SIT_GRAVITY_SOUTH_WEST:
    case SIT_GRAVITY_SOUTH_EAST:
    case SIT_GRAVITY_SOUTH:
      return TRUE;
    case SIT_GRAVITY_NORTH_EAST:
    case SIT_GRAVITY_NORTH:
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_WEST:
    case SIT_GRAVITY_EAST:
    case SIT_GRAVITY_CENTER:
      return FALSE;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
is_gravity_facing_west (SitGravity gravity)
{
  switch (gravity)
    {
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_SOUTH_WEST:
    case SIT_GRAVITY_WEST:
      return TRUE;
    case SIT_GRAVITY_NORTH_EAST:
    case SIT_GRAVITY_SOUTH_EAST:
    case SIT_GRAVITY_EAST:
    case SIT_GRAVITY_NORTH:
    case SIT_GRAVITY_CENTER:
    case SIT_GRAVITY_SOUTH:
      return FALSE;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
is_gravity_facing_east (SitGravity gravity)
{
  switch (gravity)
    {
    case SIT_GRAVITY_NORTH_EAST:
    case SIT_GRAVITY_SOUTH_EAST:
    case SIT_GRAVITY_EAST:
      return TRUE;
    case SIT_GRAVITY_NORTH_WEST:
    case SIT_GRAVITY_STATIC:
    case SIT_GRAVITY_SOUTH_WEST:
    case SIT_GRAVITY_WEST:
    case SIT_GRAVITY_NORTH:
    case SIT_GRAVITY_CENTER:
    case SIT_GRAVITY_SOUTH:
      return FALSE;
    default:
      g_assert_not_reached ();
    }
}

static gboolean
did_flip_horizontally (SitGravity original_gravity,
                       SitGravity final_gravity)
{
  g_return_val_if_fail (original_gravity, FALSE);
  g_return_val_if_fail (final_gravity, FALSE);

  if (is_gravity_facing_east (original_gravity) &&
      is_gravity_facing_west (final_gravity))
    return TRUE;

  if (is_gravity_facing_west (original_gravity) &&
      is_gravity_facing_east (final_gravity))
    return TRUE;

  return FALSE;
}

static gboolean
did_flip_vertically (SitGravity original_gravity,
                     SitGravity final_gravity)
{
  g_return_val_if_fail (original_gravity, FALSE);
  g_return_val_if_fail (final_gravity, FALSE);

  if (is_gravity_facing_north (original_gravity) &&
      is_gravity_facing_south (final_gravity))
    return TRUE;

  if (is_gravity_facing_south (original_gravity) &&
      is_gravity_facing_north (final_gravity))
    return TRUE;

  return FALSE;
}

static void
update_popover_layout (SitPopover     *popover,
                       SitPopupLayout *layout,
                       int             width,
                       int             height)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitRectangle final_rect;
  gboolean flipped_x;
  gboolean flipped_y;
  gboolean attachment_point_changed;
  SitPopup *popup = SIT_POPUP (priv->surface);
  SitPositionType position;

  g_clear_pointer (&priv->layout, sit_popup_layout_unref);
  priv->layout = layout;

  final_rect = (SitRectangle) {
    .x = sit_popup_get_position_x (SIT_POPUP (priv->surface)),
    .y = sit_popup_get_position_y (SIT_POPUP (priv->surface)),
    .width = sit_surface_get_width (priv->surface),
    .height = sit_surface_get_height (priv->surface),
  };

  flipped_x =
    did_flip_horizontally (sit_popup_layout_get_rect_anchor (layout),
                           sit_popup_get_rect_anchor (popup)) &&
    did_flip_horizontally (sit_popup_layout_get_surface_anchor (layout),
                           sit_popup_get_surface_anchor (popup));
  flipped_y =
    did_flip_vertically (sit_popup_layout_get_rect_anchor (layout),
                         sit_popup_get_rect_anchor (popup)) &&
    did_flip_vertically (sit_popup_layout_get_surface_anchor (layout),
                         sit_popup_get_surface_anchor (popup));

  attachment_point_changed = final_rect.x != priv->final_rect.x ||
                             final_rect.y != priv->final_rect.y;

  priv->final_rect = final_rect;

  position = priv->final_position;

  switch (priv->position)
    {
    case SIT_POS_LEFT:
      priv->final_position = flipped_x ? SIT_POS_RIGHT : SIT_POS_LEFT;
      break;
    case SIT_POS_RIGHT:
      priv->final_position = flipped_x ? SIT_POS_LEFT : SIT_POS_RIGHT;
      break;
    case SIT_POS_TOP:
      priv->final_position = flipped_y ? SIT_POS_BOTTOM : SIT_POS_TOP;
      break;
    case SIT_POS_BOTTOM:
      priv->final_position = flipped_y ? SIT_POS_TOP : SIT_POS_BOTTOM;
      break;
    default:
      g_assert_not_reached ();
      break;
    }

  if (priv->final_position != position ||
      priv->final_rect.width != width ||
      priv->final_rect.height != height ||
      attachment_point_changed)
    {
      sit_widget_queue_allocate (SIT_WIDGET (popover));
      g_clear_pointer (&priv->arrow_render_node, sit_render_node_unref);
    }

  sit_widget_queue_draw (SIT_WIDGET (popover));
}

static void
compute_surface_pointing_to (SitPopover   *popover,
                             SitRectangle *rect)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitWidget *parent;
  SitNative *native;
  graphene_rect_t bounds;
  double nx, ny;

  parent = sit_widget_get_parent (SIT_WIDGET (popover));
  native = sit_widget_get_native (parent);

  if (priv->has_pointing_to)
    {
      graphene_matrix_t transform;
      graphene_rect_t pointing_to = GRAPHENE_RECT_INIT (priv->pointing_to.x,
                                                        priv->pointing_to.y,
                                                        priv->pointing_to.width,
                                                        priv->pointing_to.height);

      if (!sit_widget_compute_transform (parent, SIT_WIDGET (native), &transform))
        graphene_matrix_init_identity (&transform);

      graphene_matrix_transform_bounds (&transform, &pointing_to, &bounds);
    }
  else
    {
      if (!sit_widget_compute_bounds (parent, SIT_WIDGET (native), &bounds))
        g_warning ("Failed to compute bounds");
    }

  sit_native_get_surface_transform (native, &nx, &ny);

  rect->x = (int) floor (bounds.origin.x + nx);
  rect->y = (int) floor (bounds.origin.y + ny);
  rect->width = (int) ceilf (bounds.size.width);
  rect->height = (int) ceilf (bounds.size.height);
}

static SitPopupLayout *
create_popup_layout (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitRectangle rect;
  SitGravity parent_anchor;
  SitGravity surface_anchor;
  SitAnchorHints anchor_hints;
  SitPopupLayout *layout;
  SitCssStyle *style;
  SitBorder shadow_width;
  gboolean ltr = sit_widget_get_direction (SIT_WIDGET (popover)) != SIT_TEXT_DIR_RTL;

  compute_surface_pointing_to (popover, &rect);

  style = sit_css_node_get_style (sit_widget_get_css_node (SIT_WIDGET (priv->contents_widget)));
  sit_css_shadow_value_get_extents (style->used->box_shadow, &shadow_width);

  switch (priv->position)
    {
    case SIT_POS_LEFT:
      switch (sit_widget_get_valign (SIT_WIDGET (popover)))
        {
        case SIT_ALIGN_START:
          parent_anchor = SIT_GRAVITY_NORTH_WEST;
          surface_anchor = SIT_GRAVITY_NORTH_EAST;
          break;

        case SIT_ALIGN_END:
          parent_anchor = SIT_GRAVITY_SOUTH_WEST;
          surface_anchor = SIT_GRAVITY_SOUTH_EAST;
          break;

        case SIT_ALIGN_FILL:
        case SIT_ALIGN_CENTER:
        case SIT_ALIGN_BASELINE_FILL:
        case SIT_ALIGN_BASELINE_CENTER:
        default:
          parent_anchor = SIT_GRAVITY_WEST;
          surface_anchor = SIT_GRAVITY_EAST;
          break;
        }
      anchor_hints = SIT_ANCHOR_FLIP_X | SIT_ANCHOR_SLIDE_Y;
      break;

    case SIT_POS_RIGHT:
      switch (sit_widget_get_valign (SIT_WIDGET (popover)))
        {
        case SIT_ALIGN_START:
          parent_anchor = SIT_GRAVITY_NORTH_EAST;
          surface_anchor = SIT_GRAVITY_NORTH_WEST;
          break;

        case SIT_ALIGN_END:
          parent_anchor = SIT_GRAVITY_SOUTH_EAST;
          surface_anchor = SIT_GRAVITY_SOUTH_WEST;
          break;

        case SIT_ALIGN_FILL:
        case SIT_ALIGN_CENTER:
        case SIT_ALIGN_BASELINE_FILL:
        case SIT_ALIGN_BASELINE_CENTER:
        default:
          parent_anchor = SIT_GRAVITY_EAST;
          surface_anchor = SIT_GRAVITY_WEST;
          break;
        }
      anchor_hints = SIT_ANCHOR_FLIP_X | SIT_ANCHOR_SLIDE_Y;
      break;

    case SIT_POS_TOP:
      switch (sit_widget_get_halign (SIT_WIDGET (popover)))
        {
        case SIT_ALIGN_START:
          parent_anchor = ltr ? SIT_GRAVITY_NORTH_WEST : SIT_GRAVITY_NORTH_EAST;
          surface_anchor = ltr ? SIT_GRAVITY_SOUTH_WEST : SIT_GRAVITY_SOUTH_EAST;
          break;

        case SIT_ALIGN_END:
          parent_anchor = ltr ? SIT_GRAVITY_NORTH_EAST : SIT_GRAVITY_NORTH_WEST;
          surface_anchor = ltr ? SIT_GRAVITY_SOUTH_EAST : SIT_GRAVITY_SOUTH_WEST;
          break;

        case SIT_ALIGN_FILL:
        case SIT_ALIGN_CENTER:
        case SIT_ALIGN_BASELINE_FILL:
        case SIT_ALIGN_BASELINE_CENTER:
        default:
          parent_anchor = SIT_GRAVITY_NORTH;
          surface_anchor = SIT_GRAVITY_SOUTH;
          break;
        }
      anchor_hints = SIT_ANCHOR_FLIP_Y | SIT_ANCHOR_SLIDE_X;
      break;

    case SIT_POS_BOTTOM:
      switch (sit_widget_get_halign (SIT_WIDGET (popover)))
        {
        case SIT_ALIGN_START:
          parent_anchor = ltr ? SIT_GRAVITY_SOUTH_WEST : SIT_GRAVITY_SOUTH_EAST;
          surface_anchor = ltr ? SIT_GRAVITY_NORTH_WEST : SIT_GRAVITY_NORTH_EAST;
          break;

        case SIT_ALIGN_END:
          parent_anchor = ltr ? SIT_GRAVITY_SOUTH_EAST : SIT_GRAVITY_SOUTH_WEST;
          surface_anchor = ltr ? SIT_GRAVITY_NORTH_EAST : SIT_GRAVITY_NORTH_WEST;
          break;

        case SIT_ALIGN_FILL:
        case SIT_ALIGN_CENTER:
        case SIT_ALIGN_BASELINE_FILL:
        case SIT_ALIGN_BASELINE_CENTER:
        default:
          parent_anchor = SIT_GRAVITY_SOUTH;
          surface_anchor = SIT_GRAVITY_NORTH;
          break;
        }
      anchor_hints = SIT_ANCHOR_FLIP_Y | SIT_ANCHOR_SLIDE_X;
      break;

    default:
      g_assert_not_reached ();
    }

  anchor_hints |= SIT_ANCHOR_RESIZE;

  layout = sit_popup_layout_new (&rect, parent_anchor, surface_anchor);
  sit_popup_layout_set_anchor_hints (layout, anchor_hints);
  sit_popup_layout_set_shadow_width (layout,
                                     shadow_width.left,
                                     shadow_width.right,
                                     shadow_width.top,
                                     shadow_width.bottom);

  if (priv->x_offset || priv->y_offset)
    sit_popup_layout_set_offset (layout, priv->x_offset, priv->y_offset);

  return layout;
}

static gboolean
present_popup (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitRequisition nat;
  SitPopupLayout *layout;

  layout = create_popup_layout (popover);
  sit_widget_get_preferred_size (SIT_WIDGET (popover), NULL, &nat);

  if (sit_popup_present (SIT_POPUP (priv->surface), nat.width, nat.height, layout))
    {
      update_popover_layout (popover, layout, nat.width, nat.height);
      return TRUE;
    }

  return FALSE;
}

/**
 * sit_popover_present:
 * @popover: a `SitPopover`
 *
 * Allocate a size for the `SitPopover`.
 *
 * This function needs to be called in size-allocate by widgets
 * who have a `SitPopover` as child. When using a layout manager,
 * this is happening automatically.
 *
 * To make a popover appear on screen, use [method@Sit.Popover.popup].
 */
void
sit_popover_present (SitPopover *popover)
{
  SitWidget *widget = SIT_WIDGET (popover);

  if (!_sit_widget_get_alloc_needed (widget))
    sit_widget_ensure_allocate (widget);
  else if (sit_widget_get_visible (widget))
    present_popup (popover);
}

static void
maybe_request_motion_event (SitPopover *popover)
{
  SitWidget *widget = SIT_WIDGET (popover);
  SitRoot *root = sit_widget_get_root (widget);
  SitSeat *seat;
  SitDevice *device;
  SitWidget *focus;
  SitSurface *focus_surface;

  seat = sit_display_get_default_seat (sit_widget_get_display (widget));
  if (!seat)
    return;


  device = sit_seat_get_pointer (seat);
  focus = sit_window_lookup_pointer_focus_widget (SIT_WINDOW (root),
                                                  device, NULL);
  if (!focus)
    return;

  if (!sit_widget_is_ancestor (focus, SIT_WIDGET (popover)))
    return;

  focus_surface = sit_native_get_surface (sit_widget_get_native (focus));
  sit_surface_request_motion (focus_surface);
}

static gboolean
is_acceptable_size (SitWidget *widget,
                    int        width,
                    int        height)
{
  if (sit_widget_get_request_mode (widget) == SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT)
    {
      int min_height, min_width_for_height;

      sit_widget_measure (widget, SIT_ORIENTATION_VERTICAL, -1,
                          &min_height, NULL, NULL, NULL);
      if (height < min_height)
        return FALSE;
      sit_widget_measure (widget, SIT_ORIENTATION_HORIZONTAL, height,
                          &min_width_for_height, NULL, NULL, NULL);
      if (width < min_width_for_height)
        return FALSE;
    }
  else /* SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH or CONSTANT_SIZE */
    {
      int min_width, min_height_for_width;

      sit_widget_measure (widget, SIT_ORIENTATION_HORIZONTAL, -1,
                          &min_width, NULL, NULL, NULL);
      if (width < min_width)
        return FALSE;
      sit_widget_measure (widget, SIT_ORIENTATION_VERTICAL, width,
                          &min_height_for_width, NULL, NULL, NULL);
      if (height < min_height_for_width)
        return FALSE;
    }

  return TRUE;
}

static void
sit_popover_native_layout (SitNative *native,
                           int        width,
                           int        height)
{
  SitPopover *popover = SIT_POPOVER (native);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitWidget *widget = SIT_WIDGET (popover);

  if (!is_acceptable_size (widget, width, height))
    {
      sit_popover_popdown (popover);
      return;
    }

  update_popover_layout (popover, sit_popup_layout_ref (priv->layout), width, height);

  if (sit_widget_needs_allocate (widget))
    {
      /* We know the popup's position in the toplevel's coordinate space,
       * so convert it to be relative to the parent widget to define the
       * popover's transform.
       */
      SitTransform *transform = NULL;
      double native_x, native_y;
      SitWidget *parent = sit_widget_get_parent (widget);
      SitWidget *root = SIT_WIDGET (sit_widget_get_root (parent));
      graphene_point_t parent_coords;
      if (sit_widget_compute_point (parent, root, &GRAPHENE_POINT_INIT (0, 0), &parent_coords))
        {
          transform = sit_transform_translate (transform,
                                               &GRAPHENE_POINT_INIT (
                                                 priv->final_rect.x - parent_coords.x,
                                                 priv->final_rect.y - parent_coords.y));
        }
      sit_native_get_surface_transform (native, &native_x, &native_y);
      transform = sit_transform_translate (transform,
                                           &GRAPHENE_POINT_INIT (-native_x, -native_y));
      sit_widget_allocate (widget, width, height, -1, transform);

      /* This fake motion event is needed for getting up to date pointer focus
       * and coordinates when the pointer didn't move but the layout changed
       * within the popover.
       */
      maybe_request_motion_event (popover);
    }
  else
    {
      sit_widget_ensure_allocate (widget);
    }
}

static gboolean
sit_popover_has_mnemonic_modifier_pressed (SitPopover *popover)
{
  GList *seats, *s;
  gboolean retval = FALSE;

  seats = sit_display_list_seats (sit_widget_get_display (SIT_WIDGET (popover)));

  for (s = seats; s; s = s->next)
    {
      SitDevice *dev = sit_seat_get_keyboard (s->data);
      SitModifierType mask;

      mask = sit_device_get_modifier_state (dev);
      if ((mask & sit_accelerator_get_default_mod_mask ()) == SIT_ALT_MASK)
        {
          retval = TRUE;
          break;
        }
    }

  g_list_free (seats);

  return retval;
}

static gboolean
schedule_mnemonics_visible_cb (gpointer data)
{
  SitPopover *popover = data;
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  priv->mnemonics_display_timeout_id = 0;

  sit_popover_set_mnemonics_visible (popover, TRUE);

  return G_SOURCE_REMOVE;
}

static void
sit_popover_schedule_mnemonics_visible (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  if (priv->mnemonics_display_timeout_id)
    return;

  priv->mnemonics_display_timeout_id =
    g_timeout_add (MNEMONICS_DELAY, schedule_mnemonics_visible_cb, popover);
  sit_source_set_static_name_by_id (priv->mnemonics_display_timeout_id, "[sit] popover_schedule_mnemonics_visible_cb");
}

static void
sit_popover_focus_in (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);

  if (sit_widget_get_visible (widget))
    {
      if (sit_popover_has_mnemonic_modifier_pressed (popover))
        sit_popover_schedule_mnemonics_visible (popover);
    }
}

static void
sit_popover_focus_out (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);

  sit_popover_set_mnemonics_visible (popover, FALSE);
}

static void
update_mnemonics_visible (SitPopover      *popover,
                          guint            keyval,
                          SitModifierType  state,
                          gboolean         visible)
{
  if ((keyval == SIT_KEY_Alt_L || keyval == SIT_KEY_Alt_R) &&
      ((state & (sit_accelerator_get_default_mod_mask ()) & ~(SIT_ALT_MASK)) == 0))
    {
      if (visible)
        sit_popover_schedule_mnemonics_visible (popover);
      else
        sit_popover_set_mnemonics_visible (popover, FALSE);
    }
}

static gboolean
sit_popover_key_pressed (SitWidget       *widget,
                         guint            keyval,
                         guint            keycode,
                         SitModifierType  state)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitWindow *root;

  if (keyval == SIT_KEY_Escape)
    {
      sit_popover_popdown (popover);
      return TRUE;
    }

  root = SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (popover)));
  _sit_window_update_focus_visible (root, keyval, state, TRUE);
  update_mnemonics_visible (popover, keyval, state, TRUE);

  return FALSE;
}

static gboolean
sit_popover_key_released (SitWidget       *widget,
                          guint            keyval,
                          guint            keycode,
                          SitModifierType  state)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitWindow *root;

  root = SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (popover)));
  _sit_window_update_focus_visible (root, keyval, state, FALSE);
  update_mnemonics_visible (popover, keyval, state, FALSE);

  return FALSE;
}

static void
surface_mapped_changed (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  sit_widget_set_visible (widget, sit_surface_get_mapped (priv->surface));
}

static gboolean
surface_render (SitSurface     *surface,
                cairo_region_t *region,
                SitWidget      *widget)
{
  sit_widget_render (widget, surface, region);
  return TRUE;
}

static gboolean
surface_event (SitSurface *surface,
               SitEvent   *event,
               SitWidget  *widget)
{
  sit_main_do_event (event);
  return TRUE;
}

static void
sit_popover_activate_default (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitWidget *focus_widget;

  focus_widget = sit_window_get_focus (SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (popover))));
  if (!sit_widget_is_ancestor (focus_widget, SIT_WIDGET (popover)))
    focus_widget = NULL;

  if (priv->default_widget && sit_widget_is_sensitive (priv->default_widget) &&
      (!focus_widget || !sit_widget_get_receives_default (focus_widget)
))
    sit_widget_activate (priv->default_widget);
  else if (focus_widget && sit_widget_is_sensitive (focus_widget))
    sit_widget_activate (focus_widget);
}

static void
activate_default_cb (GSimpleAction *action,
                     GVariant      *parameter,
                     gpointer       data)
{
  sit_popover_activate_default (SIT_POPOVER (data));
}

static void
add_actions (SitPopover *popover)
{
  GActionEntry entries[] = {
    { "activate", activate_default_cb, NULL, NULL, NULL },
  };

  GActionGroup *actions;

  actions = G_ACTION_GROUP (g_simple_action_group_new ());
  g_action_map_add_action_entries (G_ACTION_MAP (actions),
                                   entries, G_N_ELEMENTS (entries),
                                   popover);
  sit_widget_insert_action_group (SIT_WIDGET (popover), "default", actions);
  g_object_unref (actions);
}

static void
node_style_changed_cb (SitCssNode        *node,
                       SitCssStyleChange *change,
                       SitWidget         *widget)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (SIT_POPOVER (widget));
  g_clear_pointer (&priv->arrow_render_node, sit_render_node_unref);

  if (sit_css_style_change_affects (change, SIT_CSS_AFFECTS_SIZE))
    sit_widget_queue_resize (widget);
  else
    sit_widget_queue_draw (widget);
}

static void
sit_popover_init (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitWidget *widget = SIT_WIDGET (popover);
  SitEventController *controller;

  priv->position = SIT_POS_BOTTOM;
  priv->final_position = SIT_POS_BOTTOM;
  priv->autohide = TRUE;
  priv->has_arrow = TRUE;
  priv->cascade_popdown = FALSE;

  controller = sit_event_controller_key_new ();
  g_signal_connect_swapped (controller, "key-pressed", G_CALLBACK (sit_popover_key_pressed), popover);
  g_signal_connect_swapped (controller, "key-released", G_CALLBACK (sit_popover_key_released), popover);
  sit_widget_add_controller (SIT_WIDGET (popover), controller);

  controller = sit_event_controller_legacy_new ();
  sit_event_controller_set_propagation_phase (controller, SIT_PHASE_CAPTURE);
  g_signal_connect (controller, "event", G_CALLBACK (sit_popover_slide_event), popover);
  sit_widget_add_controller (widget, controller);

  controller = sit_event_controller_focus_new ();
  g_signal_connect_swapped (controller, "enter", G_CALLBACK (sit_popover_focus_in), popover);
  g_signal_connect_swapped (controller, "leave", G_CALLBACK (sit_popover_focus_out), popover);
  sit_widget_add_controller (widget, controller);

  priv->arrow_node = sit_css_node_new ();
  sit_css_node_set_name (priv->arrow_node, g_quark_from_static_string ("arrow"));
  sit_css_node_set_parent (priv->arrow_node, sit_widget_get_css_node (widget));
  sit_css_node_set_state (priv->arrow_node,
                          sit_css_node_get_state (sit_widget_get_css_node (widget)));
  g_signal_connect_object (priv->arrow_node, "style-changed",
                           G_CALLBACK (node_style_changed_cb), popover, 0);
  g_object_unref (priv->arrow_node);

  priv->contents_widget = sit_popover_content_new ();

  sit_widget_set_layout_manager (priv->contents_widget, sit_bin_layout_new ());
  sit_widget_set_parent (priv->contents_widget, SIT_WIDGET (popover));
  sit_widget_set_overflow (priv->contents_widget, SIT_OVERFLOW_HIDDEN);

  sit_widget_add_css_class (widget, "background");

  add_actions (popover);
}

static void
sit_popover_realize (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitSurface *parent_surface;
  SitWidget *parent;

  parent = sit_widget_get_parent (widget);
  parent_surface = sit_native_get_surface (sit_widget_get_native (parent));
  priv->surface = sit_surface_new_popup (parent_surface, priv->autohide);

  sit_surface_set_widget (priv->surface, widget);

  g_signal_connect_swapped (priv->surface, "notify::mapped", G_CALLBACK (surface_mapped_changed), widget);
  g_signal_connect (priv->surface, "render", G_CALLBACK (surface_render), widget);
  g_signal_connect (priv->surface, "event", G_CALLBACK (surface_event), widget);

  SIT_WIDGET_CLASS (sit_popover_parent_class)->realize (widget);

  priv->renderer = sit_renderer_new_for_surface_full (priv->surface, TRUE);

  sit_native_realize (SIT_NATIVE (popover));
}

static void
sit_popover_unrealize (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  sit_native_unrealize (SIT_NATIVE (popover));

  SIT_WIDGET_CLASS (sit_popover_parent_class)->unrealize (widget);

  sit_renderer_unrealize (priv->renderer);
  g_clear_object (&priv->renderer);

  g_signal_handlers_disconnect_by_func (priv->surface, surface_mapped_changed, widget);
  g_signal_handlers_disconnect_by_func (priv->surface, surface_render, widget);
  g_signal_handlers_disconnect_by_func (priv->surface, surface_event, widget);
  sit_surface_set_widget (priv->surface, NULL);
  g_clear_pointer (&priv->surface, sit_surface_destroy);
}

static gboolean
sit_popover_focus (SitWidget        *widget,
                   SitDirectionType  direction)
{
  if (!sit_widget_get_visible (widget))
    return FALSE;

  /* This code initially comes from sitpopovermenu.c */
  if (sit_widget_get_first_child (widget) == NULL)
    {
      /* Empty popover, so nothing to Tab through. */
      return FALSE;
    }
  else
    {
      /* Move focus normally, but when nothing can be focused in this direction then we cycle around. */
      if (sit_widget_focus_move (widget, direction))
        return TRUE;

      if (sit_popover_get_autohide (SIT_POPOVER (widget)))
        {
          SitWidget *p = sit_root_get_focus (sit_widget_get_root (widget));

          /* In the case where the popover doesn't have any focusable child (like
           * the SitTreePopover for combo boxes) then the focus will end up out of
           * the popover, hence creating an infinite loop below. To avoid this, just
           * say we had focus and stop here.
           */
          if (!sit_widget_is_ancestor (p, widget) && p != widget)
            return TRUE;

          /* Cycle around with (Shift+)Tab */
          if (direction == SIT_DIR_TAB_FORWARD || direction == SIT_DIR_TAB_BACKWARD)
            {
              for (;
                   p != widget;
                   p = sit_widget_get_parent (p))
                {
                  /* Unfocus everything in the popover. */
                  sit_widget_set_focus_child (p, NULL);
                }
            }
          /* Focus again from scratch */
          sit_widget_focus_move (widget, direction);
          return TRUE;
        }
      else
        {
          return FALSE;
        }
    }
}

static void
sit_popover_show (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  _sit_widget_set_visible_flag (widget, TRUE);
  sit_widget_realize (widget);
  if (!present_popup (popover))
    return;

  sit_widget_map (widget);

  if (priv->autohide)
    {
      if (!sit_widget_get_focus_child (widget))
        sit_widget_child_focus (widget, SIT_DIR_TAB_FORWARD);
    }
}

static void
sit_popover_hide (SitWidget *widget)
{
  sit_popover_set_mnemonics_visible (SIT_POPOVER (widget), FALSE);
  _sit_widget_set_visible_flag (widget, FALSE);
  sit_widget_unmap (widget);
  g_signal_emit (widget, signals[CLOSED], 0);
}

static void
unset_surface_transform_changed_cb (gpointer data)
{
  SitPopover *popover = data;
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  priv->surface_transform_changed_cb = 0;
}

static gboolean
surface_transform_changed_cb (SitWidget               *widget,
                              const graphene_matrix_t *transform,
                              gpointer                 user_data)
{
  SitPopover *popover = user_data;
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  if (priv->surface && sit_surface_get_mapped (priv->surface))
    present_popup (popover);

  return G_SOURCE_CONTINUE;
}

static void
sit_popover_map (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitWidget *parent;

  present_popup (popover);

  parent = sit_widget_get_parent (widget);
  sit_popover_end_slide (popover);
  if (offered_slide_sequence != NULL && offered_slide_surface != NULL &&
      sit_widget_get_native (parent) != NULL &&
      sit_native_get_surface (sit_widget_get_native (parent)) == offered_slide_surface)
    {
      g_set_weak_pointer (&priv->slide_surface, offered_slide_surface);
      priv->slide_sequence = offered_slide_sequence;
      g_clear_weak_pointer (&offered_slide_surface);
      offered_slide_sequence = NULL;
    }
  priv->surface_transform_changed_cb =
    sit_widget_add_surface_transform_changed_callback (parent,
                                                       surface_transform_changed_cb,
                                                       popover,
                                                       unset_surface_transform_changed_cb);

  SIT_WIDGET_CLASS (sit_popover_parent_class)->map (widget);

  if (priv->autohide)
    sit_grab_add (widget);
}

static void
sit_popover_unmap (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitWidget *parent;

  if (priv->autohide)
    sit_grab_remove (widget);

  sit_popover_end_slide (popover);
  parent = sit_widget_get_parent (widget);
  sit_widget_remove_surface_transform_changed_callback (parent,
                                                        priv->surface_transform_changed_cb);
  priv->surface_transform_changed_cb = 0;

  SIT_WIDGET_CLASS (sit_popover_parent_class)->unmap (widget);
  sit_tooltip_unset_surface (SIT_NATIVE (popover));
  sit_surface_hide (priv->surface);
}

static void
sit_popover_dispose (GObject *object)
{
  SitPopover *popover = SIT_POPOVER (object);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  sit_popover_end_slide (popover);
  g_clear_object (&priv->default_widget);
  g_clear_pointer (&priv->contents_widget, sit_widget_unparent);
  g_clear_pointer (&priv->arrow_render_node, sit_render_node_unref);

  G_OBJECT_CLASS (sit_popover_parent_class)->dispose (object);
}

static void
sit_popover_finalize (GObject *object)
{
  SitPopover *popover = SIT_POPOVER (object);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_clear_pointer (&priv->layout, sit_popup_layout_unref);

  if (priv->mnemonics_display_timeout_id)
    {
      g_source_remove (priv->mnemonics_display_timeout_id);
      priv->mnemonics_display_timeout_id = 0;
    }

  G_OBJECT_CLASS (sit_popover_parent_class)->finalize (object);
}

static double
get_border_radius (SitWidget *widget)
{
  SitCssStyle *style = sit_css_node_get_style (sit_widget_get_css_node (widget));

  /* FIXME this is a very crude interpretation of border radius */
  return MAX (_sit_css_corner_value_get_x (style->border->border_top_left_radius, 100),
              _sit_css_corner_value_get_y (style->border->border_top_left_radius, 100));
}

static void
sit_popover_get_gap_coords (SitPopover *popover,
                            int        *initial_x_out,
                            int        *initial_y_out,
                            int        *tip_x_out,
                            int        *tip_y_out,
                            int        *final_x_out,
                            int        *final_y_out)
{
  SitWidget *widget = SIT_WIDGET (popover);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitRectangle rect = { 0 };
  int base, tip, tip_pos;
  int initial_x, initial_y;
  int tip_x, tip_y;
  int final_x, final_y;
  SitPositionType pos;
  int border_top, border_right, border_bottom;
  int border_radius;
  int popover_width, popover_height;
  SitCssStyle *style;
  SitBorder shadow_width;

  popover_width = sit_widget_get_width (widget);
  popover_height = sit_widget_get_height (widget);

  compute_surface_pointing_to (popover, &rect);

  rect.x -= priv->final_rect.x;
  rect.y -= priv->final_rect.y;

  pos = priv->final_position;

  style = sit_css_node_get_style (sit_widget_get_css_node (priv->contents_widget));
  border_radius = round (get_border_radius (widget));
  border_top = sit_css_number_value_get (style->border->border_top_width, 100);
  border_right = sit_css_number_value_get (style->border->border_right_width, 100);
  border_bottom = sit_css_number_value_get (style->border->border_bottom_width, 100);

  sit_css_shadow_value_get_extents (style->used->box_shadow, &shadow_width);

  if (pos == SIT_POS_BOTTOM)
    {
      tip = shadow_width.top;
      base = tip + TAIL_HEIGHT + border_top;
    }
  else if (pos == SIT_POS_RIGHT)
    {
      tip = shadow_width.left;
      base = tip + TAIL_HEIGHT + border_top;
    }
  else if (pos == SIT_POS_TOP)
    {
      tip = popover_height - shadow_width.bottom;
      base = tip - border_bottom - TAIL_HEIGHT;
    }
  else if (pos == SIT_POS_LEFT)
    {
      tip = popover_width - shadow_width.right;
      base = tip - border_right - TAIL_HEIGHT;
    }
  else
    g_assert_not_reached ();

  if (POS_IS_VERTICAL (pos))
    {
      tip_pos = rect.x + (rect.width / 2);
      initial_x = CLAMP (tip_pos - TAIL_GAP_WIDTH / 2,
                         border_radius,
                         popover_width - TAIL_GAP_WIDTH - border_radius);
      initial_y = base;

      tip_x = CLAMP (tip_pos, 0, popover_width);
      tip_y = tip;

      final_x = CLAMP (tip_pos + TAIL_GAP_WIDTH / 2,
                       border_radius + TAIL_GAP_WIDTH,
                       popover_width - border_radius);
      final_y = base;
    }
  else
    {
      tip_pos = rect.y + (rect.height / 2);

      initial_x = base;
      initial_y = CLAMP (tip_pos - TAIL_GAP_WIDTH / 2,
                         border_radius,
                         popover_height - TAIL_GAP_WIDTH - border_radius);

      tip_x = tip;
      tip_y = CLAMP (tip_pos, 0, popover_height);

      final_x = base;
      final_y = CLAMP (tip_pos + TAIL_GAP_WIDTH / 2,
                       border_radius + TAIL_GAP_WIDTH,
                       popover_height - border_radius);
    }

  *initial_x_out = initial_x;
  *initial_y_out = initial_y;

  *tip_x_out = tip_x;
  *tip_y_out = tip_y;

  *final_x_out = final_x;
  *final_y_out = final_y;
}

static void
get_border (SitCssNode *node,
            SitBorder *border)
{
  SitCssStyle *style;

  style = sit_css_node_get_style (node);

  border->top = sit_css_number_value_get (style->border->border_top_width, 100);
  border->right = sit_css_number_value_get (style->border->border_right_width, 100);
  border->bottom = sit_css_number_value_get (style->border->border_bottom_width, 100);
  border->left = sit_css_number_value_get (style->border->border_left_width, 100);
}

static void
sit_popover_apply_tail_path (SitPopover *popover,
                             cairo_t    *cr)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  int initial_x, initial_y;
  int tip_x, tip_y;
  int final_x, final_y;
  SitBorder border;
  SitWidget *parent;

  parent = sit_widget_get_parent (SIT_WIDGET (popover));

  if (!parent)
    return;

  get_border (priv->arrow_node, &border);

  cairo_set_line_width (cr, 1);
  sit_popover_get_gap_coords (popover,
                              &initial_x, &initial_y,
                              &tip_x, &tip_y,
                              &final_x, &final_y);

  cairo_move_to (cr, initial_x, initial_y);
  cairo_line_to (cr, tip_x, tip_y);
  cairo_line_to (cr, final_x, final_y);
}

static void
sit_popover_update_shape (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  if (priv->has_arrow)
    {
      SitCssBoxes content_css_boxes;
      const SitRoundedRect *box;
      cairo_surface_t *cairo_surface;
      cairo_region_t *region;
      cairo_t *cr;
      graphene_point_t p;
      double native_x, native_y;
      int width, height, scale;

      sit_native_get_surface_transform (SIT_NATIVE (popover), &native_x, &native_y);
      sit_css_boxes_init (&content_css_boxes, priv->contents_widget);

      width = sit_surface_get_width (priv->surface);
      height = sit_surface_get_height (priv->surface);
      scale = sit_surface_get_scale_factor (priv->surface);

      cairo_surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width * scale, height * scale);
      cairo_surface_set_device_scale (cairo_surface, scale, scale);

      cr = cairo_create (cairo_surface);

      cairo_translate (cr, native_x, native_y);

      cairo_set_source_rgba (cr, 0, 0, 0, 1);
      sit_popover_apply_tail_path (popover, cr);
      cairo_close_path (cr);
      cairo_fill (cr);

      box = sit_css_boxes_get_border_box (&content_css_boxes);
      if (!sit_widget_compute_point (priv->contents_widget, SIT_WIDGET (popover),
                                     &GRAPHENE_POINT_INIT (0, 0), &p))
        graphene_point_init (&p, 0, 0);

      cairo_translate (cr, p.x, p.y);
      sit_rounded_rect_path (box, cr);
      cairo_fill (cr);
      cairo_destroy (cr);

      region = sit_cairo_region_create_from_surface (cairo_surface);
      cairo_surface_destroy (cairo_surface);

      sit_surface_set_input_region (priv->surface, region);
      cairo_region_destroy (region);
    }
  else
    {
      SitCssNode *content_css_node;
      SitCssStyle *style;
      SitBorder shadow_width;
      cairo_rectangle_int_t input_rect;
      cairo_region_t *region;

      content_css_node =
        sit_widget_get_css_node (SIT_WIDGET (priv->contents_widget));
      style = sit_css_node_get_style (content_css_node);
      sit_css_shadow_value_get_extents (style->used->box_shadow, &shadow_width);

      input_rect.x = shadow_width.left;
      input_rect.y = shadow_width.top;
      input_rect.width =
        sit_surface_get_width (priv->surface) -
        (shadow_width.left + shadow_width.right);
      input_rect.height =
        sit_surface_get_height (priv->surface) -
        (shadow_width.top + shadow_width.bottom);

      region = cairo_region_create_rectangle (&input_rect);
      sit_surface_set_input_region (priv->surface, region);
      cairo_region_destroy (region);
    }
}

static int
get_minimal_size (SitPopover     *popover,
                  SitOrientation  orientation)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitPositionType pos;
  int minimal_size;
  int tail_gap_width = priv->has_arrow ? TAIL_GAP_WIDTH : 0;
  int min_width, min_height;

  minimal_size = 2 * round (get_border_radius (SIT_WIDGET (priv->contents_widget)));
  pos = priv->position;

  if ((orientation == SIT_ORIENTATION_HORIZONTAL && POS_IS_VERTICAL (pos)) ||
      (orientation == SIT_ORIENTATION_VERTICAL && !POS_IS_VERTICAL (pos)))
    minimal_size += tail_gap_width;

  sit_widget_get_size_request (SIT_WIDGET (popover), &min_width, &min_height);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    minimal_size = MAX (minimal_size, min_width);
  else
    minimal_size = MAX (minimal_size, min_height);

  return minimal_size;
}

static void
sit_popover_measure (SitWidget      *widget,
                     SitOrientation  orientation,
                     int             for_size,
                     int            *minimum,
                     int            *natural,
                     int            *minimum_baseline,
                     int            *natural_baseline)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  int minimal_size;
  int tail_height = priv->has_arrow ? TAIL_HEIGHT : 0;
  SitCssStyle *style;
  SitBorder shadow_width;

  style = sit_css_node_get_style (sit_widget_get_css_node (SIT_WIDGET (priv->contents_widget)));
  sit_css_shadow_value_get_extents (style->used->box_shadow, &shadow_width);

  if (for_size >= 0)
    {
      if ((POS_IS_VERTICAL (priv->position) == (orientation == SIT_ORIENTATION_HORIZONTAL)))
        for_size -= tail_height;

      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        for_size -= shadow_width.top + shadow_width.bottom;
      else
        for_size -= shadow_width.left + shadow_width.right;
    }

  sit_widget_measure (priv->contents_widget,
                      orientation, for_size,
                      minimum, natural,
                      minimum_baseline, natural_baseline);

  minimal_size = get_minimal_size (popover, orientation);
  *minimum = MAX (*minimum, minimal_size);
  *natural = MAX (*natural, minimal_size);

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      *minimum += shadow_width.left + shadow_width.right;
      *natural += shadow_width.left + shadow_width.right;
    }
  else
    {
      *minimum += shadow_width.top + shadow_width.bottom;
      *natural += shadow_width.top + shadow_width.bottom;
    }

  if (POS_IS_VERTICAL (priv->position) == (orientation == SIT_ORIENTATION_VERTICAL))
    {
      *minimum += tail_height;
      *natural += tail_height;
    }
}

static void
sit_popover_size_allocate (SitWidget *widget,
                           int        width,
                           int        height,
                           int        baseline)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitAllocation child_alloc;
  int tail_height = priv->has_arrow ? TAIL_HEIGHT : 0;
  SitCssStyle *style;
  SitBorder shadow_width;

  style = sit_css_node_get_style (sit_widget_get_css_node (SIT_WIDGET (priv->contents_widget)));
  sit_css_shadow_value_get_extents (style->used->box_shadow, &shadow_width);

  switch (priv->final_position)
    {
    case SIT_POS_TOP:
      child_alloc.x = shadow_width.left;
      child_alloc.y = shadow_width.top;
      child_alloc.width = width - (shadow_width.left + shadow_width.right);
      child_alloc.height = height - (shadow_width.top + shadow_width.bottom + tail_height);
      break;
    case SIT_POS_BOTTOM:
      child_alloc.x = shadow_width.left;
      child_alloc.y = shadow_width.top + tail_height;
      child_alloc.width = width - (shadow_width.left + shadow_width.right);
      child_alloc.height = height - (shadow_width.top + shadow_width.bottom + tail_height);
      break;
    case SIT_POS_LEFT:
      child_alloc.x = shadow_width.left;
      child_alloc.y = shadow_width.top;
      child_alloc.width = width - (shadow_width.left + shadow_width.right + tail_height);
      child_alloc.height = height - (shadow_width.top + shadow_width.bottom);
      break;
    case SIT_POS_RIGHT:
      child_alloc.x = shadow_width.left + tail_height;
      child_alloc.y = shadow_width.top;
      child_alloc.width = width - (shadow_width.left + shadow_width.right + tail_height);
      child_alloc.height = height - (shadow_width.top + shadow_width.bottom);
      break;
    default:
      break;
    }

  sit_widget_size_allocate (priv->contents_widget, &child_alloc, baseline);

  if (priv->surface)
    {
      sit_popover_update_shape (popover);
      g_clear_pointer (&priv->arrow_render_node, sit_render_node_unref);
    }

  sit_tooltip_maybe_allocate (SIT_NATIVE (popover));
}

static void
create_arrow_render_node (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);
  SitWidget *widget = SIT_WIDGET (popover);
  SitBorder border;
  cairo_t *cr;
  SitSnapshot *snapshot;
  SitSnapshot *bg_snapshot;
  SitRenderNode *node;
  SitCssBoxes boxes;
  SitCssStyle *style;

  snapshot = sit_snapshot_new ();

  cr = sit_snapshot_append_cairo (snapshot,
                                  &GRAPHENE_RECT_INIT (
                                    0, 0,
                                    sit_widget_get_width (widget),
                                    sit_widget_get_height (widget)
                                  ));

  /* Clip to the arrow shape */
  cairo_save (cr);
  sit_popover_apply_tail_path (popover, cr);
  cairo_clip (cr);

  get_border (priv->arrow_node, &border);

  style = sit_css_node_get_style (priv->arrow_node);

  /* Render the arrow background */
  bg_snapshot = sit_snapshot_new ();
  sit_css_boxes_init_border_box (&boxes, style,
                                 0, 0,
                                 sit_widget_get_width (widget),
                                 sit_widget_get_height (widget));
  sit_css_style_snapshot_background (&boxes, bg_snapshot);
  node = sit_snapshot_free_to_node (bg_snapshot);
  if (node)
    {
      sit_render_node_draw (node, cr);
      sit_render_node_unref (node);
    }

  /* Render the border of the arrow tip */
  if (border.bottom > 0)
    {
      const SitRGBA *border_color;

      border_color = sit_css_color_value_get_rgba (style->used->border_left_color);

      sit_popover_apply_tail_path (popover, cr);
      sit_cairo_set_source_rgba (cr, border_color);

      cairo_set_line_width (cr, border.bottom + 1);
      cairo_stroke (cr);
    }

  cairo_restore (cr);
  cairo_destroy (cr);

  priv->arrow_render_node = sit_snapshot_free_to_node (snapshot);
}

static void
sit_popover_snapshot (SitWidget   *widget,
                      SitSnapshot *snapshot)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  sit_widget_snapshot_child (widget, priv->contents_widget, snapshot);

  if (priv->has_arrow)
    {
      if (!priv->arrow_render_node)
        create_arrow_render_node (popover);

      sit_snapshot_append_node (snapshot, priv->arrow_render_node);
    }
}

static void
sit_popover_set_property (GObject      *object,
                          guint         prop_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  SitPopover *popover = SIT_POPOVER (object);

  switch (prop_id)
    {
    case PROP_POINTING_TO:
      sit_popover_set_pointing_to (popover, g_value_get_boxed (value));
      break;

    case PROP_POSITION:
      sit_popover_set_position (popover, g_value_get_enum (value));
      break;

    case PROP_AUTOHIDE:
      sit_popover_set_autohide (popover, g_value_get_boolean (value));
      break;

    case PROP_DEFAULT_WIDGET:
      sit_popover_set_default_widget (popover, g_value_get_object (value));
      break;

    case PROP_HAS_ARROW:
      sit_popover_set_has_arrow (popover, g_value_get_boolean (value));
      break;

    case PROP_MNEMONICS_VISIBLE:
      sit_popover_set_mnemonics_visible (popover, g_value_get_boolean (value));
      break;

    case PROP_CHILD:
      sit_popover_set_child (popover, g_value_get_object (value));
      break;

    case PROP_CASCADE_POPDOWN:
      sit_popover_set_cascade_popdown (popover, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_popover_get_property (GObject      *object,
                          guint         prop_id,
                          GValue       *value,
                          GParamSpec   *pspec)
{
  SitPopover *popover = SIT_POPOVER (object);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  switch (prop_id)
    {
    case PROP_POINTING_TO:
      g_value_set_boxed (value, &priv->pointing_to);
      break;

    case PROP_POSITION:
      g_value_set_enum (value, priv->position);
      break;

    case PROP_AUTOHIDE:
      g_value_set_boolean (value, priv->autohide);
      break;

    case PROP_DEFAULT_WIDGET:
      g_value_set_object (value, priv->default_widget);
      break;

    case PROP_HAS_ARROW:
      g_value_set_boolean (value, priv->has_arrow);
      break;

    case PROP_MNEMONICS_VISIBLE:
      g_value_set_boolean (value, priv->mnemonics_visible);
      break;

    case PROP_CHILD:
      g_value_set_object (value, sit_popover_get_child (popover));
      break;

    case PROP_CASCADE_POPDOWN:
      g_value_set_boolean (value, priv->cascade_popdown);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
add_tab_bindings (SitWidgetClass   *widget_class,
                  SitModifierType   modifiers,
                  SitDirectionType  direction)
{
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_Tab, modifiers,
                                       "move-focus",
                                       "(i)", direction);
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_KP_Tab, modifiers,
                                       "move-focus",
                                       "(i)", direction);
}

static void
add_arrow_bindings (SitWidgetClass   *widget_class,
                    guint             keysym,
                    SitDirectionType  direction)
{
  guint keypad_keysym = keysym - SIT_KEY_Left + SIT_KEY_KP_Left;

  sit_widget_class_add_binding_signal (widget_class, keysym, 0,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keysym, SIT_CONTROL_MASK,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keypad_keysym, 0,
                                       "move-focus",
                                       "(i)",
                                       direction);
  sit_widget_class_add_binding_signal (widget_class, keypad_keysym, SIT_CONTROL_MASK,
                                       "move-focus",
                                       "(i)",
                                       direction);
}

static void
sit_popover_compute_expand (SitWidget *widget,
                            gboolean  *hexpand,
                            gboolean  *vexpand)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  if (priv->child)
    {
      *hexpand = sit_widget_compute_expand (priv->child, SIT_ORIENTATION_HORIZONTAL);
      *vexpand = sit_widget_compute_expand (priv->child, SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      *hexpand = FALSE;
      *vexpand = FALSE;
    }
}

static SitSizeRequestMode
sit_popover_get_request_mode (SitWidget *widget)
{
  SitPopover *popover = SIT_POPOVER (widget);
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  if (priv->child)
    return sit_widget_get_request_mode (priv->child);
  else
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

static void
sit_popover_class_init (SitPopoverClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_popover_dispose;
  object_class->finalize = sit_popover_finalize;
  object_class->set_property = sit_popover_set_property;
  object_class->get_property = sit_popover_get_property;

  widget_class->realize = sit_popover_realize;
  widget_class->unrealize = sit_popover_unrealize;
  widget_class->map = sit_popover_map;
  widget_class->unmap = sit_popover_unmap;
  widget_class->focus = sit_popover_focus;
  widget_class->show = sit_popover_show;
  widget_class->hide = sit_popover_hide;
  widget_class->measure = sit_popover_measure;
  widget_class->size_allocate = sit_popover_size_allocate;
  widget_class->snapshot = sit_popover_snapshot;
  widget_class->compute_expand = sit_popover_compute_expand;
  widget_class->get_request_mode = sit_popover_get_request_mode;

  klass->activate_default = sit_popover_activate_default;

  /**
   * SitPopover:pointing-to:
   *
   * Rectangle in the parent widget that the popover points to.
   */
  properties[PROP_POINTING_TO] =
      g_param_spec_boxed ("pointing-to", NULL, NULL,
                          SIT_TYPE_RECTANGLE,
                          SIT_PARAM_READWRITE);

  /**
   * SitPopover:position:
   *
   * How to place the popover, relative to its parent.
   */
  properties[PROP_POSITION] =
      g_param_spec_enum ("position", NULL, NULL,
                         SIT_TYPE_POSITION_TYPE, SIT_POS_BOTTOM,
                         SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopover:autohide:
   *
   * Whether to dismiss the popover on outside clicks.
   */
  properties[PROP_AUTOHIDE] =
      g_param_spec_boolean ("autohide", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopover:default-widget:
   *
   * The default widget inside the popover.
   */
  properties[PROP_DEFAULT_WIDGET] =
      g_param_spec_object ("default-widget", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopover:has-arrow:
   *
   * Whether to draw an arrow.
   */
  properties[PROP_HAS_ARROW] =
      g_param_spec_boolean ("has-arrow", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopover:mnemonics-visible:
   *
   * Whether mnemonics are currently visible in this popover.
   */
  properties[PROP_MNEMONICS_VISIBLE] =
      g_param_spec_boolean ("mnemonics-visible", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopover:child:
   *
   * The child widget.
   */
  properties[PROP_CHILD] =
      g_param_spec_object ("child", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitPopover:cascade-popdown:
   *
   * Whether the popover pops down after a child popover.
   *
   * This is used to implement the expected behavior of submenus.
   */
  properties[PROP_CASCADE_POPDOWN] =
      g_param_spec_boolean ("cascade-popdown", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

  /**
   * SitPopover::closed:
   * @self: the `SitPopover` which received the signal
   *
   * Emitted when the popover is closed.
   */
  signals[CLOSED] =
    g_signal_new (I_("closed"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitPopoverClass, closed),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

  /**
   * SitPopover::activate-default:
   * @self: the `SitPopover` which received the signal
   *
   * Emitted whend the user activates the default widget.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default binding for this signal is <kbd>Enter</kbd>.
   */
  signals[ACTIVATE_DEFAULT] =
    g_signal_new (I_("activate-default"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitPopoverClass, activate_default),
                  NULL, NULL,
                  NULL,
                  G_TYPE_NONE,
                  0);

  add_arrow_bindings (widget_class, SIT_KEY_Up, SIT_DIR_UP);
  add_arrow_bindings (widget_class, SIT_KEY_Down, SIT_DIR_DOWN);
  add_arrow_bindings (widget_class, SIT_KEY_Left, SIT_DIR_LEFT);
  add_arrow_bindings (widget_class, SIT_KEY_Right, SIT_DIR_RIGHT);

  add_tab_bindings (widget_class, 0, SIT_DIR_TAB_FORWARD);
  add_tab_bindings (widget_class, SIT_CONTROL_MASK, SIT_DIR_TAB_FORWARD);
  add_tab_bindings (widget_class, SIT_SHIFT_MASK, SIT_DIR_TAB_BACKWARD);
  add_tab_bindings (widget_class, SIT_CONTROL_MASK | SIT_SHIFT_MASK, SIT_DIR_TAB_BACKWARD);

  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_Return, 0,
                                       "activate-default", NULL);
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_ISO_Enter, 0,
                                       "activate-default", NULL);
  sit_widget_class_add_binding_signal (widget_class, SIT_KEY_KP_Enter, 0,
                                       "activate-default", NULL);

  sit_widget_class_set_css_name (widget_class, "popover");
}

/**
 * sit_popover_new:
 *
 * Creates a new `SitPopover`.
 *
 * Returns: the new `SitPopover`
 */
SitWidget *
sit_popover_new (void)
{
  return g_object_new (SIT_TYPE_POPOVER, NULL);
}

/**
 * sit_popover_set_child:
 * @popover: a `SitPopover`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @popover.
 */
void
sit_popover_set_child (SitPopover *popover,
                       SitWidget  *child)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));
  g_return_if_fail (child == NULL || priv->child == child || sit_widget_get_parent (child) == NULL);

  if (priv->child == child)
    return;

  g_clear_pointer (&priv->child, sit_widget_unparent);

  if (child)
    {
      priv->child = child;
      sit_widget_set_parent (child, priv->contents_widget);
    }

  g_object_notify_by_pspec (G_OBJECT (popover), properties[PROP_CHILD]);
}

/**
 * sit_popover_get_child:
 * @popover: a `SitPopover`
 *
 * Gets the child widget of @popover.
 *
 * Returns: (nullable) (transfer none): the child widget of @popover
 */
SitWidget *
sit_popover_get_child (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_val_if_fail (SIT_IS_POPOVER (popover), NULL);

  return priv->child;
}


/**
 * sit_popover_set_default_widget:
 * @popover: a `SitPopover`
 * @widget: (nullable): a child widget of @popover to set as
 *   the default, or %NULL to unset the default widget for the popover
 *
 * Sets the default widget of a `SitPopover`.
 *
 * The default widget is the widget that’s activated when the user
 * presses Enter in a dialog (for example). This function sets or
 * unsets the default widget for a `SitPopover`.
 */
void
sit_popover_set_default_widget (SitPopover *popover,
                                SitWidget  *widget)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));

  if (priv->default_widget == widget)
    return;

  if (priv->default_widget)
    {
      _sit_widget_set_has_default (priv->default_widget, FALSE);
      sit_widget_queue_draw (priv->default_widget);
      g_object_notify (G_OBJECT (priv->default_widget), "has-default");
    }

  g_set_object (&priv->default_widget, widget);

  if (priv->default_widget)
    {
      _sit_widget_set_has_default (priv->default_widget, TRUE);
      sit_widget_queue_draw (priv->default_widget);
      g_object_notify (G_OBJECT (priv->default_widget), "has-default");
    }

  g_object_notify_by_pspec (G_OBJECT (popover), properties[PROP_DEFAULT_WIDGET]);
}

static void
sit_popover_shortcut_manager_interface_init (SitShortcutManagerInterface *iface)
{
}

static void
sit_popover_native_interface_init (SitNativeInterface *iface)
{
  iface->get_surface = sit_popover_native_get_surface;
  iface->get_renderer = sit_popover_native_get_renderer;
  iface->get_surface_transform = sit_popover_native_get_surface_transform;
  iface->layout = sit_popover_native_layout;
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_popover_buildable_add_child (SitBuildable *buildable,
                                 SitBuilder   *builder,
                                 GObject      *child,
                                 const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_popover_set_child (SIT_POPOVER (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_popover_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_popover_buildable_add_child;
}

/**
 * sit_popover_set_pointing_to:
 * @popover: a `SitPopover`
 * @rect: (nullable): rectangle to point to
 *
 * Sets the rectangle that @popover points to.
 *
 * This is in the coordinate space of the @popover parent.
 */
void
sit_popover_set_pointing_to (SitPopover         *popover,
                             const SitRectangle *rect)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));

  if (rect)
    {
      priv->pointing_to = *rect;
      priv->has_pointing_to = TRUE;
      priv->pointing_to.width = MAX (priv->pointing_to.width, 1);
      priv->pointing_to.height = MAX (priv->pointing_to.height, 1);
    }
  else
    priv->has_pointing_to = FALSE;

  g_object_notify_by_pspec (G_OBJECT (popover), properties[PROP_POINTING_TO]);

  if (sit_widget_is_visible (SIT_WIDGET (popover)))
    present_popup (popover);
}

/**
 * sit_popover_get_pointing_to:
 * @popover: a `SitPopover`
 * @rect: (out): location to store the rectangle
 *
 * Gets the rectangle that the popover points to.
 *
 * If a rectangle to point to has been set, this function will
 * return %TRUE and fill in @rect with such rectangle, otherwise
 * it will return %FALSE and fill in @rect with the parent
 * widget coordinates.
 *
 * Returns: %TRUE if a rectangle to point to was set.
 */
gboolean
sit_popover_get_pointing_to (SitPopover   *popover,
                             SitRectangle *rect)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_val_if_fail (SIT_IS_POPOVER (popover), FALSE);
  g_return_val_if_fail (rect != NULL, FALSE);

  if (priv->has_pointing_to)
    *rect = priv->pointing_to;
  else
    {
      graphene_rect_t r;
      SitWidget *parent = sit_widget_get_parent (SIT_WIDGET (popover));

      if (!sit_widget_compute_bounds (parent, parent, &r))
        {
          memset (rect, 0, sizeof (SitRectangle));
          return FALSE;
        }

      rect->x = floorf (r.origin.x);
      rect->y = floorf (r.origin.y);
      rect->width = ceilf (r.size.width);
      rect->height = ceilf (r.size.height);
    }

  return priv->has_pointing_to;
}

/**
 * sit_popover_set_position:
 * @popover: a `SitPopover`
 * @position: preferred popover position
 *
 * Sets the preferred position for @popover to appear.
 *
 * If the @popover is currently visible, it will be immediately
 * updated.
 *
 * This preference will be respected where possible, although
 * on lack of space (eg. if close to the window edges), the
 * `SitPopover` may choose to appear on the opposite side.
 */
void
sit_popover_set_position (SitPopover      *popover,
                          SitPositionType  position)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));

  if (priv->position == position)
    return;

  priv->position = position;
  priv->final_position = position;

  g_object_notify_by_pspec (G_OBJECT (popover), properties[PROP_POSITION]);

  sit_widget_queue_resize (SIT_WIDGET (popover));

  if (sit_widget_is_visible (SIT_WIDGET (popover)))
    present_popup (popover);
}

/**
 * sit_popover_get_position:
 * @popover: a `SitPopover`
 *
 * Returns the preferred position of @popover.
 *
 * Returns: The preferred position.
 */
SitPositionType
sit_popover_get_position (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_val_if_fail (SIT_IS_POPOVER (popover), SIT_POS_TOP);

  return priv->position;
}

/**
 * sit_popover_set_autohide:
 * @popover: a `SitPopover`
 * @autohide: %TRUE to dismiss the popover on outside clicks
 *
 * Sets whether @popover is modal.
 *
 * A modal popover will grab the keyboard focus on it when being
 * displayed. Focus will wrap around within the popover. Clicking
 * outside the popover area or pressing Esc will dismiss the popover.
 *
 * Called this function on an already showing popup with a new
 * autohide value different from the current one, will cause the
 * popup to be hidden.
 */
void
sit_popover_set_autohide (SitPopover *popover,
                          gboolean    autohide)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));

  autohide = autohide != FALSE;

  if (priv->autohide == autohide)
    return;

  priv->autohide = autohide;

  sit_widget_unrealize (SIT_WIDGET (popover));

  g_object_notify_by_pspec (G_OBJECT (popover), properties[PROP_AUTOHIDE]);
}

/**
 * sit_popover_get_autohide:
 * @popover: a `SitPopover`
 *
 * Returns whether the popover is modal.
 *
 * See [method@Sit.Popover.set_autohide] for the
 * implications of this.
 *
 * Returns: %TRUE if @popover is modal
 */
gboolean
sit_popover_get_autohide (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_val_if_fail (SIT_IS_POPOVER (popover), FALSE);

  return priv->autohide;
}

/**
 * sit_popover_popup:
 * @popover: a `SitPopover`
 *
 * Pops @popover up.
 */
void
sit_popover_popup (SitPopover *popover)
{
  g_return_if_fail (SIT_IS_POPOVER (popover));

  sit_widget_set_visible (SIT_WIDGET (popover), TRUE);
}

static void
cascade_popdown (SitPopover *popover)
{
  SitWidget *parent;
  SitWidget *new_focus;

  /* Do not trigger cascade close from non-modal popovers */
  if (!sit_popover_get_autohide (popover))
    return;

  parent = sit_widget_get_parent (SIT_WIDGET (popover));
  new_focus = parent;

  while (parent)
    {
      if (SIT_IS_POPOVER (parent))
        {
          new_focus = sit_widget_get_parent (parent);
          if (sit_popover_get_cascade_popdown (SIT_POPOVER (parent)))
            sit_widget_set_visible (parent, FALSE);
          else
            break;
        }

      parent = sit_widget_get_parent (parent);
    }

    if (new_focus)
      sit_widget_grab_focus (new_focus);
}

/**
 * sit_popover_popdown:
 * @popover: a `SitPopover`
 *
 * Pops @popover down.
 *
 * This may have the side-effect of closing a parent popover
 * as well. See [property@Sit.Popover:cascade-popdown].
 */
void
sit_popover_popdown (SitPopover *popover)
{
  g_return_if_fail (SIT_IS_POPOVER (popover));

  if (!sit_widget_get_visible (SIT_WIDGET (popover)))
    return;

  sit_widget_set_visible (SIT_WIDGET (popover), FALSE);

  cascade_popdown (popover);
}

SitWidget *
sit_popover_get_contents_widget (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  return priv->contents_widget;
}

/**
 * sit_popover_set_has_arrow:
 * @popover: a `SitPopover`
 * @has_arrow: %TRUE to draw an arrow
 *
 * Sets whether this popover should draw an arrow
 * pointing at the widget it is relative to.
 */
void
sit_popover_set_has_arrow (SitPopover *popover,
                           gboolean    has_arrow)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));

  if (priv->has_arrow == has_arrow)
    return;

  priv->has_arrow = has_arrow;

  g_object_notify_by_pspec (G_OBJECT (popover), properties[PROP_HAS_ARROW]);
  sit_widget_queue_resize (SIT_WIDGET (popover));
}

/**
 * sit_popover_get_has_arrow:
 * @popover: a `SitPopover`
 *
 * Gets whether this popover is showing an arrow
 * pointing at the widget that it is relative to.
 *
 * Returns: whether the popover has an arrow
 */
gboolean
sit_popover_get_has_arrow (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_val_if_fail (SIT_IS_POPOVER (popover), TRUE);

  return priv->has_arrow;
}

/**
 * sit_popover_set_mnemonics_visible:
 * @popover: a `SitPopover`
 * @mnemonics_visible: the new value
 *
 * Sets whether mnemonics should be visible.
 */
void
sit_popover_set_mnemonics_visible (SitPopover *popover,
                                   gboolean    mnemonics_visible)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));

  if (priv->mnemonics_visible == mnemonics_visible)
    return;

  priv->mnemonics_visible = mnemonics_visible;

  g_object_notify_by_pspec (G_OBJECT (popover), properties[PROP_MNEMONICS_VISIBLE]);
  sit_widget_queue_resize (SIT_WIDGET (popover));

  if (priv->mnemonics_display_timeout_id)
    {
      g_source_remove (priv->mnemonics_display_timeout_id);
      priv->mnemonics_display_timeout_id = 0;
    }
}

/**
 * sit_popover_get_mnemonics_visible:
 * @popover: a `SitPopover`
 *
 * Gets whether mnemonics are visible.
 *
 * Returns: %TRUE if mnemonics are supposed to be visible
 *   in this popover
 */
gboolean
sit_popover_get_mnemonics_visible (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_val_if_fail (SIT_IS_POPOVER (popover), FALSE);

  return priv->mnemonics_visible;
}

/**
 * sit_popover_set_offset:
 * @popover: a `SitPopover`
 * @x_offset: the x offset to adjust the position by
 * @y_offset: the y offset to adjust the position by
 *
 * Sets the offset to use when calculating the position
 * of the popover.
 *
 * These values are used when preparing the [struct@Sit.PopupLayout]
 * for positioning the popover.
 */
void
sit_popover_set_offset (SitPopover *popover,
                        int         x_offset,
                        int         y_offset)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));

  if (priv->x_offset != x_offset || priv->y_offset != y_offset)
    {
      priv->x_offset = x_offset;
      priv->y_offset = y_offset;

      sit_widget_queue_resize (SIT_WIDGET (popover));
    }
}

/**
 * sit_popover_get_offset:
 * @popover: a `SitPopover`
 * @x_offset: (out) (optional): a location for the x_offset
 * @y_offset: (out) (optional): a location for the y_offset
 *
 * Gets the offset previous set with [method@Sit.Popover.set_offset].
 */
void
sit_popover_get_offset (SitPopover *popover,
                        int        *x_offset,
                        int        *y_offset)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  g_return_if_fail (SIT_IS_POPOVER (popover));

  if (x_offset)
    *x_offset = priv->x_offset;

  if (y_offset)
    *y_offset = priv->y_offset;
}

/**
 * sit_popover_set_cascade_popdown:
 * @popover: A `SitPopover`
 * @cascade_popdown: %TRUE if the popover should follow a child closing
 *
 * If @cascade_popdown is %TRUE, the popover will be
 * closed when a child modal popover is closed.
 *
 * If %FALSE, @popover will stay visible.
 */
void
sit_popover_set_cascade_popdown (SitPopover *popover,
                                 gboolean    cascade_popdown)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  if (priv->cascade_popdown != !!cascade_popdown)
    {
      priv->cascade_popdown = !!cascade_popdown;
      g_object_notify (G_OBJECT (popover), "cascade-popdown");
    }
}

/**
 * sit_popover_get_cascade_popdown:
 * @popover: a `SitPopover`
 *
 * Returns whether the popover will close after a modal child is closed.
 *
 * Returns: %TRUE if @popover will close after a modal child.
 */
gboolean
sit_popover_get_cascade_popdown (SitPopover *popover)
{
  SitPopoverPrivate *priv = sit_popover_get_instance_private (popover);

  return priv->cascade_popdown;
}
