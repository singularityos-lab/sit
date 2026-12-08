/* sitshortcutswindow.c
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

#include "sitshortcutswindowprivate.h"

#include "sitbox.h"
#include "sitbuildable.h"
#include "sitgrid.h"
#include "sitheaderbar.h"
#include <glib/gi18n-lib.h>
#include "sitlabel.h"
#include "sitlistbox.h"
#include "sitmain.h"
#include "sitmenubutton.h"
#include "sitpopover.h"
#include "sitprivate.h"
#include "sitscrolledwindow.h"
#include "sitsearchbar.h"
#include "sitsearchentry.h"
#include "sitshortcutssection.h"
#include "sitshortcutsgroup.h"
#include "sitshortcutsshortcutprivate.h"
#include "sitsizegroup.h"
#include "sitstack.h"
#include "sittogglebutton.h"
#include "sittypebuiltins.h"
#include "sitwidgetprivate.h"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * SitShortcutsWindow:
 *
 * A `SitShortcutsWindow` shows information about the keyboard shortcuts
 * and gestures of an application.
 *
 * The shortcuts can be grouped, and you can have multiple sections in this
 * window, corresponding to the major modes of your application.
 *
 * Additionally, the shortcuts can be filtered by the current view, to avoid
 * showing information that is not relevant in the current application context.
 *
 * The recommended way to construct a `SitShortcutsWindow` is with
 * [class@Sit.Builder], by using the `<child>` tag to populate a
 * `SitShortcutsWindow` with one or more [class@Sit.ShortcutsSection] objects,
 * which contain one or more [class@Sit.ShortcutsGroup] instances, which, in turn,
 * contain [class@Sit.ShortcutsShortcut] instances.
 *
 * If you need to add a section programmatically, use [method@Sit.ShortcutsWindow.add_section]
 * instead of [method@Sit.Window.set_child], as the shortcuts window manages
 * its children directly.
 *
 * # A simple example:
 *
 * <picture>
 *   <source srcset="gedit-shortcuts-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="A simple example" src="gedit-shortcuts.png">
 * </picture>
 *
 * This example has as single section. As you can see, the shortcut groups
 * are arranged in columns, and spread across several pages if there are too
 * many to find on a single page.
 *
 * The .ui file for this example can be found [here](https://gitlab.gnome.org/GNOME/gtk/tree/main/demos/gtk-demo/shortcuts-gedit.ui).
 *
 * # An example with multiple views:
 *
 * <picture>
 *   <source srcset="clocks-shortcuts-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example with multiple views" src="clocks-shortcuts.png">
 * </picture>
 *
 * This example shows a `SitShortcutsWindow` that has been configured to show only
 * the shortcuts relevant to the “Stopwatch” view.
 *
 * The .ui file for this example can be found [here](https://gitlab.gnome.org/GNOME/gtk/tree/main/demos/gtk-demo/shortcuts-clocks.ui).
 *
 * # An example with multiple sections:
 *
 * <picture>
 *   <source srcset="builder-shortcuts-dark.png" media="(prefers-color-scheme: dark)">
 *   <img alt="An example with multiple sections" src="builder-shortcuts.png">
 * </picture>
 *
 * This example shows a `SitShortcutsWindow` with two sections, “Editor Shortcuts”
 * and “Terminal Shortcuts”.
 *
 * The .ui file for this example can be found [here](https://gitlab.gnome.org/GNOME/gtk/tree/main/demos/gtk-demo/shortcuts-builder.ui).
 *
 * # Shortcuts and Gestures
 *
 * The following signals have default keybindings:
 *
 * - [signal@Sit.ShortcutsWindow::close]
 * - [signal@Sit.ShortcutsWindow::search]
 *
 * # CSS nodes
 *
 * `SitShortcutsWindow` has a single CSS node with the name `window` and style
 * class `.shortcuts`.
 *
 * Deprecated: 4.18: This widget will be removed in GTK 5
 */

struct _SitShortcutsWindow
{
  SitWindow       parent_instance;

  GHashTable     *keywords;
  char           *initial_section;
  char           *last_section_name;
  char           *view_name;
  SitSizeGroup   *search_text_group;
  SitSizeGroup   *search_image_group;
  GHashTable     *search_items_hash;

  SitStack       *stack;
  SitStack       *title_stack;
  SitMenuButton  *menu_button;
  SitSearchBar   *search_bar;
  SitSearchEntry *search_entry;
  SitHeaderBar   *header_bar;
  SitWidget      *main_box;
  SitPopover     *popover;
  SitListBox     *list_box;
  SitBox         *search_gestures;
  SitBox         *search_shortcuts;

  SitWindow      *window;
};

typedef struct
{
  SitWindowClass parent_class;

  void (*close)  (SitShortcutsWindow *self);
  void (*search) (SitShortcutsWindow *self);
} SitShortcutsWindowClass;

typedef struct
{
  SitShortcutsWindow *self;
  SitBuilder        *builder;
  GQueue            *stack;
  char              *property_name;
  guint              translatable : 1;
} ViewsParserData;

static void sit_shortcuts_window_buildable_iface_init (SitBuildableIface *iface);


G_DEFINE_TYPE_WITH_CODE (SitShortcutsWindow, sit_shortcuts_window, SIT_TYPE_WINDOW,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_BUILDABLE,
                                                sit_shortcuts_window_buildable_iface_init))


enum {
  CLOSE,
  SEARCH,
  LAST_SIGNAL
};

enum {
  PROP_0,
  PROP_SECTION_NAME,
  PROP_VIEW_NAME,
  LAST_PROP
};

static GParamSpec *properties[LAST_PROP];
static guint signals[LAST_SIGNAL];


static gboolean
more_than_three_children (SitWidget *widget)
{
  SitWidget *child;
  int i;

  for (child = sit_widget_get_first_child (widget), i = 0;
       child != NULL;
       child = sit_widget_get_next_sibling (child), i++)
    {
      if (i == 3)
        return TRUE;
    }

  return FALSE;
}

static void
update_title_stack (SitShortcutsWindow *self)
{
  SitWidget *visible_child;

  visible_child = sit_stack_get_visible_child (self->stack);

  if (SIT_IS_SHORTCUTS_SECTION (visible_child))
    {
      if (more_than_three_children (SIT_WIDGET (self->stack)))
        {
          char *title;

          sit_stack_set_visible_child_name (self->title_stack, "sections");
          g_object_get (visible_child, "title", &title, NULL);
          sit_menu_button_set_label (self->menu_button, title);
          g_free (title);
        }
      else
        {
          sit_stack_set_visible_child_name (self->title_stack, "title");
        }
    }
  else if (visible_child != NULL)
    {
      sit_stack_set_visible_child_name (self->title_stack, "search");
    }
}

static void
sit_shortcuts_window_add_search_item (SitWidget *child, gpointer data)
{
  SitShortcutsWindow *self = data;
  SitWidget *item;
  char *accelerator = NULL;
  char *title = NULL;
  char *hash_key = NULL;
  GIcon *icon = NULL;
  gboolean icon_set = FALSE;
  gboolean subtitle_set = FALSE;
  SitTextDirection direction;
  SitShortcutType shortcut_type;
  char *action_name = NULL;
  char *subtitle;
  char *str;
  char *keywords;

  if (SIT_IS_SHORTCUTS_SHORTCUT (child))
    {
      GEnumClass *class;
      GEnumValue *value;

      g_object_get (child,
                    "accelerator", &accelerator,
                    "title", &title,
                    "direction", &direction,
                    "icon-set", &icon_set,
                    "subtitle-set", &subtitle_set,
                    "shortcut-type", &shortcut_type,
                    "action-name", &action_name,
                    NULL);

      class = G_ENUM_CLASS (g_type_class_ref (SIT_TYPE_SHORTCUT_TYPE));
      value = g_enum_get_value (class, shortcut_type);

      hash_key = g_strdup_printf ("%s-%s-%s", title, value->value_nick, accelerator);

      g_type_class_unref (class);

      if (g_hash_table_contains (self->search_items_hash, hash_key))
        {
          g_free (hash_key);
          g_free (title);
          g_free (accelerator);
          return;
        }

      g_hash_table_insert (self->search_items_hash, hash_key, GINT_TO_POINTER (1));

      item = g_object_new (SIT_TYPE_SHORTCUTS_SHORTCUT,
                           "accelerator", accelerator,
                           "title", title,
                           "direction", direction,
                           "shortcut-type", shortcut_type,
                           "accel-size-group", self->search_image_group,
                           "title-size-group", self->search_text_group,
                           "action-name", action_name,
                           NULL);
      if (icon_set)
        {
          g_object_get (child, "icon", &icon, NULL);
          g_object_set (item, "icon", icon, NULL);
          g_clear_object (&icon);
        }
      if (subtitle_set)
        {
          g_object_get (child, "subtitle", &subtitle, NULL);
          g_object_set (item, "subtitle", subtitle, NULL);
          g_free (subtitle);
        }
      str = g_strdup_printf ("%s %s", accelerator, title);
      keywords = g_utf8_strdown (str, -1);

      g_hash_table_insert (self->keywords, item, keywords);
      if (shortcut_type == SIT_SHORTCUT_ACCELERATOR)
        sit_box_append (SIT_BOX (self->search_shortcuts), item);
      else
        sit_box_append (SIT_BOX (self->search_gestures), item);

      g_free (title);
      g_free (accelerator);
      g_free (str);
      g_free (action_name);
    }
  else
    {
      SitWidget *widget;

      for (widget = sit_widget_get_first_child (child);
           widget != NULL;
           widget = sit_widget_get_next_sibling (widget))
        sit_shortcuts_window_add_search_item (widget, self);
    }
}

static void
section_notify_cb (GObject    *section,
                   GParamSpec *pspec,
                   gpointer    data)
{
  SitShortcutsWindow *self = data;

  if (strcmp (pspec->name, "section-name") == 0)
    {
      char *name;

      g_object_get (section, "section-name", &name, NULL);
      g_object_set (sit_stack_get_page (self->stack, SIT_WIDGET (section)), "name", name, NULL);
      g_free (name);
    }
  else if (strcmp (pspec->name, "title") == 0)
    {
      char *title;
      SitWidget *label;

      label = g_object_get_data (section, "gtk-shortcuts-title");
      g_object_get (section, "title", &title, NULL);
      sit_label_set_label (SIT_LABEL (label), title);
      g_free (title);
    }
}

/**
 * sit_shortcuts_window_add_section:
 * @self: a `SitShortcutsWindow`
 * @section: the `SitShortcutsSection` to add
 *
 * Adds a section to the shortcuts window.
 *
 * This is the programmatic equivalent to using [class@Sit.Builder] and a
 * `<child>` tag to add the child.
 *
 * Using [method@Sit.Window.set_child] is not appropriate as the shortcuts
 * window manages its children internally.
 *
 * Since: 4.14
 *
 * Deprecated: 4.18: This widget will be removed in GTK 5
 */
void
sit_shortcuts_window_add_section (SitShortcutsWindow  *self,
                                  SitShortcutsSection *section)
{
  g_return_if_fail (SIT_IS_SHORTCUTS_WINDOW (self));
  g_return_if_fail (SIT_IS_SHORTCUTS_SECTION (section));
  g_return_if_fail (sit_widget_get_parent (SIT_WIDGET (section)) == NULL);

  SitListBoxRow *row;
  char *title;
  char *name;
  const char *visible_section;
  SitWidget *label;
  SitWidget *child;

  for (child = sit_widget_get_first_child (SIT_WIDGET (section));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    sit_shortcuts_window_add_search_item (child, self);

  g_object_get (section,
                "section-name", &name,
                "title", &title,
                NULL);

  g_signal_connect (section, "notify", G_CALLBACK (section_notify_cb), self);

  if (name == NULL)
    name = g_strdup ("shortcuts");

  sit_stack_add_titled (self->stack, SIT_WIDGET (section), name, title);

  visible_section = sit_stack_get_visible_child_name (self->stack);
  if (strcmp (visible_section, "internal-search") == 0 ||
      (self->initial_section && strcmp (self->initial_section, visible_section) == 0))
    sit_stack_set_visible_child (self->stack, SIT_WIDGET (section));

  row = g_object_new (SIT_TYPE_LIST_BOX_ROW,
                      NULL);
  g_object_set_data (G_OBJECT (row), "gtk-shortcuts-section", section);
  label = g_object_new (SIT_TYPE_LABEL,
                        "margin-start", 6,
                        "margin-end", 6,
                        "margin-top", 6,
                        "margin-bottom", 6,
                        "label", title,
                        "xalign", 0.5f,
                        NULL);
  g_object_set_data (G_OBJECT (section), "gtk-shortcuts-title", label);
  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), SIT_WIDGET (label));
  sit_list_box_insert (SIT_LIST_BOX (self->list_box), SIT_WIDGET (row), -1);

  update_title_stack (self);

  g_free (name);
  g_free (title);
}

static SitBuildableIface *parent_buildable_iface;

static void
sit_shortcuts_window_buildable_add_child (SitBuildable *buildable,
                                          SitBuilder   *builder,
                                          GObject      *child,
                                          const char   *type)
{
  if (SIT_IS_SHORTCUTS_SECTION (child))
    sit_shortcuts_window_add_section (SIT_SHORTCUTS_WINDOW (buildable),
                                      SIT_SHORTCUTS_SECTION (child));
  else
    parent_buildable_iface->add_child (buildable, builder, child, type);
}

static void
sit_shortcuts_window_buildable_iface_init (SitBuildableIface *iface)
{
  parent_buildable_iface = g_type_interface_peek_parent (iface);

  iface->add_child = sit_shortcuts_window_buildable_add_child;
}

static void
sit_shortcuts_window_set_view_name (SitShortcutsWindow *self,
                                    const char         *view_name)
{
  SitWidget *section;

  g_free (self->view_name);
  self->view_name = g_strdup (view_name);

  for (section = sit_widget_get_first_child (SIT_WIDGET (self->stack));
       section != NULL;
       section = sit_widget_get_next_sibling (section))
    {
      if (SIT_IS_SHORTCUTS_SECTION (section))
        g_object_set (section, "view-name", self->view_name, NULL);
    }
}

static void
sit_shortcuts_window_set_section_name (SitShortcutsWindow *self,
                                       const char         *section_name)
{
  SitWidget *section = NULL;

  g_free (self->initial_section);
  self->initial_section = g_strdup (section_name);

  if (section_name)
    section = sit_stack_get_child_by_name (self->stack, section_name);
  if (section)
    sit_stack_set_visible_child (self->stack, section);
}

static void
update_accels_cb (SitWidget *widget,
                  gpointer   data)
{
  SitShortcutsWindow *self = data;

  if (SIT_IS_SHORTCUTS_SHORTCUT (widget))
    sit_shortcuts_shortcut_update_accel (SIT_SHORTCUTS_SHORTCUT (widget), self->window);
  else
    {
      SitWidget *child;

      for (child = sit_widget_get_first_child (SIT_WIDGET (widget));
           child != NULL;
           child = sit_widget_get_next_sibling (child ))
        update_accels_cb (child, self);
    }
}

static void
update_accels_for_actions (SitShortcutsWindow *self)
{
  if (self->window)
    {
      SitWidget *child;

      for (child = sit_widget_get_first_child (SIT_WIDGET (self));
           child != NULL;
           child = sit_widget_get_next_sibling (child))
        update_accels_cb (child, self);
    }
}

void
sit_shortcuts_window_set_window (SitShortcutsWindow *self,
                                 SitWindow          *window)
{
  self->window = window;

  update_accels_for_actions (self);
}

static void
sit_shortcuts_window__list_box__row_activated (SitShortcutsWindow *self,
                                               SitListBoxRow      *row,
                                               SitListBox         *list_box)
{
  SitWidget *section;

  section = g_object_get_data (G_OBJECT (row), "gtk-shortcuts-section");
  sit_stack_set_visible_child (self->stack, section);
  sit_popover_popdown (self->popover);
}

static gboolean
hidden_by_direction (SitWidget *widget)
{
  if (SIT_IS_SHORTCUTS_SHORTCUT (widget))
    {
      SitTextDirection dir;

      g_object_get (widget, "direction", &dir, NULL);
      if (dir != SIT_TEXT_DIR_NONE &&
          dir != sit_widget_get_direction (widget))
        return TRUE;
    }

  return FALSE;
}

static void
sit_shortcuts_window__entry__changed (SitShortcutsWindow *self,
                                     SitSearchEntry      *search_entry)
{
  char *downcase = NULL;
  GHashTableIter iter;
  const char *text;
  const char *last_section_name;
  gpointer key;
  gpointer value;
  gboolean has_result;

  text = sit_editable_get_text (SIT_EDITABLE (search_entry));

  if (!text || !*text)
    {
      if (self->last_section_name != NULL)
        {
          sit_stack_set_visible_child_name (self->stack, self->last_section_name);
          return;

        }
    }

  last_section_name = sit_stack_get_visible_child_name (self->stack);

  if (g_strcmp0 (last_section_name, "internal-search") != 0 &&
      g_strcmp0 (last_section_name, "no-search-results") != 0)
    {
      g_free (self->last_section_name);
      self->last_section_name = g_strdup (last_section_name);
    }

  downcase = g_utf8_strdown (text, -1);

  g_hash_table_iter_init (&iter, self->keywords);

  has_result = FALSE;
  while (g_hash_table_iter_next (&iter, &key, &value))
    {
      SitWidget *widget = key;
      const char *keywords = value;
      gboolean match;

      if (hidden_by_direction (widget))
        match = FALSE;
      else
        match = strstr (keywords, downcase) != NULL;

      sit_widget_set_visible (widget, match);
      has_result |= match;
    }

  g_free (downcase);

  if (has_result)
    sit_stack_set_visible_child_name (self->stack, "internal-search");
  else
    sit_stack_set_visible_child_name (self->stack, "no-search-results");
}

static void
sit_shortcuts_window__search_mode__changed (SitShortcutsWindow *self)
{
  if (!sit_search_bar_get_search_mode (self->search_bar))
    {
      if (self->last_section_name != NULL)
        sit_stack_set_visible_child_name (self->stack, self->last_section_name);
    }
}

static void
sit_shortcuts_window_close (SitShortcutsWindow *self)
{
  sit_window_close (SIT_WINDOW (self));
}

static void
sit_shortcuts_window_search (SitShortcutsWindow *self)
{
  sit_search_bar_set_search_mode (self->search_bar, TRUE);
}

static void
sit_shortcuts_window_constructed (GObject *object)
{
  SitShortcutsWindow *self = (SitShortcutsWindow *)object;

  G_OBJECT_CLASS (sit_shortcuts_window_parent_class)->constructed (object);

  if (self->initial_section != NULL)
    sit_stack_set_visible_child_name (self->stack, self->initial_section);
}

static void
sit_shortcuts_window_finalize (GObject *object)
{
  SitShortcutsWindow *self = (SitShortcutsWindow *)object;

  g_clear_pointer (&self->keywords, g_hash_table_unref);
  g_clear_pointer (&self->initial_section, g_free);
  g_clear_pointer (&self->view_name, g_free);
  g_clear_pointer (&self->last_section_name, g_free);
  g_clear_pointer (&self->search_items_hash, g_hash_table_unref);

  g_clear_object (&self->search_image_group);
  g_clear_object (&self->search_text_group);

  G_OBJECT_CLASS (sit_shortcuts_window_parent_class)->finalize (object);
}

static void
sit_shortcuts_window_dispose (GObject *object)
{
  SitShortcutsWindow *self = (SitShortcutsWindow *)object;

  if (self->stack)
    g_signal_handlers_disconnect_by_func (self->stack, G_CALLBACK (update_title_stack), self);

  sit_shortcuts_window_set_window (self, NULL);

  self->stack = NULL;
  self->search_bar = NULL;
  self->main_box = NULL;

  G_OBJECT_CLASS (sit_shortcuts_window_parent_class)->dispose (object);
}

static void
sit_shortcuts_window_get_property (GObject    *object,
                                  guint       prop_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  SitShortcutsWindow *self = (SitShortcutsWindow *)object;

  switch (prop_id)
    {
    case PROP_SECTION_NAME:
      {
        SitWidget *child = sit_stack_get_visible_child (self->stack);

        if (child != NULL)
          {
            char *name = NULL;

            g_object_get (sit_stack_get_page (self->stack, child),
                                     "name", &name,
                                     NULL);
            g_value_take_string (value, name);
          }
      }
      break;

    case PROP_VIEW_NAME:
      g_value_set_string (value, self->view_name);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcuts_window_set_property (GObject      *object,
                                  guint         prop_id,
                                  const GValue *value,
                                  GParamSpec   *pspec)
{
  SitShortcutsWindow *self = (SitShortcutsWindow *)object;

  switch (prop_id)
    {
    case PROP_SECTION_NAME:
      sit_shortcuts_window_set_section_name (self, g_value_get_string (value));
      break;

    case PROP_VIEW_NAME:
      sit_shortcuts_window_set_view_name (self, g_value_get_string (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
sit_shortcuts_window_unmap (SitWidget *widget)
{
  SitShortcutsWindow *self = (SitShortcutsWindow *)widget;

  sit_search_bar_set_search_mode (self->search_bar, FALSE);
  sit_editable_set_text (SIT_EDITABLE (self->search_entry), "");

  SIT_WIDGET_CLASS (sit_shortcuts_window_parent_class)->unmap (widget);
}

static void
sit_shortcuts_window_keys_changed (SitWindow *window)
{
  SitShortcutsWindow *self = SIT_SHORTCUTS_WINDOW (window);

  SIT_WINDOW_CLASS (sit_shortcuts_window_parent_class)->keys_changed (window);

  if (self->window != NULL)
    update_accels_for_actions (self);
}

static void
sit_shortcuts_window_class_init (SitShortcutsWindowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  SitWindowClass *window_class = SIT_WINDOW_CLASS (klass);

  object_class->constructed = sit_shortcuts_window_constructed;
  object_class->finalize = sit_shortcuts_window_finalize;
  object_class->get_property = sit_shortcuts_window_get_property;
  object_class->set_property = sit_shortcuts_window_set_property;
  object_class->dispose = sit_shortcuts_window_dispose;

  widget_class->unmap = sit_shortcuts_window_unmap;

  window_class->keys_changed = sit_shortcuts_window_keys_changed;

  klass->close = sit_shortcuts_window_close;
  klass->search = sit_shortcuts_window_search;

  /**
   * SitShortcutsWindow:section-name:
   *
   * The name of the section to show.
   *
   * This should be the section-name of one of the `SitShortcutsSection`
   * objects that are in this shortcuts window.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  properties[PROP_SECTION_NAME] =
    g_param_spec_string ("section-name", NULL, NULL,
                         "internal-search",
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  /**
   * SitShortcutsWindow:view-name:
   *
   * The view name by which to filter the contents.
   *
   * This should correspond to the [property@Sit.ShortcutsGroup:view]
   * property of some of the [class@Sit.ShortcutsGroup] objects that
   * are inside this shortcuts window.
   *
   * Set this to %NULL to show all groups.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  properties[PROP_VIEW_NAME] =
    g_param_spec_string ("view-name", NULL, NULL,
                         NULL,
                         (G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_properties (object_class, LAST_PROP, properties);

  /**
   * SitShortcutsWindow::close:
   *
   * Emitted when the user uses a keybinding to close the window.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default binding for this signal is the <kbd>Escape</kbd> key.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  signals[CLOSE] = g_signal_new (I_("close"),
                                 G_TYPE_FROM_CLASS (klass),
                                 G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                 G_STRUCT_OFFSET (SitShortcutsWindowClass, close),
                                 NULL, NULL, NULL,
                                 G_TYPE_NONE,
                                 0);

  /**
   * SitShortcutsWindow::search:
   *
   * Emitted when the user uses a keybinding to start a search.
   *
   * This is a [keybinding signal](class.SignalAction.html).
   *
   * The default binding for this signal is <kbd>Control</kbd>+<kbd>F</kbd>.
   *
   * Deprecated: 4.18: This widget will be removed in GTK 5
   */
  signals[SEARCH] = g_signal_new (I_("search"),
                                 G_TYPE_FROM_CLASS (klass),
                                 G_SIGNAL_RUN_LAST | G_SIGNAL_ACTION,
                                 G_STRUCT_OFFSET (SitShortcutsWindowClass, search),
                                 NULL, NULL, NULL,
                                 G_TYPE_NONE,
                                 0);

  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_Escape, 0,
                                       "close",
                                       NULL);

#ifdef __APPLE__
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_f, GDK_META_MASK,
                                       "search",
                                       NULL);
#else
  sit_widget_class_add_binding_signal (widget_class,
                                       GDK_KEY_f, GDK_CONTROL_MASK,
                                       "search",
                                       NULL);
#endif

  g_type_ensure (SIT_TYPE_SHORTCUTS_GROUP);
  g_type_ensure (SIT_TYPE_SHORTCUTS_SHORTCUT);

  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_GENERIC);
}

static void
sit_shortcuts_window_init (SitShortcutsWindow *self)
{
  SitWidget *search_button;
  SitBox *box;
  SitWidget *scroller;
  SitWidget *label;
  SitWidget *empty;
  SitWidget *image;
  PangoAttrList *attributes;

  sit_window_set_resizable (SIT_WINDOW (self), FALSE);

  self->keywords = g_hash_table_new_full (NULL, NULL, NULL, g_free);
  self->search_items_hash = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, NULL);

  self->search_text_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
  self->search_image_group = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);

  self->header_bar = SIT_HEADER_BAR (sit_header_bar_new ());
  sit_window_set_titlebar (SIT_WINDOW (self), SIT_WIDGET (self->header_bar));

  search_button = g_object_new (SIT_TYPE_TOGGLE_BUTTON,
                                "icon-name", "edit-find-symbolic",
                                NULL);

  sit_accessible_update_property (SIT_ACCESSIBLE (search_button),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, _("Search Shortcuts"),
                                  -1);

  sit_header_bar_pack_start (SIT_HEADER_BAR (self->header_bar), search_button);

  self->main_box = g_object_new (SIT_TYPE_BOX,
                           "orientation", SIT_ORIENTATION_VERTICAL,
                           NULL);
  sit_window_set_child (SIT_WINDOW (self), self->main_box);

  self->search_bar = g_object_new (SIT_TYPE_SEARCH_BAR, NULL);
  g_object_bind_property (self->search_bar, "search-mode-enabled",
                          search_button, "active",
                          G_BINDING_SYNC_CREATE | G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (self->main_box), SIT_WIDGET (self->search_bar));
  sit_search_bar_set_key_capture_widget (SIT_SEARCH_BAR (self->search_bar),
                                         SIT_WIDGET (self));

  self->stack = g_object_new (SIT_TYPE_STACK,
                              "hexpand", TRUE,
                              "vexpand", TRUE,
                              "hhomogeneous", TRUE,
                              "vhomogeneous", TRUE,
                              "transition-type", SIT_STACK_TRANSITION_TYPE_CROSSFADE,
                              NULL);
  sit_box_append (SIT_BOX (self->main_box), SIT_WIDGET (self->stack));

  self->title_stack = g_object_new (SIT_TYPE_STACK,
                                    NULL);
  sit_header_bar_set_title_widget (self->header_bar, SIT_WIDGET (self->title_stack));

  /* Translators: This is the window title for the shortcuts window in normal mode */
  label = sit_label_new (_("Shortcuts"));
  sit_widget_add_css_class (label, "title");
  sit_stack_add_named (self->title_stack, label, "title");

  /* Translators: This is the window title for the shortcuts window in search mode */
  label = sit_label_new (_("Search Results"));
  sit_widget_add_css_class (label, "title");
  sit_stack_add_named (self->title_stack, label, "search");

  self->menu_button = g_object_new (SIT_TYPE_MENU_BUTTON,
                                    "focus-on-click", FALSE,
                                    NULL);
  sit_widget_add_css_class (SIT_WIDGET (self->menu_button), "flat");
  sit_stack_add_named (self->title_stack, SIT_WIDGET (self->menu_button), "sections");

  self->popover = g_object_new (SIT_TYPE_POPOVER,
                                "position", SIT_POS_BOTTOM,
                                NULL);
  sit_menu_button_set_popover (self->menu_button, SIT_WIDGET (self->popover));

  self->list_box = g_object_new (SIT_TYPE_LIST_BOX,
                                 "selection-mode", SIT_SELECTION_NONE,
                                 NULL);
  g_signal_connect_object (self->list_box,
                           "row-activated",
                           G_CALLBACK (sit_shortcuts_window__list_box__row_activated),
                           self,
                           G_CONNECT_SWAPPED);
  sit_popover_set_child (SIT_POPOVER (self->popover), SIT_WIDGET (self->list_box));

  self->search_entry = SIT_SEARCH_ENTRY (sit_search_entry_new ());
  sit_search_bar_set_child (SIT_SEARCH_BAR (self->search_bar), SIT_WIDGET (self->search_entry));

  g_object_set (self->search_entry,
                /* Translators: This is placeholder text for the search entry in the shortcuts window */
                "placeholder-text", _("Search Shortcuts"),
                "width-chars", 31,
                "max-width-chars", 40,
                NULL);

  sit_accessible_update_property (SIT_ACCESSIBLE (self->search_entry),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, _("Search Shortcuts"),
                                  -1);

  sit_accessible_update_relation (SIT_ACCESSIBLE (self->search_bar),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, self->search_entry, NULL,
                                  -1);

  g_signal_connect_object (self->search_entry,
                           "search-changed",
                           G_CALLBACK (sit_shortcuts_window__entry__changed),
                           self,
                           G_CONNECT_SWAPPED);
  g_signal_connect_object (self->search_bar,
                           "notify::search-mode-enabled",
                           G_CALLBACK (sit_shortcuts_window__search_mode__changed),
                           self,
                           G_CONNECT_SWAPPED);

  scroller = sit_scrolled_window_new ();
  box = g_object_new (SIT_TYPE_BOX,
                      "halign", SIT_ALIGN_CENTER,
                      "orientation", SIT_ORIENTATION_VERTICAL,
                      NULL);
  sit_widget_add_css_class (SIT_WIDGET (box), "shortcuts-search-results");
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scroller), SIT_WIDGET (box));
  sit_stack_add_named (self->stack, scroller, "internal-search");

  self->search_shortcuts = g_object_new (SIT_TYPE_BOX,
                                         "halign", SIT_ALIGN_CENTER,
                                         "spacing", 6,
                                         "orientation", SIT_ORIENTATION_VERTICAL,
                                         NULL);
  sit_box_append (SIT_BOX (box), SIT_WIDGET (self->search_shortcuts));

  self->search_gestures = g_object_new (SIT_TYPE_BOX,
                                        "halign", SIT_ALIGN_CENTER,
                                        "spacing", 6,
                                        "orientation", SIT_ORIENTATION_VERTICAL,
                                        NULL);
  sit_box_append (SIT_BOX (box), SIT_WIDGET (self->search_gestures));

  empty = g_object_new (SIT_TYPE_GRID,
                        "row-spacing", 12,
                        "margin-start", 12,
                        "margin-end", 12,
                        "margin-top", 12,
                        "margin-bottom", 12,
                        "hexpand", TRUE,
                        "vexpand", TRUE,
                        "halign", SIT_ALIGN_CENTER,
                        "valign", SIT_ALIGN_CENTER,
                        NULL);
  sit_widget_add_css_class (empty, "dim-label");
  image = g_object_new (SIT_TYPE_IMAGE,
                        "icon-name", "edit-find-symbolic",
                        "pixel-size", 72,
                        NULL);
  sit_grid_attach (SIT_GRID (empty), image, 0, 0, 1, 1);
  attributes = pango_attr_list_new ();
  pango_attr_list_insert (attributes, pango_attr_weight_new (PANGO_WEIGHT_BOLD));
  pango_attr_list_insert (attributes, pango_attr_scale_new (1.44));
  label = g_object_new (SIT_TYPE_LABEL,
                        "label", _("No Results Found"),
                        "attributes", attributes,
                        NULL);
  pango_attr_list_unref (attributes);
  sit_grid_attach (SIT_GRID (empty), label, 0, 1, 1, 1);

  sit_accessible_update_relation (SIT_ACCESSIBLE (image),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                  -1);

  label = g_object_new (SIT_TYPE_LABEL,
                        "label", _("Try a different search"),
                        NULL);
  sit_grid_attach (SIT_GRID (empty), label, 0, 2, 1, 1);

  sit_stack_add_named (self->stack, empty, "no-search-results");

  g_signal_connect_object (self->stack, "notify::visible-child",
                           G_CALLBACK (update_title_stack), self, G_CONNECT_SWAPPED);

  sit_widget_add_css_class (SIT_WIDGET (self), "shortcuts");
}
