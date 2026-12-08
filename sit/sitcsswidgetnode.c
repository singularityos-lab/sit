/* GTK - The GIMP Toolkit
 * Copyright (C) 2014 Benjamin Otte <otte@gnome.org>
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

#include "sitcsswidgetnodeprivate.h"

#include "sitcssanimatedstyleprivate.h"
#include "sitprivate.h"
#include "sitsettingsprivate.h"
#include "deprecated/sitstylecontextprivate.h"
#include "sitwidgetprivate.h"
#include "sitwindowprivate.h"

G_DEFINE_TYPE (SitCssWidgetNode, sit_css_widget_node, SIT_TYPE_CSS_NODE)

static void
sit_css_widget_node_finalize (GObject *object)
{
  SitCssWidgetNode *node = SIT_CSS_WIDGET_NODE (object);

  g_object_unref (node->last_updated_style);

  G_OBJECT_CLASS (sit_css_widget_node_parent_class)->finalize (object);
}

static gboolean
sit_css_widget_node_queue_callback (SitWidget     *widget,
                                    GdkFrameClock *frame_clock,
                                    gpointer       user_data)
{
  SitCssNode *node = user_data;

  sit_css_node_invalidate_frame_clock (node, TRUE);
  sit_root_queue_restyle (SIT_ROOT (widget));

  return G_SOURCE_CONTINUE;
}

static void
sit_css_widget_node_queue_validate (SitCssNode *node)
{
  SitCssWidgetNode *widget_node = SIT_CSS_WIDGET_NODE (node);

  if (SIT_IS_ROOT (widget_node->widget))
    widget_node->validate_cb_id = sit_widget_add_tick_callback (widget_node->widget,
                                                                sit_css_widget_node_queue_callback,
                                                                node,
                                                                NULL);
}

static void
sit_css_widget_node_dequeue_validate (SitCssNode *node)
{
  SitCssWidgetNode *widget_node = SIT_CSS_WIDGET_NODE (node);

  if (widget_node->widget && SIT_IS_ROOT (widget_node->widget))
    sit_widget_remove_tick_callback (widget_node->widget,
                                     widget_node->validate_cb_id);
}

static void
sit_css_widget_node_validate (SitCssNode *node)
{
  SitCssWidgetNode *widget_node = SIT_CSS_WIDGET_NODE (node);
  SitCssStyleChange change;
  SitCssStyle *style;

  if (widget_node->widget == NULL)
    return;

  if (node->style == widget_node->last_updated_style)
    return;

  style = sit_css_node_get_style (node);

  sit_css_style_change_init (&change, widget_node->last_updated_style, style);
  if (sit_css_style_change_has_change (&change))
    {
      sit_widget_css_changed (widget_node->widget, &change);
      g_set_object (&widget_node->last_updated_style, style);
    }
  sit_css_style_change_finish (&change);
}

static SitStyleProvider *
sit_css_widget_node_get_style_provider (SitCssNode *node)
{
  SitCssWidgetNode *widget_node = SIT_CSS_WIDGET_NODE (node);
  SitStyleContext *context;
  SitStyleCascade *cascade;

  if (widget_node->widget == NULL)
    return NULL;

  context = _sit_widget_peek_style_context (widget_node->widget);
  if (context)
    return sit_style_context_get_style_provider (context);

  cascade = _sit_settings_get_style_cascade (sit_widget_get_settings (widget_node->widget),
                                             sit_widget_get_scale_factor (widget_node->widget));
  return SIT_STYLE_PROVIDER (cascade);
}

static GdkFrameClock *
sit_css_widget_node_get_frame_clock (SitCssNode *node)
{
  SitCssWidgetNode *widget_node = SIT_CSS_WIDGET_NODE (node);

  if (widget_node->widget == NULL)
    return NULL;

  if (!sit_settings_get_enable_animations (sit_widget_get_settings (widget_node->widget)))
    return NULL;

  return sit_widget_get_frame_clock (widget_node->widget);
}

static void
sit_css_widget_node_class_init (SitCssWidgetNodeClass *klass)
{
  SitCssNodeClass *node_class = SIT_CSS_NODE_CLASS (klass);
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_css_widget_node_finalize;
  node_class->validate = sit_css_widget_node_validate;
  node_class->queue_validate = sit_css_widget_node_queue_validate;
  node_class->dequeue_validate = sit_css_widget_node_dequeue_validate;
  node_class->get_style_provider = sit_css_widget_node_get_style_provider;
  node_class->get_frame_clock = sit_css_widget_node_get_frame_clock;
}

static void
sit_css_widget_node_init (SitCssWidgetNode *node)
{
  node->last_updated_style = g_object_ref (sit_css_static_style_get_default ());
}

SitCssNode *
sit_css_widget_node_new (SitWidget *widget)
{
  SitCssWidgetNode *result;

  sit_internal_return_val_if_fail (SIT_IS_WIDGET (widget), NULL);

  result = g_object_new (SIT_TYPE_CSS_WIDGET_NODE, NULL);
  result->widget = widget;
  sit_css_node_set_visible (SIT_CSS_NODE (result),
                            _sit_widget_get_visible (widget));

  return SIT_CSS_NODE (result);
}

void
sit_css_widget_node_widget_destroyed (SitCssWidgetNode *node)
{
  sit_internal_return_if_fail (SIT_IS_CSS_WIDGET_NODE (node));
  sit_internal_return_if_fail (node->widget != NULL);

  node->widget = NULL;
  /* Contents of this node are now undefined.
   * So we don't clear the style or anything.
   */
}

SitWidget *
sit_css_widget_node_get_widget (SitCssWidgetNode *node)
{
  sit_internal_return_val_if_fail (SIT_IS_CSS_WIDGET_NODE (node), NULL);

  return node->widget;
}

