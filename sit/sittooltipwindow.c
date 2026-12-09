/* GTK - The GIMP Toolkit
 * Copyright 2015  Emmanuele Bassi 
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

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#include "config.h"

#include "sittooltipwindowprivate.h"

#include "sitcssprovider.h"
#include "sitstyleprovider.h"

#include "sitbinlayout.h"
#include "sitbox.h"
#include "sitimage.h"
#include "sitlabel.h"
#include "sitprivate.h"
#include "sitsettings.h"
#include "sitsizerequest.h"
#include "sitwindowprivate.h"
#include "sitwidgetprivate.h"
#include "sitnativeprivate.h"
#include "sitcssboxesimplprivate.h"

#include "sit/display/sitsurfaceprivate.h"
#include "sit/render/sitrendererprivate.h"

struct _SitTooltipWindow
{
  SitWidget parent_instance;

  SitSurface *surface;
  SitRenderer *renderer;

  SitWidget *relative_to;
  SitRectangle rect;
  SitGravity rect_anchor;
  SitGravity surface_anchor;
  SitAnchorHints anchor_hints;
  int dx;
  int dy;
  guint surface_transform_changed_cb;

  SitWidget *box;
  SitWidget *image;
  SitWidget *label;
  SitWidget *custom_widget;
};

struct _SitTooltipWindowClass
{
  SitWidgetClass parent_class;
};

static void sit_tooltip_window_native_init (SitNativeInterface *iface);

G_DEFINE_TYPE_WITH_CODE (SitTooltipWindow, sit_tooltip_window, SIT_TYPE_WIDGET,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_NATIVE,
                                                sit_tooltip_window_native_init))


static SitSurface *
sit_tooltip_window_native_get_surface (SitNative *native)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (native);

  return window->surface;
}

static SitRenderer *
sit_tooltip_window_native_get_renderer (SitNative *native)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (native);

  return window->renderer;
}

static void
sit_tooltip_window_native_get_surface_transform (SitNative *native,
                                                 double    *x,
                                                 double    *y)
{
  SitCssBoxes css_boxes;
  const graphene_rect_t *margin_rect;

  sit_css_boxes_init (&css_boxes, SIT_WIDGET (native));
  margin_rect = sit_css_boxes_get_margin_rect (&css_boxes);

  *x = - margin_rect->origin.x;
  *y = - margin_rect->origin.y;
}

static SitPopupLayout *
create_popup_layout (SitTooltipWindow *window)
{
  SitPopupLayout *layout;

  layout = sit_popup_layout_new (&window->rect,
                                 window->rect_anchor,
                                 window->surface_anchor);
  sit_popup_layout_set_anchor_hints (layout, window->anchor_hints);
  sit_popup_layout_set_offset (layout, window->dx, window->dy);

  return layout;
}

static void
sit_tooltip_window_relayout (SitTooltipWindow *window)
{
  SitRequisition req;
  SitPopupLayout *layout;

  if (!sit_widget_get_visible (SIT_WIDGET (window)) ||
      window->surface == NULL)
    return;

  sit_widget_get_preferred_size (SIT_WIDGET (window), NULL, &req);
  layout = create_popup_layout (window);
  sit_popup_present (SIT_POPUP (window->surface),
                     MAX (req.width, 1),
                     MAX (req.height, 1),
                     layout);
  sit_popup_layout_unref (layout);
}

void
sit_tooltip_window_present (SitTooltipWindow *window)
{
  SitWidget *widget = SIT_WIDGET (window);

  if (!_sit_widget_get_alloc_needed (widget))
    {
      sit_widget_ensure_allocate (widget);
    }
  else if (sit_widget_get_visible (widget))
    {
      sit_tooltip_window_relayout (window);
    }
}

static void
sit_tooltip_window_native_layout (SitNative *native,
                                  int        width,
                                  int        height)
{
  SitWidget *widget = SIT_WIDGET (native);

  if (sit_widget_needs_allocate (widget))
    sit_widget_allocate (widget, width, height, -1, NULL);
  else
    sit_widget_ensure_allocate (widget);

}

static void
sit_tooltip_window_native_init (SitNativeInterface *iface)
{
  iface->get_surface = sit_tooltip_window_native_get_surface;
  iface->get_renderer = sit_tooltip_window_native_get_renderer;
  iface->get_surface_transform = sit_tooltip_window_native_get_surface_transform;
  iface->layout = sit_tooltip_window_native_layout;
}

static void
mapped_changed (SitSurface *surface,
                GParamSpec *pspec,
                SitWidget  *widget)
{
  if (!sit_surface_get_mapped (surface))
    sit_widget_set_visible (widget, FALSE);
}

static gboolean
surface_render (SitSurface     *surface,
                cairo_region_t *region,
                SitWidget      *widget)
{
  sit_widget_render (widget, surface, region);
  return TRUE;
}

static gboolean
surface_event (SitSurface *surface,
               SitEvent   *event,
               SitWidget  *widget)
{
  return sit_main_do_event (event);
}

static void
sit_tooltip_window_realize (SitWidget *widget)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (widget);
  SitSurface *parent;

  parent = sit_native_get_surface (sit_widget_get_native (window->relative_to));
  window->surface = sit_surface_new_popup (parent, FALSE);

  sit_surface_set_widget (window->surface, widget);

  g_signal_connect (window->surface, "notify::mapped", G_CALLBACK (mapped_changed), widget);
  g_signal_connect (window->surface, "render", G_CALLBACK (surface_render), widget);
  g_signal_connect (window->surface, "event", G_CALLBACK (surface_event), widget);

  SIT_WIDGET_CLASS (sit_tooltip_window_parent_class)->realize (widget);

  window->renderer = sit_renderer_new_for_surface_full (window->surface, TRUE);

  sit_native_realize (SIT_NATIVE (window));
}

static void
sit_tooltip_window_unrealize (SitWidget *widget)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (widget);

  sit_native_unrealize (SIT_NATIVE (window));

  SIT_WIDGET_CLASS (sit_tooltip_window_parent_class)->unrealize (widget);

  sit_renderer_unrealize (window->renderer);
  g_clear_object (&window->renderer);

  g_signal_handlers_disconnect_by_func (window->surface, mapped_changed, widget);
  g_signal_handlers_disconnect_by_func (window->surface, surface_render, widget);
  g_signal_handlers_disconnect_by_func (window->surface, surface_event, widget);
  sit_surface_set_widget (window->surface, NULL);
  g_clear_pointer (&window->surface, sit_surface_destroy);
}


static void
unset_surface_transform_changed_cb (gpointer data)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (data);

  window->surface_transform_changed_cb = 0;
}

static gboolean
surface_transform_changed_cb (SitWidget               *widget,
                              const graphene_matrix_t *transform,
                              gpointer                 user_data)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (user_data);

  sit_tooltip_window_relayout (window);

  return G_SOURCE_CONTINUE;
}


static const char tooltip_css[] =
  "tooltip.background, tooltip.background.csd { padding: 5px 12px; border-radius: 14px; }"
  "@keyframes sit-tooltip-fade { from { opacity: 0; } to { opacity: 1; } }"
  "@keyframes sit-tooltip-rise { from { transform: translateY(4px) scale(0.96); } to { transform: none; } }"
  "tooltip.appearing { animation: sit-tooltip-fade 140ms ease-out; }"
  "tooltip.appearing > box { animation: sit-tooltip-rise 180ms ease-out; }";

static void
ensure_tooltip_style (SitDisplay *display)
{
  SitCssProvider *provider;

  if (g_object_get_data (G_OBJECT (display), "sit-tooltip-style"))
    return;

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider, tooltip_css);
  sit_style_context_add_provider_for_display (display,
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_THEME + 1);
  g_object_set_data_full (G_OBJECT (display), "sit-tooltip-style", provider, g_object_unref);
}

static void
sit_tooltip_window_map (SitWidget *widget)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (widget);
  SitPopupLayout *layout;

  ensure_tooltip_style (sit_widget_get_display (widget));
  sit_widget_add_css_class (widget, "appearing");

  layout = create_popup_layout (window);
  sit_popup_present (SIT_POPUP (window->surface),
                     sit_surface_get_width (window->surface),
                     sit_surface_get_height (window->surface),
                     layout);
  sit_popup_layout_unref (layout);

  window->surface_transform_changed_cb =
    sit_widget_add_surface_transform_changed_callback (window->relative_to,
                                                       surface_transform_changed_cb,
                                                       window,
                                                       unset_surface_transform_changed_cb);

  SIT_WIDGET_CLASS (sit_tooltip_window_parent_class)->map (widget);

  if (sit_widget_get_visible (window->box))
    sit_widget_map (window->box);
}

static void
sit_tooltip_window_unmap (SitWidget *widget)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (widget);

  sit_widget_remove_surface_transform_changed_callback (window->relative_to,
                                                        window->surface_transform_changed_cb);
  window->surface_transform_changed_cb = 0;

  SIT_WIDGET_CLASS (sit_tooltip_window_parent_class)->unmap (widget);
  sit_surface_hide (window->surface);
  sit_widget_remove_css_class (widget, "appearing");

  sit_widget_unmap (window->box);
}

static void
sit_tooltip_window_show (SitWidget *widget)
{
  _sit_widget_set_visible_flag (widget, TRUE);
  sit_widget_realize (widget);
  sit_tooltip_window_present (SIT_TOOLTIP_WINDOW (widget));
  sit_widget_map (widget);
}

static void
sit_tooltip_window_hide (SitWidget *widget)
{
  _sit_widget_set_visible_flag (widget, FALSE);
  sit_widget_unmap (widget);
}

static void
sit_tooltip_window_dispose (GObject *object)
{
  SitTooltipWindow *window = SIT_TOOLTIP_WINDOW (object);

  if (window->relative_to)
    sit_widget_unparent (SIT_WIDGET (window));

  g_clear_pointer (&window->box, sit_widget_unparent);

  G_OBJECT_CLASS (sit_tooltip_window_parent_class)->dispose (object);
}

static void
sit_tooltip_window_class_init (SitTooltipWindowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->dispose = sit_tooltip_window_dispose;
  widget_class->realize = sit_tooltip_window_realize;
  widget_class->unrealize = sit_tooltip_window_unrealize;
  widget_class->map = sit_tooltip_window_map;
  widget_class->unmap = sit_tooltip_window_unmap;
  widget_class->show = sit_tooltip_window_show;
  widget_class->hide = sit_tooltip_window_hide;

  sit_widget_class_set_css_name (widget_class, I_("tooltip"));
  sit_widget_class_set_layout_manager_type (widget_class, SIT_TYPE_BIN_LAYOUT);
  sit_widget_class_set_template_from_resource (widget_class, "/org/sinty/sit/ui/sittooltipwindow.ui");

  sit_widget_class_bind_template_child (widget_class, SitTooltipWindow, box);
  sit_widget_class_bind_template_child (widget_class, SitTooltipWindow, image);
  sit_widget_class_bind_template_child (widget_class, SitTooltipWindow, label);
}

static void
sit_tooltip_window_init (SitTooltipWindow *self)
{
  sit_widget_init_template (SIT_WIDGET (self));
}

SitWidget *
sit_tooltip_window_new (void)
{
  return g_object_new (SIT_TYPE_TOOLTIP_WINDOW, NULL);
}

void
sit_tooltip_window_set_label_markup (SitTooltipWindow *window,
                                     const char       *markup)
{
  if (markup != NULL)
    sit_label_set_markup (SIT_LABEL (window->label), markup);

  sit_widget_set_visible (window->label, markup != NULL);
}

void
sit_tooltip_window_set_label_text (SitTooltipWindow *window,
                                   const char       *text)
{
  if (text != NULL)
    sit_label_set_text (SIT_LABEL (window->label), text);

  sit_widget_set_visible (window->label, text != NULL);
}

void
sit_tooltip_window_set_image_icon (SitTooltipWindow *window,
                                   SitPaintable     *paintable)
{
  if (paintable != NULL)
    sit_image_set_from_paintable (SIT_IMAGE (window->image), paintable);

  sit_widget_set_visible (window->image, paintable != NULL);
}

void
sit_tooltip_window_set_image_icon_from_name (SitTooltipWindow *window,
                                             const char       *icon_name)
{
  sit_widget_set_visible (window->image, icon_name != NULL);
  if (icon_name)
    sit_image_set_from_icon_name (SIT_IMAGE (window->image), icon_name);
}

void
sit_tooltip_window_set_image_icon_from_gicon (SitTooltipWindow *window,
                                              GIcon            *gicon)
{
  sit_widget_set_visible (window->image, gicon != NULL);
  if (gicon != NULL)
    sit_image_set_from_gicon (SIT_IMAGE (window->image), gicon);
}

void
sit_tooltip_window_set_custom_widget (SitTooltipWindow *window,
                                      SitWidget        *custom_widget)
{
  /* No need to do anything if the custom widget stays the same */
  if (window->custom_widget == custom_widget)
    return;

  if (window->custom_widget != NULL)
    {
      SitWidget *custom = window->custom_widget;

      /* Note: We must reset window->custom_widget first,
       * since sit_container_remove() will recurse into
       * sit_tooltip_set_custom()
       */
      window->custom_widget = NULL;
      sit_box_remove (SIT_BOX (window->box), custom);
      g_object_unref (custom);
    }

  if (custom_widget != NULL)
    {
      window->custom_widget = g_object_ref (custom_widget);

      sit_box_append (SIT_BOX (window->box), custom_widget);
      sit_widget_set_visible (custom_widget, TRUE);
      sit_widget_set_visible (window->image, FALSE);
      sit_widget_set_visible (window->label, FALSE);
    }
}

void
sit_tooltip_window_set_relative_to (SitTooltipWindow *window,
                                    SitWidget        *relative_to)
{
  g_return_if_fail (SIT_WIDGET (window) != relative_to);

  if (window->relative_to == relative_to)
    return;

  g_object_ref (window);

  if (window->relative_to)
    sit_widget_unparent (SIT_WIDGET (window));

  window->relative_to = relative_to;

  if (window->relative_to)
    sit_widget_set_parent (SIT_WIDGET (window), relative_to);

  g_object_unref (window);
}

void
sit_tooltip_window_position (SitTooltipWindow *window,
                             SitRectangle     *rect,
                             SitGravity        rect_anchor,
                             SitGravity        surface_anchor,
                             SitAnchorHints    anchor_hints,
                             int               dx,
                             int               dy)
{
  window->rect = *rect;
  window->rect_anchor = rect_anchor;
  window->surface_anchor = surface_anchor;
  window->anchor_hints = anchor_hints;
  window->dx = dx;
  window->dy = dy;

  sit_tooltip_window_relayout (window);
}
