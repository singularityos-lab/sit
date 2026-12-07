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

/**
 * SitBox:
 *
 * Arranges child widgets into a single row or column.
 *
 * <picture>
 *   <source srcset="box-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitBox" src="box.png">
 * </picture>
 *
 * Whether it is a row or column depends on the value of its
 * [property@Sit.Orientable:orientation] property. Within the other
 * dimension, all children are allocated the same size. The
 * [property@Sit.Widget:halign] and [property@Sit.Widget:valign]
 * properties can be used on the children to influence their allocation.
 *
 * Use repeated calls to [method@Sit.Box.append] to pack widgets into a
 * `SitBox` from start to end. Use [method@Sit.Box.remove] to remove widgets
 * from the `SitBox`. [method@Sit.Box.insert_child_after] can be used to add
 * a child at a particular position.
 *
 * Use [method@Sit.Box.set_homogeneous] to specify whether or not all children
 * of the `SitBox` are forced to get the same amount of space.
 *
 * Use [method@Sit.Box.set_spacing] to determine how much space will be minimally
 * placed between all children in the `SitBox`. Note that spacing is added
 * *between* the children.
 *
 * Use [method@Sit.Box.reorder_child_after] to move a child to a different
 * place in the box.
 *
 * # CSS nodes
 *
 * `SitBox` uses a single CSS node with name box.
 *
 * # Accessibility
 *
 * Until GTK 4.10, `SitBox` used the [enum@Sit.AccessibleRole.group] role.
 *
 * Starting from GTK 4.12, `SitBox` uses the [enum@Sit.AccessibleRole.generic] role.
 */

#include "config.h"

#include "sitbox.h"
#include "sitboxlayout.h"
#include "sitbuildable.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"


enum {
  PROP_0,
  PROP_SPACING,
  PROP_HOMOGENEOUS,
  PROP_BASELINE_CHILD,
  PROP_BASELINE_POSITION,

  /* orientable */
  PROP_ORIENTATION,
  LAST_PROP = PROP_ORIENTATION
};

typedef struct
{
  gint16          spacing;

  guint           homogeneous    : 1;
  guint           baseline_pos   : 2;
} SitBoxPrivate;

static GParamSpec *props[LAST_PROP] = { NULL, };

static void sit_box_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitBox, sit_box, SIT_TYPE_WIDGET,
                         G_ADD_PRIVATE (SitBox)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ORIENTABLE, NULL)
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_box_buildable_iface_init))


static void
sit_box_set_property (GObject      *object,
                      guint         prop_id,
                      const GValue *value,
                      GParamSpec   *pspec)
{
  SitBox *box = SIT_BOX (object);
  SitLayoutManager *box_layout = sit_widget_get_layout_manager (SIT_WIDGET (box));

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      {
        SitOrientation orientation = g_value_get_enum (value);
        if (sit_orientable_get_orientation (SIT_ORIENTABLE (box_layout)) != orientation)
          {
            sit_orientable_set_orientation (SIT_ORIENTABLE (box_layout), orientation);
            sit_widget_update_orientation (SIT_WIDGET (box), orientation);
            g_object_notify_by_pspec (G_OBJECT (box), pspec);
          }
      }
      break;
    case PROP_SPACING:
      sit_box_set_spacing (box, g_value_get_int (value));
      break;
    case PROP_BASELINE_CHILD:
      sit_box_set_baseline_child (box, g_value_get_int (value));
      break;
    case PROP_BASELINE_POSITION:
      sit_box_set_baseline_position (box, g_value_get_enum (value));
      break;
    case PROP_HOMOGENEOUS:
      sit_box_set_homogeneous (box, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_box_get_property (GObject    *object,
                      guint       prop_id,
                      GValue     *value,
                      GParamSpec *pspec)
{
  SitBox *box = SIT_BOX (object);
  SitBoxLayout *box_layout = SIT_BOX_LAYOUT (sit_widget_get_layout_manager (SIT_WIDGET (box)));

  switch (prop_id)
    {
    case PROP_ORIENTATION:
      g_value_set_enum (value, sit_orientable_get_orientation (SIT_ORIENTABLE (box_layout)));
      break;
    case PROP_SPACING:
      g_value_set_int (value, sit_box_layout_get_spacing (box_layout));
      break;
    case PROP_BASELINE_CHILD:
      g_value_set_int (value, sit_box_layout_get_baseline_child (box_layout));
      break;
    case PROP_BASELINE_POSITION:
      g_value_set_enum (value, sit_box_layout_get_baseline_position (box_layout));
      break;
    case PROP_HOMOGENEOUS:
      g_value_set_boolean (value, sit_box_layout_get_homogeneous (box_layout));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_box_compute_expand (SitWidget *widget,
                        gboolean  *hexpand_p,
                        gboolean  *vexpand_p)
{
  SitWidget *w;
  gboolean hexpand = FALSE;
  gboolean vexpand = FALSE;

  for (w = sit_widget_get_first_child (widget);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      hexpand = hexpand || sit_widget_compute_expand (w, SIT_ORIENTATION_HORIZONTAL);
      vexpand = vexpand || sit_widget_compute_expand (w, SIT_ORIENTATION_VERTICAL);
    }

  *hexpand_p = hexpand;
  *vexpand_p = vexpand;
}

static SitSizeRequestMode
sit_box_get_request_mode (SitWidget *widget)
{
  SitWidget *w;
  int wfh = 0, hfw = 0;

  for (w = sit_widget_get_first_child (widget);
       w != NULL;
       w = sit_widget_get_next_sibling (w))
    {
      SitSizeRequestMode mode = sit_widget_get_request_mode (w);

      switch (mode)
        {
        case SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH:
          hfw ++;
          break;
        case SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT:
          wfh ++;
          break;
        case SIT_SIZE_REQUEST_CONSTANT_SIZE:
        default:
          break;
        }
    }

  if (hfw == 0 && wfh == 0)
    return SIT_SIZE_REQUEST_CONSTANT_SIZE;
  else
    return wfh > hfw ?
        SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT :
        SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
sit_box_dispose (GObject *object)
{
  SitWidget *child;

  while ((child = sit_widget_get_first_child (SIT_WIDGET (object))))
    sit_widget_unparent (child);

  G_OBJECT_CLASS (sit_box_parent_class)->dispose (object);
}

static void
sit_box_class_init (SitBoxClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->set_property = sit_box_set_property;
  object_class->get_property = sit_box_get_property;
  object_class->dispose = sit_box_dispose;

  widget_class->focus = sit_widget_focus_child;
  widget_class->compute_expand = sit_box_compute_expand;
  widget_class->get_request_mode = sit_box_get_request_mode;

  g_object_class_override_property (object_class,
                                    PROP_ORIENTATION,
                                    "orientation");

  /**
   * SitBox:spacing:
   *
   * The amount of space between children.
   */
  props[PROP_SPACING] =
    g_param_spec_int ("spacing", NULL, NULL,
                      0, G_MAXINT, 0,
                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitBox:homogeneous:
   *
   * Whether the children should all be the same size.
   */
  props[PROP_HOMOGENEOUS] =
    g_param_spec_boolean ("homogeneous", NULL, NULL,
                          FALSE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitBox:baseline-child:
   *
   * The position of the child that determines the baseline.
   *
   * This is only relevant if the box is in vertical orientation.
   *
   * Since: 4.12
   */
  props[PROP_BASELINE_CHILD] =
    g_param_spec_int ("baseline-child", NULL, NULL,
                      -1, G_MAXINT, -1,
                      SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitBox:baseline-position:
   *
   * How to position baseline-aligned widgets if extra space is available.
   */
  props[PROP_BASELINE_POSITION] =
    g_param_spec_enum ("baseline-position", NULL, NULL,
                       SIT_TYPE_BASELINE_POSITION,
                       SIT_BASELINE_POSITION_CENTER,
                       SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BOX_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("box"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GENERIC);
}

static void
sit_box_init (SitBox *box)
{
  sit_widget_update_orientation (SIT_WIDGET (box), SIT_ORIENTATION_HORIZONTAL);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_box_buildable_add_child (SitBuildable *buildable,
                             SitBuilder   *builder,
                             GObject      *child,
                             const char   *type)
{
  if (SIT_IS_WIDGET (child))
    sit_box_append (SIT_BOX (buildable), SIT_WIDGET (child));
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_box_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_box_buildable_add_child;
}

/**
 * sit_box_new:
 * @orientation: the box’s orientation
 * @spacing: the number of pixels to place between children
 *
 * Creates a new box.
 *
 * Returns: a new `SitBox`.
 */
SitWidget*
sit_box_new (SitOrientation orientation,
             int            spacing)
{
  return g_object_new (SIT_TYPE_BOX,
                       "orientation", orientation,
                       "spacing", spacing,
                       NULL);
}

/**
 * sit_box_set_homogeneous:
 * @box: a box
 * @homogeneous: true to create equal allotments,
 *   false for variable allotments
 *
 * Sets whether or not all children are given equal space
 * in the box.
 */
void
sit_box_set_homogeneous (SitBox  *box,
                         gboolean homogeneous)
{
  SitBoxLayout *box_layout;

  g_return_if_fail (SIT_IS_BOX (box));

  homogeneous = !!homogeneous;

  box_layout = SIT_BOX_LAYOUT (sit_widget_get_layout_manager (SIT_WIDGET (box)));
  if (homogeneous == sit_box_layout_get_homogeneous (box_layout))
    return;

  sit_box_layout_set_homogeneous (box_layout, homogeneous);
  g_object_notify_by_pspec (G_OBJECT (box), props[PROP_HOMOGENEOUS]);
}

/**
 * sit_box_get_homogeneous:
 * @box: a box
 *
 * Returns whether the box is homogeneous.
 *
 * In a homogeneous box all children are the same size.
 *
 * Returns: true if the box is homogeneous
 */
gboolean
sit_box_get_homogeneous (SitBox *box)
{
  SitLayoutManager *box_layout;

  g_return_val_if_fail (SIT_IS_BOX (box), FALSE);

  box_layout = sit_widget_get_layout_manager (SIT_WIDGET (box));

  return sit_box_layout_get_homogeneous (SIT_BOX_LAYOUT (box_layout));
}

/**
 * sit_box_set_spacing:
 * @box: a box
 * @spacing: the number of pixels to put between children
 *
 * Sets the number of pixels to place between children.
 */
void
sit_box_set_spacing (SitBox *box,
                     int     spacing)
{
  SitBoxLayout *box_layout;

  g_return_if_fail (SIT_IS_BOX (box));

  box_layout = SIT_BOX_LAYOUT (sit_widget_get_layout_manager (SIT_WIDGET (box)));
  if (spacing == sit_box_layout_get_spacing (box_layout))
    return;

  sit_box_layout_set_spacing (box_layout, spacing);
  g_object_notify_by_pspec (G_OBJECT (box), props[PROP_SPACING]);
}

/**
 * sit_box_get_spacing:
 * @box: a box
 *
 * Gets the value set by [method@Sit.Box.set_spacing].
 *
 * Returns: spacing between children
 */
int
sit_box_get_spacing (SitBox *box)
{
  SitLayoutManager *box_layout;

  g_return_val_if_fail (SIT_IS_BOX (box), 0);

  box_layout = sit_widget_get_layout_manager (SIT_WIDGET (box));

  return sit_box_layout_get_spacing (SIT_BOX_LAYOUT (box_layout));
}

/**
 * sit_box_set_baseline_child:
 * @box: a box
 * @child: a child position, or -1
 *
 * Sets the baseline child of a box.
 *
 * This affects only vertical boxes.
 *
 * Since: 4.12
 */
void
sit_box_set_baseline_child (SitBox *box,
                            int     child)
{
  SitBoxLayout *box_layout;

  g_return_if_fail (SIT_IS_BOX (box));
  g_return_if_fail (child >= -1);

  box_layout = SIT_BOX_LAYOUT (sit_widget_get_layout_manager (SIT_WIDGET (box)));
  if (child == sit_box_layout_get_baseline_child (box_layout))
    return;

  sit_box_layout_set_baseline_child  (box_layout, child);
  g_object_notify_by_pspec (G_OBJECT (box), props[PROP_BASELINE_CHILD]);
  sit_widget_queue_resize (SIT_WIDGET (box));
}

/**
 * sit_box_get_baseline_child:
 * @box: a box
 *
 * Gets the value set by [method@Sit.Box.set_baseline_child].
 *
 * Returns: the baseline child
 *
 * Since: 4.12
 */
int
sit_box_get_baseline_child (SitBox *box)
{
  SitLayoutManager *box_layout;

  g_return_val_if_fail (SIT_IS_BOX (box), -1);

  box_layout = sit_widget_get_layout_manager (SIT_WIDGET (box));

  return sit_box_layout_get_baseline_child (SIT_BOX_LAYOUT (box_layout));
}

/**
 * sit_box_set_baseline_position:
 * @box: a box
 * @position: the baseline position
 *
 * Sets the baseline position of a box.
 *
 * This affects only horizontal boxes with at least one baseline
 * aligned child. If there is more vertical space available than
 * requested, and the baseline is not allocated by the parent then
 * @position is used to allocate the baseline with respect to the
 * extra space available.
 */
void
sit_box_set_baseline_position (SitBox             *box,
                               SitBaselinePosition position)
{
  SitBoxLayout *box_layout;

  g_return_if_fail (SIT_IS_BOX (box));

  box_layout = SIT_BOX_LAYOUT (sit_widget_get_layout_manager (SIT_WIDGET (box)));
  if (position == sit_box_layout_get_baseline_position (box_layout))
    return;

  sit_box_layout_set_baseline_position (box_layout, position);
  g_object_notify_by_pspec (G_OBJECT (box), props[PROP_BASELINE_POSITION]);
}

/**
 * sit_box_get_baseline_position:
 * @box: a box
 *
 * Gets the value set by [method@Sit.Box.set_baseline_position].
 *
 * Returns: the baseline position
 */
SitBaselinePosition
sit_box_get_baseline_position (SitBox *box)
{
  SitLayoutManager *box_layout;

  g_return_val_if_fail (SIT_IS_BOX (box), SIT_BASELINE_POSITION_CENTER);

  box_layout = sit_widget_get_layout_manager (SIT_WIDGET (box));

  return sit_box_layout_get_baseline_position (SIT_BOX_LAYOUT (box_layout));
}

/**
 * sit_box_insert_child_after:
 * @box: a box
 * @child: the widget to insert
 * @sibling: (nullable): the sibling after which to insert @child
 *
 * Inserts a child at a specific position.
 *
 * The child is added after @sibling in the list of @box children.
 *
 * If @sibling is `NULL`, the @child is placed at the beginning.
 */
void
sit_box_insert_child_after (SitBox    *box,
                            SitWidget *child,
                            SitWidget *sibling)
{
  SitWidget *widget;

  g_return_if_fail (SIT_IS_BOX (box));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (sit_widget_get_parent (child) == NULL);

  widget = SIT_WIDGET (box);

  if (sibling)
    {
      g_return_if_fail (SIT_IS_WIDGET (sibling));
      g_return_if_fail (sit_widget_get_parent (sibling) == widget);
    }

  if (child == sibling)
    return;

  sit_widget_insert_after (child, widget, sibling);
}

/**
 * sit_box_reorder_child_after:
 * @box: a box
 * @child: the widget to move, must be a child of @box
 * @sibling: (nullable): the sibling to move @child after
 *
 * Moves a child to a different position.
 *
 * The child is moved to the position after @sibling in the list
 * of @box children.
 *
 * If @sibling is `NULL`, the child is placed at the beginning.
 */
void
sit_box_reorder_child_after (SitBox    *box,
                             SitWidget *child,
                             SitWidget *sibling)
{
  SitWidget *widget;

  g_return_if_fail (SIT_IS_BOX (box));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (sit_widget_get_parent (child) == (SitWidget *)box);

 widget = SIT_WIDGET (box);

  if (sibling)
    {
      g_return_if_fail (SIT_IS_WIDGET (sibling));
      g_return_if_fail (sit_widget_get_parent (sibling) == widget);
    }

  if (child == sibling)
    return;

  sit_widget_insert_after (child, widget, sibling);
}

/**
 * sit_box_append:
 * @box: a box
 * @child: the widget to append
 *
 * Adds a child at the end.
 */
void
sit_box_append (SitBox    *box,
                SitWidget *child)
{
  g_return_if_fail (SIT_IS_BOX (box));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (sit_widget_get_parent (child) == NULL);

  sit_widget_insert_before (child, SIT_WIDGET (box), NULL);
}

/**
 * sit_box_prepend:
 * @box: a box
 * @child: the widget to prepend
 *
 * Adds a child at the beginning.
 */
void
sit_box_prepend (SitBox    *box,
                 SitWidget *child)
{
  g_return_if_fail (SIT_IS_BOX (box));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (sit_widget_get_parent (child) == NULL);

  sit_widget_insert_after (child, SIT_WIDGET (box), NULL);
}

/**
 * sit_box_remove:
 * @box: a box
 * @child: the child to remove
 *
 * Removes a child widget from the box.
 *
 * The child must have been added before with
 * [method@Sit.Box.append], [method@Sit.Box.prepend], or
 * [method@Sit.Box.insert_child_after].
 */
void
sit_box_remove (SitBox    *box,
                SitWidget *child)
{
  g_return_if_fail (SIT_IS_BOX (box));
  g_return_if_fail (SIT_IS_WIDGET (child));
  g_return_if_fail (sit_widget_get_parent (child) == (SitWidget *)box);

  sit_widget_unparent (child);
}
