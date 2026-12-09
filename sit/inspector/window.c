/*
 * Copyright (c) 2008-2009  Christian Hammond
 * Copyright (c) 2008-2009  David Trowbridge
 * Copyright (c) 2013 Intel Corporation
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include "config.h"
#include <glib/gi18n-lib.h>

#include <stdlib.h>

#include "init.h"
#include "window.h"
#include "prop-list.h"
#include "clipboard.h"
#include "controllers.h"
#include "css-editor.h"
#include "css-node-tree.h"
#include "object-tree.h"
#include "size-groups.h"
#include "a11y.h"
#include "actions.h"
#include "shortcuts.h"
#include "list-data.h"
#include "menu.h"
#include "misc-info.h"
#include "magnifier.h"
#include "recorder.h"
#include "tree-data.h"
#include "visual.h"
#include "general.h"
#include "logs.h"

#include "sitdisplaydebugprivate.h"
#include "sitdisplaymarshalers.h"
#include "sitrendererprivate.h"
#include "sitbutton.h"
#include "sitcsswidgetnodeprivate.h"
#include "sitlabel.h"
#include "sitmodulesprivate.h"
#include "sitprivate.h"
#include "sitnative.h"
#include "sitstack.h"
#include "sitwindowgroup.h"
#include "sitrevealer.h"
#include "sitlayoutmanager.h"
#include "sitcssprovider.h"
#include "sitwidgetprivate.h"


enum {
  PROP_INSPECTED_DISPLAY = 1,
  NUM_PROPERTIES
};

static GParamSpec *properties[NUM_PROPERTIES];

enum {
  EVENT,
  LAST_SIGNAL
};

static guint signals[LAST_SIGNAL];


G_DEFINE_TYPE (SitInspectorWindow, sit_inspector_window, SIT_TYPE_WINDOW)


/* Fast way of knowing that further checks are necessary because at least
 * one inspector window has been constructed. */
static gboolean any_inspector_window_constructed = FALSE;


static gboolean
set_selected_object (SitInspectorWindow *iw,
                     GObject            *selected)
{
  GList *l;
  char *title;

  if (!sit_inspector_prop_list_set_object (SIT_INSPECTOR_PROP_LIST (iw->prop_list), selected))
    return FALSE;

  title = sit_inspector_get_object_title (selected);
  sit_label_set_label (SIT_LABEL (iw->object_title), title);
  g_free (title);

  sit_inspector_prop_list_set_layout_child (SIT_INSPECTOR_PROP_LIST (iw->layout_prop_list), selected);
  sit_inspector_misc_info_set_object (SIT_INSPECTOR_MISC_INFO (iw->misc_info), selected);
  sit_inspector_css_node_tree_set_object (SIT_INSPECTOR_CSS_NODE_TREE (iw->widget_css_node_tree), selected);
  sit_inspector_size_groups_set_object (SIT_INSPECTOR_SIZE_GROUPS (iw->size_groups), selected);
  sit_inspector_tree_data_set_object (SIT_INSPECTOR_TREE_DATA (iw->tree_data), selected);
  sit_inspector_list_data_set_object (SIT_INSPECTOR_LIST_DATA (iw->list_data), selected);
  sit_inspector_actions_set_object (SIT_INSPECTOR_ACTIONS (iw->actions), selected);
  sit_inspector_shortcuts_set_object (SIT_INSPECTOR_SHORTCUTS (iw->shortcuts), selected);
  sit_inspector_menu_set_object (SIT_INSPECTOR_MENU (iw->menu), selected);
  sit_inspector_controllers_set_object (SIT_INSPECTOR_CONTROLLERS (iw->controllers), selected);
  sit_inspector_magnifier_set_object (SIT_INSPECTOR_MAGNIFIER (iw->magnifier), selected);
  sit_inspector_a11y_set_object (SIT_INSPECTOR_A11Y (iw->a11y), selected);

  for (l = iw->extra_pages; l != NULL; l = l->next)
    g_object_set (l->data, "object", selected, NULL);

  return TRUE;
}

static void
on_object_activated (SitInspectorObjectTree *wt,
                     GObject                *selected,
                     SitInspectorWindow     *iw)
{
  if (SIT_IS_WIDGET (selected))
    sit_inspector_window_set_object (iw, selected, CHILD_KIND_WIDGET, 0);
  else
    sit_inspector_window_set_object (iw, selected, CHILD_KIND_OTHER, 0);

  sit_stack_set_visible_child_name (SIT_STACK (iw->object_stack), "object-details");
  sit_stack_set_visible_child_name (SIT_STACK (iw->object_buttons), "details");
}

static void
on_object_selected (SitInspectorObjectTree *wt,
                    GObject                *selected,
                    SitInspectorWindow     *iw)
{
  sit_widget_set_sensitive (iw->object_details_button, selected != NULL);
  if (SIT_IS_WIDGET (selected))
    sit_inspector_flash_widget (iw, SIT_WIDGET (selected));
}

static void
notify_node (SitInspectorCssNodeTree *cnt,
             GParamSpec              *pspec,
             SitInspectorWindow      *iw)
{
  SitCssNode *node;
  SitWidget *widget = NULL;

  for (node = sit_inspector_css_node_tree_get_node (cnt);
       node != NULL;
       node = sit_css_node_get_parent (node))
    {
      if (!SIT_IS_CSS_WIDGET_NODE (node))
        continue;

      widget = sit_css_widget_node_get_widget (SIT_CSS_WIDGET_NODE (node));
      if (widget != NULL)
        break;
    }
  if (widget)
    sit_inspector_flash_widget (iw, widget);
}

static void
close_object_details (SitWidget *button, SitInspectorWindow *iw)
{
  sit_stack_set_visible_child_name (SIT_STACK (iw->object_stack), "object-tree");
  sit_stack_set_visible_child_name (SIT_STACK (iw->object_buttons), "list");
}

static void
open_object_details (SitWidget *button, SitInspectorWindow *iw)
{
  GObject *selected;

  selected = sit_inspector_object_tree_get_selected (SIT_INSPECTOR_OBJECT_TREE (iw->object_tree));

  sit_inspector_window_set_object (iw, selected, CHILD_KIND_WIDGET, 0);

  sit_stack_set_visible_child_name (SIT_STACK (iw->object_stack), "object-details");
  sit_stack_set_visible_child_name (SIT_STACK (iw->object_buttons), "details");
}

static gboolean
translate_visible_child_name (GBinding     *binding,
                              const GValue *from,
                              GValue       *to,
                              gpointer      user_data)
{
  SitInspectorWindow *iw = user_data;
  const char *name;

  name = g_value_get_string (from);

  if (sit_stack_get_child_by_name (SIT_STACK (iw->object_start_stack), name))
    g_value_set_string (to, name);
  else
    g_value_set_string (to, "empty");

  return TRUE;
}

typedef struct
{
  GObject *object;
  ChildKind kind;
  guint position;
} ChildData;

static void
sit_inspector_window_init (SitInspectorWindow *iw)
{
  GIOExtensionPoint *extension_point;
  GList *l, *extensions;

  iw->objects = g_array_new (FALSE, FALSE, sizeof (ChildData));

  sit_widget_init_template (SIT_WIDGET (iw));

  g_object_bind_property_full (iw->object_details, "visible-child-name",
                               iw->object_start_stack, "visible-child-name",
                               G_BINDING_SYNC_CREATE,
                               translate_visible_child_name,
                               NULL,
                               iw,
                               NULL);

  sit_window_group_add_window (sit_window_group_new (), SIT_WINDOW (iw));

  extension_point = g_io_extension_point_lookup ("sit-inspector-page");
  extensions = g_io_extension_point_get_extensions (extension_point);

  for (l = extensions; l != NULL; l = l->next)
    {
      GIOExtension *extension = l->data;
      GType type;
      SitWidget *widget;
      const char *name;
      char *title;
      SitWidget *button;
      gboolean use_picker;

      type = g_io_extension_get_type (extension);

      widget = g_object_new (type, NULL);

      iw->extra_pages = g_list_prepend (iw->extra_pages, widget);

      name = g_io_extension_get_name (extension);
      g_object_get (widget, "title", &title, NULL);

      if (g_object_class_find_property (G_OBJECT_GET_CLASS (widget), "use-picker"))
        g_object_get (widget, "use-picker", &use_picker, NULL);
      else
        use_picker = FALSE;

      if (use_picker)
        {
          button = sit_button_new_from_icon_name ("find-location-symbolic");
          sit_widget_set_focus_on_click (button, FALSE);
          sit_widget_set_halign (button, SIT_ALIGN_START);
          sit_widget_set_valign (button, SIT_ALIGN_CENTER);
          g_signal_connect (button, "clicked",
                            G_CALLBACK (sit_inspector_on_inspect), iw);
        }
      else
        button = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);

      sit_stack_add_titled (SIT_STACK (iw->top_stack), widget, name, title);
      sit_stack_add_named (SIT_STACK (iw->button_stack), button, name);

      g_free (title);
    }
}

static void
sit_inspector_window_constructed (GObject *object)
{
  SitInspectorWindow *iw = SIT_INSPECTOR_WINDOW (object);

  G_OBJECT_CLASS (sit_inspector_window_parent_class)->constructed (object);

  g_object_set_data (G_OBJECT (iw->inspected_display), "-sit-inspector", iw);
  any_inspector_window_constructed = TRUE;

  sit_inspector_object_tree_set_display (SIT_INSPECTOR_OBJECT_TREE (iw->object_tree), iw->inspected_display);
  sit_inspector_css_editor_set_display (SIT_INSPECTOR_CSS_EDITOR (iw->css_editor), iw->inspected_display);
  sit_inspector_visual_set_display (SIT_INSPECTOR_VISUAL (iw->visual), iw->inspected_display);
  sit_inspector_general_set_display (SIT_INSPECTOR_GENERAL (iw->general), iw->inspected_display);
  sit_inspector_clipboard_set_display (SIT_INSPECTOR_CLIPBOARD (iw->clipboard), iw->inspected_display);
  sit_inspector_logs_set_display (SIT_INSPECTOR_LOGS (iw->logs), iw->inspected_display);
  sit_inspector_css_node_tree_set_display (SIT_INSPECTOR_CSS_NODE_TREE (iw->widget_css_node_tree), iw->inspected_display);
}

static void
sit_inspector_window_dispose (GObject *object)
{
  SitInspectorWindow *iw = SIT_INSPECTOR_WINDOW (object);

  g_object_set_data (G_OBJECT (iw->inspected_display), "-sit-inspector", NULL);

  g_clear_object (&iw->flash_overlay);
  g_clear_pointer (&iw->objects, g_array_unref);

  sit_widget_dispose_template (SIT_WIDGET (iw), SIT_TYPE_INSPECTOR_WINDOW);

  G_OBJECT_CLASS (sit_inspector_window_parent_class)->dispose (object);
}

static void
object_details_changed (SitWidget          *combo,
                        GParamSpec         *pspec,
                        SitInspectorWindow *iw)
{
  sit_stack_set_visible_child_name (SIT_STACK (iw->object_center_stack), "title");
}

static void
go_up_cb (SitWidget          *button,
          SitInspectorWindow *iw)
{
  if (iw->objects->len > 1)
    {
      sit_inspector_window_pop_object (iw);
      return;
    }
  else if (iw->objects->len > 0)
    {
      ChildData *data = &g_array_index (iw->objects, ChildData, 0);
      SitWidget *widget = (SitWidget *)data->object;
      if (SIT_IS_WIDGET (widget) && sit_widget_get_parent (widget))
        {
          GObject *obj = G_OBJECT (sit_widget_get_parent (widget));
          sit_inspector_window_replace_object (iw, obj, CHILD_KIND_WIDGET, 0);
          return;
        }
    }

  sit_widget_error_bell (SIT_WIDGET (iw));
}

static void
go_down_cb (SitWidget          *button,
            SitInspectorWindow *iw)
{
  ChildData *data;
  GObject *object;

  if (iw->objects->len < 1)
    {
      sit_widget_error_bell (SIT_WIDGET (iw));
      return;
    }

  data = &g_array_index (iw->objects, ChildData, iw->objects->len - 1);
  object = data->object;

  if (SIT_IS_WIDGET (object))
    {
      SitWidget *child = sit_widget_get_first_child (SIT_WIDGET (object));

      if (child)
        {
          sit_inspector_window_push_object (iw, G_OBJECT (child), CHILD_KIND_WIDGET, 0);
          return;
        }
    }
  else if (G_IS_LIST_MODEL (object))
    {
      GObject *item = g_list_model_get_item (G_LIST_MODEL (object), 0);
      if (item)
        {
          sit_inspector_window_push_object (iw, item, CHILD_KIND_LISTITEM, 0);
          g_object_unref (item);
          return;
        }
    }

  sit_widget_error_bell (SIT_WIDGET (iw));
}

static void
go_previous_cb (SitWidget          *button,
                SitInspectorWindow *iw)
{
  ChildData *data;
  GObject *object;
  GObject *parent;

  if (iw->objects->len < 1)
    {
      sit_widget_error_bell (SIT_WIDGET (iw));
      return;
    }

  if (iw->objects->len > 1)
    {
      data = &g_array_index (iw->objects, ChildData, iw->objects->len - 2);
      parent = data->object;
    }
  else
    parent = NULL;

  data = &g_array_index (iw->objects, ChildData, iw->objects->len - 1);
  object = data->object;

  switch (data->kind)
    {
    case CHILD_KIND_WIDGET:
      {
        SitWidget *sibling = sit_widget_get_prev_sibling (SIT_WIDGET (object));
        if (sibling)
          {
            sit_inspector_window_replace_object (iw, (GObject*)sibling, CHILD_KIND_WIDGET, 0);
            return;
          }
      }
      break;

    case CHILD_KIND_LISTITEM:
      {
        GObject *item;

        if (parent && data->position > 0)
          item = g_list_model_get_item (G_LIST_MODEL (parent), data->position - 1);
        else
          item = NULL;

        if (item)
          {
            sit_inspector_window_replace_object (iw, item, CHILD_KIND_LISTITEM, data->position - 1);
            g_object_unref (item);
            return;
          }
      }
      break;

    case CHILD_KIND_CONTROLLER:
    case CHILD_KIND_PROPERTY:
    case CHILD_KIND_OTHER:
    default: ;
    }

  sit_widget_error_bell (SIT_WIDGET (iw));
}

static void
go_next_cb (SitWidget          *button,
            SitInspectorWindow *iw)
{
  ChildData *data;
  GObject *object;
  GObject *parent;

  if (iw->objects->len < 1)
    {
      sit_widget_error_bell (SIT_WIDGET (iw));
      return;
    }

  if (iw->objects->len > 1)
    {
      data = &g_array_index (iw->objects, ChildData, iw->objects->len - 2);
      parent = data->object;
    }
  else
    parent = NULL;

  data = &g_array_index (iw->objects, ChildData, iw->objects->len - 1);
  object = data->object;

  switch (data->kind)
    {
    case CHILD_KIND_WIDGET:
      {
        SitWidget *sibling = sit_widget_get_next_sibling (SIT_WIDGET (object));
        if (sibling)
          {
            sit_inspector_window_replace_object (iw, (GObject*)sibling, CHILD_KIND_WIDGET, 0);
            return;
          }
      }
      break;

    case CHILD_KIND_LISTITEM:
      {
        GObject *item;

        if (parent &&
            data->position + 1 < g_list_model_get_n_items (G_LIST_MODEL (parent)))
          item = g_list_model_get_item (G_LIST_MODEL (parent), data->position + 1);
        else
          item = NULL;

        if (item)
          {
            sit_inspector_window_replace_object (iw, item, CHILD_KIND_LISTITEM, data->position + 1);
            g_object_unref (item);
            return;
          }
      }
      break;

    case CHILD_KIND_CONTROLLER:
    case CHILD_KIND_PROPERTY:
    case CHILD_KIND_OTHER:
    default: ;
    }

  sit_widget_error_bell (SIT_WIDGET (iw));
}

static void
sit_inspector_window_realize (SitWidget *widget)
{
  SitRenderer *renderer;
  SitCssProvider *provider;

  SIT_WIDGET_CLASS (sit_inspector_window_parent_class)->realize (widget);

  renderer = sit_native_get_renderer (SIT_NATIVE (widget));
  sit_renderer_set_debug_flags (renderer, 0);

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_resource (provider, "/org/sinty/sit/inspector/inspector.css");
  sit_style_context_add_provider_for_display (sit_widget_get_display (widget),
                                              SIT_STYLE_PROVIDER (provider),
                                              800);
  g_object_unref (provider);
}

static void
sit_inspector_window_set_property (GObject      *object,
                                   guint         prop_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)
{
  SitInspectorWindow *iw = SIT_INSPECTOR_WINDOW (object);

  switch (prop_id)
    {
    case PROP_INSPECTED_DISPLAY:
      iw->inspected_display = g_value_get_object (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_inspector_window_get_property (GObject    *object,
                                   guint       prop_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  SitInspectorWindow *iw = SIT_INSPECTOR_WINDOW (object);

  switch (prop_id)
    {
    case PROP_INSPECTED_DISPLAY:
      g_value_set_object (value, iw->inspected_display);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static gboolean
sit_inspector_window_enable_debugging (SitWindow *window,
                                       gboolean   toggle)
{
  return FALSE;
}

static void
force_one_full_redraw (SitWidget *w)
{
  sit_widget_queue_draw (w);
  for (w = sit_widget_get_first_child (w); w; w = sit_widget_get_next_sibling (w))
    force_one_full_redraw (w);
}

static void
force_full_redraw (SitInspectorWindow *window)
{
  GListModel *toplevels;

  toplevels = sit_window_get_toplevels ();
  for (unsigned int i = 0; i < g_list_model_get_n_items (toplevels); i++)
    {
      SitWidget *w = SIT_WIDGET (g_list_model_get_item (toplevels, i));

      if (sit_widget_get_display (w) == window->inspected_display)
        force_one_full_redraw (w);

      g_object_unref (w);
    }
}

static void
sit_inspector_window_class_init (SitInspectorWindowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  SitWindowClass *window_class = SIT_WINDOW_CLASS (klass);

  object_class->constructed = sit_inspector_window_constructed;
  object_class->dispose = sit_inspector_window_dispose;
  object_class->set_property = sit_inspector_window_set_property;
  object_class->get_property = sit_inspector_window_get_property;

  widget_class->realize = sit_inspector_window_realize;

  window_class->enable_debugging = sit_inspector_window_enable_debugging;

  properties[PROP_INSPECTED_DISPLAY] =
      g_param_spec_object ("inspected-display", NULL, NULL,
                           SIT_TYPE_DISPLAY,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

  signals[EVENT] = g_signal_new (g_intern_static_string ("event"),
                                 G_OBJECT_CLASS_TYPE (object_class),
                                 G_SIGNAL_RUN_LAST,
                                 0,
                                 g_signal_accumulator_true_handled,
                                 NULL,
                                 _sit_display_marshal_BOOLEAN__POINTER,
                                 G_TYPE_BOOLEAN,
                                 1,
                                 SIT_TYPE_EVENT);
  g_signal_set_va_marshaller (signals[EVENT],
                              G_OBJECT_CLASS_TYPE (object_class),
                              _sit_display_marshal_BOOLEAN__POINTERv);

  sit_widget_class_set_template_from_resource (widget_class, "/org/sinty/sit/inspector/window.ui");

  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, top_stack);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, button_stack);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, object_stack);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, object_tree);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, object_details);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, object_start_stack);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, object_center_stack);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, object_buttons);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, object_details_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, select_object);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, prop_list);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, layout_prop_list);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, widget_css_node_tree);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, widget_recorder);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, object_title);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, size_groups);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, tree_data);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, list_data);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, actions);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, shortcuts);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, menu);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, misc_info);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, controllers);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, magnifier);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, a11y);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, sidebar_revealer);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, css_editor);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, visual);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, general);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, clipboard);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, logs);

  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, go_up_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, go_down_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, go_previous_button);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, list_position_label);
  sit_widget_class_bind_template_child (widget_class, SitInspectorWindow, go_next_button);

  sit_widget_class_bind_template_callback (widget_class, sit_inspector_on_inspect);
  sit_widget_class_bind_template_callback (widget_class, on_object_activated);
  sit_widget_class_bind_template_callback (widget_class, on_object_selected);
  sit_widget_class_bind_template_callback (widget_class, open_object_details);
  sit_widget_class_bind_template_callback (widget_class, close_object_details);
  sit_widget_class_bind_template_callback (widget_class, object_details_changed);
  sit_widget_class_bind_template_callback (widget_class, notify_node);
  sit_widget_class_bind_template_callback (widget_class, go_previous_cb);
  sit_widget_class_bind_template_callback (widget_class, go_up_cb);
  sit_widget_class_bind_template_callback (widget_class, go_down_cb);
  sit_widget_class_bind_template_callback (widget_class, go_next_cb);
  sit_widget_class_bind_template_callback (widget_class, force_full_redraw);
}

static SitDisplay *
get_inspector_display (void)
{
  SitDisplay *display;
  const char *name;

  name = g_getenv ("SIT_INSPECTOR_DISPLAY");
  display = sit_display_open (name);

  if (display)
    g_debug ("Using display %s for SitInspector", name);
  else
    g_message ("Failed to open display %s", name);

  if (!display)
    {
      display = sit_display_open (NULL);
      if (display)
        g_debug ("Using default display for SitInspector");
      else
        g_message ("Failed to open separate connection to default display");
    }


  if (display)
    {
      name = g_getenv ("SIT_INSPECTOR_RENDERER");

      g_object_set_data_full (G_OBJECT (display), "sit-renderer",
                              g_strdup (name), g_free);
    }

  if (!display)
    display = sit_display_get_default ();

  if (display == sit_display_get_default ())
    g_message ("Using default display for SitInspector; expect some spillover");

  return display;
}

static SitInspectorWindow *
sit_inspector_window_new (SitDisplay *display)
{
  SitInspectorWindow *iw;

  iw = g_object_new (SIT_TYPE_INSPECTOR_WINDOW,
                     "display", get_inspector_display (),
                     "inspected-display", display,
                     NULL);

  return iw;
}

SitWidget *
sit_inspector_window_get (SitDisplay *display)
{
  SitWidget *iw;

  sit_inspector_init ();

  iw = SIT_WIDGET (g_object_get_data (G_OBJECT (display), "-sit-inspector"));

  if (!iw)
    iw = SIT_WIDGET (sit_inspector_window_new (display));

  return iw;
}

void
sit_inspector_window_add_overlay (SitInspectorWindow  *iw,
                                  SitInspectorOverlay *overlay)
{
  iw->overlays = g_list_prepend (iw->overlays, g_object_ref (overlay));

  sit_inspector_overlay_queue_draw (overlay);
}

void
sit_inspector_window_remove_overlay (SitInspectorWindow  *iw,
                                     SitInspectorOverlay *overlay)
{
  GList *item;

  item = g_list_find (iw->overlays, overlay);
  if (item == NULL)
    return;

  sit_inspector_overlay_queue_draw (overlay);

  iw->overlays = g_list_delete_link (iw->overlays, item);
  g_object_unref (overlay);
}

static SitInspectorWindow *
sit_inspector_window_get_for_display (SitDisplay *display)
{
  return g_object_get_data (G_OBJECT (display), "-sit-inspector");
}

SitRenderNode *
sit_inspector_prepare_render (SitWidget            *widget,
                              SitRenderer          *renderer,
                              SitSurface           *surface,
                              const cairo_region_t *region,
                              SitRenderNode        *root,
                              SitRenderNode        *widget_node)
{
  SitInspectorWindow *iw;

  iw = sit_inspector_window_get_for_display (sit_widget_get_display (widget));
  if (iw == NULL)
    return root;

  /* sanity check for single-display SIT backends */
  if (SIT_WIDGET (iw) == widget)
    return root;

  sit_inspector_recorder_record_render (SIT_INSPECTOR_RECORDER (iw->widget_recorder),
                                        widget,
                                        renderer,
                                        surface,
                                        region,
                                        root);

  if (iw->overlays)
    {
      SitSnapshot *snapshot;
      GList *l;
      double native_x, native_y;

      snapshot = sit_snapshot_new ();
      sit_snapshot_append_node (snapshot, root);

      sit_native_get_surface_transform (SIT_NATIVE (widget), &native_x, &native_y);

      sit_snapshot_save (snapshot);
      sit_snapshot_translate (snapshot, &(graphene_point_t) { native_x, native_y });

      for (l = iw->overlays; l; l = l->next)
        {
          sit_inspector_overlay_snapshot (l->data, snapshot, widget_node, widget);
        }

      sit_snapshot_restore (snapshot);

      sit_render_node_unref (root);
      root = sit_snapshot_free_to_node (snapshot);
    }

  return root;
}

gboolean
sit_inspector_is_recording (SitWidget *widget)
{
  SitInspectorWindow *iw;

  if (!any_inspector_window_constructed)
    return FALSE;

  iw = sit_inspector_window_get_for_display (sit_widget_get_display (widget));
  if (iw == NULL)
    return FALSE;

  /* sanity check for single-display SIT backends */
  if (SIT_WIDGET (iw) == widget)
    return FALSE;

  return sit_inspector_recorder_is_recording (SIT_INSPECTOR_RECORDER (iw->widget_recorder));
}

gboolean
sit_inspector_handle_event (SitEvent *event)
{
  SitInspectorWindow *iw;
  gboolean handled = FALSE;

  if (!any_inspector_window_constructed)
    return FALSE;

  iw = sit_inspector_window_get_for_display (sit_event_get_display (event));
  if (iw == NULL)
    return FALSE;

  if (SIT_IS_EVENT_TYPE (event, SIT_KEY_PRESS))
    {
      SitInspectorRecorder *recorder = SIT_INSPECTOR_RECORDER (iw->widget_recorder);

      if (sit_key_event_matches (event, SIT_KEY_r, SIT_SUPER_MASK) == SIT_KEY_MATCH_EXACT)
        {
          gboolean recording = sit_inspector_recorder_is_recording (recorder);

          sit_inspector_recorder_set_recording (recorder, !recording);
          return TRUE;
        }
      else if (sit_key_event_matches (event, SIT_KEY_c, SIT_SUPER_MASK) == SIT_KEY_MATCH_EXACT)
        {
          sit_inspector_recorder_record_single_frame (recorder, FALSE);
          return TRUE;
        }
      else if (sit_key_event_matches (event, SIT_KEY_f, SIT_SUPER_MASK) == SIT_KEY_MATCH_EXACT)
        {
          sit_inspector_recorder_record_single_frame (recorder, TRUE);
          return TRUE;
        }
    }

  sit_inspector_recorder_record_event (SIT_INSPECTOR_RECORDER (iw->widget_recorder),
                                       sit_get_event_widget (event),
                                       event);

  g_signal_emit (iw, signals[EVENT], 0, event, &handled);

  return handled;
}

void
sit_inspector_trace_event (SitEvent            *event,
                           SitPropagationPhase  phase,
                           SitWidget           *widget,
                           SitEventController  *controller,
                           SitWidget           *target,
                           gboolean             handled)
{
  SitInspectorWindow *iw;

  if (!any_inspector_window_constructed)
    return;

  iw = sit_inspector_window_get_for_display (sit_event_get_display (event));
  if (iw == NULL)
    return;

  sit_inspector_recorder_trace_event (SIT_INSPECTOR_RECORDER (iw->widget_recorder),
                                      event, phase, widget, controller, target, handled);
}

SitDisplay *
sit_inspector_window_get_inspected_display (SitInspectorWindow *iw)
{
  return iw->inspected_display;
}

static void
update_go_button (SitWidget  *button,
                  gboolean    enabled,
                  const char *tooltip)
{
  sit_widget_set_sensitive (button, enabled);
  sit_widget_set_tooltip_text (button, tooltip);
}

static void
update_go_buttons (SitInspectorWindow *iw)
{
  GObject *parent;
  GObject *object;
  ChildKind kind;
  guint position;

  if (iw->objects->len > 1)
    {
      ChildData *data = &g_array_index (iw->objects, ChildData, iw->objects->len - 2);
      parent = data->object;
    }
  else
    {
      parent = NULL;
    }

  if (iw->objects->len > 0)
    {
      ChildData *data = &g_array_index (iw->objects, ChildData, iw->objects->len - 1);
      object = data->object;
      kind = data->kind;
      position = data->position;
    }
  else
    {
      object = NULL;
      kind = CHILD_KIND_OTHER;
      position = 0;
    }

  if (parent)
    {
      char *text;
      text = g_strdup_printf ("Go to %s", G_OBJECT_TYPE_NAME (parent));
      update_go_button (iw->go_up_button, TRUE, text);
      g_free (text);
    }
  else
    {
      update_go_button (iw->go_up_button, SIT_IS_WIDGET (object) && !SIT_IS_ROOT (object), "Parent widget");
    }

  switch (kind)
    {
    case CHILD_KIND_WIDGET:
      update_go_button (iw->go_down_button,
                        SIT_IS_WIDGET (object) &&sit_widget_get_first_child (SIT_WIDGET (object)) != NULL,
                        "First child");
      update_go_button (iw->go_previous_button,
                        SIT_IS_WIDGET (object) && sit_widget_get_prev_sibling (SIT_WIDGET (object)) != NULL,
                        "Previous sibling");
      update_go_button (iw->go_next_button,
                        SIT_IS_WIDGET (object) && sit_widget_get_next_sibling (SIT_WIDGET (object)) != NULL,
                        "Next sibling");
      sit_widget_set_visible (iw->list_position_label, FALSE);
      break;
    case CHILD_KIND_LISTITEM:
      update_go_button (iw->go_down_button, FALSE, NULL);
      update_go_button (iw->go_previous_button, position > 0, "Previous list item");
      update_go_button (iw->go_next_button, position + 1 < g_list_model_get_n_items (G_LIST_MODEL (parent)), "Next list item");
      {
        char *text = g_strdup_printf ("%u", position);
        sit_label_set_label (SIT_LABEL (iw->list_position_label), text);
        g_free (text);
        sit_widget_set_visible (iw->list_position_label, TRUE);
      }
      break;
    case CHILD_KIND_PROPERTY:
    case CHILD_KIND_CONTROLLER:
    case CHILD_KIND_OTHER:
      update_go_button (iw->go_down_button, FALSE, NULL);
      update_go_button (iw->go_previous_button, FALSE, NULL);
      update_go_button (iw->go_next_button, FALSE, NULL);
      sit_widget_set_visible (iw->list_position_label, FALSE);
      break;
    default:
      g_assert_not_reached ();
      break;
    }
}

static void
show_object_details (SitInspectorWindow *iw,
                     GObject            *object,
                     const char         *tab)
{
  set_selected_object (iw, object);

  if (tab)
    sit_stack_set_visible_child_name (SIT_STACK (iw->object_details), tab);
  if (!sit_stack_get_visible_child_name (SIT_STACK (iw->object_details)))
    sit_stack_set_visible_child_name (SIT_STACK (iw->object_details), "properties");

  sit_stack_set_visible_child_name (SIT_STACK (iw->object_stack), "object-details");
  sit_stack_set_visible_child_name (SIT_STACK (iw->object_buttons), "details");
}

void
sit_inspector_window_push_object (SitInspectorWindow *iw,
                                  GObject            *object,
                                  ChildKind           kind,
                                  guint               position)
{
  ChildData data;

  data.kind = kind;
  data.object = object;
  data.position = position;
  g_array_append_val (iw->objects, data);
  show_object_details (iw, object, "properties");
  update_go_buttons (iw);
}

void
sit_inspector_window_pop_object (SitInspectorWindow *iw)
{
  ChildData *data;
  const char *tabs[] = {
    "properties",
    "controllers",
    "properties",
    "list-data",
    "misc",
  };
  const char *tab;

  if (iw->objects->len < 2)
    {
      sit_widget_error_bell (SIT_WIDGET (iw));
      return;
    }

  data = &g_array_index (iw->objects, ChildData, iw->objects->len - 1);
  tab = tabs[data->kind];
  g_array_remove_index (iw->objects, iw->objects->len - 1);
  data = &g_array_index (iw->objects, ChildData, iw->objects->len - 1);
  show_object_details (iw, data->object, tab);
  update_go_buttons (iw);
}

void
sit_inspector_window_replace_object (SitInspectorWindow *iw,
                                     GObject            *object,
                                     ChildKind           kind,
                                     guint               position)
{
  ChildData *data;

  data = &g_array_index (iw->objects, ChildData, iw->objects->len - 1);
  g_assert (data->kind == kind);
  data->object = object;
  data->position = position;
  show_object_details (iw, object, NULL);
  update_go_buttons (iw);
}

void
sit_inspector_window_set_object (SitInspectorWindow *iw,
                                 GObject            *object,
                                 ChildKind           kind,
                                 guint               position)
{
  g_array_set_size (iw->objects, 0);
  sit_inspector_window_push_object (iw, object, kind, position);
  update_go_buttons (iw);
}

void
sit_inspector_add_profile_node (SitDisplay    *display,
                                SitRenderNode *node,
                                SitRenderNode *profile_node)
{
  SitInspectorWindow *iw;

  if (!any_inspector_window_constructed)
    return;

  iw = sit_inspector_window_get_for_display (display);
  if (iw == NULL)
    return;

  sit_inspector_recorder_add_profile_node (SIT_INSPECTOR_RECORDER (iw->widget_recorder),
                                           node,
                                           profile_node);
}

// vim: set et sw=2 ts=2:
