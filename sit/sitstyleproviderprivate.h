/* GTK - The GIMP Toolkit
 * Copyright (C) 2011 Benjamin Otte <otte@gnome.org>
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

#pragma once

#include <glib-object.h>
#include <sit/sitstyleprovider.h>
#include "sit/sitcountingbloomfilterprivate.h"
#include "sit/sitcsskeyframesprivate.h"
#include "sit/sitcsslookupprivate.h"
#include "sit/sitcssnodeprivate.h"
#include "sit/sitcssvalueprivate.h"
#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_STYLE_PROVIDER_PRIORITY_INSPECTOR  1000

#define SIT_STYLE_PROVIDER_GET_INTERFACE(o)  (G_TYPE_INSTANCE_GET_INTERFACE ((o), SIT_TYPE_STYLE_PROVIDER, SitStyleProviderInterface))

typedef struct _SitStyleProviderInterface SitStyleProviderInterface;

struct _SitStyleProviderInterface
{
  GTypeInterface g_iface;

  SitCssValue *         (* get_color)           (SitStyleProvider        *provider,
                                                 const char              *name);
  SitSettings *         (* get_settings)        (SitStyleProvider        *provider);
  SitCssKeyframes *     (* get_keyframes)       (SitStyleProvider        *provider,
                                                 const char              *name);
  int                   (* get_scale)           (SitStyleProvider        *provider);
  void                  (* lookup)              (SitStyleProvider        *provider,
                                                 const SitCountingBloomFilter *filter,
                                                 SitCssNode              *node,
                                                 SitCssLookup            *lookup,
                                                 SitCssChange            *out_change);
  void                  (* emit_error)          (SitStyleProvider        *provider,
                                                 SitCssSection           *section,
                                                 const GError            *error);
  /* signal */
  void                  (* changed)             (SitStyleProvider        *provider);
  gboolean              (* has_section)         (SitStyleProvider        *provider,
                                                 SitCssSection           *section);
};

SitSettings *           sit_style_provider_get_settings          (SitStyleProvider        *provider);
SitCssValue *           sit_style_provider_get_color             (SitStyleProvider        *provider,
                                                                  const char              *name);
SitCssKeyframes *       sit_style_provider_get_keyframes         (SitStyleProvider        *provider,
                                                                  const char              *name);
int                     sit_style_provider_get_scale             (SitStyleProvider        *provider);
void                    sit_style_provider_lookup                (SitStyleProvider        *provider,
                                                                  const SitCountingBloomFilter *filter,
                                                                  SitCssNode              *node,
                                                                  SitCssLookup            *lookup,
                                                                  SitCssChange            *out_change);

void                    sit_style_provider_changed               (SitStyleProvider        *provider);

void                    sit_style_provider_emit_error            (SitStyleProvider        *provider,
                                                                  SitCssSection           *section,
                                                                  GError                  *error);
gboolean                sit_style_provider_has_section           (SitStyleProvider        *provider,
                                                                  SitCssSection           *section);

G_END_DECLS

