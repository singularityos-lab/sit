/*
 * Copyright (c) 2020 Red Hat, Inc.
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

#include "config.h"
#include <glib/gi18n-lib.h>

#include "a11y.h"
#include "window.h"

#include "sittypebuiltins.h"
#include "sitlabel.h"
#include "sitstack.h"
#include "sitbinlayout.h"
#include "sitaccessibleprivate.h"
#include "sitaccessibletext.h"
#include "sitaccessiblerange.h"
#include "sitaccessiblevalueprivate.h"
#include "sitatcontextprivate.h"
#include "sitcolumnview.h"
#include "sitsignallistitemfactory.h"
#include "sitlistitem.h"
#include "sitnoselection.h"
#include "sitfilterlistmodel.h"
#include "sitboolfilter.h"
#ifdef G_OS_UNIX
#include "a11y/sitatspicontextprivate.h"
#endif

typedef enum {
  STATE,
  PROPERTY,
  RELATION
} AttributeKind;

typedef struct _AccessibleAttribute AccessibleAttribute;
typedef struct _AccessibleAttributeClass AccessibleAttributeClass;

struct _AccessibleAttribute
{
  GObject parent_instance;
  AttributeKind kind;
  int attribute;
  char *name;
  gboolean is_default;
  SitAccessibleValue *value;
};

struct _AccessibleAttributeClass
{
  GObjectClass parent_class;
};

enum {
  PROP_KIND = 1,
  PROP_ATTRIBUTE,
  PROP_NAME,
  PROP_IS_DEFAULT,
  PROP_VALUE
};

static GType accessible_attribute_get_type (void);

G_DEFINE_TYPE (AccessibleAttribute, accessible_attribute, G_TYPE_OBJECT);

static void
accessible_attribute_init (AccessibleAttribute *object)
{
}

static void
accessible_attribute_finalize (GObject *object)
{
  AccessibleAttribute *self = (AccessibleAttribute *)object;

  g_free (self->name);
  sit_accessible_value_unref (self->value);

  G_OBJECT_CLASS (accessible_attribute_parent_class)->finalize (object);
}

static void
accessible_attribute_set_property (GObject      *object,
                                   guint         prop_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)
{
  AccessibleAttribute *self = (AccessibleAttribute *)object;

  switch (prop_id)
    {
    case PROP_KIND:
      self->kind = g_value_get_uint (value);
      break;

    case PROP_ATTRIBUTE:
      self->attribute = g_value_get_uint (value);
      break;

    case PROP_NAME:
      g_clear_pointer (&self->name, g_free);
      self->name = g_value_dup_string (value);
      break;

    case PROP_IS_DEFAULT:
      self->is_default = g_value_get_boolean (value);
      break;

    case PROP_VALUE:
      g_clear_pointer (&self->value, sit_accessible_value_unref);
      self->value = g_value_dup_boxed (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
accessible_attribute_get_property (GObject    *object,
                                   guint       prop_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  AccessibleAttribute *self = (AccessibleAttribute *)object;

  switch (prop_id)
    {
    case PROP_KIND:
      g_value_set_uint (value, self->kind);
      break;

    case PROP_ATTRIBUTE:
      g_value_set_uint (value, self->attribute);
      break;

    case PROP_NAME:
      g_value_set_string (value, self->name);
      break;

    case PROP_IS_DEFAULT:
      g_value_set_boolean (value, self->is_default);
      break;

    case PROP_VALUE:
      g_value_set_boxed (value, self->value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
accessible_attribute_class_init (AccessibleAttributeClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->finalize = accessible_attribute_finalize;
  object_class->set_property = accessible_attribute_set_property;
  object_class->get_property = accessible_attribute_get_property;

  g_object_class_install_property (object_class, PROP_KIND,
      g_param_spec_uint ("kind", NULL, NULL,
                         0, 2, 0,
                         G_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_ATTRIBUTE,
      g_param_spec_uint ("attribute", NULL, NULL,
                         0, G_MAXUINT, 0,
                         G_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_NAME,
      g_param_spec_string ("name", NULL, NULL,
                           NULL,
                           G_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_IS_DEFAULT,
      g_param_spec_boolean ("is-default", NULL, NULL,
                            FALSE,
                            G_PARAM_READWRITE));
  g_object_class_install_property (object_class, PROP_VALUE,
      g_param_spec_boxed ("value", NULL, NULL,
                          SIT_TYPE_ACCESSIBLE_VALUE,
                          G_PARAM_READWRITE));
}

struct _SitInspectorA11y
{
  SitWidget parent;

  GObject *object;

  SitWidget *box;
  SitWidget *role;
  SitWidget *name;
  SitWidget *description;
  SitWidget *bounds;
  SitWidget *path_label;
  SitWidget *path;
  SitWidget *interface_label;
  SitWidget *interface;
  SitWidget *attributes;
};

typedef struct _SitInspectorA11yClass
{
  SitWidgetClass parent_class;
} SitInspectorA11yClass;

G_DEFINE_TYPE (SitInspectorA11y, sit_inspector_a11y, SIT_TYPE_WIDGET)

static void
update_role (SitInspectorA11y *sl)
{
  SitAccessibleRole role;
  GEnumClass *eclass;
  GEnumValue *value;

  role = sit_accessible_get_accessible_role (SIT_ACCESSIBLE (sl->object));

  eclass = g_type_class_ref (SIT_TYPE_ACCESSIBLE_ROLE);
  value = g_enum_get_value (eclass, role);
  sit_label_set_label (SIT_LABEL (sl->role), value->value_nick);
  g_type_class_unref (eclass);
}

static void
update_name (SitInspectorA11y *sl)
{
  SitATContext *context;
  char *name;

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (sl->object));
  if (context == NULL)
    return;

  name = sit_at_context_get_name (context);
  sit_label_set_label (SIT_LABEL (sl->name), name);

  g_object_unref (context);
}

static void
update_description (SitInspectorA11y *sl)
{
  SitATContext *context;
  char *description;

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (sl->object));
  if (context == NULL)
    return;

  description = sit_at_context_get_description (context);
  sit_label_set_label (SIT_LABEL (sl->description), description);

  g_object_unref (context);
}

static void
update_path (SitInspectorA11y *sl)
{
#ifdef G_OS_UNIX
  const char *path = NULL;
  SitATContext *context;

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (sl->object));
  if (SIT_IS_AT_SPI_CONTEXT (context))
    {
      if (sit_at_context_is_realized (context))
        path = sit_at_spi_context_get_context_path (SIT_AT_SPI_CONTEXT (context));
      else
        path = "not realized";
    }

  if (path != NULL)
      sit_label_set_label (SIT_LABEL (sl->path), path);

  sit_widget_set_visible (sl->path, path != NULL);
  sit_widget_set_visible (sl->path_label, path != NULL);

  g_clear_object (&context);
#endif
}

static void
update_bounds (SitInspectorA11y *sl)
{
  int x, y, w, h;

  if (sit_accessible_get_bounds (SIT_ACCESSIBLE (sl->object), &x, &y, &w, &h))
    {
      char *size_label = g_strdup_printf ("%d × %d +%d +%d", w, h, x, y);
      sit_label_set_label (SIT_LABEL (sl->bounds), size_label);
      g_free (size_label);
    }
}

static void
update_interface (SitInspectorA11y *sl)
{
  const char *interface = NULL;

  if (SIT_IS_ACCESSIBLE_TEXT (sl->object))
    interface = "SitAccessibleText";
  else if (SIT_IS_ACCESSIBLE_RANGE (sl->object))
    interface = "SitAccessibleRange";

  sit_label_set_label (SIT_LABEL (sl->interface), interface ? interface : "");

  sit_widget_set_visible (sl->interface, interface != NULL);
  sit_widget_set_visible (sl->interface_label, interface != NULL);
}

extern GType sit_string_pair_get_type (void);

static void
update_attributes (SitInspectorA11y *sl)
{
  SitATContext *context;
  GListStore *store;
  SitBoolFilter *filter;
  SitFilterListModel *filter_model;
  SitNoSelection *selection;
  GObject *obj;
  GEnumClass *eclass;
  guint i;
  const char *name;
  SitAccessibleState state;
  SitAccessibleProperty prop;
  SitAccessibleRelation rel;
  SitAccessibleValue *value;
  gboolean has_value;

  context = sit_accessible_get_at_context (SIT_ACCESSIBLE (sl->object));
  if (context == NULL)
    return;

  store = g_list_store_new (G_TYPE_OBJECT);

  eclass = g_type_class_ref (SIT_TYPE_ACCESSIBLE_STATE);

  for (i = 0; i < eclass->n_values; i++)
    {
      state = eclass->values[i].value;
      name = eclass->values[i].value_nick;
      has_value = sit_at_context_has_accessible_state (context, state);
      value = sit_at_context_get_accessible_state (context, state);
      obj = g_object_new (accessible_attribute_get_type (),
                          "kind", STATE,
                          "attribute", state,
                          "name", name,
                          "is-default", !has_value,
                          "value", value,
                          NULL);
      g_list_store_append (store, obj);
      g_object_unref (obj);
    }

  g_type_class_unref (eclass);

  eclass = g_type_class_ref (SIT_TYPE_ACCESSIBLE_PROPERTY);

  for (i = 0; i < eclass->n_values; i++)
    {
      prop = eclass->values[i].value;
      name = eclass->values[i].value_nick;
      has_value = sit_at_context_has_accessible_property (context, prop);
      value = sit_at_context_get_accessible_property (context, prop);
      obj = g_object_new (accessible_attribute_get_type (),
                          "kind", PROPERTY,
                          "attribute", prop,
                          "name", name,
                          "is-default", !has_value,
                          "value", value,
                          NULL);
      g_list_store_append (store, obj);
      g_object_unref (obj);
    }

  g_type_class_unref (eclass);

  eclass = g_type_class_ref (SIT_TYPE_ACCESSIBLE_RELATION);

  for (i = 0; i < eclass->n_values; i++)
    {
      rel = eclass->values[i].value;
      name = eclass->values[i].value_nick;
      has_value = sit_at_context_has_accessible_relation (context, rel);
      value = sit_at_context_get_accessible_relation (context, rel);
      obj = g_object_new (accessible_attribute_get_type (),
                          "kind", RELATION,
                          "attribute", rel,
                          "name", name,
                          "is-default", !has_value,
                          "value", value,
                          NULL);
      g_list_store_append (store, obj);
      g_object_unref (obj);
    }

  g_type_class_unref (eclass);

  filter = sit_bool_filter_new (sit_property_expression_new (accessible_attribute_get_type (), NULL, "is-default"));
  sit_bool_filter_set_invert (filter, TRUE);

  filter_model = sit_filter_list_model_new (G_LIST_MODEL (store), SIT_FILTER (filter));
  selection = sit_no_selection_new (G_LIST_MODEL (filter_model));
  sit_column_view_set_model (SIT_COLUMN_VIEW (sl->attributes), SIT_SELECTION_MODEL (selection));
  g_object_unref (selection);

  sit_widget_set_visible (sl->attributes, g_list_model_get_n_items (G_LIST_MODEL (filter_model)) > 0);

  g_object_unref (context);
}

static void
setup_cell_cb (SitSignalListItemFactory *factory,
               SitListItem              *list_item)
{
  SitWidget *label;

  label = sit_label_new (NULL);
  sit_label_set_xalign (SIT_LABEL (label), 0.0);
  sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
  sit_label_set_width_chars (SIT_LABEL (label), 50);
  sit_widget_set_margin_start (label, 6);
  sit_widget_set_margin_end (label, 6);
  sit_list_item_set_child (list_item, label);
}

static void
bind_name_cb (SitSignalListItemFactory *factory,
              SitListItem              *list_item)
{
  AccessibleAttribute *item;
  SitWidget *label;

  item = sit_list_item_get_item (list_item);
  label = sit_list_item_get_child (list_item);

  if (item->is_default)
    sit_widget_add_css_class (label, "dim-label");
  else
    sit_widget_remove_css_class (label, "dim-label");

  sit_label_set_label (SIT_LABEL (label), item->name);
}

static void
bind_value_cb (SitSignalListItemFactory *factory,
               SitListItem              *list_item)
{
  AccessibleAttribute *item;
  SitWidget *label;
  char *string;

  item = sit_list_item_get_item (list_item);
  label = sit_list_item_get_child (list_item);

  if (item->is_default)
    sit_widget_add_css_class (label, "dim-label");
  else
    sit_widget_remove_css_class (label, "dim-label");

  string = sit_accessible_value_to_string (item->value);
  sit_label_set_label (SIT_LABEL (label), string);
  g_free (string);
}

static void
refresh_all (SitInspectorA11y *sl)
{
  update_role (sl);
  update_name (sl);
  update_description (sl);
  update_path (sl);
  update_interface (sl);
  update_attributes (sl);
}

void
sit_inspector_a11y_set_object (SitInspectorA11y *sl,
                               GObject          *object)
{
  SitWidget *stack;
  SitStackPage *page;
  SitATContext *context;

  if (sl->object && SIT_IS_ACCESSIBLE (sl->object))
    {
      context = sit_accessible_get_at_context (SIT_ACCESSIBLE (sl->object));
      if (context != NULL)
        {
          g_signal_handlers_disconnect_by_func (context, refresh_all, sl);
          g_object_unref (context);
        }
    }

  g_set_object (&sl->object, object);

  stack = sit_widget_get_parent (SIT_WIDGET (sl));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (sl));

  if (SIT_IS_ACCESSIBLE (sl->object))
    {
      context = sit_accessible_get_at_context (SIT_ACCESSIBLE (sl->object));
      if (context != NULL)
        {
          sit_at_context_realize (context);
          g_signal_connect_swapped (context, "state-change", G_CALLBACK (refresh_all), sl);
          g_object_unref (context);
        }

      sit_stack_page_set_visible (page, TRUE);
      refresh_all (sl);
      update_bounds (sl);
      update_interface (sl);
    }
  else
    {
      sit_stack_page_set_visible (page, FALSE);
    }
}

static void
sit_inspector_a11y_init (SitInspectorA11y *sl)
{
  sit_widget_init_template (SIT_WIDGET (sl));

#ifndef G_OS_UNIX
  sit_widget_set_visible (sl->path, FALSE);
  sit_widget_set_visible (sl->path_label, FALSE);
#endif

  sit_widget_set_visible (sl->interface, FALSE);
  sit_widget_set_visible (sl->interface_label, FALSE);
}

static void
dispose (GObject *o)
{
  SitInspectorA11y *sl = SIT_INSPECTOR_A11Y (o);

  if (sl->object && SIT_IS_ACCESSIBLE (sl->object))
    {
      SitATContext *context;

      context = sit_accessible_get_at_context (SIT_ACCESSIBLE (sl->object));
      if (context != NULL)
        {
          g_signal_handlers_disconnect_by_func (context, refresh_all, sl);
          g_object_unref (context);
        }
    }

  g_clear_object (&sl->object);

  sit_widget_dispose_template (SIT_WIDGET (o), SIT_TYPE_INSPECTOR_A11Y);

  G_OBJECT_CLASS (sit_inspector_a11y_parent_class)->dispose (o);
}

static void
sit_inspector_a11y_class_init (SitInspectorA11yClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = dispose;

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/a11y.ui");
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, box);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, role);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, name);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, description);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, bounds);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, path_label);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, path);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, interface_label);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, interface);
  sit_widget_class_bind_template_child (widget_class, SitInspectorA11y, attributes);

  sit_widget_class_bind_template_callback (widget_class, setup_cell_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_name_cb);
  sit_widget_class_bind_template_callback (widget_class, bind_value_cb);

  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

// vim: set et sw=2 ts=2:
