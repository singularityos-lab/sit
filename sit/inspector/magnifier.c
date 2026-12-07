/*
 * Copyright (c) 2014 Red Hat, Inc.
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

#include "magnifier.h"

#include "sitmagnifierprivate.h"

#include "sitlabel.h"
#include "sitadjustment.h"
#include "sitstack.h"

enum
{
  PROP_0,
  PROP_ADJUSTMENT
};

struct _SitInspectorMagnifierPrivate
{
  SitWidget *object;
  SitWidget *magnifier;
  SitAdjustment *adjustment;
};

G_DEFINE_TYPE_WITH_PRIVATE (SitInspectorMagnifier, sit_inspector_magnifier, SIT_TYPE_BOX)

static void
sit_inspector_magnifier_init (SitInspectorMagnifier *sl)
{
  sl->priv = sit_inspector_magnifier_get_instance_private (sl);
  sit_widget_init_template (SIT_WIDGET (sl));
}

void
sit_inspector_magnifier_set_object (SitInspectorMagnifier *sl,
                                    GObject              *object)
{
  SitWidget *stack;
  SitStackPage *page;

  stack = sit_widget_get_parent (SIT_WIDGET (sl));
  page = sit_stack_get_page (SIT_STACK (stack), SIT_WIDGET (sl));

  sl->priv->object = NULL;

  if (!SIT_IS_WIDGET (object) || !sit_widget_is_visible (SIT_WIDGET (object)))
    {
      g_object_set (page, "visible", FALSE, NULL);
      _sit_magnifier_set_inspected (SIT_MAGNIFIER (sl->priv->magnifier), NULL);
      return;
    }

  g_object_set (page, "visible", TRUE, NULL);

  sl->priv->object = SIT_WIDGET (object);

  _sit_magnifier_set_inspected (SIT_MAGNIFIER (sl->priv->magnifier), SIT_WIDGET (object));
  _sit_magnifier_set_coords (SIT_MAGNIFIER (sl->priv->magnifier), 0, 0);
}

static void
get_property (GObject    *object,
              guint       param_id,
              GValue     *value,
              GParamSpec *pspec)
{
  SitInspectorMagnifier *sl = SIT_INSPECTOR_MAGNIFIER (object);

  switch (param_id)
    {
    case PROP_ADJUSTMENT:
      g_value_take_object (value, sl->priv->adjustment);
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
  SitInspectorMagnifier *sl = SIT_INSPECTOR_MAGNIFIER (object);

  switch (param_id)
    {
    case PROP_ADJUSTMENT:
      sl->priv->adjustment = g_value_get_object (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, param_id, pspec);
      break;
    }
}

static void
constructed (GObject *object)
{
  SitInspectorMagnifier *sl = SIT_INSPECTOR_MAGNIFIER (object);

  g_object_bind_property (sl->priv->adjustment, "value",
                          sl->priv->magnifier, "magnification",
                          G_BINDING_SYNC_CREATE);
}

static void
sit_inspector_magnifier_class_init (SitInspectorMagnifierClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->get_property = get_property;
  object_class->set_property = set_property;
  object_class->constructed = constructed;

  g_object_class_install_property (object_class, PROP_ADJUSTMENT,
      g_param_spec_object ("adjustment", NULL, NULL,
                           SIT_TYPE_ADJUSTMENT, G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY));

  sit_widget_class_set_template_from_resource (widget_class, "/org/gtk/libgtk/inspector/magnifier.ui");
  sit_widget_class_bind_template_child_private (widget_class, SitInspectorMagnifier, magnifier);
}

// vim: set et sw=2 ts=2:
