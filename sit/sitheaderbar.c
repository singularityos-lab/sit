/*
 * Copyright (c) 2013 Red Hat, Inc.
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

#include "sitheaderbarprivate.h"

#include "sitbinlayout.h"
#include "sitbox.h"
#include "sitbuildable.h"
#include "sitcenterbox.h"
#include "sitlabel.h"
#include "sitprivate.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"
#include "sitwindowcontrols.h"
#include "sitwindowhandle.h"
#include "sitbuilderprivate.h"

#include <string.h>

/**
 * SitHeaderBar:
 *
 * Creates a custom titlebar for a window.
 *
 * <picture>
 *   <source srcset="headerbar-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example SitHeaderBar" src="headerbar.png">
 * </picture>
 *
 * `SitHeaderBar` is similar to a horizontal `SitCenterBox`. It allows
 * children to be placed at the start or the end. In addition, it allows
 * the window title to be displayed. The title will be centered with respect
 * to the width of the box, even if the children at either side take up
 * different amounts of space.
 *
 * `SitHeaderBar` can add typical window frame controls, such as minimize,
 * maximize and close buttons, or the window icon.
 *
 * For these reasons, `SitHeaderBar` is the natural choice for use as the
 * custom titlebar widget of a `SitWindow` (see [method@Sit.Window.set_titlebar]),
 * as it gives features typical of titlebars while allowing the addition of
 * child widgets.
 *
 * ## SitHeaderBar as SitBuildable
 *
 * The `SitHeaderBar` implementation of the `SitBuildable` interface supports
 * adding children at the start or end sides by specifying “start” or “end” as
 * the “type” attribute of a `<child>` element, or setting the title widget by
 * specifying “title” value.
 *
 * By default the `SitHeaderBar` uses a `SitLabel` displaying the title of the
 * window it is contained in as the title widget, equivalent to the following
 * UI definition:
 *
 * ```xml
 * <object class="SitHeaderBar">
 *   <property name="title-widget">
 *     <object class="SitLabel">
 *       <property name="label" translatable="yes">Label</property>
 *       <property name="single-line-mode">True</property>
 *       <property name="ellipsize">end</property>
 *       <property name="width-chars">5</property>
 *       <style>
 *         <class name="title"/>
 *       </style>
 *     </object>
 *   </property>
 * </object>
 * ```
 *
 * # CSS nodes
 *
 * ```
 * headerbar
 * ╰── windowhandle
 *     ╰── box
 *         ├── box.start
 *         │   ├── windowcontrols.start
 *         │   ╰── [other children]
 *         ├── [Title Widget]
 *         ╰── box.end
 *             ├── [other children]
 *             ╰── windowcontrols.end
 * ```
 *
 * A `SitHeaderBar`'s CSS node is called `headerbar`. It contains a `windowhandle`
 * subnode, which contains a `box` subnode, which contains two `box` subnodes at
 * the start and end of the header bar, as well as a center node that represents
 * the title.
 *
 * Each of the boxes contains a `windowcontrols` subnode, see
 * [class@Sit.WindowControls] for details, as well as other children.
 *
 * # Accessibility
 *
 * `SitHeaderBar` uses the [enum@Sit.AccessibleRole.group] role.
 */

#define MIN_TITLE_CHARS 5

struct _SitHeaderBar
{
  SitWidget container;

  SitWidget *handle;
  SitWidget *center_box;
  SitWidget *start_box;
  SitWidget *end_box;

  SitWidget *title_label;
  SitWidget *title_widget;

  SitWidget *start_window_controls;
  SitWidget *end_window_controls;

  char *decoration_layout;

  guint show_title_buttons : 1;
  guint use_native_controls : 1;
  guint track_default_decoration : 1;
};

typedef struct _SitHeaderBarClass SitHeaderBarClass;

struct _SitHeaderBarClass
{
  SitWidgetClass parent_class;
};

enum {
  PROP_0,
  PROP_TITLE_WIDGET,
  PROP_SHOW_TITLE_BUTTONS,
  PROP_DECORATION_LAYOUT,
  PROP_USE_NATIVE_CONTROLS,
  LAST_PROP
};

static GParamSpec *header_bar_props[LAST_PROP] = { NULL, };

static void sit_header_bar_buildable_init (SitBuildableIface *iface);

G_DEFINE_TYPE_WITH_CODE (SitHeaderBar, sit_header_bar, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_header_bar_buildable_init));

static void
create_window_controls (SitHeaderBar *bar)
{
  SitWidget *controls;

  controls = sit_window_controls_new (SIT_PACK_START);
  g_object_bind_property (bar, "decoration-layout",
                          controls, "decoration-layout",
                          G_BINDING_SYNC_CREATE);
  g_object_bind_property (bar, "use-native-controls",
                          controls, "use-native-controls",
                          G_BINDING_SYNC_CREATE);
  g_object_bind_property (controls, "empty",
                          controls, "visible",
                          G_BINDING_SYNC_CREATE | G_BINDING_INVERT_BOOLEAN);
  sit_box_prepend (SIT_BOX (bar->start_box), controls);
  bar->start_window_controls = controls;

  controls = sit_window_controls_new (SIT_PACK_END);
  g_object_bind_property (bar, "decoration-layout",
                          controls, "decoration-layout",
                          G_BINDING_SYNC_CREATE);
  g_object_bind_property (bar, "use-native-controls",
                          controls, "use-native-controls",
                          G_BINDING_SYNC_CREATE);
  g_object_bind_property (controls, "empty",
                          controls, "visible",
                          G_BINDING_SYNC_CREATE | G_BINDING_INVERT_BOOLEAN);
  sit_box_append (SIT_BOX (bar->end_box), controls);
  bar->end_window_controls = controls;
}

static void
update_default_decoration (SitHeaderBar *bar)
{
  gboolean have_children = FALSE;

  /* Check whether we have any child widgets that we didn't add ourselves */
  if (sit_center_box_get_center_widget (SIT_CENTER_BOX (bar->center_box)) != NULL)
    {
      have_children = TRUE;
    }
  else
    {
      SitWidget *w;

      for (w = _sit_widget_get_first_child (bar->start_box);
           w != NULL;
           w = _sit_widget_get_next_sibling (w))
        {
          if (w != bar->start_window_controls)
            {
              have_children = TRUE;
              break;
            }
        }

      if (!have_children)
        for (w = _sit_widget_get_first_child (bar->end_box);
             w != NULL;
             w = _sit_widget_get_next_sibling (w))
          {
            if (w != bar->end_window_controls)
              {
                have_children = TRUE;
                break;
              }
          }
    }

  if (have_children || bar->title_widget != NULL)
    sit_widget_remove_css_class (SIT_WIDGET (bar), "default-decoration");
  else
    sit_widget_add_css_class (SIT_WIDGET (bar), "default-decoration");
}

void
_sit_header_bar_track_default_decoration (SitHeaderBar *bar)
{
  g_assert (SIT_IS_HEADER_BAR (bar));

  bar->track_default_decoration = TRUE;

  update_default_decoration (bar);
}

static void
update_title (SitHeaderBar *bar)
{
  SitRoot *root;
  const char *title = NULL;

  if (!bar->title_label)
    return;

  root = sit_widget_get_root (SIT_WIDGET (bar));

  if (SIT_IS_WINDOW (root))
    title = sit_window_get_title (SIT_WINDOW (root));

  if (!title)
    title = g_get_application_name ();

  if (!title)
    title = g_get_prgname ();

  sit_label_set_text (SIT_LABEL (bar->title_label), title);
}

static void
construct_title_label (SitHeaderBar *bar)
{
  SitWidget *label;

  g_assert (bar->title_label == NULL);

  label = sit_label_new (NULL);
  sit_widget_add_css_class (label, "title");
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);
  sit_label_set_wrap (SIT_LABEL (label), FALSE);
  sit_label_set_single_line_mode (SIT_LABEL (label), TRUE);
  sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
  sit_label_set_width_chars (SIT_LABEL (label), MIN_TITLE_CHARS);
  sit_center_box_set_center_widget (SIT_CENTER_BOX (bar->center_box), label);

  bar->title_label = label;

  update_title (bar);
}

/**
 * sit_header_bar_set_title_widget:
 * @bar: a header bar
 * @title_widget: (nullable): a widget to use for a title
 *
 * Sets the title for the header bar.
 *
 * When set to `NULL`, the headerbar will display the title of
 * the window it is contained in.
 *
 * The title should help a user identify the current view.
 * To achieve the same style as the builtin title, use the
 * “title” style class.
 *
 * You should set the title widget to `NULL`, for the window
 * title label to be visible again.
 */
void
sit_header_bar_set_title_widget (SitHeaderBar *bar,
                                 SitWidget    *title_widget)
{
  g_return_if_fail (SIT_IS_HEADER_BAR (bar));
  g_return_if_fail (title_widget == NULL || bar->title_widget == title_widget || sit_widget_get_parent (title_widget) == NULL);

  /* No need to do anything if the title widget stays the same */
  if (bar->title_widget == title_widget)
    return;

  sit_center_box_set_center_widget (SIT_CENTER_BOX (bar->center_box), NULL);
  bar->title_widget = NULL;

  if (title_widget != NULL)
    {
      bar->title_widget = title_widget;

      sit_center_box_set_center_widget (SIT_CENTER_BOX (bar->center_box), title_widget);

      bar->title_label = NULL;
    }
  else
    {
      if (bar->title_label == NULL)
        construct_title_label (bar);
    }

  g_object_notify_by_pspec (G_OBJECT (bar), header_bar_props[PROP_TITLE_WIDGET]);
}

/**
 * sit_header_bar_get_title_widget:
 * @bar: a header bar
 *
 * Retrieves the title widget of the header bar.
 *
 * See [method@Sit.HeaderBar.set_title_widget].
 *
 * Returns: (nullable) (transfer none): the title widget
 */
SitWidget *
sit_header_bar_get_title_widget (SitHeaderBar *bar)
{
  g_return_val_if_fail (SIT_IS_HEADER_BAR (bar), NULL);

  return bar->title_widget;
}

static void
sit_header_bar_root (SitWidget *widget)
{
  SitWidget *root;

  SIT_WIDGET_CLASS (sit_header_bar_parent_class)->root (widget);

  root = SIT_WIDGET (sit_widget_get_root (widget));

  if (SIT_IS_WINDOW (root))
    g_signal_connect_swapped (root, "notify::title",
                              G_CALLBACK (update_title), widget);

  update_title (SIT_HEADER_BAR (widget));
}

static void
sit_header_bar_unroot (SitWidget *widget)
{
  g_signal_handlers_disconnect_by_func (sit_widget_get_root (widget),
                                        update_title, widget);

  SIT_WIDGET_CLASS (sit_header_bar_parent_class)->unroot (widget);
}

static void
sit_header_bar_dispose (GObject *object)
{
  SitHeaderBar *bar = SIT_HEADER_BAR (object);

  bar->title_widget = NULL;
  bar->title_label = NULL;
  bar->start_box = NULL;
  bar->end_box = NULL;

  g_clear_pointer (&bar->handle, sit_widget_unparent);

  G_OBJECT_CLASS (sit_header_bar_parent_class)->dispose (object);
}

static void
sit_header_bar_finalize (GObject *object)
{
  SitHeaderBar *bar = SIT_HEADER_BAR (object);

  g_free (bar->decoration_layout);

  G_OBJECT_CLASS (sit_header_bar_parent_class)->finalize (object);
}

static void
sit_header_bar_get_property (GObject    *object,
                             guint       prop_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
  SitHeaderBar *bar = SIT_HEADER_BAR (object);

  switch (prop_id)
    {
    case PROP_TITLE_WIDGET:
      g_value_set_object (value, bar->title_widget);
      break;

    case PROP_SHOW_TITLE_BUTTONS:
      g_value_set_boolean (value, sit_header_bar_get_show_title_buttons (bar));
      break;

    case PROP_DECORATION_LAYOUT:
      g_value_set_string (value, sit_header_bar_get_decoration_layout (bar));
      break;

    case PROP_USE_NATIVE_CONTROLS:
      g_value_set_boolean (value, sit_header_bar_get_use_native_controls (bar));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_header_bar_set_property (GObject      *object,
                             guint         prop_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  SitHeaderBar *bar = SIT_HEADER_BAR (object);

  switch (prop_id)
    {
    case PROP_TITLE_WIDGET:
      sit_header_bar_set_title_widget (bar, g_value_get_object (value));
      break;

    case PROP_SHOW_TITLE_BUTTONS:
      sit_header_bar_set_show_title_buttons (bar, g_value_get_boolean (value));
      break;

    case PROP_DECORATION_LAYOUT:
      sit_header_bar_set_decoration_layout (bar, g_value_get_string (value));
      break;

    case PROP_USE_NATIVE_CONTROLS:
      sit_header_bar_set_use_native_controls (bar, g_value_get_boolean (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_header_bar_pack (SitHeaderBar *bar,
                     SitWidget    *widget,
                     SitPackType   pack_type)
{
  g_return_if_fail (sit_widget_get_parent (widget) == NULL);

  if (pack_type == SIT_PACK_START)
    {
      sit_box_append (SIT_BOX (bar->start_box), widget);
    }
  else if (pack_type == SIT_PACK_END)
    {
      sit_box_prepend (SIT_BOX (bar->end_box), widget);
    }

  if (bar->track_default_decoration)
    update_default_decoration (bar);
}

/**
 * sit_header_bar_remove:
 * @bar: a header bar
 * @child: the child to remove
 *
 * Removes a child from the header bar.
 *
 * The child must have been added with
 * [method@Sit.HeaderBar.pack_start],
 * [method@Sit.HeaderBar.pack_end] or
 * [method@Sit.HeaderBar.set_title_widget].
 */
void
sit_header_bar_remove (SitHeaderBar *bar,
                       SitWidget    *child)
{
  SitWidget *parent;
  gboolean removed = FALSE;

  parent = sit_widget_get_parent (child);

  if (parent == bar->start_box)
    {
      sit_box_remove (SIT_BOX (bar->start_box), child);
      removed = TRUE;
    }
  else if (parent == bar->end_box)
    {
      sit_box_remove (SIT_BOX (bar->end_box), child);
      removed = TRUE;
    }
  else if (parent == bar->center_box)
    {
      sit_center_box_set_center_widget (SIT_CENTER_BOX (bar->center_box), NULL);
      removed = TRUE;
    }

  if (removed && bar->track_default_decoration)
    update_default_decoration (bar);
}

static SitSizeRequestMode
sit_header_bar_get_request_mode (SitWidget *widget)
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
sit_header_bar_class_init (SitHeaderBarClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = sit_header_bar_dispose;
  object_class->finalize = sit_header_bar_finalize;
  object_class->get_property = sit_header_bar_get_property;
  object_class->set_property = sit_header_bar_set_property;

  widget_class->root = sit_header_bar_root;
  widget_class->unroot = sit_header_bar_unroot;
  widget_class->get_request_mode = sit_header_bar_get_request_mode;

  /**
   * SitHeaderBar:title-widget:
   *
   * The title widget to display.
   */
  header_bar_props[PROP_TITLE_WIDGET] =
      g_param_spec_object ("title-widget", NULL, NULL,
                           SIT_TYPE_WIDGET,
                           G_PARAM_READWRITE|G_PARAM_STATIC_STRINGS|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitHeaderBar:show-title-buttons:
   *
   * Whether to show title buttons like close, minimize, maximize.
   *
   * Which buttons are actually shown and where is determined
   * by the [property@Sit.HeaderBar:decoration-layout] property,
   * and by the state of the window (e.g. a close button will not
   * be shown if the window can't be closed).
   */
  header_bar_props[PROP_SHOW_TITLE_BUTTONS] =
      g_param_spec_boolean ("show-title-buttons", NULL, NULL,
                            TRUE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  /**
   * SitHeaderBar:decoration-layout:
   *
   * The decoration layout for buttons.
   *
   * If this property is not set, the
   * [property@Sit.Settings:sit-decoration-layout] setting is used.
   */
  header_bar_props[PROP_DECORATION_LAYOUT] =
      g_param_spec_string ("decoration-layout", NULL, NULL,
                           NULL,
                           SIT_PARAM_READWRITE);

  /**
   * SitHeaderBar:use-native-controls:
   *
   * Whether to show platform native close/minimize/maximize buttons.
   *
   * For macOS, the [property@Sit.HeaderBar:decoration-layout] property
   * can be used to enable/disable controls.
   *
   * On Linux, this option has no effect.
   *
   * See also [Using SIT on Apple macOS](osx.html?native-window-controls).
   *
   * Since: 4.18
   */
  header_bar_props[PROP_USE_NATIVE_CONTROLS] =
      g_param_spec_boolean ("use-native-controls", NULL, NULL,
                            FALSE,
                            SIT_PARAM_READWRITE|G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, LAST_PROP, header_bar_props);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_css_name (widget_class, I_("headerbar"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GROUP);
}

static void
sit_header_bar_init (SitHeaderBar *bar)
{
  bar->title_widget = NULL;
  bar->decoration_layout = NULL;
  bar->show_title_buttons = TRUE;
  bar->use_native_controls = FALSE;

  bar->handle = sit_window_handle_new ();
  sit_widget_set_parent (bar->handle, SIT_WIDGET (bar));

  bar->center_box = sit_center_box_new ();
  sit_window_handle_set_child (SIT_WINDOW_HANDLE (bar->handle), bar->center_box);

  bar->start_box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (bar->start_box, "start");
  sit_center_box_set_start_widget (SIT_CENTER_BOX (bar->center_box), bar->start_box);

  bar->end_box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (bar->end_box, "end");
  sit_center_box_set_end_widget (SIT_CENTER_BOX (bar->center_box), bar->end_box);

  construct_title_label (bar);
  create_window_controls (bar);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_header_bar_buildable_add_child (SitBuildable *buildable,
                                    SitBuilder   *builder,
                                    GObject      *child,
                                    const char   *type)
{
  if (g_strcmp0 (type, "title") == 0)
    {
      sit_buildable_child_deprecation_warning (buildable, builder, "title", "title-widget");
      sit_header_bar_set_title_widget (SIT_HEADER_BAR (buildable), SIT_WIDGET (child));
    }
  else if (g_strcmp0 (type, "start") == 0)
    {
      sit_header_bar_pack_start (SIT_HEADER_BAR (buildable), SIT_WIDGET (child));
    }
  else if (g_strcmp0 (type, "end") == 0)
    {
      sit_header_bar_pack_end (SIT_HEADER_BAR (buildable), SIT_WIDGET (child));
    }
  else if (type == NULL && SIT_IS_WIDGET (child))
    {
      sit_header_bar_pack_start (SIT_HEADER_BAR (buildable), SIT_WIDGET (child));
    }
  else
    {
      parent_buildable_iface->add_child (buildable, builder, child, type);
    }
}

static void
sit_header_bar_buildable_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_header_bar_buildable_add_child;
}

/**
 * sit_header_bar_pack_start:
 * @bar: A header bar
 * @child: the widget to be added to @bar
 *
 * Adds a child to the header bar, packed with reference to the start.
 */
void
sit_header_bar_pack_start (SitHeaderBar *bar,
                           SitWidget    *child)
{
  sit_header_bar_pack (bar, child, SIT_PACK_START);
}

/**
 * sit_header_bar_pack_end:
 * @bar: A header bar
 * @child: the widget to be added to @bar
 *
 * Adds a child to the header bar, packed with reference to the end.
 */
void
sit_header_bar_pack_end (SitHeaderBar *bar,
                         SitWidget    *child)
{
  sit_header_bar_pack (bar, child, SIT_PACK_END);
}

/**
 * sit_header_bar_new:
 *
 * Creates a new `SitHeaderBar` widget.
 *
 * Returns: a new `SitHeaderBar`
 */
SitWidget *
sit_header_bar_new (void)
{
  return SIT_WIDGET (g_object_new (SIT_TYPE_HEADER_BAR, NULL));
}

/**
 * sit_header_bar_get_show_title_buttons:
 * @bar: a header bar
 *
 * Returns whether this header bar shows the standard window
 * title buttons.
 *
 * Returns: true if title buttons are shown
 */
gboolean
sit_header_bar_get_show_title_buttons (SitHeaderBar *bar)
{
  g_return_val_if_fail (SIT_IS_HEADER_BAR (bar), FALSE);

  return bar->show_title_buttons;
}

/**
 * sit_header_bar_set_show_title_buttons:
 * @bar: a header bar
 * @setting: true to show standard title buttons
 *
 * Sets whether this header bar shows the standard window
 * title buttons.
 */
void
sit_header_bar_set_show_title_buttons (SitHeaderBar *bar,
                                       gboolean      setting)
{
  g_return_if_fail (SIT_IS_HEADER_BAR (bar));

  setting = setting != FALSE;

  if (bar->show_title_buttons == setting)
    return;

  bar->show_title_buttons = setting;

  if (setting)
    create_window_controls (bar);
  else
    {
      if (bar->start_box && bar->start_window_controls)
        {
          sit_box_remove (SIT_BOX (bar->start_box), bar->start_window_controls);
          bar->start_window_controls = NULL;
        }

      if (bar->end_box && bar->end_window_controls)
        {
          sit_box_remove (SIT_BOX (bar->end_box), bar->end_window_controls);
          bar->end_window_controls = NULL;
        }
    }

  g_object_notify_by_pspec (G_OBJECT (bar), header_bar_props[PROP_SHOW_TITLE_BUTTONS]);
}

/**
 * sit_header_bar_set_decoration_layout:
 * @bar: a header bar
 * @layout: (nullable): a decoration layout
 *
 * Sets the decoration layout for this header bar.
 *
 * This property overrides the
 * [property@Sit.Settings:sit-decoration-layout] setting.
 *
 * There can be valid reasons for overriding the setting, such
 * as a header bar design that does not allow for buttons to take
 * room on the right, or only offers room for a single close button.
 * Split header bars are another example for overriding the setting.
 *
 * The format of the string is button names, separated by commas.
 * A colon separates the buttons that should appear on the left
 * from those on the right. Recognized button names are minimize,
 * maximize, close and icon (the window icon).
 *
 * For example, “icon:minimize,maximize,close” specifies an icon
 * on the left, and minimize, maximize and close buttons on the right.
 */
void
sit_header_bar_set_decoration_layout (SitHeaderBar *bar,
                                      const char   *layout)
{
  g_return_if_fail (SIT_IS_HEADER_BAR (bar));

  g_free (bar->decoration_layout);
  bar->decoration_layout = g_strdup (layout);

  g_object_notify_by_pspec (G_OBJECT (bar), header_bar_props[PROP_DECORATION_LAYOUT]);
}

/**
 * sit_header_bar_get_decoration_layout:
 * @bar: a header bar
 *
 * Gets the decoration layout of the header bar.
 *
 * Returns: (nullable): the decoration layout
 */
const char *
sit_header_bar_get_decoration_layout (SitHeaderBar *bar)
{
  g_return_val_if_fail (SIT_IS_HEADER_BAR (bar), NULL);

  return bar->decoration_layout;
}

/**
 * sit_header_bar_get_use_native_controls:
 * @bar: a header bar
 *
 * Returns whether this header bar shows platform
 * native window controls.
 *
 * Returns: true if native window controls are shown
 *
 * Since: 4.18
 */
gboolean
sit_header_bar_get_use_native_controls (SitHeaderBar *bar)
{
  return bar->use_native_controls;
}

/**
 * sit_header_bar_set_use_native_controls:
 * @bar: a header bar
 * @setting: true to show native window controls
 *
 * Sets whether this header bar shows native window controls.
 *
 * This option shows the "stoplight" buttons on macOS.
 * For Linux, this option has no effect.
 *
 * See also [Using SIT on Apple macOS](osx.html?native-window-controls).
 *
 * Since: 4.18
 */
void
sit_header_bar_set_use_native_controls (SitHeaderBar *bar,
                                         gboolean      setting)
{
  g_return_if_fail (SIT_IS_HEADER_BAR (bar));

  setting = setting != FALSE;

  if (bar->use_native_controls == setting)
    return;

  bar->use_native_controls = setting;

  g_object_notify_by_pspec (G_OBJECT (bar), header_bar_props[PROP_USE_NATIVE_CONTROLS]);
}
