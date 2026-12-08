/*
 * sitoverlay.c
 * This file is part of gtk
 *
 * Copyright (C) 2011 - Ignacio Casal Quinteiro, Mike Krüger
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

#include "sitoverlay.h"

#include "sitoverlaylayout.h"
#include "sitbuildable.h"
#include "sitbuilderprivate.h"
#include "sitmarshalers.h"
#include "sitprivate.h"
#include "sitscrolledwindow.h"
#include "sitsnapshot.h"
#include "sitwidgetprivate.h"

/**
 * SitOverlay
 *
 * Places “overlay” widgets on top of a single main child.
 *
 * <picture>
 *   <source srcset="overlay-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitOverlay" src="overlay.png">
 * </picture>
 *
 * The position of each overlay widget is determined by its
 * [property@Sit.Widget:halign] and [property@Sit.Widget:valign]
 * properties. E.g. a widget with both alignments set to %SIT_ALIGN_START
 * will be placed at the top left corner of the `SitOverlay` container,
 * whereas an overlay with halign set to %SIT_ALIGN_CENTER and valign set
 * to %SIT_ALIGN_END will be placed a the bottom edge of the `SitOverlay`,
 * horizontally centered. The position can be adjusted by setting the margin
 * properties of the child to non-zero values.
 *
 * More complicated placement of overlays is possible by connecting
 * to the [signal@Sit.Overlay::get-child-position] signal.
 *
 * An overlay’s minimum and natural sizes are those of its main child.
 * The sizes of overlay children are not considered when measuring these
 * preferred sizes.
 *
 * # SitOverlay as SitBuildable
 *
 * The `SitOverlay` implementation of the `SitBuildable` interface
 * supports placing a child as an overlay by specifying “overlay” as
 * the “type” attribute of a `<child>` element.
 *
 * # CSS nodes
 *
 * `SitOverlay` has a single CSS node with the name “overlay”. Overlay children
 * whose alignments cause them to be positioned at an edge get the style classes
 * “.left”, “.right”, “.top”, and/or “.bottom” according to their position.
 */

enum {
  GET_CHILD_POSITION,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL] = { 0 };

enum {
  PROP_CHILD = 1
};

static void sit_overlay_buildable_init (SitBuildableIface *iface);

typedef struct _SitOverlayClass SitOverlayClass;

struct _SitOverlay
{
  SitWidget parent_instance;

  SitWidget *child;
};

struct _SitOverlayClass
{
  SitWidgetClass parent_class;

  gboolean (*get_child_position) (SitOverlay    *overlay,
                                  SitWidget     *widget,
                                  SitAllocation *allocation);
};

G_DEFINE_TYPE_WITH_CODE (SitOverlay, sit_overlay, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_overlay_buildable_init))

static SitAlign
effective_align (SitAlign         align,
                 SitTextDirection direction)
{
  switch (align)
    {
    case SIT_ALIGN_START:
      return direction == SIT_TEXT_DIR_RTL ? SIT_ALIGN_END : SIT_ALIGN_START;
    case SIT_ALIGN_END:
      return direction == SIT_TEXT_DIR_RTL ? SIT_ALIGN_START : SIT_ALIGN_END;
    case SIT_ALIGN_FILL:
    case SIT_ALIGN_CENTER:
    case SIT_ALIGN_BASELINE_FILL:
    case SIT_ALIGN_BASELINE_CENTER:
    default:
      return align;
    }
}

static gboolean
sit_overlay_get_child_position (SitOverlay    *overlay,
                                SitWidget     *widget,
                                SitAllocation *alloc)
{
  SitRequisition min, req;
  SitAlign halign;
  SitTextDirection direction;
  int width, height;

  sit_widget_get_preferred_size (widget, &min, &req);
  width = sit_widget_get_width (SIT_WIDGET (overlay));
  height = sit_widget_get_height (SIT_WIDGET (overlay));

  alloc->x = 0;
  alloc->width = MAX (min.width, MIN (width, req.width));

  direction = _sit_widget_get_direction (widget);

  halign = sit_widget_get_halign (widget);
  switch (effective_align (halign, direction))
    {
    case SIT_ALIGN_START:
      /* nothing to do */
      break;
    case SIT_ALIGN_FILL:
      alloc->width = MAX (alloc->width, width);
      break;
    case SIT_ALIGN_CENTER:
      alloc->x += width / 2 - alloc->width / 2;
      break;
    case SIT_ALIGN_END:
      alloc->x += width - alloc->width;
      break;
    case SIT_ALIGN_BASELINE_FILL:
    case SIT_ALIGN_BASELINE_CENTER:
    default:
      g_assert_not_reached ();
      break;
    }

  alloc->y = 0;
  alloc->height = MAX  (min.height, MIN (height, req.height));

  switch (sit_widget_get_valign (widget))
    {
    case SIT_ALIGN_START:
      /* nothing to do */
      break;
    case SIT_ALIGN_FILL:
      alloc->height = MAX (alloc->height, height);
      break;
    case SIT_ALIGN_CENTER:
      alloc->y += height / 2 - alloc->height / 2;
      break;
    case SIT_ALIGN_END:
      alloc->y += height - alloc->height;
      break;
    case SIT_ALIGN_BASELINE_FILL:
    case SIT_ALIGN_BASELINE_CENTER:
    default:
      g_assert_not_reached ();
      break;
    }

  return TRUE;
}

static void
sit_overlay_snapshot_child (SitWidget   *overlay,
                            SitWidget   *child,
                            SitSnapshot *snapshot)
{
  graphene_rect_t bounds;
  gboolean clip_set;

  clip_set = sit_overlay_get_clip_overlay (SIT_OVERLAY (overlay), child);

  if (!clip_set)
    {
      sit_widget_snapshot_child (overlay, child, snapshot);
      return;
    }

  graphene_rect_init (&bounds, 0, 0,
                      sit_widget_get_width (overlay),
                      sit_widget_get_height (overlay));

  sit_snapshot_push_clip (snapshot, &bounds);
  sit_widget_snapshot_child (overlay, child, snapshot);
  sit_snapshot_pop (snapshot);
}

static void
sit_overlay_snapshot (SitWidget   *widget,
                      SitSnapshot *snapshot)
{
  SitWidget *child;

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    {
      sit_overlay_snapshot_child (widget, child, snapshot);
    }
}

static void
sit_overlay_get_property (GObject    *object,
                          guint       prop_id,
                          GValue     *value,
                          GParamSpec *pspec)
{
  SitOverlay *overlay = SIT_OVERLAY (object);

  switch (prop_id)
    {
    case PROP_CHILD:
      g_value_set_object (value, sit_overlay_get_child (overlay));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_overlay_set_property (GObject      *object,
                          guint         prop_id,
                          const GValue *value,
                          GParamSpec   *pspec)
{
  SitOverlay *overlay = SIT_OVERLAY (object);

  switch (prop_id)
    {
    case PROP_CHILD:
      sit_overlay_set_child (overlay, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_overlay_dispose (GObject *object)
{
  SitOverlay *overlay = SIT_OVERLAY (object);
  SitWidget *child;

  g_clear_pointer (&overlay->child, sit_widget_unparent);

  while ((child = sit_widget_get_first_child (SIT_WIDGET (overlay))))
    sit_widget_unparent (child);

  G_OBJECT_CLASS (sit_overlay_parent_class)->dispose (object);
}

static void
sit_overlay_compute_expand (SitWidget *widget,
                            gboolean  *hexpand,
                            gboolean  *vexpand)
{
  SitOverlay *overlay = SIT_OVERLAY (widget);

  if (overlay->child)
    {
      *hexpand = sit_widget_compute_expand (overlay->child, SIT_ORIENTATION_HORIZONTAL);
      *vexpand = sit_widget_compute_expand (overlay->child, SIT_ORIENTATION_VERTICAL);
    }
  else
    {
      *hexpand = FALSE;
      *vexpand = FALSE;
    }
}

static void
sit_overlay_class_init (SitOverlayClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_overlay_dispose;

  object_class->get_property = sit_overlay_get_property;
  object_class->set_property = sit_overlay_set_property;

  widget_class->snapshot = sit_overlay_snapshot;
  widget_class->compute_expand = sit_overlay_compute_expand;

  klass->get_child_position = sit_overlay_get_child_position;

  /**
   * SitOverlay:child:
   *
   * The main child widget.
   */
  g_object_class_install_property (object_class,
                                   PROP_CHILD,
                                   g_param_spec_object ("child", NULL, NULL,
                                                        SIT_TYPE_WIDGET,
                                                        SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitOverlay::get-child-position:
   * @overlay: the `SitOverlay`
   * @widget: the child widget to position
   * @allocation: (type Gdk.Rectangle) (out caller-allocates): return
   *   location for the allocation
   *
   * Emitted to determine the position and size of any overlay
   * child widgets.
   *
   * A handler for this signal should fill @allocation with
   * the desired position and size for @widget, relative to
   * the 'main' child of @overlay.
   *
   * The default handler for this signal uses the @widget's
   * halign and valign properties to determine the position
   * and gives the widget its natural size (except that an
   * alignment of %SIT_ALIGN_FILL will cause the overlay to
   * be full-width/height). If the main child is a
   * `SitScrolledWindow`, the overlays are placed relative
   * to its contents.
   *
   * Returns: %TRUE if the @allocation has been filled
   */
  signals[GET_CHILD_POSITION] =
    g_signal_new (I_("get-child-position"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST,
                  G_STRUCT_OFFSET (SitOverlayClass, get_child_position),
                  _sit_boolean_handled_accumulator, NULL,
                  _sit_marshal_BOOLEAN__OBJECT_BOXED,
                  G_TYPE_BOOLEAN, 2,
                  SIT_TYPE_WIDGET,
                  GDK_TYPE_RECTANGLE | G_SIGNAL_TYPE_STATIC_SCOPE);
  g_signal_set_va_marshaller (signals[GET_CHILD_POSITION],
                              G_TYPE_FROM_CLASS (object_class),
                              _sit_marshal_BOOLEAN__OBJECT_BOXEDv);

  sit_widget_class_set_css_name (widget_class, I_("overlay"));

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_OVERLAY_LAYOUT);
}

static void
sit_overlay_init (SitOverlay *overlay)
{
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_overlay_buildable_add_child (SitBuildable *buildable,
                                 SitBuilder   *builder,
                                 GObject      *child,
                                 const char   *type)
{
  if (SIT_IS_WIDGET (child))
    {
      if (type && strcmp (type, "overlay") == 0)
        {
          sit_overlay_add_overlay (SIT_OVERLAY (buildable), SIT_WIDGET (child));
        }
      else if (!type)
        {
          sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
          sit_overlay_set_child (SIT_OVERLAY (buildable), SIT_WIDGET (child));
        }
      else
        {
          SIT_BUILDER_WARN_INVALID_CHILD_TYPE (buildable, type);
        }
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_overlay_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_overlay_buildable_add_child;
}

/**
 * sit_overlay_new:
 *
 * Creates a new `SitOverlay`.
 *
 * Returns: a new `SitOverlay` object.
 */
SitWidget *
sit_overlay_new (void)
{
  return g_object_new (SIT_TYPE_OVERLAY, NULL);
}

/**
 * sit_overlay_add_overlay:
 * @overlay: a `SitOverlay`
 * @widget: a `SitWidget` to be added to the container
 *
 * Adds @widget to @overlay.
 *
 * The widget will be stacked on top of the main widget
 * added with [method@Sit.Overlay.set_child].
 *
 * The position at which @widget is placed is determined
 * from its [property@Sit.Widget:halign] and
 * [property@Sit.Widget:valign] properties.
 */
void
sit_overlay_add_overlay (SitOverlay *overlay,
                         SitWidget  *widget)
{
  g_return_if_fail (SIT_IS_OVERLAY (overlay));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (widget != overlay->child);

  sit_widget_insert_before (widget, SIT_WIDGET (overlay), NULL);
}

/**
 * sit_overlay_remove_overlay:
 * @overlay: a `SitOverlay`
 * @widget: a `SitWidget` to be removed
 *
 * Removes an overlay that was added with sit_overlay_add_overlay().
 */
void
sit_overlay_remove_overlay (SitOverlay *overlay,
                            SitWidget  *widget)
{
  g_return_if_fail (SIT_IS_OVERLAY (overlay));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (sit_widget_get_parent (widget) == SIT_WIDGET (overlay));
  g_return_if_fail (widget != overlay->child);

  sit_widget_unparent (widget);
}

/**
 * sit_overlay_set_measure_overlay:
 * @overlay: a `SitOverlay`
 * @widget: an overlay child of `SitOverlay`
 * @measure: whether the child should be measured
 *
 * Sets whether @widget is included in the measured size of @overlay.
 *
 * The overlay will request the size of the largest child that has
 * this property set to %TRUE. Children who are not included may
 * be drawn outside of @overlay's allocation if they are too large.
 */
void
sit_overlay_set_measure_overlay (SitOverlay *overlay,
				 SitWidget  *widget,
				 gboolean    measure)
{
  SitLayoutManager *layout;
  SitOverlayLayoutChild *child;

  g_return_if_fail (SIT_IS_OVERLAY (overlay));
  g_return_if_fail (SIT_IS_WIDGET (widget));

  layout = sit_widget_get_layout_manager (SIT_WIDGET (overlay));
  child = SIT_OVERLAY_LAYOUT_CHILD (sit_layout_manager_get_layout_child (layout, widget));
  sit_overlay_layout_child_set_measure (child, measure);
}

/**
 * sit_overlay_get_measure_overlay:
 * @overlay: a `SitOverlay`
 * @widget: an overlay child of `SitOverlay`
 *
 * Gets whether @widget's size is included in the measurement of
 * @overlay.
 *
 * Returns: whether the widget is measured
 */
gboolean
sit_overlay_get_measure_overlay (SitOverlay *overlay,
				 SitWidget  *widget)
{
  SitLayoutManager *layout;
  SitOverlayLayoutChild *child;

  g_return_val_if_fail (SIT_IS_OVERLAY (overlay), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (widget), FALSE);

  layout = sit_widget_get_layout_manager (SIT_WIDGET (overlay));
  child = SIT_OVERLAY_LAYOUT_CHILD (sit_layout_manager_get_layout_child (layout, widget));
  return sit_overlay_layout_child_get_measure (child);
}

/**
 * sit_overlay_set_clip_overlay:
 * @overlay: a `SitOverlay`
 * @widget: an overlay child of `SitOverlay`
 * @clip_overlay: whether the child should be clipped
 *
 * Sets whether @widget should be clipped within the parent.
 */
void
sit_overlay_set_clip_overlay (SitOverlay *overlay,
                              SitWidget  *widget,
                              gboolean    clip_overlay)
{
  SitLayoutManager *layout;
  SitOverlayLayoutChild *child;

  g_return_if_fail (SIT_IS_OVERLAY (overlay));
  g_return_if_fail (SIT_IS_WIDGET (widget));

  layout = sit_widget_get_layout_manager (SIT_WIDGET (overlay));
  child = SIT_OVERLAY_LAYOUT_CHILD (sit_layout_manager_get_layout_child (layout, widget));
  sit_overlay_layout_child_set_clip_overlay (child, clip_overlay);
}

/**
 * sit_overlay_get_clip_overlay:
 * @overlay: a `SitOverlay`
 * @widget: an overlay child of `SitOverlay`
 *
 * Gets whether @widget should be clipped within the parent.
 *
 * Returns: whether the widget is clipped within the parent.
 */
gboolean
sit_overlay_get_clip_overlay (SitOverlay *overlay,
                              SitWidget  *widget)
{
  SitLayoutManager *layout;
  SitOverlayLayoutChild *child;

  g_return_val_if_fail (SIT_IS_OVERLAY (overlay), FALSE);
  g_return_val_if_fail (SIT_IS_WIDGET (widget), FALSE);

  layout = sit_widget_get_layout_manager (SIT_WIDGET (overlay));
  child = SIT_OVERLAY_LAYOUT_CHILD (sit_layout_manager_get_layout_child (layout, widget));

  return sit_overlay_layout_child_get_clip_overlay (child);
}

/**
 * sit_overlay_set_child:
 * @overlay: a `SitOverlay`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @overlay.
 */
void
sit_overlay_set_child (SitOverlay *overlay,
                       SitWidget  *child)
{
  g_return_if_fail (SIT_IS_OVERLAY (overlay));
  g_return_if_fail (child == NULL || overlay->child == child || sit_widget_get_parent (child) == NULL);

  if (overlay->child == child)
    return;

  g_clear_pointer (&overlay->child, sit_widget_unparent);

  overlay->child = child;

  if (child)
    {
      /* Make sure the main-child node is the first one */
      sit_widget_insert_after (child, SIT_WIDGET (overlay), NULL);
    }

  g_object_notify (G_OBJECT (overlay), "child");
}

/**
 * sit_overlay_get_child:
 * @overlay: a `SitOverlay`
 *
 * Gets the child widget of @overlay.
 *
 * Returns: (nullable) (transfer none): the child widget of @overlay
 */
SitWidget *
sit_overlay_get_child (SitOverlay *overlay)
{
  g_return_val_if_fail (SIT_IS_OVERLAY (overlay), NULL);

  return overlay->child;
}
