/* GTK - The GIMP Toolkit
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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/. 
 */

#include "config.h"
#include <string.h>
#include "sitframe.h"
#include "sitlabel.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"
#include "sitbuildable.h"
#include "sitwidgetprivate.h"
#include "sitlabel.h"
#include "sitbuilderprivate.h"

/**
 * SitFrame:
 *
 * Surrounds its child with a decorative frame and an optional label.
 *
 * <picture>
 *   <source srcset="frame-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitFrame" src="frame.png">
 * </picture>
 *
 * If present, the label is drawn inside the top edge of the frame.
 * The horizontal position of the label can be controlled with
 * [method@Sit.Frame.set_label_align].
 *
 * `SitFrame` clips its child. You can use this to add rounded corners
 * to widgets, but be aware that it also cuts off shadows.
 *
 * # SitFrame as SitBuildable
 *
 * An example of a UI definition fragment with SitFrame:
 *
 * ```xml
 * <object class="SitFrame">
 *   <property name="label-widget">
 *     <object class="SitLabel" id="frame_label"/>
 *   </property>
 *   <property name="child">
 *     <object class="SitEntry" id="frame_content"/>
 *   </property>
 * </object>
 * ```
 *
 * # CSS nodes
 *
 * ```
 * frame
 * ├── <label widget>
 * ╰── <child>
 * ```
 *
 * `SitFrame` has a main CSS node with name “frame”, which is used to draw the
 * visible border. You can set the appearance of the border using CSS properties
 * like “border-style” on this node.
 *
 * # Accessibility
 *
 * `SitFrame` uses the [enum@Sit.AccessibleRole.group] role.
 */

typedef struct
{
  /* Properties */
  SitWidget *label_widget;
  SitWidget *child;

  guint has_frame : 1;
  float label_xalign;
} SitFramePrivate;

enum {
  PROP_0,
  PROP_LABEL,
  PROP_LABEL_XALIGN,
  PROP_LABEL_WIDGET,
  PROP_CHILD,
  LAST_PROP
};

static GParamSpec *frame_props[LAST_PROP];

static void sit_frame_dispose      (GObject      *object);
static void sit_frame_set_property (GObject      *object,
                                    guint         param_id,
                                    const GValue *value,
                                    GParamSpec   *pspec);
static void sit_frame_get_property (GObject     *object,
                                    guint        param_id,
                                    GValue      *value,
                                    GParamSpec  *pspec);
static void sit_frame_size_allocate (SitWidget  *widget,
                                     int         width,
                                     int         height,
                                     int         baseline);
static void sit_frame_real_compute_child_allocation (SitFrame      *frame,
                                                     SitAllocation *child_allocation);

/* SitBuildable */
static void sit_frame_buildable_init                (SitBuildableIface *iface);
static void sit_frame_buildable_add_child           (SitBuildable *buildable,
                                                     SitBuilder   *builder,
                                                     GObject      *child,
                                                     const char   *type);
static void     sit_frame_measure (SitWidget           *widget,
                                   SitOrientation       orientation,
                                   int                  for_size,
                                   int                 *minimum_size,
                                   int                 *natural_size,
                                   int                 *minimum_baseline,
                                   int                 *natural_baseline);
static void     sit_frame_compute_expand (SitWidget *widget,
                                          gboolean  *hexpand,
                                          gboolean  *vexpand);
static SitSizeRequestMode sit_frame_get_request_mode (SitWidget *widget);

G_DEFINE_TYPE_WITH_CODE (SitFrame, sit_frame, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitFrame)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_frame_buildable_init))

static void
sit_frame_class_init (SitFrameClass *class)
{
  GObjectClass *gobject_class;
  SitWidgetClass *widget_class;

  gobject_class = (GObjectClass*) class;
  widget_class = SIT_WIDGET_CLASS (class);

  gobject_class->dispose = sit_frame_dispose;
  gobject_class->set_property = sit_frame_set_property;
  gobject_class->get_property = sit_frame_get_property;

  widget_class->size_allocate = sit_frame_size_allocate;
  widget_class->measure = sit_frame_measure;
  widget_class->compute_expand = sit_frame_compute_expand;
  widget_class->get_request_mode = sit_frame_get_request_mode;

  class->compute_child_allocation = sit_frame_real_compute_child_allocation;

  /**
   * SitFrame:label:
   *
   * Text of the frame's label.
   */
  frame_props[PROP_LABEL] =
      g_param_spec_string ("label", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitFrame:label-xalign: (getter get_label_align) (setter set_label_align)
   *
   * The horizontal alignment of the label.
   */
  frame_props[PROP_LABEL_XALIGN] =
      g_param_spec_float ("label-xalign", NULL, NULL,
                          0.0, 1.0,
                          0.0,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitFrame:label-widget:
   *
   * Widget to display in place of the usual frame label.
   */
  frame_props[PROP_LABEL_WIDGET] =
      g_param_spec_object ("label-widget", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitFrame:child:
   *
   * The child widget.
   */
  frame_props[PROP_CHILD] =
      g_param_spec_object ("child", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (gobject_class, LAST_PROP, frame_props);

  sit_widget_class_set_css_name (widget_class, I_("frame"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_frame_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_frame_buildable_add_child;
}

static void
sit_frame_buildable_add_child (SitBuildable *buildable,
                               SitBuilder   *builder,
                               GObject      *child,
                               const char   *type)
{
  if (type && strcmp (type, "label") == 0)
    {
      sit_buildable_child_deprecation_warning (buildable, builder, "label", "label-widget");
      sit_frame_set_label_widget (SIT_FRAME (buildable), SIT_WIDGET (child));
    }
  else if (SIT_IS_WIDGET (child))
    {
      sit_buildable_child_deprecation_warning (buildable, builder, NULL, "child");
      sit_frame_set_child (SIT_FRAME (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_frame_init (SitFrame *frame)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  sit_widget_set_overflow (SIT_WIDGET (frame), SIT_OVERFLOW_HIDDEN);

  priv->label_widget = NULL;
  priv->has_frame = TRUE;
  priv->label_xalign = 0.0;
}

static void
sit_frame_dispose (GObject *object)
{
  SitFrame *frame = SIT_FRAME (object);
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  g_clear_pointer (&priv->label_widget, sit_widget_unparent);
  g_clear_pointer (&priv->child, sit_widget_unparent);

  G_OBJECT_CLASS (sit_frame_parent_class)->dispose (object);
}

static void
sit_frame_set_property (GObject         *object,
                        guint            prop_id,
                        const GValue    *value,
                        GParamSpec      *pspec)
{
  SitFrame *frame = SIT_FRAME (object);

  switch (prop_id)
    {
    case PROP_LABEL:
      sit_frame_set_label (frame, g_value_get_string (value));
      break;
    case PROP_LABEL_XALIGN:
      sit_frame_set_label_align (frame, g_value_get_float (value));
     break;
    case PROP_LABEL_WIDGET:
      sit_frame_set_label_widget (frame, g_value_get_object (value));
      break;
    case PROP_CHILD:
      sit_frame_set_child (frame, g_value_get_object (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_frame_get_property (GObject         *object,
                        guint            prop_id,
                        GValue          *value,
                        GParamSpec      *pspec)
{
  SitFrame *frame = SIT_FRAME (object);
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  switch (prop_id)
    {
    case PROP_LABEL:
      g_value_set_string (value, sit_frame_get_label (frame));
      break;
    case PROP_LABEL_XALIGN:
      g_value_set_float (value, priv->label_xalign);
      break;
    case PROP_LABEL_WIDGET:
      g_value_set_object (value,
                          priv->label_widget ?
                          G_OBJECT (priv->label_widget) : NULL);
      break;
    case PROP_CHILD:
      g_value_set_object (value, sit_frame_get_child (frame));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

/**
 * sit_frame_new:
 * @label: (nullable): the text to use as the label of the frame
 *
 * Creates a new `SitFrame`, with optional label @label.
 *
 * If @label is %NULL, the label is omitted.
 *
 * Returns: a new `SitFrame` widget
 */
SitWidget*
sit_frame_new (const char *label)
{
  return g_object_new (SIT_TYPE_FRAME, "label", label, NULL);
}

/**
 * sit_frame_set_label:
 * @frame: a `SitFrame`
 * @label: (nullable): the text to use as the label of the frame
 *
 * Creates a new `SitLabel` with the @label and sets it as the frame's
 * label widget.
 */
void
sit_frame_set_label (SitFrame *frame,
                     const char *label)
{
  g_return_if_fail (SIT_IS_FRAME (frame));

  if (!label)
    sit_frame_set_label_widget (frame, NULL);
  else
    sit_frame_set_label_widget (frame, sit_label_new (label));
}

/**
 * sit_frame_get_label:
 * @frame: a `SitFrame`
 *
 * Returns the frame labels text.
 *
 * If the frame's label widget is not a `SitLabel`, %NULL
 * is returned.
 *
 * Returns: (nullable): the text in the label, or %NULL if there
 *    was no label widget or the label widget was not a `SitLabel`.
 *    This string is owned by GTK and must not be modified or freed.
 */
const char *
sit_frame_get_label (SitFrame *frame)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  g_return_val_if_fail (SIT_IS_FRAME (frame), NULL);

  if (SIT_IS_LABEL (priv->label_widget))
    return sit_label_get_text (SIT_LABEL (priv->label_widget));
  else
    return NULL;
}

static void
update_accessible_relation (SitFrame *frame)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  if (!priv->child)
    return;

  if (priv->label_widget)
    sit_accessible_update_relation (SIT_ACCESSIBLE (priv->child),
                                    SIT_ACCESSIBLE_RELATION_LABELLED_BY, priv->label_widget, NULL,
                                    -1);
  else
    sit_accessible_reset_relation (SIT_ACCESSIBLE (priv->child),
                                   SIT_ACCESSIBLE_RELATION_LABELLED_BY);
}

/**
 * sit_frame_set_label_widget:
 * @frame: a `SitFrame`
 * @label_widget: (nullable): the new label widget
 *
 * Sets the label widget for the frame.
 *
 * This is the widget that will appear embedded in the top edge
 * of the frame as a title.
 */
void
sit_frame_set_label_widget (SitFrame  *frame,
                            SitWidget *label_widget)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  g_return_if_fail (SIT_IS_FRAME (frame));
  g_return_if_fail (label_widget == NULL || priv->label_widget == label_widget || sit_widget_get_parent (label_widget) == NULL);

  if (priv->label_widget == label_widget)
    return;

  if (priv->label_widget)
    sit_widget_unparent (priv->label_widget);

  priv->label_widget = label_widget;

  if (label_widget)
    {
      priv->label_widget = label_widget;
      sit_widget_set_parent (label_widget, SIT_WIDGET (frame));
    }

  update_accessible_relation (frame);

  g_object_freeze_notify (G_OBJECT (frame));
  g_object_notify_by_pspec (G_OBJECT (frame), frame_props[PROP_LABEL_WIDGET]);
  g_object_notify_by_pspec (G_OBJECT (frame),  frame_props[PROP_LABEL]);
  g_object_thaw_notify (G_OBJECT (frame));
}

/**
 * sit_frame_get_label_widget:
 * @frame: a `SitFrame`
 *
 * Retrieves the label widget for the frame.
 *
 * Returns: (nullable) (transfer none): the label widget
 */
SitWidget *
sit_frame_get_label_widget (SitFrame *frame)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  g_return_val_if_fail (SIT_IS_FRAME (frame), NULL);

  return priv->label_widget;
}

/**
 * sit_frame_set_label_align: (set-property label-xalign)
 * @frame: a `SitFrame`
 * @xalign: The position of the label along the top edge
 *   of the widget. A value of 0.0 represents left alignment;
 *   1.0 represents right alignment.
 *
 * Sets the X alignment of the frame widget’s label.
 *
 * The default value for a newly created frame is 0.0.
 */
void
sit_frame_set_label_align (SitFrame *frame,
                           float     xalign)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  g_return_if_fail (SIT_IS_FRAME (frame));

  xalign = CLAMP (xalign, 0.0, 1.0);
  if (priv->label_xalign == xalign)
    return;

  priv->label_xalign = xalign;
  g_object_notify_by_pspec (G_OBJECT (frame), frame_props[PROP_LABEL_XALIGN]);
  sit_widget_queue_allocate (SIT_WIDGET (frame));
}

/**
 * sit_frame_get_label_align: (get-property label-xalign)
 * @frame: a `SitFrame`
 *
 * Retrieves the X alignment of the frame’s label.
 *
 * Returns: the frames X alignment
 */
float
sit_frame_get_label_align (SitFrame *frame)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  g_return_val_if_fail (SIT_IS_FRAME (frame), 0.0);

  return priv->label_xalign;
}

static void
sit_frame_size_allocate (SitWidget *widget,
                         int        width,
                         int        height,
                         int        baseline)
{
  SitFrame *frame = SIT_FRAME (widget);
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);
  SitAllocation new_allocation;

  SIT_FRAME_GET_CLASS (frame)->compute_child_allocation (frame, &new_allocation);

  if (priv->label_widget &&
      sit_widget_get_visible (priv->label_widget))
    {
      SitAllocation label_allocation;
      int nat_width, label_width, label_height;
      float xalign;

      if (_sit_widget_get_direction (widget) == SIT_TEXT_DIR_LTR)
        xalign = priv->label_xalign;
      else
        xalign = 1 - priv->label_xalign;

      sit_widget_measure (priv->label_widget, SIT_ORIENTATION_HORIZONTAL, -1,
                          NULL, &nat_width, NULL, NULL);
      label_width = MIN (new_allocation.width, nat_width);
      sit_widget_measure (priv->label_widget, SIT_ORIENTATION_VERTICAL, width,
                          &label_height, NULL, NULL, NULL);

      label_allocation.x = new_allocation.x + (new_allocation.width - label_width) * xalign;
      label_allocation.y = new_allocation.y - label_height;
      label_allocation.height = label_height;
      label_allocation.width = label_width;

      sit_widget_size_allocate (priv->label_widget, &label_allocation, -1);
    }

  if (priv->child && sit_widget_get_visible (priv->child))
    sit_widget_size_allocate (priv->child, &new_allocation, -1);
}

static void
sit_frame_real_compute_child_allocation (SitFrame      *frame,
                                         SitAllocation *child_allocation)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);
  int frame_width, frame_height;
  int height;

  frame_width = sit_widget_get_width (SIT_WIDGET (frame));
  frame_height = sit_widget_get_height (SIT_WIDGET (frame));

  if (priv->label_widget)
    {
      int nat_width, width;

      sit_widget_measure (priv->label_widget, SIT_ORIENTATION_HORIZONTAL, -1,
                          NULL, &nat_width, NULL, NULL);
      width = MIN (frame_width, nat_width);
      sit_widget_measure (priv->label_widget, SIT_ORIENTATION_VERTICAL, width,
                          &height, NULL, NULL, NULL);
    }
  else
    height = 0;

  child_allocation->x = 0;
  child_allocation->y = height;
  child_allocation->width = MAX (1, frame_width);
  child_allocation->height = MAX (1, frame_height - height);
}

static void
sit_frame_measure (SitWidget      *widget,
                   SitOrientation  orientation,
                   int             for_size,
                   int             *minimum,
                   int             *natural,
                   int             *minimum_baseline,
                   int             *natural_baseline)
{
  SitFrame *frame = SIT_FRAME (widget);
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);
  int child_min, child_nat;

  if (priv->child && sit_widget_get_visible (priv->child))
    {
      sit_widget_measure (priv->child,
                          orientation, for_size,
                          &child_min, &child_nat,
                          NULL, NULL);

      *minimum = child_min;
      *natural = child_nat;
    }
  else
    {
      *minimum = 0;
      *natural = 0;
    }

  if (priv->label_widget && sit_widget_get_visible (priv->label_widget))
    {
      if (orientation == SIT_ORIENTATION_HORIZONTAL)
        {
          sit_widget_measure (priv->label_widget,
                              orientation, -1,
                              &child_min, &child_nat,
                              NULL, NULL);

          *minimum = MAX (child_min, *minimum);
          *natural = MAX (child_nat, *natural);
        }
      else
        {
          sit_widget_measure (priv->label_widget,
                              orientation, for_size,
                              &child_min, &child_nat,
                              NULL, NULL);

          *minimum += child_min;
          *natural += child_nat;
        }
    }
}

static void
sit_frame_compute_expand (SitWidget *widget,
                          gboolean  *hexpand,
                          gboolean  *vexpand)
{
  SitFrame *frame = SIT_FRAME (widget);
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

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
sit_frame_get_request_mode (SitWidget *widget)
{
  SitFrame *frame = SIT_FRAME (widget);
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  if (priv->child)
    return sit_widget_get_request_mode (priv->child);
  else
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
}

/**
 * sit_frame_set_child:
 * @frame: a `SitFrame`
 * @child: (nullable): the child widget
 *
 * Sets the child widget of @frame.
 */
void
sit_frame_set_child (SitFrame  *frame,
                     SitWidget *child)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  g_return_if_fail (SIT_IS_FRAME (frame));
  g_return_if_fail (child == NULL || priv->child == child || sit_widget_get_parent (child) == NULL);

  if (priv->child == child)
    return;

  g_clear_pointer (&priv->child, sit_widget_unparent);

  if (child)
    {
      priv->child = child;
      sit_widget_set_parent (child, SIT_WIDGET (frame));
    }

  update_accessible_relation (frame);

  g_object_notify_by_pspec (G_OBJECT (frame), frame_props[PROP_CHILD]);
}

/**
 * sit_frame_get_child:
 * @frame: a `SitFrame`
 *
 * Gets the child widget of @frame.
 *
 * Returns: (nullable) (transfer none): the child widget of @frame
 */
SitWidget *
sit_frame_get_child (SitFrame *frame)
{
  SitFramePrivate *priv = sit_frame_get_instance_private (frame);

  g_return_val_if_fail (SIT_IS_FRAME (frame), NULL);

  return priv->child;
}
