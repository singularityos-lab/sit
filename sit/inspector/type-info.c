/*
 * Copyright © 2019 Zander Brown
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

#include "type-info.h"

#include "sitpopover.h"

struct _SitInspectorTypePopover
{
  SitPopover parent_instance;
};

typedef struct _SitInspectorTypePopoverPrivate SitInspectorTypePopoverPrivate;

struct _SitInspectorTypePopoverPrivate
{
  GType type;

  SitWidget *parents;
  SitWidget *interfaces;
};

enum
{
  PROP_0,
  PROP_TYPE
};

G_DEFINE_TYPE_WITH_PRIVATE (SitInspectorTypePopover, sit_inspector_type_popover,
                            SIT_TYPE_POPOVER)

static void
add_row (SitWidget  *box,
         const char *name)
{
  SitWidget *row;
  SitWidget *label;

  row = g_object_new (SIT_TYPE_LIST_BOX_ROW,
                      "selectable", FALSE,
                      "activatable", FALSE,
                      NULL);

  label = g_object_new (SIT_TYPE_LABEL,
                        "margin-start", 6,
                        "margin-end", 6,
                        "margin-top", 6,
                        "margin-bottom", 6,
                        "label", name,
                        "selectable", TRUE,
                        "xalign", 0.0,
                        NULL);

  sit_list_box_row_set_child (SIT_LIST_BOX_ROW (row), label);
  sit_list_box_insert (SIT_LIST_BOX (box), row, -1);
}

void
sit_inspector_type_popover_set_gtype (SitInspectorTypePopover *self,
                                      GType                    gtype)
{
  SitInspectorTypePopoverPrivate *priv;
  GHashTable *implements;
  GHashTableIter iter;
  const char *name;
  GType *interfaces;
  GType tmp;
  int i;
  SitWidget *child;

  g_return_if_fail (SIT_IS_INSPECTOR_TYPE_POPOVER (self));

  priv = sit_inspector_type_popover_get_instance_private (self);

  if (priv->type == gtype)
    return;

  priv->type = gtype;

  while ((child = sit_widget_get_first_child (priv->parents)))
    sit_list_box_remove (SIT_LIST_BOX (priv->parents), child);
  while ((child = sit_widget_get_first_child (priv->interfaces)))
    sit_list_box_remove (SIT_LIST_BOX (priv->interfaces), child);

  implements = g_hash_table_new (g_str_hash, g_str_equal);

  tmp = gtype;

  do
    {
      add_row (priv->parents, g_type_name (tmp));

      interfaces = g_type_interfaces (tmp, NULL);

      for (i = 0; interfaces[i]; i++)
        g_hash_table_add (implements, (char *) g_type_name (interfaces[i]));

      g_free (interfaces);
    }
  while ((tmp = g_type_parent (tmp)));

  g_hash_table_iter_init (&iter, implements);

  while (g_hash_table_iter_next (&iter, (gpointer *) &name, NULL))
    add_row (priv->interfaces, name);

  g_hash_table_unref (implements);
}

static void
sit_inspector_type_popover_init (SitInspectorTypePopover *self)
{
  SitInspectorTypePopoverPrivate *priv;
  SitWidget *label;

  sit_widget_init_template (SIT_WIDGET (self));

  priv = sit_inspector_type_popover_get_instance_private (self);

  priv->type = G_TYPE_NONE;

  label = g_object_new (SIT_TYPE_LABEL,
                        "margin-start", 12,
                        "margin-end", 12,
                        "margin-top", 12,
                        "margin-bottom", 12,
                        "label", "None",
                        NULL);

  sit_list_box_set_placeholder (SIT_LIST_BOX (priv->parents), label);

  label = g_object_new (SIT_TYPE_LABEL,
                        "margin-start", 12,
                        "margin-end", 12,
                        "margin-top", 12,
                        "margin-bottom", 12,
                        "label", "None",
                        NULL);

  sit_list_box_set_placeholder (SIT_LIST_BOX (priv->interfaces), label);
}

static void
sit_inspector_type_popover_get_property (GObject    *object,
                                      guint       param_id,
                                      GValue     *value,
                                      GParamSpec *pspec)
{
  SitInspectorTypePopover *self = SIT_INSPECTOR_TYPE_POPOVER (object);
  SitInspectorTypePopoverPrivate *priv = sit_inspector_type_popover_get_instance_private (self);

  switch (param_id)
    {
      case PROP_TYPE:
        g_value_set_gtype (value, priv->type);
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
        break;
    }
}

static void
sit_inspector_type_popover_set_property (GObject      *object,
                                      guint         param_id,
                                      const GValue *value,
                                      GParamSpec   *pspec)
{
  SitInspectorTypePopover *self = SIT_INSPECTOR_TYPE_POPOVER (object);

  switch (param_id)
    {
      case PROP_TYPE:
        sit_inspector_type_popover_set_gtype (self, g_value_get_gtype (value));
        break;

      default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
        break;
    }
}

static void
sit_inspector_type_popover_class_init (SitInspectorTypePopoverClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->get_property = sit_inspector_type_popover_get_property;
  object_class->set_property = sit_inspector_type_popover_set_property;

  g_object_class_install_property (object_class, PROP_TYPE,
      g_param_spec_gtype ("type", NULL, NULL,
                          G_TYPE_NONE, G_PARAM_READWRITE));

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/type-info.ui");
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorTypePopover, parents);
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorTypePopover, interfaces);
}
