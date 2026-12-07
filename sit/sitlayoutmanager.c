/* sitlayoutmanager.c: Layout manager base class
 * Copyright 2018  The GNOME Foundation
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Emmanuele Bassi
 */

/**
 * SitLayoutManager:
 *
 * Handles the preferred size and allocation for children of a widget.
 *
 * You typically subclass `SitLayoutManager` if you want to implement a
 * layout policy for the children of a widget, or if you want to determine
 * the size of a widget depending on its contents.
 *
 * Each `SitWidget` can only have a `SitLayoutManager` instance associated
 * to it at any given time; it is possible, though, to replace the layout
 * manager instance using [method@Sit.Widget.set_layout_manager].
 *
 * ## Layout properties
 *
 * A layout manager can expose properties for controlling the layout of
 * each child, by creating an object type derived from [class@Sit.LayoutChild]
 * and installing the properties on it as normal `GObject` properties.
 *
 * Each `SitLayoutChild` instance storing the layout properties for a
 * specific child is created through the [method@Sit.LayoutManager.get_layout_child]
 * method; a `SitLayoutManager` controls the creation of its `SitLayoutChild`
 * instances by overriding the SitLayoutManagerClass.create_layout_child()
 * virtual function. The typical implementation should look like:
 *
 * ```c
 * static SitLayoutChild *
 * create_layout_child (SitLayoutManager *manager,
 *                      SitWidget        *container,
 *                      SitWidget        *child)
 * {
 *   return g_object_new (your_layout_child_get_type (),
 *                        "layout-manager", manager,
 *                        "child-widget", child,
 *                        NULL);
 * }
 * ```
 *
 * The [property@Sit.LayoutChild:layout-manager] and
 * [property@Sit.LayoutChild:child-widget] properties
 * on the newly created `SitLayoutChild` instance are mandatory. The
 * `SitLayoutManager` will cache the newly created `SitLayoutChild` instance
 * until the widget is removed from its parent, or the parent removes the
 * layout manager.
 *
 * Each `SitLayoutManager` instance creating a `SitLayoutChild` should use
 * [method@Sit.LayoutManager.get_layout_child] every time it needs to query
 * the layout properties; each `SitLayoutChild` instance should call
 * [method@Sit.LayoutManager.layout_changed] every time a property is
 * updated, in order to queue a new size measuring and allocation.
 */

#include "config.h"

#include "sitlayoutmanagerprivate.h"
#include "sitlayoutchild.h"
#include "sitwidgetprivate.h"
#include "sitnative.h"
#include "sitpopover.h"
#include "sittexthandleprivate.h"
#include "sittooltipwindowprivate.h"

#ifdef G_ENABLE_DEBUG
#define LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED(m,method)   G_STMT_START {  \
        GObject *_obj = G_OBJECT (m);                                   \
        g_warning ("Layout managers of type %s do not implement "       \
                   "the SitLayoutManager::%s method",                   \
                   G_OBJECT_TYPE_NAME (_obj),                           \
                   #method);                           } G_STMT_END
#else
#define LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED(m,method)
#endif

typedef struct {
  SitWidget *widget;
  SitRoot *root;

  /* HashTable<Widget, LayoutChild> */
  GHashTable *layout_children;
} SitLayoutManagerPrivate;

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (SitLayoutManager, sit_layout_manager, G_TYPE_OBJECT)

static void
sit_layout_manager_real_root (SitLayoutManager *manager)
{
}

static void
sit_layout_manager_real_unroot (SitLayoutManager *manager)
{
}

static SitSizeRequestMode
sit_layout_manager_real_get_request_mode (SitLayoutManager *manager,
                                          SitWidget        *widget)
{
  int hfw = 0, wfh = 0;
  SitWidget *child;

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    {
      SitSizeRequestMode res;

      if (!sit_widget_should_layout (child))
        continue;

      res = sit_widget_get_request_mode (child);

      switch (res)
        {
        case SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH:
          hfw += 1;
          break;

        case SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT:
          wfh += 1;
          break;

        case SIT_SIZE_REQUEST_CONSTANT_SIZE:
        default:
          break;
        }
    }

 if (hfw == 0 && wfh == 0)
   return SIT_SIZE_REQUEST_CONSTANT_SIZE;

 return hfw >= wfh ? SIT_SIZE_REQUEST_HEIGHT_FOR_WIDTH
                   : SIT_SIZE_REQUEST_WIDTH_FOR_HEIGHT;
}

static void
sit_layout_manager_real_measure (SitLayoutManager *manager,
                                 SitWidget        *widget,
                                 SitOrientation    orientation,
                                 int               for_size,
                                 int              *minimum,
                                 int              *natural,
                                 int              *baseline_minimum,
                                 int              *baseline_natural)
{
  LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED (manager, measure);

  if (minimum != NULL)
    *minimum = 0;

  if (natural != NULL)
    *natural = 0;

  if (baseline_minimum != NULL)
    *baseline_minimum = 0;

  if (baseline_natural != NULL)
    *baseline_natural = 0;
}

static void
sit_layout_manager_real_allocate (SitLayoutManager *manager,
                                  SitWidget        *widget,
                                  int               width,
                                  int               height,
                                  int               baseline)
{
  LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED (manager, allocate);
}

static SitLayoutChild *
sit_layout_manager_real_create_layout_child (SitLayoutManager *manager,
                                             SitWidget        *widget,
                                             SitWidget        *child)
{
  SitLayoutManagerClass *manager_class = SIT_LAYOUT_MANAGER_GET_CLASS (manager);

  if (manager_class->layout_child_type == G_TYPE_INVALID)
    {
      LAYOUT_MANAGER_WARN_NOT_IMPLEMENTED (manager, create_layout_child);
      return NULL;
    }

  return g_object_new (manager_class->layout_child_type,
                       "layout-manager", manager,
                       "child-widget", child,
                       NULL);
}

static void
sit_layout_manager_finalize (GObject *gobject)
{
  SitLayoutManager *self = SIT_LAYOUT_MANAGER (gobject);
  SitLayoutManagerPrivate *priv = sit_layout_manager_get_instance_private (self);

  g_clear_pointer (&priv->layout_children, g_hash_table_unref);

  G_OBJECT_CLASS (sit_layout_manager_parent_class)->finalize (gobject);
}

static void
sit_layout_manager_class_init (SitLayoutManagerClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->finalize = sit_layout_manager_finalize;

  klass->get_request_mode = sit_layout_manager_real_get_request_mode;
  klass->measure = sit_layout_manager_real_measure;
  klass->allocate = sit_layout_manager_real_allocate;
  klass->create_layout_child = sit_layout_manager_real_create_layout_child;
  klass->root = sit_layout_manager_real_root;
  klass->unroot = sit_layout_manager_real_unroot;
}

static void
sit_layout_manager_init (SitLayoutManager *self)
{
}

/*< private >
 * sit_layout_manager_set_widget:
 * @layout_manager: a `SitLayoutManager`
 * @widget: (nullable): a `SitWidget`
 *
 * Sets a back pointer from @widget to @layout_manager.
 */
void
sit_layout_manager_set_widget (SitLayoutManager *layout_manager,
                               SitWidget        *widget)
{
  SitLayoutManagerPrivate *priv = sit_layout_manager_get_instance_private (layout_manager);

  if (widget != NULL && priv->widget != NULL)
    {
      g_critical ("The layout manager %p of type %s is already in use "
                  "by widget %p '%s', and cannot be used by widget %p '%s'",
                  layout_manager, G_OBJECT_TYPE_NAME (layout_manager),
                  priv->widget, sit_widget_get_name (priv->widget),
                  widget, sit_widget_get_name (widget));
      return;
    }

  priv->widget = widget;

  if (widget != NULL)
    sit_layout_manager_set_root (layout_manager, sit_widget_get_root (widget));
}

/*< private >
 * sit_layout_manager_set_root:
 * @layout_manager: a i`SitLayoutManager`
 * @root: (nullable): a `SitWidget` implementing `SitRoot`
 *
 * Sets a back pointer from @root to @layout_manager.
 *
 * This function is called by `SitWidget` when getting rooted and unrooted,
 * and will call `SitLayoutManagerClass.root()` or `SitLayoutManagerClass.unroot()`
 * depending on whether @root is a `SitWidget` or %NULL.
 */
void
sit_layout_manager_set_root (SitLayoutManager *layout_manager,
                             SitRoot          *root)
{
  SitLayoutManagerPrivate *priv = sit_layout_manager_get_instance_private (layout_manager);
  SitRoot *old_root = priv->root;

  priv->root = root;

  if (old_root != root)
    {
      if (priv->root != NULL)
        SIT_LAYOUT_MANAGER_GET_CLASS (layout_manager)->root (layout_manager);
      else
        SIT_LAYOUT_MANAGER_GET_CLASS (layout_manager)->unroot (layout_manager);
    }
}

/**
 * sit_layout_manager_measure:
 * @manager: a `SitLayoutManager`
 * @widget: the `SitWidget` using @manager
 * @orientation: the orientation to measure
 * @for_size: Size for the opposite of @orientation; for instance, if
 *   the @orientation is %SIT_ORIENTATION_HORIZONTAL, this is the height
 *   of the widget; if the @orientation is %SIT_ORIENTATION_VERTICAL, this
 *   is the width of the widget. This allows to measure the height for the
 *   given width, and the width for the given height. Use -1 if the size
 *   is not known
 * @minimum: (out) (optional): the minimum size for the given size and
 *   orientation
 * @natural: (out) (optional): the natural, or preferred size for the
 *   given size and orientation
 * @minimum_baseline: (out) (optional): the baseline position for the
 *   minimum size
 * @natural_baseline: (out) (optional): the baseline position for the
 *   natural size
 *
 * Measures the size of the @widget using @manager, for the
 * given @orientation and size.
 *
 * See the [class@Sit.Widget] documentation on layout management for
 * more details.
 */
void
sit_layout_manager_measure (SitLayoutManager *manager,
                            SitWidget        *widget,
                            SitOrientation    orientation,
                            int               for_size,
                            int              *minimum,
                            int              *natural,
                            int              *minimum_baseline,
                            int              *natural_baseline)
{
  SitLayoutManagerClass *klass;
  int min_size = 0;
  int nat_size = 0;
  int min_baseline = -1;
  int nat_baseline = -1;


  g_return_if_fail (SIT_IS_LAYOUT_MANAGER (manager));
  g_return_if_fail (SIT_IS_WIDGET (widget));

  klass = SIT_LAYOUT_MANAGER_GET_CLASS (manager);

  klass->measure (manager, widget, orientation,
                  for_size,
                  &min_size, &nat_size,
                  &min_baseline, &nat_baseline);

  if (minimum)
    *minimum = min_size;

  if (natural)
    *natural = nat_size;

  if (minimum_baseline)
    *minimum_baseline = min_baseline;

  if (natural_baseline)
    *natural_baseline = nat_baseline;
}

static void
allocate_native_children (SitWidget *widget)
{
  SitWidget *child;

  for (child = _sit_widget_get_first_child (widget);
       child != NULL;
       child = _sit_widget_get_next_sibling (child))
    {
      if (SIT_IS_POPOVER (child))
        sit_popover_present (SIT_POPOVER (child));
      else if (SIT_IS_TEXT_HANDLE (child))
        sit_text_handle_present (SIT_TEXT_HANDLE (child));
      else if (SIT_IS_TOOLTIP_WINDOW (child))
        sit_tooltip_window_present (SIT_TOOLTIP_WINDOW (child));
      else if (SIT_IS_NATIVE (child))
        g_warning ("Unable to present a to the layout manager unknown auxiliary child surface widget type %s",
                   G_OBJECT_TYPE_NAME (child));
    }
}

/**
 * sit_layout_manager_allocate:
 * @manager: a `SitLayoutManager`
 * @widget: the `SitWidget` using @manager
 * @width: the new width of the @widget
 * @height: the new height of the @widget
 * @baseline: the baseline position of the @widget, or -1
 *
 * Assigns the given @width, @height, and @baseline to
 * a @widget, and computes the position and sizes of the children of
 * the @widget using the layout management policy of @manager.
 */
void
sit_layout_manager_allocate (SitLayoutManager *manager,
                             SitWidget        *widget,
                             int               width,
                             int               height,
                             int               baseline)
{
  SitLayoutManagerClass *klass;

  g_return_if_fail (SIT_IS_LAYOUT_MANAGER (manager));
  g_return_if_fail (SIT_IS_WIDGET (widget));
  g_return_if_fail (baseline >= -1);

  allocate_native_children (widget);

  klass = SIT_LAYOUT_MANAGER_GET_CLASS (manager);

  klass->allocate (manager, widget, width, height, baseline);
}

/**
 * sit_layout_manager_get_request_mode:
 * @manager: a `SitLayoutManager`
 *
 * Retrieves the request mode of @manager.
 *
 * Returns: a `SitSizeRequestMode`
 */
SitSizeRequestMode
sit_layout_manager_get_request_mode (SitLayoutManager *manager)
{
  SitLayoutManagerPrivate *priv = sit_layout_manager_get_instance_private (manager);
  SitLayoutManagerClass *klass;

  g_return_val_if_fail (SIT_IS_LAYOUT_MANAGER (manager), SIT_SIZE_REQUEST_CONSTANT_SIZE);
  g_return_val_if_fail (priv->widget != NULL, SIT_SIZE_REQUEST_CONSTANT_SIZE);

  klass = SIT_LAYOUT_MANAGER_GET_CLASS (manager);

  return klass->get_request_mode (manager, priv->widget);
}

/**
 * sit_layout_manager_get_widget:
 * @manager: a `SitLayoutManager`
 *
 * Retrieves the `SitWidget` using the given `SitLayoutManager`.
 *
 * Returns: (transfer none) (nullable): a `SitWidget`
 */
SitWidget *
sit_layout_manager_get_widget (SitLayoutManager *manager)
{
  SitLayoutManagerPrivate *priv = sit_layout_manager_get_instance_private (manager);

  g_return_val_if_fail (SIT_IS_LAYOUT_MANAGER (manager), NULL);

  return priv->widget;
}

/**
 * sit_layout_manager_layout_changed:
 * @manager: a `SitLayoutManager`
 *
 * Queues a resize on the `SitWidget` using @manager, if any.
 *
 * This function should be called by subclasses of `SitLayoutManager`
 * in response to changes to their layout management policies.
 */
void
sit_layout_manager_layout_changed (SitLayoutManager *manager)
{
  SitLayoutManagerPrivate *priv = sit_layout_manager_get_instance_private (manager);

  g_return_if_fail (SIT_IS_LAYOUT_MANAGER (manager));

  if (priv->widget != NULL)
    sit_widget_queue_resize (priv->widget);
}

/*< private >
 * sit_layout_manager_remove_layout_child:
 * @manager: a `SitLayoutManager`
 * @widget: a `SitWidget`
 *
 * Removes the `SitLayoutChild` associated with @widget from the
 * given `SitLayoutManager`, if any is set.
 */
void
sit_layout_manager_remove_layout_child (SitLayoutManager *manager,
                                        SitWidget        *widget)
{
  SitLayoutManagerPrivate *priv = sit_layout_manager_get_instance_private (manager);

  if (priv->layout_children != NULL)
    {
      g_hash_table_remove (priv->layout_children, widget);
      if (g_hash_table_size (priv->layout_children) == 0)
        g_clear_pointer (&priv->layout_children, g_hash_table_unref);
    }
}

/**
 * sit_layout_manager_get_layout_child:
 * @manager: a `SitLayoutManager`
 * @child: a `SitWidget`
 *
 * Retrieves a `SitLayoutChild` instance for the `SitLayoutManager`,
 * creating one if necessary.
 *
 * The @child widget must be a child of the widget using @manager.
 *
 * The `SitLayoutChild` instance is owned by the `SitLayoutManager`,
 * and is guaranteed to exist as long as @child is a child of the
 * `SitWidget` using the given `SitLayoutManager`.
 *
 * Returns: (transfer none): a `SitLayoutChild`
 */
SitLayoutChild *
sit_layout_manager_get_layout_child (SitLayoutManager *manager,
                                     SitWidget        *child)
{
  SitLayoutManagerPrivate *priv = sit_layout_manager_get_instance_private (manager);
  SitLayoutChild *res;
  SitWidget *parent;

  g_return_val_if_fail (SIT_IS_LAYOUT_MANAGER (manager), NULL);
  g_return_val_if_fail (SIT_IS_WIDGET (child), NULL);

  parent = _sit_widget_get_parent (child);
  g_return_val_if_fail (parent != NULL, NULL);

  if (priv->widget != parent)
    {
      g_critical ("The parent %s %p of the widget %s %p does not "
                  "use the given layout manager of type %s %p",
                  sit_widget_get_name (parent), parent,
                  sit_widget_get_name (child), child,
                  G_OBJECT_TYPE_NAME (manager), manager);
      return NULL;
    }

  if (priv->layout_children == NULL)
    {
      priv->layout_children = g_hash_table_new_full (NULL, NULL,
                                                     NULL,
                                                     (GDestroyNotify) g_object_unref);
    }

  res = g_hash_table_lookup (priv->layout_children, child);
  if (res != NULL)
    {
      /* If the LayoutChild instance is stale, and refers to another
       * layout manager, then we simply ask the LayoutManager to
       * replace it, as it means the layout manager for the parent
       * widget was replaced
       */
      if (sit_layout_child_get_layout_manager (res) == manager)
        return res;
    }

  res = SIT_LAYOUT_MANAGER_GET_CLASS (manager)->create_layout_child (manager, parent, child);
  if (res == NULL)
    {
      g_critical ("The layout manager of type %s %p does not create "
                  "SitLayoutChild instances",
                  G_OBJECT_TYPE_NAME (manager), manager);
      return NULL;
    }

  g_assert (g_type_is_a (G_OBJECT_TYPE (res), SIT_TYPE_LAYOUT_CHILD));
  g_hash_table_insert (priv->layout_children, child, res);

  return res;
}
