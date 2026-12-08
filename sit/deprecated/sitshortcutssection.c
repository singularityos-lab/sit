/* sitshortcutssection.c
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

#include "sitshortcutssection.h"

#include "sitbox.h"
#include "sitbuildable.h"
#include "sitshortcutsgroup.h"
#include "sitbutton.h"
#include "sitlabel.h"
#include "sitstack.h"
#include "sitstackswitcher.h"
#include "sitorientable.h"
#include "sitsizegroup.h"
#include "sitwidget.h"
#include "sitprivate.h"
#include "sitmarshalers.h"
#include "sitgesturepan.h"
#include "sitwidgetprivate.h"
#include "sitcenterbox.h"
#include <glib/gi18n-lib.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitShortcutsSection:
 *
 * A `SitShortcutsSection` collects all the keyboard shortcuts and gestures
 * for a major application mode.
 *
 * If your application needs multiple sections, you should give each
 * section a unique [property@Sit.ShortcutsSection:section-name] and
 * a [property@Sit.ShortcutsSection:title] that can be shown in the
 * section selector of the [class@Sit.ShortcutsWindow].
 *
 * The [property@Sit.ShortcutsSection:max-height] property can be used
 * to influence how the groups in the section are distributed over pages
 * and columns.
 *
 * This widget is only meant to be used with [class@Sit.ShortcutsWindow].
 *
 * The recommended way to construct a `SitShortcutsSection` is with
 * [class@Sit.Builder], by using the `<child>` tag to populate a
 * `SitShortcutsSection` with one or more [class@Sit.ShortcutsGroup]
 * instances, which in turn contain one or more [class@Sit.ShortcutsShortcut]
 * objects.
 *
 * If you need to add a group programmatically, use
 * [method@Sit.ShortcutsSection.add_group].
 *
 * # Shortcuts and Gestures
 *
 * Pan gestures allow to navigate between sections.
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.ShortcutsSection::change-current-page]
 *
 * Deprecated: 4.18: This widget will be removed in SIT 5
 */

struct _SitShortcutsSection
{
  SitBox            parent_instance;

  char             *name;
  char             *title;
  char             *view_name;
  guint             max_height;

  SitStack         *stack;
  SitStackSwitcher *switcher;
  SitWidget        *show_all;
  SitWidget        *footer;
  GList            *groups;

  gboolean          has_filtered_group;
};

struct _SitShortcutsSectionClass
{
  SitBoxClass parent_class;

  gboolean (* change_current_page) (SitShortcutsSection *self,
                                    int                  offset);

};

static void sit_shortcuts_section_buildable_iface_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitShortcutsSection, sit_shortcuts_section, SIT_TYPE_BOX,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_shortcuts_section_buildable_iface_init))

enum {
  PROP_0,
  PROP_TITLE,
  PROP_SECTION_NAME,
  PROP_VIEW_NAME,
  PROP_MAX_HEIGHT,
  LAST_PROP
};

enum {
  CHANGE_CURRENT_PAGE,
  LAST_SIGNAL
};

static GParamSpec *properties[LAST_PROP];
static guint signals[LAST_SIGNAL];

static void sit_shortcuts_section_set_view_name    (SitShortcutsSection *self,
                                                    const char          *view_name);
static void sit_shortcuts_section_set_max_height   (SitShortcutsSection *self,
                                                    guint                max_height);

static void sit_shortcuts_section_show_all         (SitShortcutsSection *self);
static void sit_shortcuts_section_filter_groups    (SitShortcutsSection *self);
static void sit_shortcuts_section_reflow_groups    (SitShortcutsSection *self);

static gboolean sit_shortcuts_section_change_current_page (SitShortcutsSection *self,
                                                           int                  offset);

static void sit_shortcuts_section_pan_gesture_pan (SitGesturePan       *gesture,
                                                   SitPanDirection      direction,
                                                   double               offset,
                                                   SitShortcutsSection *self);

static SitBuildableIface *parent_buildable_iface;

static void
sit_shortcuts_section_buildable_add_child (SitBuildable *buildable,
                                           SitBuilder   *builder,
                                           GObject      *child,
                                           const char   *type)
{
  if (SIT_IS_SHORTCUTS_GROUP (child))
    sit_shortcuts_section_add_group (SIT_SHORTCUTS_SECTION (buildable), SIT_SHORTCUTS_GROUP (child));
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_shortcuts_section_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_shortcuts_section_buildable_add_child;
}

static void
map_child (SitWidget *child)
{
  if (_sit_widget_get_visible (child) &&
      _sit_widget_get_child_visible (child) &&
      !_sit_widget_get_mapped (child))
    sit_widget_map (child);
}

static void
sit_shortcuts_section_map (SitWidget *widget)
{
  SitShortcutsSection *self = SIT_SHORTCUTS_SECTION (widget);

  SIT_WIDGET_CLASS (sit_shortcuts_section_parent_class)->map (widget);

  map_child (SIT_WIDGET (self->stack));
  map_child (SIT_WIDGET (self->footer));
}

static void
sit_shortcuts_section_unmap (SitWidget *widget)
{
  SitShortcutsSection *self = SIT_SHORTCUTS_SECTION (widget);

  SIT_WIDGET_CLASS (sit_shortcuts_section_parent_class)->unmap (widget);

  sit_widget_unmap (SIT_WIDGET (self->footer));
  sit_widget_unmap (SIT_WIDGET (self->stack));
}

static void
sit_shortcuts_section_dispose (GObject *object)
{
  SitShortcutsSection *self = SIT_SHORTCUTS_SECTION (object);

  g_clear_pointer ((SitWidget **)&self->stack, sit_widget_unparent);
  g_clear_pointer (&self->footer, sit_widget_unparent);

  g_list_free (self->groups);
  self->groups = NULL;

  G_OBJECT_CLASS (sit_shortcuts_section_parent_class)->dispose (object);
}

static void
sit_shortcuts_section_finalize (GObject *object)
{
  SitShortcutsSection *self = (SitShortcutsSection *)object;

  g_clear_pointer (&self->name, g_free);
  g_clear_pointer (&self->title, g_free);
  g_clear_pointer (&self->view_name, g_free);

  G_OBJECT_CLASS (sit_shortcuts_section_parent_class)->finalize (object);
}

static void
sit_shortcuts_section_get_property (GObject    *object,
                                    guint       prop_id,
                                    GValue     *value,
                                    GParamSpec *pspec)
{
  SitShortcutsSection *self = (SitShortcutsSection *)object;

  switch (prop_id)
    {
    case PROP_SECTION_NAME:
      g_value_set_string (value, self->name);
      break;

    case PROP_VIEW_NAME:
      g_value_set_string (value, self->view_name);
      break;

    case PROP_TITLE:
      g_value_set_string (value, self->title);
      break;

    case PROP_MAX_HEIGHT:
      g_value_set_uint (value, self->max_height);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcuts_section_set_property (GObject      *object,
                                    guint         prop_id,
                                    const GValue *value,
                                    GParamSpec   *pspec)
{
  SitShortcutsSection *self = (SitShortcutsSection *)object;

  switch (prop_id)
    {
    case PROP_SECTION_NAME:
      g_free (self->name);
      self->name = g_value_dup_string (value);
      break;

    case PROP_VIEW_NAME:
      sit_shortcuts_section_set_view_name (self, g_value_get_string (value));
      break;

    case PROP_TITLE:
      g_free (self->title);
      self->title = g_value_dup_string (value);
      break;

    case PROP_MAX_HEIGHT:
      sit_shortcuts_section_set_max_height (self, g_value_get_uint (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcuts_section_class_init (SitShortcutsSectionClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_shortcuts_section_finalize;
  object_class->dispose = sit_shortcuts_section_dispose;
  object_class->get_property = sit_shortcuts_section_get_property;
  object_class->set_property = sit_shortcuts_section_set_property;

  widget_class->map = sit_shortcuts_section_map;
  widget_class->unmap = sit_shortcuts_section_unmap;

  klass->change_current_page = sit_shortcuts_section_change_current_page;

  /**
   * SitShortcutsSection:section-name:
   *
   * A unique name to identify this section among the sections
   * added to the `SitShortcutsWindow`.
   *
   * Setting the [property@Sit.ShortcutsWindow:section-name] property
   * to this string will make this section shown in the `SitShortcutsWindow`.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_SECTION_NAME] =
    g_param_spec_string ("section-name", NULL, NULL,
                         NULL,
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsSection:view-name:
   *
   * A view name to filter the groups in this section by.
   *
   * See [property@Sit.ShortcutsGroup:view].
   *
   * Applications are expected to use the
   * [property@Sit.ShortcutsWindow:view-name] property
   * for this purpose.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_VIEW_NAME] =
    g_param_spec_string ("view-name", NULL, NULL,
                         NULL,
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY));

  /**
   * SitShortcutsSection:title:
   *
   * The string to show in the section selector of the `SitShortcutsWindow`
   * for this section.
   *
   * If there is only one section, you don't need to set a title,
   * since the section selector will not be shown in this case.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_TITLE] =
    g_param_spec_string ("title", NULL, NULL,
                         NULL,
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsSection:max-height:
   *
   * The maximum number of lines to allow per column.
   *
   * This property can be used to influence how the groups in this
   * section are distributed across pages and columns. The default
   * value of 15 should work in most cases.
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  properties[PROP_MAX_HEIGHT] =
    g_param_spec_uint ("max-height", NULL, NULL,
                       0, G_MAXUINT, 15,
                       (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY));

  g_object_class_install_properties (object_class, LAST_PROP, properties);

  /**
   * SitShortcutsSection::change-current-page:
   * @shortcut_section: the shortcut section
   * @offset: the offset
   *
   * Emitted when we change the current page.
   *
   * The default bindings for this signal are
   * <kbd>Ctrl</kbd>+<kbd>PgUp</kbd>, <kbd>PgUp</kbd>,
   * <kbd>Ctrl</kbd>+<kbd>PgDn</kbd>, <kbd>PgDn</kbd>.
   *
   * Returns: whether the page was changed
   *
   * Deprecated: 4.18: This widget will be removed in SIT 5
   */
  signals[CHANGE_CURRENT_PAGE] =
    g_signal_new (I_("change-current-page"),
                  G_TYPE_FROM_CLASS (object_class),
                  G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                  G_STRUCT_OFFSET (SitShortcutsSectionClass, change_current_page),
                  NULL, NULL,
                  _sit_marshal_BOOLEAN__INT,
                  G_TYPE_BOOLEAN, 1,
                  G_TYPE_INT);
  g_signal_set_va_marshaller (signals[CHANGE_CURRENT_PAGE],
                              G_TYPE_FROM_CLASS (object_class),
                              _sit_marshal_BOOLEAN__INTv);

  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Page_Up, 0,
                                       "change-current-page",
                                       "(i)", -1);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Page_Down, 0,
                                       "change-current-page",
                                       "(i)", 1);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Page_Up, SIT_CONTROL_MASK,
                                       "change-current-page",
                                       "(i)", -1);
  sit_widget_class_add_binding_signal (widget_class,
                                       SIT_KEY_Page_Down, SIT_CONTROL_MASK,
                                       "change-current-page",
                                       "(i)", 1);

  sit_widget_class_set_css_name (widget_class, I_("shortcuts-section"));
}

static void
sit_shortcuts_section_init (SitShortcutsSection *self)
{
  SitGesture *gesture;

  self->max_height = 15;

  sit_orientable_set_orientation (SIT_ORIENTABLE (self), SIT_ORIENTATION_VERTICAL);
  sit_box_set_homogeneous (SIT_BOX (self), FALSE);
  sit_box_set_spacing (SIT_BOX (self), 22);

  self->stack = g_object_new (SIT_TYPE_STACK,
                              "hhomogeneous", TRUE,
                              "vhomogeneous", TRUE,
                              "transition-type", SIT_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT,
                              "vexpand", TRUE,
                              "visible", TRUE,
                              NULL);
  sit_box_append (SIT_BOX (self), SIT_WIDGET (self->stack));

  self->switcher = g_object_new (SIT_TYPE_STACK_SWITCHER,
                                 "halign", SIT_ALIGN_CENTER,
                                 "stack", self->stack,
                                 "visible", FALSE,
                                 NULL);

  sit_widget_remove_css_class (SIT_WIDGET (self->switcher), "linked");

  self->show_all = sit_button_new_with_mnemonic (_("_Show All"));
  sit_widget_set_visible (self->show_all, FALSE);
  g_signal_connect_swapped (self->show_all, "clicked",
                            G_CALLBACK (sit_shortcuts_section_show_all), self);

  self->footer = sit_center_box_new ();
  sit_box_append (SIT_BOX (self), SIT_WIDGET (self->footer));

  sit_widget_set_hexpand (SIT_WIDGET (self->switcher), TRUE);
  sit_widget_set_halign (SIT_WIDGET (self->switcher), SIT_ALIGN_CENTER);
  sit_center_box_set_center_widget (SIT_CENTER_BOX (self->footer), SIT_WIDGET (self->switcher));
  sit_center_box_set_end_widget (SIT_CENTER_BOX (self->footer), self->show_all);
  sit_widget_set_halign (self->show_all, SIT_ALIGN_END);

  gesture = sit_gesture_pan_new (SIT_ORIENTATION_HORIZONTAL);
  g_signal_connect (gesture, "pan",
                    G_CALLBACK (sit_shortcuts_section_pan_gesture_pan), self);
  sit_widget_add_controller (SIT_WIDGET (self->stack), SIT_EVENT_CONTROLLER (gesture));
}

static void
sit_shortcuts_section_set_view_name (SitShortcutsSection *self,
                                     const char          *view_name)
{
  if (g_strcmp0 (self->view_name, view_name) == 0)
    return;

  g_free (self->view_name);
  self->view_name = g_strdup (view_name);

  sit_shortcuts_section_filter_groups (self);
  sit_shortcuts_section_reflow_groups (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_VIEW_NAME]);
}

static void
sit_shortcuts_section_set_max_height (SitShortcutsSection *self,
                                      guint                max_height)
{
  if (self->max_height == max_height)
    return;

  self->max_height = max_height;

  sit_shortcuts_section_reflow_groups (self);

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_MAX_HEIGHT]);
}

/**
 * sit_shortcuts_section_add_group:
 * @self: a `SitShortcutsSection`
 * @group: the `SitShortcutsGroup` to add
 *
 * Adds a group to the shortcuts section.
 *
 * This is the programmatic equivalent to using [class@Sit.Builder] and a
 * `<child>` tag to add the child.
 * 
 * Adding children with the `SitBox` API is not appropriate, as
 * `SitShortcutsSection` manages its children internally.
 *
 * Since: 4.14
 *
 * Deprecated: 4.18: This widget will be removed in SIT 5
 */
void
sit_shortcuts_section_add_group (SitShortcutsSection *self,
                                 SitShortcutsGroup   *group)
{
  g_return_if_fail (SIT_IS_SHORTCUTS_SECTION (self));
  g_return_if_fail (SIT_IS_SHORTCUTS_GROUP (group));
  g_return_if_fail (sit_widget_get_parent (SIT_WIDGET (group)) == NULL);

  SitWidget *page, *column;

  page = sit_widget_get_last_child (SIT_WIDGET (self->stack));
  if (page == NULL)
    {
      page = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 22);
      sit_stack_add_named (self->stack, page, "1");
    }

  column = sit_widget_get_last_child (page);
  if (column == NULL)
    {
      column = sit_box_new (SIT_ORIENTATION_VERTICAL, 22);
      sit_box_append (SIT_BOX (page), column);
    }

  sit_box_append (SIT_BOX (column), SIT_WIDGET (group));
  self->groups = g_list_append (self->groups, group);

  sit_shortcuts_section_reflow_groups (self);
}

static void
sit_shortcuts_section_show_all (SitShortcutsSection *self)
{
  sit_shortcuts_section_set_view_name (self, NULL);
}

static void
update_group_visibility (SitWidget *child, gpointer data)
{
  SitShortcutsSection *self = data;

  if (SIT_IS_SHORTCUTS_GROUP (child))
    {
      char *view;
      gboolean match;

      g_object_get (child, "view", &view, NULL);
      match = view == NULL ||
              self->view_name == NULL ||
              strcmp (view, self->view_name) == 0;

      sit_widget_set_visible (child, match);
      self->has_filtered_group |= !match;

      g_free (view);
    }
  else
    {
      for (child = sit_widget_get_first_child (SIT_WIDGET (child));
           child != NULL;
           child = sit_widget_get_next_sibling (child))
        update_group_visibility (child, self);
    }
}

static void
sit_shortcuts_section_filter_groups (SitShortcutsSection *self)
{
  SitWidget *child;

  self->has_filtered_group = FALSE;

  for (child = sit_widget_get_first_child (SIT_WIDGET (self));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    update_group_visibility (child, self);

  sit_widget_set_visible (SIT_WIDGET (self->show_all), self->has_filtered_group);
  sit_widget_set_visible (sit_widget_get_parent (SIT_WIDGET (self->show_all)),
                          sit_widget_get_visible (SIT_WIDGET (self->show_all)) ||
                          sit_widget_get_visible (SIT_WIDGET (self->switcher)));
}

static void
sit_shortcuts_section_reflow_groups (SitShortcutsSection *self)
{
  GList *pages, *p;
  SitWidget *page;
  GList *groups, *g;
  guint n_rows;
  guint n_columns;
  guint n_pages;
  SitWidget *current_page, *current_column;

  /* collect all groups from the current pages */
  groups = NULL;
  for (page = sit_widget_get_first_child (SIT_WIDGET (self->stack));
       page != NULL;
       page = sit_widget_get_next_sibling (page))
    {
      SitWidget *column;

      for (column = sit_widget_get_last_child (page);
           column != NULL;
           column = sit_widget_get_prev_sibling (column))
        {
          SitWidget *group;

          for (group = sit_widget_get_last_child (column);
               group != NULL;
               group = sit_widget_get_prev_sibling (group))
            {
              groups = g_list_prepend (groups, group);
            }
        }
    }

  /* create new pages */
  current_page = NULL;
  current_column = NULL;

  pages = NULL;
  n_rows = 0;
  n_columns = 0;
  n_pages = 0;
  for (g = groups; g; g = g->next)
    {
      SitShortcutsGroup *group = g->data;
      guint height;
      gboolean visible;

      g_object_get (group,
                    "visible", &visible,
                    "height", &height,
                    NULL);
      if (!visible)
        height = 0;

      if (current_column == NULL || n_rows + height > self->max_height)
        {
          SitWidget *column_box;
          SitSizeGroup *size_group;

          column_box = sit_box_new (SIT_ORIENTATION_VERTICAL, 22);

          size_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
          g_object_set_data_full (G_OBJECT (column_box), "accel-size-group", size_group, g_object_unref);
          size_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
          g_object_set_data_full (G_OBJECT (column_box), "title-size-group", size_group, g_object_unref);

          if (n_columns % 2 == 0)
            {
              page = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 22);

              pages = g_list_append (pages, page);
              current_page = page;
            }

          sit_box_append (SIT_BOX (current_page), column_box);
          current_column = column_box;
          n_columns += 1;
          n_rows = 0;
        }

      n_rows += height;

      g_object_set (group,
                    "accel-size-group", g_object_get_data (G_OBJECT (current_column), "accel-size-group"),
                    "title-size-group", g_object_get_data (G_OBJECT (current_column), "title-size-group"),
                    NULL);

      g_object_ref (group);
      sit_box_remove (SIT_BOX (sit_widget_get_parent (SIT_WIDGET (group))), SIT_WIDGET (group));
      sit_box_append (SIT_BOX (current_column), SIT_WIDGET (group));
      g_object_unref (group);
    }

  /* balance the last page */
  if (n_columns % 2 == 1)
    {
      SitWidget *column_box;
      SitSizeGroup *size_group;
      GList *content;
      SitWidget *child;
      guint n;

      column_box = sit_box_new (SIT_ORIENTATION_VERTICAL, 22);

      size_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
      g_object_set_data_full (G_OBJECT (column_box), "accel-size-group", size_group, g_object_unref);
      size_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
      g_object_set_data_full (G_OBJECT (column_box), "title-size-group", size_group, g_object_unref);

      sit_box_append (SIT_BOX (current_page), column_box);

      content = NULL;
      for (child = sit_widget_get_last_child (current_column);
           child != NULL;
           child = sit_widget_get_prev_sibling (child))
        content = g_list_prepend (content, child);
      n = 0;

      for (g = g_list_last (content); g; g = g->prev)
        {
          SitShortcutsGroup *group = g->data;
          guint height;
          gboolean visible;

          g_object_get (group,
                        "visible", &visible,
                        "height", &height,
                        NULL);
          if (!visible)
            height = 0;

          if (n_rows - height == 0)
            break;
          if (n_rows - n < 2 * height)
            break;

          n_rows -= height;
          n += height;
        }

      g_assert (g);
      for (g = g->next; g; g = g->next)
        {
          SitShortcutsGroup *group = g->data;

          g_object_set (group,
                        "accel-size-group", g_object_get_data (G_OBJECT (column_box), "accel-size-group"),
                        "title-size-group", g_object_get_data (G_OBJECT (column_box), "title-size-group"),
                        NULL);

          g_object_ref (group);
          sit_box_remove (SIT_BOX (current_column), SIT_WIDGET (group));
          sit_box_append (SIT_BOX (column_box), SIT_WIDGET (group));
          g_object_unref (group);
        }

      g_list_free (content);
    }

  /* replace the current pages with the new pages */
  while ((page = sit_widget_get_first_child (SIT_WIDGET (self->stack))))
    sit_stack_remove (self->stack, page);

  for (p = pages, n_pages = 0; p; p = p->next, n_pages++)
    {
      char *title;

      page = p->data;
      title = g_strdup_printf ("_%u", n_pages + 1);
      sit_stack_add_titled (self->stack, page, title, title);
      g_free (title);
    }

  /* fix up stack switcher */
  {
    SitWidget *w;

    sit_widget_add_css_class (SIT_WIDGET (self->switcher), "circular");

    for (w = sit_widget_get_first_child (SIT_WIDGET (self->switcher));
         w != NULL;
         w = sit_widget_get_next_sibling (w))
      {
        SitWidget *label;

        sit_widget_add_css_class (w, "circular");

        label = sit_button_get_child (SIT_BUTTON (w));
        sit_label_set_use_underline (SIT_LABEL (label), TRUE);
      }

    sit_widget_set_visible (SIT_WIDGET (self->switcher), (n_pages > 1));
    sit_widget_set_visible (sit_widget_get_parent (SIT_WIDGET (self->switcher)),
                            sit_widget_get_visible (SIT_WIDGET (self->show_all)) ||
                            sit_widget_get_visible (SIT_WIDGET (self->switcher)));
  }

  /* clean up */
  g_list_free (groups);
  g_list_free (pages);
}

static gboolean
sit_shortcuts_section_change_current_page (SitShortcutsSection *self,
                                           int                  offset)
{
  SitWidget *child;

  child = sit_stack_get_visible_child (self->stack);

  if (offset == 1)
    child = sit_widget_get_next_sibling (child);
  else if (offset == -1)
    child = sit_widget_get_prev_sibling (child);
  else
    g_assert_not_reached ();

  if (child)
    sit_stack_set_visible_child (self->stack, child);
  else
    sit_widget_error_bell (SIT_WIDGET (self));

  return TRUE;
}

static void
sit_shortcuts_section_pan_gesture_pan (SitGesturePan       *gesture,
                                       SitPanDirection      direction,
                                       double               offset,
                                       SitShortcutsSection *self)
{
  if (offset < 50)
    return;

  if (direction == SIT_PAN_DIRECTION_LEFT)
    sit_shortcuts_section_change_current_page (self, 1);
  else if (direction == SIT_PAN_DIRECTION_RIGHT)
    sit_shortcuts_section_change_current_page (self, -1);
  else
    g_assert_not_reached ();

  sit_gesture_set_state (SIT_GESTURE (gesture), SIT_EVENT_SEQUENCE_DENIED);
}
