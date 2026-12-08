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

#pragma once

#include "sitlistitembaseprivate.h"

#include "sitlistitemfactory.h"

G_BEGIN_DECLS

#define SIT_TYPE_LIST_FACTORY_WIDGET         (sit_list_factory_widget_get_type ())
#define SIT_LIST_FACTORY_WIDGET(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_LIST_FACTORY_WIDGET, SitListFactoryWidget))
#define SIT_LIST_FACTORY_WIDGET_CLASS(k)     (G_TYPE_CHECK_CLASS_CAST ((k), SIT_TYPE_LIST_FACTORY_WIDGET, SitListFactoryWidgetClass))
#define SIT_IS_LIST_FACTORY_WIDGET(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_LIST_FACTORY_WIDGET))
#define SIT_IS_LIST_FACTORY_WIDGET_CLASS(k)  (G_TYPE_CHECK_CLASS_TYPE ((k), SIT_TYPE_LIST_FACTORY_WIDGET))
#define SIT_LIST_FACTORY_WIDGET_GET_CLASS(o) (G_TYPE_INSTANCE_GET_CLASS ((o), SIT_TYPE_LIST_FACTORY_WIDGET, SitListFactoryWidgetClass))

typedef struct _SitListFactoryWidget SitListFactoryWidget;
typedef struct _SitListFactoryWidgetClass SitListFactoryWidgetClass;

struct _SitListFactoryWidget
{
  SitListItemBase parent_instance;
};

struct _SitListFactoryWidgetClass
{
  SitListItemBaseClass parent_class;

  void          (* activate_signal)                             (SitListFactoryWidget         *self);

  gpointer      (* create_object)                               (SitListFactoryWidget         *self);
  void          (* setup_object)                                (SitListFactoryWidget         *self,
                                                                 gpointer                      object);
  void          (* update_object)                               (SitListFactoryWidget         *self,
                                                                 gpointer                      object,
                                                                 guint                         position,
                                                                 gpointer                      item,
                                                                 gboolean                      selected);
  void          (* teardown_object)                             (SitListFactoryWidget         *self,
                                                                 gpointer                      object);
};

GType                   sit_list_factory_widget_get_type        (void) G_GNUC_CONST;

gpointer                sit_list_factory_widget_get_object      (SitListFactoryWidget   *self);

void                    sit_list_factory_widget_set_factory     (SitListFactoryWidget   *self,
                                                                 SitListItemFactory     *factory);
SitListItemFactory *    sit_list_factory_widget_get_factory     (SitListFactoryWidget   *self);

void                    sit_list_factory_widget_set_single_click_activate
                                                                (SitListFactoryWidget   *self,
                                                                 gboolean                single_click_activate);
gboolean                sit_list_factory_widget_get_single_click_activate
                                                                (SitListFactoryWidget   *self);

void                    sit_list_factory_widget_set_activatable (SitListFactoryWidget   *self,
                                                                 gboolean                activatable);
gboolean                sit_list_factory_widget_get_activatable (SitListFactoryWidget   *self);

void                    sit_list_factory_widget_set_selectable  (SitListFactoryWidget   *self,
                                                                 gboolean                activatable);
gboolean                sit_list_factory_widget_get_selectable  (SitListFactoryWidget   *self);

G_END_DECLS

