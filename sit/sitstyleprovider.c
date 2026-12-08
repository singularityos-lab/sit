/* GTK - The GIMP Toolkit
 * Copyright (C) 2010 Carlos Garnacho <carlosg@gnome.org>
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

#include "sitsettingsprivate.h"
#include "sitstyleproviderprivate.h"

#include "sitprivate.h"

/**
 * SitStyleProvider:
 *
 * An interface for style information used by [class@Sit.StyleContext].
 *
 * See [method@Sit.StyleContext.add_provider] and
 * [func@Sit.StyleContext.add_provider_for_display] for
 * adding `SitStyleProviders`.
 *
 * SIT uses the `SitStyleProvider` implementation for CSS in
 * [class@Sit.CssProvider].
 */

enum {
  CHANGED,
  LAST_SIGNAL
};

G_DEFINE_INTERFACE (SitStyleProvider, sit_style_provider, G_TYPE_OBJECT)

static guint signals[LAST_SIGNAL];

static void
sit_style_provider_default_init (SitStyleProviderInterface *iface)
{
  signals[CHANGED] = g_signal_new (I_("sit-private-changed"),
                                   G_TYPE_FROM_INTERFACE (iface),
                                   G_SIGNAL_RUN_LAST,
                                   G_STRUCT_OFFSET (SitStyleProviderInterface, changed),
                                   NULL, NULL,
                                   NULL,
                                   G_TYPE_NONE, 0);

}

SitCssValue *
sit_style_provider_get_color (SitStyleProvider *provider,
                              const char       *name)
{
  SitStyleProviderInterface *iface;

  /* for compat with sit_symbolic_color_resolve() */
  if (provider == NULL)
    return NULL;

  sit_internal_return_val_if_fail (SIT_IS_STYLE_PROVIDER (provider), NULL);

  iface = SIT_STYLE_PROVIDER_GET_INTERFACE (provider);

  if (!iface->get_color)
    return NULL;

  return iface->get_color (provider, name);
}

SitCssKeyframes *
sit_style_provider_get_keyframes (SitStyleProvider *provider,
                                  const char       *name)
{
  SitStyleProviderInterface *iface;

  sit_internal_return_val_if_fail (SIT_IS_STYLE_PROVIDER (provider), NULL);
  sit_internal_return_val_if_fail (name != NULL, NULL);

  iface = SIT_STYLE_PROVIDER_GET_INTERFACE (provider);

  if (!iface->get_keyframes)
    return NULL;

  return iface->get_keyframes (provider, name);
}

void
sit_style_provider_lookup (SitStyleProvider             *provider,
                           const SitCountingBloomFilter *filter,
                           SitCssNode                   *node,
                           SitCssLookup                 *lookup,
                           SitCssChange                 *out_change)
{
  SitStyleProviderInterface *iface;

  sit_internal_return_if_fail (SIT_IS_STYLE_PROVIDER (provider));
  sit_internal_return_if_fail (SIT_IS_CSS_NODE (node));
  sit_internal_return_if_fail (lookup != NULL);

  if (out_change)
    *out_change = 0;

  iface = SIT_STYLE_PROVIDER_GET_INTERFACE (provider);

  if (!iface->lookup)
    return;

  iface->lookup (provider, filter, node, lookup, out_change);
}

void
sit_style_provider_changed (SitStyleProvider *provider)
{
  sit_internal_return_if_fail (SIT_IS_STYLE_PROVIDER (provider));

  g_signal_emit (provider, signals[CHANGED], 0);
}

SitSettings *
sit_style_provider_get_settings (SitStyleProvider *provider)
{
  SitStyleProviderInterface *iface;

  sit_internal_return_val_if_fail (SIT_IS_STYLE_PROVIDER (provider), NULL);

  iface = SIT_STYLE_PROVIDER_GET_INTERFACE (provider);

  if (!iface->get_settings)
    return NULL;

  return iface->get_settings (provider);
}

int
sit_style_provider_get_scale (SitStyleProvider *provider)
{
  SitStyleProviderInterface *iface;

  sit_internal_return_val_if_fail (SIT_IS_STYLE_PROVIDER (provider), 1);

  iface = SIT_STYLE_PROVIDER_GET_INTERFACE (provider);

  if (!iface->get_scale)
    return 1;

  return iface->get_scale (provider);
}

void
sit_style_provider_emit_error (SitStyleProvider *provider,
                               SitCssSection    *section,
                               GError           *error)
{
  SitStyleProviderInterface *iface;

  iface = SIT_STYLE_PROVIDER_GET_INTERFACE (provider);

  if (iface->emit_error)
    iface->emit_error (provider, section, error);
}

gboolean
sit_style_provider_has_section (SitStyleProvider *provider,
                                SitCssSection    *section)
{
  SitStyleProviderInterface *iface;

  iface = SIT_STYLE_PROVIDER_GET_INTERFACE (provider);

  if (iface->has_section)
    return iface->has_section (provider, section);

  return FALSE;
}

/* These apis are misnamed, and the rest of SitStyleContext is deprecated,
 * so put them here for now
 */

/**
 * sit_style_context_add_provider_for_display:
 * @display: a `SitDisplay`
 * @provider: a `SitStyleProvider`
 * @priority: the priority of the style provider. The lower
 *   it is, the earlier it will be used in the style construction.
 *   Typically this will be in the range between
 *   %SIT_STYLE_PROVIDER_PRIORITY_FALLBACK and
 *   %SIT_STYLE_PROVIDER_PRIORITY_USER
 *
 * Adds a global style provider to @display, which will be used
 * in style construction for all `SitStyleContexts` under @display.
 *
 * SIT uses this to make styling information from `SitSettings`
 * available.
 *
 * Note: If both priorities are the same, A `SitStyleProvider`
 * added through [method@Sit.StyleContext.add_provider] takes
 * precedence over another added through this function.
 */
void
sit_style_context_add_provider_for_display (SitDisplay       *display,
                                            SitStyleProvider *provider,
                                            guint             priority)
{
  SitStyleCascade *cascade;

  g_return_if_fail (SIT_IS_DISPLAY (display));
  g_return_if_fail (SIT_IS_STYLE_PROVIDER (provider));
  g_return_if_fail (!SIT_IS_SETTINGS (provider) || _sit_settings_get_display (SIT_SETTINGS (provider)) == display);

  cascade = _sit_settings_get_style_cascade (sit_settings_get_for_display (display), 1);
  _sit_style_cascade_add_provider (cascade, provider, priority);
}

/**
 * sit_style_context_remove_provider_for_display:
 * @display: a `SitDisplay`
 * @provider: a `SitStyleProvider`
 *
 * Removes @provider from the global style providers list in @display.
 */
void
sit_style_context_remove_provider_for_display (SitDisplay       *display,
                                               SitStyleProvider *provider)
{
  SitStyleCascade *cascade;

  g_return_if_fail (SIT_IS_DISPLAY (display));
  g_return_if_fail (SIT_IS_STYLE_PROVIDER (provider));
  g_return_if_fail (!SIT_IS_SETTINGS (provider));

  cascade = _sit_settings_get_style_cascade (sit_settings_get_for_display (display), 1);
  _sit_style_cascade_remove_provider (cascade, provider);
}
