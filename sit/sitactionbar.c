/*
 * Copyright (c) 2013 - 2014 Red Hat, Inc.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 */

#include "config.h"

#include "sitactionbar.h"
#include "sitbuildable.h"
#include "sittypebuiltins.h"
#include "sitbox.h"
#include "sitrevealer.h"
#include "sitwidgetprivate.h"
#include "sitprivate.h"
#include "sitcenterbox.h"
#include "sitbinlayout.h"

#include <string.h>

/**
 * SitActionBar:
 *
 * Presents contextual actions.
 *
 * <picture>
 *   <source srcset="action-bar-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitActionBar" src="action-bar.png">
 * </picture>
 *
 * `SitActionBar` is expected to be displayed below the content and expand
 * horizontally to fill the area.
 *
 * It allows placing children at the start or the end. In addition, it
 * contains an internal centered box which is centered with respect to
 * the full width of the box, even if the children at either side take
 * up different amounts of space.
 *
 * # SitActionBar as SitBuildable
 *
 * The `SitActionBar` implementation of the `SitBuildable` interface supports
 * adding children at the start or end sides by specifying “start” or “end” as
 * the “type” attribute of a `<child>` element, or setting the center widget
 * by specifying “center” value.
 *
 * # CSS nodes
 *
 * ```
 * actionbar
 * ╰── revealer
 *     ╰── box
 *         ├── box.start
 *         │   ╰── [start children]
 *         ├── [center widget]
 *         ╰── box.end
 *             ╰── [end children]
 * ```
 *
 * A `SitActionBar`'s CSS node is called `actionbar`. It contains a `revealer`
 * subnode, which contains a `box` subnode, which contains two `box` subnodes at
 * the start and end of the action bar, with `start` and `end` style classes
 * respectively, as well as a center node that represents the center child.
 *
 * Each of the boxes contains children packed for that side.
 */

typedef struct _SitActionBarClass         SitActionBarClass;

struct _SitActionBar
{
  SitWidget parent;

  SitWidget *center_box;
  SitWidget *start_box;
  SitWidget *end_box;
  SitWidget *revealer;
};

struct _SitActionBarClass
{
  SitWidgetClass parent_class;
};

enum {
  PROP_0,
  PROP_REVEALED,
  LAST_PROP
};
static GParamSpec *props[LAST_PROP] = { NULL, };

static void sit_action_bar_buildable_interface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitActionBar, sit_action_bar, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_action_bar_buildable_interface_init))

static void
sit_action_bar_set_property (GObject      *object,
                             guint         prop_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  SitActionBar *self = SIT_ACTION_BAR (object);

  switch (prop_id)
    {
    case PROP_REVEALED:
      sit_action_bar_set_revealed (self, g_value_get_boolean (value));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_action_bar_get_property (GObject    *object,
                             guint       prop_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
  SitActionBar *self = SIT_ACTION_BAR (object);

  switch (prop_id)
    {
    case PROP_REVEALED:
      g_value_set_boolean (value, sit_action_bar_get_revealed (self));
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_action_bar_dispose (GObject *object)
{
  SitActionBar *self = SIT_ACTION_BAR (object);

  g_clear_pointer (&self->revealer, sit_widget_unparent);

  self->center_box = NULL;
  self->start_box = NULL;
  self->end_box = NULL;

  G_OBJECT_CLASS (sit_action_bar_parent_class)->dispose (object);
}

static void
sit_action_bar_class_init (SitActionBarClass *klass)
{
  GObjectClass *object_class;
  SitWidgetClass *widget_class;

  object_class = G_OBJECT_CLASS (klass);
  widget_class = SIT_WIDGET_CLASS (klass);

  object_class->set_property = sit_action_bar_set_property;
  object_class->get_property = sit_action_bar_get_property;
  object_class->dispose = sit_action_bar_dispose;

  widget_class->focus = sit_widget_focus_child;

  /**
   * SitActionBar:revealed:
   *
   * Controls whether the action bar shows its contents.
   */
  props[PROP_REVEALED] =
    g_param_spec_boolean ("revealed", NULL, NULL,
                          TRUE,
                          SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("actionbar"));
}

static void
sit_action_bar_init (SitActionBar *self)
{
  SitWidget *widget = SIT_WIDGET (self);

  self->revealer = sit_revealer_new ();
  sit_widget_set_parent (self->revealer, widget);

  sit_revealer_set_reveal_child (SIT_REVEALER (self->revealer), TRUE);
  sit_revealer_set_transition_type (SIT_REVEALER (self->revealer), SIT_REVEALER_TRANSITION_TYPE_SLIDE_UP);

  self->start_box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  self->end_box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);

  sit_widget_add_css_class (self->start_box, "start");
  sit_widget_add_css_class (self->end_box, "end");

  self->center_box = sit_center_box_new ();
  sit_center_box_set_start_widget (SIT_CENTER_BOX (self->center_box), self->start_box);
  sit_center_box_set_end_widget (SIT_CENTER_BOX (self->center_box), self->end_box);

  sit_revealer_set_child (SIT_REVEALER (self->revealer), self->center_box);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_action_bar_buildable_add_child (SitBuildable *buildable,
                                    SitBuilder   *builder,
                                    GObject      *child,
                                    const char   *type)
{
  SitActionBar *self = SIT_ACTION_BAR (buildable);

  if (g_strcmp0 (type, "start") == 0)
    sit_action_bar_pack_start (self, SIT_WIDGET (child));
  else if (g_strcmp0 (type, "center") == 0)
    sit_action_bar_set_center_widget (self, SIT_WIDGET (child));
  else if (g_strcmp0 (type, "end") == 0)
    sit_action_bar_pack_end (self, SIT_WIDGET (child));
  else if (type == NULL && SIT_IS_WIDGET (child))
    sit_action_bar_pack_start (self, SIT_WIDGET (child));
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_action_bar_buildable_interface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);
  iface->add_child = sit_action_bar_buildable_add_child;
}

/**
 * sit_action_bar_pack_start:
 * @action_bar: an action bar
 * @child: the widget to be added
 *
 * Adds a child to the action, packed with reference to the
 * start of the action bar.
 */
void
sit_action_bar_pack_start (SitActionBar *action_bar,
                           SitWidget    *child)
{
  sit_box_append (SIT_BOX (action_bar->start_box), child);
}

/**
 * sit_action_bar_pack_end:
 * @action_bar: an action bar
 * @child: the widget to be added
 *
 * Adds a child to the action bar, packed with reference to the
 * end of the action bar.
 */
void
sit_action_bar_pack_end (SitActionBar *action_bar,
                         SitWidget    *child)
{
  sit_box_insert_child_after (SIT_BOX (action_bar->end_box), child, NULL);
}

/**
 * sit_action_bar_remove:
 * @action_bar: an action bar
 * @child: the widget to be removed
 *
 * Removes a child from the action bar.
 */
void
sit_action_bar_remove (SitActionBar *action_bar,
                       SitWidget    *child)
{
  if (sit_widget_get_parent (child) == action_bar->start_box)
    sit_box_remove (SIT_BOX (action_bar->start_box), child);
  else if (sit_widget_get_parent (child) == action_bar->end_box)
    sit_box_remove (SIT_BOX (action_bar->end_box), child);
  else if (child == sit_center_box_get_center_widget (SIT_CENTER_BOX (action_bar->center_box)))
    sit_center_box_set_center_widget (SIT_CENTER_BOX (action_bar->center_box), NULL);
  else
    g_warning ("Can't remove non-child %s %p from SitActionBar %p",
               G_OBJECT_TYPE_NAME (child), child, action_bar);
}

/**
 * sit_action_bar_set_center_widget:
 * @action_bar: an action bar
 * @center_widget: (nullable): a widget to use for the center
 *
 * Sets the center widget for the action bar.
 */
void
sit_action_bar_set_center_widget (SitActionBar *action_bar,
                                  SitWidget    *center_widget)
{
  sit_center_box_set_center_widget (SIT_CENTER_BOX (action_bar->center_box), center_widget);
}

/**
 * sit_action_bar_get_center_widget:
 * @action_bar: an action bsar
 *
 * Retrieves the center bar widget of the bar.
 *
 * Returns: (transfer none) (nullable): the center widget
 */
SitWidget *
sit_action_bar_get_center_widget (SitActionBar *action_bar)
{
  g_return_val_if_fail (SIT_IS_ACTION_BAR (action_bar), NULL);

  return sit_center_box_get_center_widget (SIT_CENTER_BOX (action_bar->center_box));
}

/**
 * sit_action_bar_new:
 *
 * Creates a new action bar widget.
 *
 * Returns: a new `SitActionBar`
 */
SitWidget *
sit_action_bar_new (void)
{
  return SIT_WIDGET (g_object_new (SIT_TYPE_ACTION_BAR, NULL));
}

/**
 * sit_action_bar_set_revealed:
 * @action_bar: an action bar
 * @revealed: the new value for the property
 *
 * Reveals or conceals the content of the action bar.
 *
 * Note: this does not show or hide the action bar in the
 * [property@Sit.Widget:visible] sense, so revealing has
 * no effect if the action bar is hidden.
 */
void
sit_action_bar_set_revealed (SitActionBar *action_bar,
                             gboolean      revealed)
{
  g_return_if_fail (SIT_IS_ACTION_BAR (action_bar));

  if (revealed == sit_revealer_get_reveal_child (SIT_REVEALER (action_bar->revealer)))
    return;

  sit_revealer_set_reveal_child (SIT_REVEALER (action_bar->revealer), revealed);
  g_object_notify_by_pspec (G_OBJECT (action_bar), props[PROP_REVEALED]);
}

/**
 * sit_action_bar_get_revealed:
 * @action_bar: an action bar
 *
 * Gets whether the contents of the action bar are revealed.
 *
 * Returns: the current value of the [property@Sit.ActionBar:revealed]
 *   property
 */
gboolean
sit_action_bar_get_revealed (SitActionBar *action_bar)
{
  g_return_val_if_fail (SIT_IS_ACTION_BAR (action_bar), FALSE);

  return sit_revealer_get_reveal_child (SIT_REVEALER (action_bar->revealer));
}
