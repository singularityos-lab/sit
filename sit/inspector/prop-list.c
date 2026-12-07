/*
 * Copyright (c) 2008-2009  Christian Hammond
 * Copyright (c) 2008-2009  David Trowbridge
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

#include "prop-list.h"

#include "prop-editor.h"

#include "sitpopover.h"
#include "sitsearchentry.h"
#include "sitlabel.h"
#include "sitmain.h"
#include "sitstack.h"
#include "siteventcontrollerkey.h"
#include "sitlayoutmanager.h"
#include "sitsizegroup.h"
#include "sitroot.h"
#include "prop-holder.h"
#include "window.h"

enum
{
  PROP_0,
  PROP_SEARCH_ENTRY
};

struct _SitInspectorPropListPrivate
{
  GObject *object;
  gulong notify_handler_id;
  SitWidget *search_entry;
  SitWidget *search_stack;
  SitWidget *list;
  SitStringFilter *filter;
  SitColumnViewColumn *name;
  SitColumnViewColumn *type;
  SitColumnViewColumn *origin;
};

G_DEFINE_TYPE_WITH_PRIVATE (SitInspectorPropList, sit_inspector_prop_list, SIT_TYPE_BOX)

static void
search_close_clicked (SitWidget            *button,
                      SitInspectorPropList *pl)
{
  sit_editable_set_text (SIT_EDITABLE (pl->priv->search_entry), "");
  sit_stack_set_visible_child_name (SIT_STACK (pl->priv->search_stack), "title");
}

static void
show_search_entry (SitInspectorPropList *pl)
{
  sit_stack_set_visible_child (SIT_STACK (pl->priv->search_stack),
                               pl->priv->search_entry);
}

static char *
holder_prop (gpointer item)
{
  GParamSpec *prop = prop_holder_get_pspec (PROP_HOLDER (item));

  return g_strdup (prop->name);
}

static char *
holder_type (gpointer item)
{
  GParamSpec *prop = prop_holder_get_pspec (PROP_HOLDER (item));

  return g_strdup (g_type_name (prop->value_type));
}

static char *
holder_origin (gpointer item)
{
  GParamSpec *prop = prop_holder_get_pspec (PROP_HOLDER (item));

  return g_strdup (g_type_name (prop->owner_type));
}

static void
sit_inspector_prop_list_init (SitInspectorPropList *pl)
{
  SitSorter *sorter;

  pl->priv = sit_inspector_prop_list_get_instance_private (pl);
  sit_widget_init_template (SIT_WIDGET (pl));
  pl->priv->filter = sit_string_filter_new (NULL);
  sit_string_filter_set_match_mode (pl->priv->filter, SIT_STRING_FILTER_MATCH_MODE_SUBSTRING);

  sorter = SIT_SORTER (sit_string_sorter_new (sit_cclosure_expression_new (G_TYPE_STRING, NULL,
                                                               0, NULL,
                                                               (GCallback)holder_prop,
                                                               NULL, NULL)));
 
  sit_string_filter_set_expression (pl->priv->filter,
                                    sit_string_sorter_get_expression (SIT_STRING_SORTER (sorter)));

  sit_column_view_column_set_sorter (pl->priv->name, sorter);
  g_object_unref (sorter);

  sorter = SIT_SORTER (sit_string_sorter_new (sit_cclosure_expression_new (G_TYPE_STRING, NULL,
                                                               0, NULL,
                                                               (GCallback)holder_type,
                                                               NULL, NULL)));

  sit_column_view_column_set_sorter (pl->priv->type, sorter);
  g_object_unref (sorter);

  sorter = SIT_SORTER (sit_string_sorter_new (sit_cclosure_expression_new (G_TYPE_STRING, NULL,
                                                               0, NULL,
                                                               (GCallback)holder_origin,
                                                               NULL, NULL)));

  sit_column_view_column_set_sorter (pl->priv->origin, sorter);
  g_object_unref (sorter);
}

static void
get_property (GObject    *object,
              guint       param_id,
              GValue     *value,
              GParamSpec *pspec)
{
  SitInspectorPropList *pl = SIT_INSPECTOR_PROP_LIST (object);

  switch (param_id)
    {
      case PROP_SEARCH_ENTRY:
        g_value_take_object (value, pl->priv->search_entry);
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
        break;
    }
}

static void
set_property (GObject      *object,
              guint         param_id,
              const GValue *value,
              GParamSpec   *pspec)
{
  SitInspectorPropList *pl = SIT_INSPECTOR_PROP_LIST (object);

  switch (param_id)
    {
      case PROP_SEARCH_ENTRY:
        pl->priv->search_entry = g_value_get_object (value);
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
        break;
    }
}

static void
show_object (SitInspectorPropEditor *editor,
             GObject                *object,
             const char             *name,
             const char             *tab,
             SitInspectorPropList   *pl)
{
  SitInspectorWindow *iw;

  iw = SIT_INSPECTOR_WINDOW (sit_widget_get_ancestor (SIT_WIDGET (pl), SIT_TYPE_INSPECTOR_WINDOW));
  sit_inspector_window_push_object (iw, object, CHILD_KIND_PROPERTY, 0);
}


static void cleanup_object (SitInspectorPropList *pl);

static void
finalize (GObject *object)
{
  SitInspectorPropList *pl = SIT_INSPECTOR_PROP_LIST (object);

  cleanup_object (pl);

  G_OBJECT_CLASS (sit_inspector_prop_list_parent_class)->finalize (object);
}

static void
update_filter (SitInspectorPropList *pl,
               SitSearchEntry *entry)
{
  const char *text;

  text = sit_editable_get_text (SIT_EDITABLE (entry));
  sit_string_filter_set_search (pl->priv->filter, text);
}

static void
constructed (GObject *object)
{
  SitInspectorPropList *pl = SIT_INSPECTOR_PROP_LIST (object);

  pl->priv->search_stack = sit_widget_get_parent (pl->priv->search_entry);

  g_signal_connect (pl->priv->search_entry, "stop-search",
                    G_CALLBACK (search_close_clicked), pl);

  g_signal_connect_swapped (pl->priv->search_entry, "search-started",
                            G_CALLBACK (show_search_entry), pl);
  g_signal_connect_swapped (pl->priv->search_entry, "search-changed",
                            G_CALLBACK (update_filter), pl);
}

static void
update_key_capture (SitInspectorPropList *pl)
{
  SitWidget *capture_widget;

  if (sit_widget_get_mapped (SIT_WIDGET (pl)))
    {
      SitWidget *toplevel;
      SitWidget *focus;

      toplevel = SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (pl)));
      focus = sit_root_get_focus (SIT_ROOT (toplevel));

      if (SIT_IS_EDITABLE (focus) &&
          sit_widget_is_ancestor (focus, pl->priv->list))
        capture_widget = NULL;
      else
        capture_widget = toplevel;
    }
  else
    capture_widget = NULL;

  sit_search_entry_set_key_capture_widget (SIT_SEARCH_ENTRY (pl->priv->search_entry),
                                           capture_widget);
}

static void
map (SitWidget *widget)
{
  SIT_WIDGET_CLASS (sit_inspector_prop_list_parent_class)->map (widget);

  update_key_capture (SIT_INSPECTOR_PROP_LIST (widget));
}

static void
unmap (SitWidget *widget)
{
  SIT_WIDGET_CLASS (sit_inspector_prop_list_parent_class)->unmap (widget);

  update_key_capture (SIT_INSPECTOR_PROP_LIST (widget));
}

static void
root (SitWidget *widget)
{
  SIT_WIDGET_CLASS (sit_inspector_prop_list_parent_class)->root (widget);

  g_signal_connect_swapped (sit_widget_get_root (widget), "notify::focus-widget",
                            G_CALLBACK (update_key_capture), widget);
}

static void
unroot (SitWidget *widget)
{
  g_signal_handlers_disconnect_by_func (sit_widget_get_root (widget),
                                        update_key_capture, widget);

  SIT_WIDGET_CLASS (sit_inspector_prop_list_parent_class)->unroot (widget);
}

static void
setup_name_cb (SitSignalListItemFactory *factory,
               SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_list_item_set_child (list_item, label);
  sit_widget_add_css_class (label, "cell");
}

static void
bind_name_cb (SitSignalListItemFactory *factory,
              SitListItem              *list_item)
{
  GObject *item;
  SitWidget *label;

  item = sit_list_item_get_item (list_item);
  label = sit_list_item_get_child (list_item);

  sit_label_set_label (SIT_LABEL (label), prop_holder_get_name (PROP_HOLDER (item)));
}

static void
setup_type_cb (SitSignalListItemFactory *factory,
               SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_list_item_set_child (list_item, label);
  sit_widget_add_css_class (label, "cell");
}

static void
bind_type_cb (SitSignalListItemFactory *factory,
              SitListItem              *list_item)
{
  GObject *item;
  SitWidget *label;
  GParamSpec *prop;
  const char *type;

  item = sit_list_item_get_item (list_item);
  label = sit_list_item_get_child (list_item);

  prop = prop_holder_get_pspec (PROP_HOLDER (item));
  type = g_type_name (G_PARAM_SPEC_VALUE_TYPE (prop));

  sit_label_set_label (SIT_LABEL (label), type);
}

static void
setup_origin_cb (SitSignalListItemFactory *factory,
                 SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_list_item_set_child (list_item, label);
  sit_widget_add_css_class (label, "cell");
}

static void
bind_origin_cb (SitSignalListItemFactory *factory,
                SitListItem              *list_item)
{
  GObject *item;
  SitWidget *label;
  GParamSpec *prop;
  const char *origin;

  item = sit_list_item_get_item (list_item);
  label = sit_list_item_get_child (list_item);

  prop = prop_holder_get_pspec (PROP_HOLDER (item));
  origin = g_type_name (prop->owner_type);

  sit_label_set_label (SIT_LABEL (label), origin);
}

static void
setup_value_cb (SitSignalListItemFactory *factory,
                SitListItem              *list_item,
                gpointer                  data)
{
  SitWidget *widget;

  widget = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (widget, "cell");
  sit_list_item_set_child (list_item, widget);
}

static void
bind_value_cb (SitSignalListItemFactory *factory,
               SitListItem              *list_item,
               gpointer                  data)
{
  GObject *item;
  SitWidget *editor;
  SitWidget *widget;
  GObject *object;
  const char *name;

  item = sit_list_item_get_item (list_item);

  object = prop_holder_get_object (PROP_HOLDER (item));
  name = prop_holder_get_name (PROP_HOLDER (item));

  editor = sit_inspector_prop_editor_new (object, name, NULL);
  g_signal_connect (editor, "show-object", G_CALLBACK (show_object), data);
  widget = sit_list_item_get_child (list_item);
  sit_box_append (SIT_BOX (widget), editor);
}

static void
unbind_value_cb (SitSignalListItemFactory *factory,
                 SitListItem              *list_item,
                 gpointer                  data)
{
  SitWidget *widget;

  widget = sit_list_item_get_child (list_item);
  sit_box_remove (SIT_BOX (widget), sit_widget_get_first_child (widget));
}

static void
sit_inspector_prop_list_class_init (SitInspectorPropListClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = finalize;
  object_class->get_property = get_property;
  object_class->set_property = set_property;
  object_class->constructed = constructed;

  widget_class->map = map;
  widget_class->unmap = unmap;
  widget_class->root = root;
  widget_class->unroot = unroot;

  g_object_class_install_property (object_class, PROP_SEARCH_ENTRY,
      g_param_spec_object ("search-entry", NULL, NULL,
                           SIT_TYPE_WIDGET, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/prop-list.ui");
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorPropList, list);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorPropList, name);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorPropList, type);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorPropList, origin);
  sit_widget_class_bind_template_callback (widget_class, setup_name_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_name_cb);
  sit_widget_class_bind_template_callback (widget_class, setup_type_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_type_cb);
  sit_widget_class_bind_template_callback (widget_class, setup_origin_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_origin_cb);
  sit_widget_class_bind_template_callback (widget_class, setup_value_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_value_cb);
  sit_widget_class_bind_template_callback (widget_class, unbind_value_cb);
}

/* Like g_strdup_value_contents, but keeps the type name separate */
void
strdup_value_contents (const GValue  *value,
                       char         **contents,
                       char         **type)
{
  const char *src;

  if (G_VALUE_HOLDS_STRING (value))
    {
      src = g_value_get_string (value);

      *type = g_strdup ("char*");

      if (!src)
        {
          *contents = g_strdup ("NULL");
        }
      else
        {
          char *s = g_strescape (src, NULL);
          *contents = g_strdup_printf ("\"%s\"", s);
          g_free (s);
        }
    }
  else if (g_value_type_transformable (G_VALUE_TYPE (value), G_TYPE_STRING))
    {
      GValue tmp_value = G_VALUE_INIT;

      *type = g_strdup (g_type_name (G_VALUE_TYPE (value)));

      g_value_init (&tmp_value, G_TYPE_STRING);
      g_value_transform (value, &tmp_value);
      src = g_value_get_string (&tmp_value);
      if (!src)
        *contents = g_strdup ("NULL");
      else
        *contents = g_strescape (src, NULL);
      g_value_unset (&tmp_value);
    }
  else if (g_value_fits_pointer (value))
    {
      gpointer p = g_value_peek_pointer (value);

      if (!p)
        {
          *type = g_strdup (g_type_name (G_VALUE_TYPE (value)));
          *contents = g_strdup ("NULL");
        }
      else if (G_VALUE_HOLDS_OBJECT (value))
        {
          *type = g_strdup (G_OBJECT_TYPE_NAME (p));
          *contents = g_strdup_printf ("%p", p);
        }
      else if (G_VALUE_HOLDS_PARAM (value))
        {
          *type = g_strdup (G_PARAM_SPEC_TYPE_NAME (p));
          *contents = g_strdup_printf ("%p", p);
        }
      else if (G_VALUE_HOLDS (value, G_TYPE_STRV))
        {
          GStrv strv = g_value_get_boxed (value);
          GString *tmp = g_string_new ("[");

          while (*strv != NULL)
            {
              char *escaped = g_strescape (*strv, NULL);

              g_string_append_printf (tmp, "\"%s\"", escaped);
              g_free (escaped);

              if (*++strv != NULL)
                g_string_append (tmp, ", ");
            }

          g_string_append (tmp, "]");
          *type = g_strdup ("char**");
          *contents = g_string_free (tmp, FALSE);
        }
      else if (G_VALUE_HOLDS_BOXED (value))
        {
          *type = g_strdup (g_type_name (G_VALUE_TYPE (value)));
          *contents = g_strdup_printf ("%p", p);
        }
      else if (G_VALUE_HOLDS_POINTER (value))
        {
          *type = g_strdup ("gpointer");
          *contents = g_strdup_printf ("%p", p);
        }
      else
        {
          *type = g_strdup ("???");
          *contents = g_strdup ("???");
        }
    }
  else
    {
      *type = g_strdup ("???");
      *contents = g_strdup ("???");
    }
}

static void
cleanup_object (SitInspectorPropList *pl)
{
  if (pl->priv->object &&
      g_signal_handler_is_connected (pl->priv->object, pl->priv->notify_handler_id))
    g_signal_handler_disconnect (pl->priv->object, pl->priv->notify_handler_id);

  pl->priv->object = NULL;
  pl->priv->notify_handler_id = 0;
}

gboolean
sit_inspector_prop_list_set_object (SitInspectorPropList *pl,
                                    GObject              *object)
{
  GParamSpec **props;
  guint num_properties;
  guint i;
  GListStore *store;
  GListModel *list;
  GListModel *filtered;
  SitSortListModel *sorted;

  if (!object)
    return FALSE;

  if (pl->priv->object == object)
    return TRUE;

  cleanup_object (pl);

  sit_editable_set_text (SIT_EDITABLE (pl->priv->search_entry), "");
  sit_stack_set_visible_child_name (SIT_STACK (pl->priv->search_stack), "title");

  props = g_object_class_list_properties (G_OBJECT_GET_CLASS (object), &num_properties);

  pl->priv->object = object;

  store = g_list_store_new (PROP_TYPE_HOLDER);

  for (i = 0; i < num_properties; i++)
    {
      GParamSpec *prop = props[i];
      PropHolder *holder;

      if (! (prop->flags & G_PARAM_READABLE))
        continue;

      holder = prop_holder_new (object, prop);
      g_list_store_append (store, holder);
      g_object_unref (holder);
    }

  g_free (props);

  if (SIT_IS_WIDGET (object))
    g_signal_connect_object (object, "destroy", G_CALLBACK (cleanup_object), pl, G_CONNECT_SWAPPED);

  filtered = G_LIST_MODEL (sit_filter_list_model_new (G_LIST_MODEL (store), g_object_ref (SIT_FILTER (pl->priv->filter))));
  sorted = sit_sort_list_model_new (filtered, NULL);
  list = G_LIST_MODEL (sit_no_selection_new (G_LIST_MODEL (sorted)));

  sit_column_view_set_model (SIT_COLUMN_VIEW (pl->priv->list), SIT_SELECTION_MODEL (list));
  sit_sort_list_model_set_sorter (sorted, sit_column_view_get_sorter (SIT_COLUMN_VIEW (pl->priv->list)));
  sit_column_view_sort_by_column (SIT_COLUMN_VIEW (pl->priv->list), pl->priv->name, SIT_SORT_ASCENDING);

  sit_widget_set_visible (SIT_WIDGET (pl), TRUE);

  g_object_unref (list);

  return TRUE;
}

void
sit_inspector_prop_list_set_layout_child (SitInspectorPropList *pl,
                                          GObject              *object)
{
  SitWidget *stack;
  SitStackPage *page;
  SitWidget *parent;
  SitLayoutManager *layout_manager;
  SitLayoutChild *layout_child;

  stack = sit_widget_get_parent (SIT_WIDGET (pl));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (pl));
  g_object_set (page, "visible", FALSE, NULL);

  if (!SIT_IS_WIDGET (object))
    return;

  parent = sit_widget_get_parent (SIT_WIDGET (object));
  if (!parent)
    return;

  layout_manager = sit_widget_get_layout_manager (parent);
  if (!layout_manager)
    return;

  if (SIT_LAYOUT_MANAGER_GET_CLASS (layout_manager)->layout_child_type == G_TYPE_INVALID)
    return;

  layout_child = sit_layout_manager_get_layout_child (layout_manager, SIT_WIDGET (object));
  if (!layout_child)
    return;

  if (!sit_inspector_prop_list_set_object (pl, G_OBJECT (layout_child)))
    return;
  
  g_object_set (page, "visible", TRUE, NULL);
}

// vim: set et sw=2 ts=2:
