/*
 * Copyright © 2023 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include "config.h"

#include "sitlistheaderwidgetprivate.h"

#include "sitbinlayout.h"
#include "sitlistheaderprivate.h"
#include "sitlistitemfactoryprivate.h"
#include "sitlistbaseprivate.h"
#include "sitwidget.h"

typedef struct _SitListHeaderWidgetPrivate SitListHeaderWidgetPrivate;
struct _SitListHeaderWidgetPrivate
{
  SitListItemFactory *factory;

  SitListHeader *header;
};

enum {
  PROP_0,
  PROP_FACTORY,

  N_PROPS
};

G_DEFINE_TYPE_WITH_PRIVATE (SitListHeaderWidget, sit_list_header_widget, SIT_TYPE_LIST_HEADER_BASE)

static GParamSpec *properties[N_PROPS] = { NULL, };

static void
sit_list_header_widget_setup_func (gpointer object,
                                   gpointer data)
{
  SitListHeaderWidget *self = SIT_LIST_HEADER_WIDGET (data);
  SitListHeaderWidgetPrivate *priv = sit_list_header_widget_get_instance_private (self);
  SitListHeader *header = object;

  priv->header = header;
  header->owner = self;

  sit_list_header_widget_set_child (self, header->child);

  sit_list_header_do_notify (header,
                             sit_list_header_base_get_item (SIT_LIST_HEADER_BASE (self)) != NULL,
                             sit_list_header_base_get_start (SIT_LIST_HEADER_BASE (self)) != SIT_INVALID_LIST_POSITION,
                             sit_list_header_base_get_end (SIT_LIST_HEADER_BASE (self)) != SIT_INVALID_LIST_POSITION,
                             sit_list_header_base_get_start (SIT_LIST_HEADER_BASE (self)) != sit_list_header_base_get_end (SIT_LIST_HEADER_BASE (self)));
}

static void
sit_list_header_widget_setup_factory (SitListHeaderWidget *self)
{
  SitListHeaderWidgetPrivate *priv = sit_list_header_widget_get_instance_private (self);
  SitListHeader *header;

  header = sit_list_header_new ();

  sit_list_item_factory_setup (priv->factory,
                               G_OBJECT (header),
                               sit_list_header_base_get_item (SIT_LIST_HEADER_BASE (self)) != NULL,
                               sit_list_header_widget_setup_func,
                               self);

  g_assert (priv->header == header);
}

static void
sit_list_header_widget_teardown_func (gpointer object,
                                      gpointer data)
{
  SitListHeaderWidget *self = SIT_LIST_HEADER_WIDGET (data);
  SitListHeaderWidgetPrivate *priv = sit_list_header_widget_get_instance_private (self);
  SitListHeader *header = object;

  header->owner = NULL;
  priv->header = NULL;

  sit_list_header_widget_set_child (self, NULL);

  sit_list_header_do_notify (header,
                             sit_list_header_base_get_item (SIT_LIST_HEADER_BASE (self)) != NULL,
                             sit_list_header_base_get_start (SIT_LIST_HEADER_BASE (self)) != SIT_INVALID_LIST_POSITION,
                             sit_list_header_base_get_end (SIT_LIST_HEADER_BASE (self)) != SIT_INVALID_LIST_POSITION,
                             sit_list_header_base_get_start (SIT_LIST_HEADER_BASE (self)) != sit_list_header_base_get_end (SIT_LIST_HEADER_BASE (self)));
}

static void
sit_list_header_widget_teardown_factory (SitListHeaderWidget *self)
{
  SitListHeaderWidgetPrivate *priv = sit_list_header_widget_get_instance_private (self);
  gpointer header = priv->header;

  sit_list_item_factory_teardown (priv->factory,
                                  header,
                                  sit_list_header_base_get_item (SIT_LIST_HEADER_BASE (self)) != NULL,
                                  sit_list_header_widget_teardown_func,
                                  self);

  g_assert (priv->header == NULL);
  g_object_unref (header);
}

typedef struct {
  SitListHeaderWidget *widget;
  gpointer item;
  guint start;
  guint end;
} SitListHeaderWidgetUpdate;

static void
sit_list_header_widget_update_func (gpointer object,
                                    gpointer data)
{
  SitListHeaderWidgetUpdate *update = data;
  SitListHeaderWidget *self = update->widget;
  SitListHeaderBase *base = SIT_LIST_HEADER_BASE (self);
  /* Track notify manually instead of freeze/thaw_notify for performance reasons. */
  gboolean notify_item, notify_start, notify_end, notify_n_items;

  /* FIXME: It's kinda evil to notify external objects from here... */
  notify_item = sit_list_header_base_get_item (base) != update->item;
  notify_start = sit_list_header_base_get_start (base) != update->start;
  notify_end = sit_list_header_base_get_end (base) != update->end;
  notify_n_items = sit_list_header_base_get_end (base) - sit_list_header_base_get_start (base) != update->end - update->start;

  SIT_LIST_HEADER_BASE_CLASS (sit_list_header_widget_parent_class)->update (base,
                                                                            update->item,
                                                                            update->start,
                                                                            update->end);

  if (object)
    sit_list_header_do_notify (object, notify_item, notify_start, notify_end, notify_n_items);
}

static void
sit_list_header_widget_update (SitListHeaderBase *base,
                               gpointer           item,
                               guint              start,
                               guint              end)
{
  SitListHeaderWidget *self = SIT_LIST_HEADER_WIDGET (base);
  SitListHeaderWidgetPrivate *priv = sit_list_header_widget_get_instance_private (self);
  SitListHeaderWidgetUpdate update = { self, item, start, end };

  if (priv->header)
    {
      sit_list_item_factory_update (priv->factory,
                                    G_OBJECT (priv->header),
                                    sit_list_header_base_get_item (SIT_LIST_HEADER_BASE (self)) != NULL,
                                    item != NULL,
                                    sit_list_header_widget_update_func,
                                    &update);
    }
  else
    {
      sit_list_header_widget_update_func (NULL, &update);
    }
}

static void
sit_list_header_widget_set_property (GObject      *object,
                                     guint         property_id,
                                     const GValue *value,
                                     GParamSpec   *pspec)
{
  SitListHeaderWidget *self = SIT_LIST_HEADER_WIDGET (object);

  switch (property_id)
    {
    case PROP_FACTORY:
      sit_list_header_widget_set_factory (self, g_value_get_object (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
      break;
    }
}

static void
sit_list_header_widget_clear_factory (SitListHeaderWidget *self)
{
  SitListHeaderWidgetPrivate *priv = sit_list_header_widget_get_instance_private (self);

  if (priv->factory == NULL)
    return;

  if (priv->header)
    sit_list_header_widget_teardown_factory (self);

  g_clear_object (&priv->factory);
}

static void
sit_list_header_widget_dispose (GObject *object)
{
  SitListHeaderWidget *self = SIT_LIST_HEADER_WIDGET (object);

  sit_list_header_widget_clear_factory (self);

  G_OBJECT_CLASS (sit_list_header_widget_parent_class)->dispose (object);
}

static void
sit_list_header_widget_class_init (SitListHeaderWidgetClass *klass)
{
  SitListHeaderBaseClass *base_class = SIT_LIST_HEADER_BASE_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  base_class->update = sit_list_header_widget_update;

  gobject_class->set_property = sit_list_header_widget_set_property;
  gobject_class->dispose = sit_list_header_widget_dispose;

  properties[PROP_FACTORY] =
    g_param_spec_object ("factory", NULL, NULL,
                         SIT_TYPE_LIST_ITEM_FACTORY,
                         G_PARAM_WRITABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (gobject_class, N_PROPS, properties);

  sit_widget_class_set_css_name (widget_class, I_("header"));
  sit_widget_class_set_accessible_role (widget_class, SIT_ACCESSIBLE_ROLE_ROW_HEADER);
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
}

static void
sit_list_header_widget_init (SitListHeaderWidget *self)
{
}

void
sit_list_header_widget_set_factory (SitListHeaderWidget *self,
                                    SitListItemFactory  *factory)
{
  SitListHeaderWidgetPrivate *priv = sit_list_header_widget_get_instance_private (self);

  if (priv->factory == factory)
    return;

  sit_list_header_widget_clear_factory (self);

  if (factory)
    {
      priv->factory = g_object_ref (factory);

      sit_list_header_widget_setup_factory (self);
    }

  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_FACTORY]);
}

SitWidget *
sit_list_header_widget_new (SitListItemFactory *factory)
{
  return g_object_new (SIT_TYPE_LIST_HEADER_WIDGET,
                       "factory", factory,
                       NULL);
}

void
sit_list_header_widget_set_child (SitListHeaderWidget *self,
                                  SitWidget           *child)
{
  SitWidget *cur_child = sit_widget_get_first_child (SIT_WIDGET (self));

  if (cur_child == child)
    return;

  g_clear_pointer (&cur_child, sit_widget_unparent);

  if (child)
    sit_widget_set_parent (child, SIT_WIDGET (self));
}

