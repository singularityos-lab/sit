/*
 * Copyright © 2020 Red Hat, Inc.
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
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#include "config.h"

#include "sitdisplayprivate.h"
#include <glib/gi18n-lib.h>
#include "sitpopupprivate.h"

/**
 * SitPopup:
 *
 * A surface that is attached to another surface.
 *
 * The `SitPopup` is positioned relative to its parent surface.
 *
 * `SitPopup`s are typically used to implement menus and similar popups.
 * They can be modal, which is indicated by the [property@Sit.Popup:autohide]
 * property.
 */

G_DEFINE_INTERFACE (SitPopup, sit_popup, SIT_TYPE_SURFACE)

static gboolean
sit_popup_default_present (SitPopup       *popup,
                           int             width,
                           int             height,
                           SitPopupLayout *layout)
{
  return FALSE;
}

static SitGravity
sit_popup_default_get_surface_anchor (SitPopup *popup)
{
  return SIT_GRAVITY_STATIC;
}

static SitGravity
sit_popup_default_get_rect_anchor (SitPopup *popup)
{
  return SIT_GRAVITY_STATIC;
}

static int
sit_popup_default_get_position_x (SitPopup *popup)
{
  return 0;
}

static int
sit_popup_default_get_position_y (SitPopup *popup)
{
  return 0;
}

static void
sit_popup_default_init (SitPopupInterface *iface)
{
  iface->present = sit_popup_default_present;
  iface->get_surface_anchor = sit_popup_default_get_surface_anchor;
  iface->get_rect_anchor = sit_popup_default_get_rect_anchor;
  iface->get_position_x = sit_popup_default_get_position_x;
  iface->get_position_y = sit_popup_default_get_position_y;

  /**
   * SitPopup:parent:
   *
   * The parent surface.
   */
  g_object_interface_install_property (iface,
      g_param_spec_object ("parent", NULL, NULL,
                           SIT_TYPE_SURFACE,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS));

  /**
   * SitPopup:autohide:
   *
   * Whether to hide on outside clicks.
   */
  g_object_interface_install_property (iface,
      g_param_spec_boolean ("autohide", NULL, NULL,
                           FALSE,
                           G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS));
}

/**
 * sit_popup_present:
 * @popup: the `SitPopup` to show
 * @width: the unconstrained popup width to layout
 * @height: the unconstrained popup height to layout
 * @layout: the `SitPopupLayout` object used to layout
 *
 * Present @popup after having processed the `SitPopupLayout` rules.
 *
 * If the popup was previously not showing, it will be shown,
 * otherwise it will change position according to @layout.
 *
 * After calling this function, the result should be handled in response
 * to the [signal@Sit.Surface::layout] signal being emitted. The resulting
 * popup position can be queried using [method@Sit.Popup.get_position_x],
 * [method@Sit.Popup.get_position_y], and the resulting size will be sent as
 * parameters in the layout signal. Use [method@Sit.Popup.get_rect_anchor]
 * and [method@Sit.Popup.get_surface_anchor] to get the resulting anchors.
 *
 * Presenting may fail, for example if the @popup is set to autohide
 * and is immediately hidden upon being presented. If presenting failed,
 * the [signal@Sit.Surface::layout] signal will not me emitted.
 *
 * Returns: %FALSE if it failed to be presented, otherwise %TRUE.
 */
gboolean
sit_popup_present (SitPopup       *popup,
                   int             width,
                   int             height,
                   SitPopupLayout *layout)
{
  g_return_val_if_fail (SIT_IS_POPUP (popup), FALSE);
  g_return_val_if_fail (width > 0, FALSE);
  g_return_val_if_fail (height > 0, FALSE);
  g_return_val_if_fail (layout != NULL, FALSE);

  return SIT_POPUP_GET_IFACE (popup)->present (popup, width, height, layout);
}

/**
 * sit_popup_get_surface_anchor:
 * @popup: a `SitPopup`
 *
 * Gets the current popup surface anchor.
 *
 * The value returned may change after calling [method@Sit.Popup.present],
 * or after the [signal@Sit.Surface::layout] signal is emitted.
 *
 * Returns: the current surface anchor value of @popup
 */
SitGravity
sit_popup_get_surface_anchor (SitPopup *popup)
{
  g_return_val_if_fail (SIT_IS_POPUP (popup), SIT_GRAVITY_STATIC);

  return SIT_POPUP_GET_IFACE (popup)->get_surface_anchor (popup);
}

/**
 * sit_popup_get_rect_anchor:
 * @popup: a `SitPopup`
 *
 * Gets the current popup rectangle anchor.
 *
 * The value returned may change after calling [method@Sit.Popup.present],
 * or after the [signal@Sit.Surface::layout] signal is emitted.
 *
 * Returns: the current rectangle anchor value of @popup
 */
SitGravity
sit_popup_get_rect_anchor (SitPopup *popup)
{
  g_return_val_if_fail (SIT_IS_POPUP (popup), SIT_GRAVITY_STATIC);

  return SIT_POPUP_GET_IFACE (popup)->get_rect_anchor (popup);
}

/**
 * sit_popup_get_parent:
 * @popup: a `SitPopup`
 *
 * Returns the parent surface of a popup.
 *
 * Returns: (transfer none) (nullable): the parent surface
 */
SitSurface *
sit_popup_get_parent (SitPopup *popup)
{
  SitSurface *surface;

  g_return_val_if_fail (SIT_IS_POPUP (popup), NULL);

  g_object_get (popup, "parent", &surface, NULL);

  if (surface)
    g_object_unref (surface);

  return surface;
}

/**
 * sit_popup_get_position_x:
 * @popup: a `SitPopup`
 *
 * Obtains the position of the popup relative to its parent.
 *
 * Returns: the X coordinate of @popup position
 */
int
sit_popup_get_position_x (SitPopup *popup)
{
  g_return_val_if_fail (SIT_IS_POPUP (popup), 0);

  return SIT_POPUP_GET_IFACE (popup)->get_position_x (popup);
}

/**
 * sit_popup_get_position_y:
 * @popup: a `SitPopup`
 *
 * Obtains the position of the popup relative to its parent.
 *
 * Returns: the Y coordinate of @popup position
 */
int
sit_popup_get_position_y (SitPopup *popup)
{
  g_return_val_if_fail (SIT_IS_POPUP (popup), 0);

  return SIT_POPUP_GET_IFACE (popup)->get_position_y (popup);
}

/**
 * sit_popup_get_autohide:
 * @popup: a `SitPopup`
 *
 * Returns whether this popup is set to hide on outside clicks.
 *
 * Returns: %TRUE if @popup will autohide
 */
gboolean
sit_popup_get_autohide (SitPopup *popup)
{
  gboolean autohide;

  g_return_val_if_fail (SIT_IS_POPUP (popup), FALSE);

  g_object_get (popup, "autohide", &autohide, NULL);

  return autohide;
}

guint
sit_popup_install_properties (GObjectClass *object_class,
                              guint         first_prop)
{
  /**
   * SitToplevel:parent:
   *
   * The parent surface of the toplevel.
   */
  g_object_class_override_property (object_class, first_prop + SIT_POPUP_PROP_PARENT, "parent");

  /**
   * SitToplevel:autohide:
   *
   * Whether the toplevel should be modal with respect to its parent.
   */
  g_object_class_override_property (object_class, first_prop + SIT_POPUP_PROP_AUTOHIDE, "autohide");

  return SIT_POPUP_NUM_PROPERTIES;
}
