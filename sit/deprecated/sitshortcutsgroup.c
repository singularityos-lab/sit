/* sitshortcutsgroup.c
 *
 * Copyright (C) 2015 Christian Hergert <christian@hergert.me>
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Library General Public License as
 *  published by the Free Software Foundation; either version 2 of the
 *  License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Library General Public License for more details.
 *
 *  You should have received a copy of the GNU Library General Public
 *  License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"

#include "sitshortcutsgroup.h"

#include "sitbox.h"
#include "sitbuildable.h"
#include "sitlabel.h"
#include "sitorientable.h"
#include "sitprivate.h"
#include "sitshortcutsshortcut.h"
#include "sitsizegroup.h"
#include "sitaccessible.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitShortcutsGroup:
 *
 * A `SitShortcutsGroup` represents a group of related keyboard shortcuts
 * or gestures.
 *
 * The group has a title. It may optionally be associated with a view
 * of the application, which can be used to show only relevant shortcuts
 * depending on the application context.
 *
 * This widget is only meant to be used with [class@Sit.ShortcutsWindow].
 *
 * The recommended way to construct a `SitShortcutsGroup` is with
 * [class@Sit.Builder], by using the `<child>` tag to populate a
 * `SitShortcutsGroup` with one or more [class@Sit.ShortcutsShortcut]
 * instances.
 *
 * If you need to add a shortcut programmatically, use
 * [method@Sit.ShortcutsGroup.add_shortcut].
 *
 * Deprecated: 4.18: This widget will be removed in GTK 5
 */

struct _SitShortcutsGroup
{
  SitBox    parent_instance;

  SitLabel *title;
  char     *view;
  guint     height;

  SitSizeGroup *accel_size_group;
  SitSizeGroup *title_size_group;
};

struct _SitShortcutsGroupClass
{
  SitBoxClass parent_class;
};

static void sit_shortcuts_group_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitShortcutsGroup, sit_shortcuts_group, SIT_TYPE_BOX,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_shortcuts_group_buildable_iface_init))

enum {
  PROP_0,
  PROP_TITLE,
  PROP_VIEW,
  PROP_ACCEL_SIZE_GROUP,
  PROP_TITLE_SIZE_GROUP,
  PROP_HEIGHT,
  LAST_PROP
};

static GParamSpec *properties[LAST_PROP];

static void
sit_shortcuts_group_apply_accel_size_group (SitShortcutsGroup *group,
                                            SitWidget         *child)
{
  if (SIT_IS_SHORTCUTS_SHORTCUT (child))
    g_object_set (child, "accel-size-group", group->accel_size_group, NULL);
}

static void
sit_shortcuts_group_apply_title_size_group (SitShortcutsGroup *group,
                                            SitWidget         *child)
{
  if (SIT_IS_SHORTCUTS_SHORTCUT (child))
    g_object_set (child, "title-size-group", group->title_size_group, NULL);
}

static void
sit_shortcuts_group_set_accel_size_group (SitShortcutsGroup *group,
                                          SitSizeGroup      *size_group)
{
  SitWidget *child;

  g_set_object (&group->accel_size_group, size_group);

  for (child = sit_widget_get_first_child (SIT_WIDGET (group));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    sit_shortcuts_group_apply_accel_size_group (group, child);
}

static void
sit_shortcuts_group_set_title_size_group (SitShortcutsGroup *group,
                                          SitSizeGroup      *size_group)
{
  SitWidget *child;

  g_set_object (&group->title_size_group, size_group);

  for (child = sit_widget_get_first_child (SIT_WIDGET (group));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    sit_shortcuts_group_apply_title_size_group (group, child);
}

static guint
sit_shortcuts_group_get_height (SitShortcutsGroup *group)
{
  SitWidget *child;
  guint height;

  height = 1;

  for (child = sit_widget_get_first_child (SIT_WIDGET (group));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      if (!sit_widget_get_visible (child))
        continue;
      else if (SIT_IS_SHORTCUTS_SHORTCUT (child))
        height += 1;
    }

  return height;
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_shortcuts_group_buildable_add_child (SitBuildable *buildable,
                                         SitBuilder   *builder,
                                         GObject      *child,
                                         const char   *type)
{
  if (SIT_IS_SHORTCUTS_SHORTCUT (child))
    {
      sit_shortcuts_group_add_shortcut (SIT_SHORTCUTS_GROUP (buildable),
                                        SIT_SHORTCUTS_SHORTCUT (child));
    }
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_shortcuts_group_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_shortcuts_group_buildable_add_child;
}

static void
sit_shortcuts_group_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  SitShortcutsGroup *self = SIT_SHORTCUTS_GROUP (object);

  switch (prop_id)
    {
    case PROP_TITLE:
      g_value_set_string (value, sit_label_get_label (self->title));
      break;

    case PROP_VIEW:
      g_value_set_string (value, self->view);
      break;

    case PROP_HEIGHT:
      g_value_set_uint (value, sit_shortcuts_group_get_height (self));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcuts_group_direction_changed (SitWidget        *widget,
                                       SitTextDirection  previous_dir)
{
  SIT_WIDGET_CLASS (sit_shortcuts_group_parent_class)->direction_changed (widget, previous_dir);
  g_object_notify (G_OBJECT (widget), "height");
}

static void
sit_shortcuts_group_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  SitShortcutsGroup *self = SIT_SHORTCUTS_GROUP (object);

  switch (prop_id)
    {
    case PROP_TITLE:
      sit_label_set_label (self->title, g_value_get_string (value));
      break;

    case PROP_VIEW:
      g_free (self->view);
      self->view = g_value_dup_string (value);
      break;

    case PROP_ACCEL_SIZE_GROUP:
      sit_shortcuts_group_set_accel_size_group (self, SIT_SIZE_GROUP (g_value_get_object (value)));
      break;

    case PROP_TITLE_SIZE_GROUP:
      sit_shortcuts_group_set_title_size_group (self, SIT_SIZE_GROUP (g_value_get_object (value)));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcuts_group_finalize (GObject *object)
{
  SitShortcutsGroup *self = SIT_SHORTCUTS_GROUP (object);

  g_free (self->view);
  g_set_object (&self->accel_size_group, NULL);
  g_set_object (&self->title_size_group, NULL);

  G_OBJECT_CLASS (sit_shortcuts_group_parent_class)->finalize (object);
}

static void
sit_shortcuts_group_dispose (GObject *object)
{
  SitShortcutsGroup *self = SIT_SHORTCUTS_GROUP (object);

  g_clear_pointer ((SitWidget **)&self->title, sit_widget_unparent);

  G_OBJECT_CLASS (sit_shortcuts_group_parent_class)->dispose (object);
}

static void
sit_shortcuts_group_class_init (SitShortcutsGroupClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_shortcuts_group_finalize;
  object_class->get_property = sit_shortcuts_group_get_property;
  object_class->set_property = sit_shortcuts_group_set_property;
  object_class->dispose = sit_shortcuts_group_dispose;

  widget_class->direction_changed = sit_shortcuts_group_direction_changed;

  /**
   * SitShortcutsGroup:title:
   *
   * The title for this group of shortcuts.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  properties[PROP_TITLE] =
    g_param_spec_string ("title", NULL, NULL,
                         "",
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsGroup:view:
   *
   * An optional view that the shortcuts in this group are relevant for.
   *
   * The group will be hidden if the [property@Sit.ShortcutsWindow:view-name]
   * property does not match the view of this group.
   *
   * Set this to %NULL to make the group always visible.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  properties[PROP_VIEW] =
    g_param_spec_string ("view", NULL, NULL,
                         NULL,
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsGroup:accel-size-group:
   *
   * The size group for the accelerator portion of shortcuts in this group.
   *
   * This is used internally by GTK, and must not be modified by applications.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  properties[PROP_ACCEL_SIZE_GROUP] =
    g_param_spec_object ("accel-size-group", NULL, NULL,
                         SIT_TYPE_SIZE_GROUP,
                         (G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsGroup:title-size-group:
   *
   * The size group for the textual portion of shortcuts in this group.
   *
   * This is used internally by GTK, and must not be modified by applications.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  properties[PROP_TITLE_SIZE_GROUP] =
    g_param_spec_object ("title-size-group", NULL, NULL,
                         SIT_TYPE_SIZE_GROUP,
                         (G_PARAM_WRITABLE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsGroup:height:
   *
   * A rough measure for the number of lines in this group.
   *
   * This is used internally by GTK, and is not useful for applications.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  properties[PROP_HEIGHT] =
    g_param_spec_uint ("height", NULL, NULL,
                       0, G_MAXUINT, 1,
                       (G_PARAM_READABLE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_properties (object_class, LAST_PROP, properties);

  sit_widget_class_set_css_name (widget_class, I_("shortcuts-group"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

static void
sit_shortcuts_group_init (SitShortcutsGroup *self)
{
  PangoAttrList *attrs;

  sit_orientable_set_orientation (SIT_ORIENTABLE (self), SIT_ORIENTATION_VERTICAL);
  sit_box_set_spacing (SIT_BOX (self), 10);

  attrs = pango_attr_list_new ();
  pango_attr_list_insert (attrs, pango_attr_weight_new (PANGO_WEIGHT_BOLD));
  self->title = g_object_new (SIT_TYPE_LABEL,
                              "accessible-role", SIT_ACCESSIBLE_ROLE_CAPTION,
                              "attributes", attrs,
                              "visible", TRUE,
                              "xalign", 0.0f,
                              NULL);
  pango_attr_list_unref (attrs);

  sit_box_append (SIT_BOX (self), SIT_WIDGET (self->title));

  sit_accessible_update_relation (SIT_ACCESSIBLE (self),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, self->title, NULL,
                                  -1);
}

/**
 * sit_shortcuts_group_add_shortcut:
 * @self: a `SitShortcutsGroup`
 * @shortcut: the `SitShortcutsShortcut` to add
 *
 * Adds a shortcut to the shortcuts group.
 *
 * This is the programmatic equivalent to using [class@Sit.Builder] and a
 * `<child>` tag to add the child. Adding children with other API is not
 * appropriate as `SitShortcutsGroup` manages its children internally.
 *
 * Since: 4.14
 *
 * Deprecated: 4.18: This widget will be removed in GTK 5
 */
void
sit_shortcuts_group_add_shortcut (SitShortcutsGroup    *self,
                                  SitShortcutsShortcut *shortcut)
{
  g_return_if_fail (SIT_IS_SHORTCUTS_GROUP (self));
  g_return_if_fail (SIT_IS_SHORTCUTS_SHORTCUT (shortcut));
  g_return_if_fail (sit_widget_get_parent (SIT_WIDGET (shortcut)) == NULL);

  SitWidget *widget = SIT_WIDGET (shortcut);
  sit_box_append (SIT_BOX (self), widget);
  sit_shortcuts_group_apply_accel_size_group (self, widget);
  sit_shortcuts_group_apply_title_size_group (self, widget);
}
