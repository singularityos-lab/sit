/* GTK - The GIMP Toolkit
 * Copyright (C) 2012 Benjamin Otte <otte@gnome.org>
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

#include "sitstylecascadeprivate.h"

#include "sitstyleprovider.h"
#include "sitstyleproviderprivate.h"
#include "sitprivate.h"

typedef struct _SitStyleCascadeIter SitStyleCascadeIter;
typedef struct _SitStyleProviderData SitStyleProviderData;

struct _SitStyleCascadeIter {
  int  n_cascades;
  int *cascade_index;  /* each one points at last index that was returned, */
                       /* not next one that should be returned */
  int index_[20];
};

struct _SitStyleProviderData
{
  SitStyleProvider *provider;
  guint priority;
  guint changed_signal_id;
};

static SitStyleProvider *
sit_style_cascade_iter_next (SitStyleCascade     *cascade,
                             SitStyleCascadeIter *iter)
{
  SitStyleCascade *cas;
  int ix, highest_priority_index = 0;
  SitStyleProviderData *highest_priority_data = NULL;

  for (cas = cascade, ix = 0; ix < iter->n_cascades; cas = cas->parent, ix++)
    {
      SitStyleProviderData *data;

      if (iter->cascade_index[ix] <= 0)
        continue;

      data = &g_array_index (cas->providers,
                             SitStyleProviderData,
                             iter->cascade_index[ix] - 1);
      if (highest_priority_data == NULL || data->priority > highest_priority_data->priority)
        {
          highest_priority_index = ix;
          highest_priority_data = data;
        }
    }

  if (highest_priority_data != NULL)
    {
      iter->cascade_index[highest_priority_index]--;
      return highest_priority_data->provider;
    }
  return NULL;
}

static SitStyleProvider *
sit_style_cascade_iter_init (SitStyleCascade     *cascade,
                             SitStyleCascadeIter *iter)
{
  SitStyleCascade *cas = cascade;
  int ix;

  iter->n_cascades = 1;
  while ((cas = cas->parent) != NULL)
    iter->n_cascades++;

  if (iter->n_cascades < 20)
    iter->cascade_index = iter->index_;
  else
    iter->cascade_index = g_new (int, iter->n_cascades);

  for (cas = cascade, ix = 0; ix < iter->n_cascades; cas = cas->parent, ix++)
    iter->cascade_index[ix] = cas->providers->len;

  return sit_style_cascade_iter_next (cascade, iter);
}

static void
sit_style_cascade_iter_clear (SitStyleCascadeIter *iter)
{
  if (iter->cascade_index != iter->index_)
    g_free (iter->cascade_index);
}

static SitSettings *
sit_style_cascade_get_settings (SitStyleProvider *provider)
{
  SitStyleCascade *cascade = SIT_STYLE_CASCADE (provider);
  SitStyleCascadeIter iter;
  SitSettings *settings;
  SitStyleProvider *item;

  for (item = sit_style_cascade_iter_init (cascade, &iter);
       item;
       item = sit_style_cascade_iter_next (cascade, &iter))
    {
      settings = sit_style_provider_get_settings (item);
      if (settings)
        {
          sit_style_cascade_iter_clear (&iter);
          return settings;
        }
    }

  sit_style_cascade_iter_clear (&iter);
  return NULL;
}

static SitCssValue *
sit_style_cascade_get_color (SitStyleProvider *provider,
                             const char              *name)
{
  SitStyleCascade *cascade = SIT_STYLE_CASCADE (provider);
  SitStyleCascadeIter iter;
  SitCssValue *color;
  SitStyleProvider *item;

  for (item = sit_style_cascade_iter_init (cascade, &iter);
       item;
       item = sit_style_cascade_iter_next (cascade, &iter))
    {
      color = sit_style_provider_get_color (item, name);
      if (color)
        {
          sit_style_cascade_iter_clear (&iter);
          return color;
        }
    }

  sit_style_cascade_iter_clear (&iter);
  return NULL;
}

static int
sit_style_cascade_get_scale (SitStyleProvider *provider)
{
  SitStyleCascade *cascade = SIT_STYLE_CASCADE (provider);

  return cascade->scale;
}

static SitCssKeyframes *
sit_style_cascade_get_keyframes (SitStyleProvider *provider,
                                 const char       *name)
{
  SitStyleCascade *cascade = SIT_STYLE_CASCADE (provider);
  SitStyleCascadeIter iter;
  SitCssKeyframes *keyframes;
  SitStyleProvider *item;

  for (item = sit_style_cascade_iter_init (cascade, &iter);
       item;
       item = sit_style_cascade_iter_next (cascade, &iter))
    {
      keyframes = sit_style_provider_get_keyframes (item, name);
      if (keyframes)
        {
          sit_style_cascade_iter_clear (&iter);
          return keyframes;
        }
    }

  sit_style_cascade_iter_clear (&iter);
  return NULL;
}

static void
sit_style_cascade_lookup (SitStyleProvider             *provider,
                          const SitCountingBloomFilter *filter,
                          SitCssNode                   *node,
                          SitCssLookup                 *lookup,
                          SitCssChange                 *change)
{
  SitStyleCascade *cascade = SIT_STYLE_CASCADE (provider);
  SitStyleCascadeIter iter;
  SitStyleProvider *item;
  SitCssChange iter_change;

  for (item = sit_style_cascade_iter_init (cascade, &iter);
       item;
       item = sit_style_cascade_iter_next (cascade, &iter))
    {
      sit_style_provider_lookup (item, filter, node, lookup,
                                 change ? &iter_change : NULL);
      if (change)
        *change |= iter_change;
    }
  sit_style_cascade_iter_clear (&iter);
}

static void
sit_style_cascade_emit_error (SitStyleProvider *provider,
                              SitCssSection    *section,
                              const GError     *error)
{
  SitStyleCascade *cascade = SIT_STYLE_CASCADE (provider);
  SitStyleCascadeIter iter;
  SitStyleProvider *item;

  for (item = sit_style_cascade_iter_init (cascade, &iter);
       item;
       item = sit_style_cascade_iter_next (cascade, &iter))
    {
      if (sit_style_provider_has_section (item, section))
        {
          sit_style_provider_emit_error (item, section, (GError *) error);
          break;
        }
    }

  sit_style_cascade_iter_clear (&iter);
}

static void
sit_style_cascade_provider_iface_init (SitStyleProviderInterface *iface)
{
  iface->get_color = sit_style_cascade_get_color;
  iface->get_settings = sit_style_cascade_get_settings;
  iface->get_scale = sit_style_cascade_get_scale;
  iface->get_keyframes = sit_style_cascade_get_keyframes;
  iface->lookup = sit_style_cascade_lookup;
  iface->emit_error = sit_style_cascade_emit_error;
}

G_DEFINE_TYPE_EXTENDED (SitStyleCascade, _sit_style_cascade, G_TYPE_OBJECT, 0,
                        G_IMPLEMENT_INTERFACE (SIT_TYPE_STYLE_PROVIDER,
                                               sit_style_cascade_provider_iface_init));

static void
sit_style_cascade_dispose (GObject *object)
{
  SitStyleCascade *cascade = SIT_STYLE_CASCADE (object);

  _sit_style_cascade_set_parent (cascade, NULL);
  g_array_unref (cascade->providers);

  G_OBJECT_CLASS (_sit_style_cascade_parent_class)->dispose (object);
}

static void
_sit_style_cascade_class_init (SitStyleCascadeClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_style_cascade_dispose;
}

static void
style_provider_data_clear (gpointer data_)
{
  SitStyleProviderData *data = data_;

  g_signal_handler_disconnect (data->provider, data->changed_signal_id);
  g_object_unref (data->provider);
}

static void
_sit_style_cascade_init (SitStyleCascade *cascade)
{
  cascade->scale = 1;

  cascade->providers = g_array_new (FALSE, FALSE, sizeof (SitStyleProviderData));
  g_array_set_clear_func (cascade->providers, style_provider_data_clear);
}

SitStyleCascade *
_sit_style_cascade_new (void)
{
  return g_object_new (SIT_TYPE_STYLE_CASCADE, NULL);
}

void
_sit_style_cascade_set_parent (SitStyleCascade *cascade,
                               SitStyleCascade *parent)
{
  sit_internal_return_if_fail (SIT_IS_STYLE_CASCADE (cascade));
  sit_internal_return_if_fail (parent == NULL || SIT_IS_STYLE_CASCADE (parent));

  if (cascade->parent == parent)
    return;

  if (parent)
    {
      g_object_ref (parent);
      g_signal_connect_swapped (parent,
                                "gtk-private-changed",
                                G_CALLBACK (sit_style_provider_changed),
                                cascade);
    }

  if (cascade->parent)
    {
      g_signal_handlers_disconnect_by_func (cascade->parent, 
                                            sit_style_provider_changed,
                                            cascade);
      g_object_unref (cascade->parent);
    }

  cascade->parent = parent;
}

void
_sit_style_cascade_add_provider (SitStyleCascade  *cascade,
                                 SitStyleProvider *provider,
                                 guint             priority)
{
  SitStyleProviderData data;
  guint i;

  sit_internal_return_if_fail (SIT_IS_STYLE_CASCADE (cascade));
  sit_internal_return_if_fail (SIT_IS_STYLE_PROVIDER (provider));
  sit_internal_return_if_fail (SIT_STYLE_PROVIDER (cascade) != provider);

  data.provider = g_object_ref (provider);
  data.priority = priority;
  data.changed_signal_id = g_signal_connect_swapped (provider,
                                                     "gtk-private-changed",
                                                     G_CALLBACK (sit_style_provider_changed),
                                                     cascade);

  /* ensure it gets removed first */
  _sit_style_cascade_remove_provider (cascade, provider);

  for (i = 0; i < cascade->providers->len; i++)
    {
      if (g_array_index (cascade->providers, SitStyleProviderData, i).priority > priority)
        break;
    }
  g_array_insert_val (cascade->providers, i, data);

  sit_style_provider_changed (SIT_STYLE_PROVIDER (cascade));
}

void
_sit_style_cascade_remove_provider (SitStyleCascade  *cascade,
                                    SitStyleProvider *provider)
{
  guint i;

  sit_internal_return_if_fail (SIT_IS_STYLE_CASCADE (cascade));
  sit_internal_return_if_fail (SIT_IS_STYLE_PROVIDER (provider));

  for (i = 0; i < cascade->providers->len; i++)
    {
      SitStyleProviderData *data = &g_array_index (cascade->providers, SitStyleProviderData, i);

      if (data->provider == provider)
        {
          g_array_remove_index (cascade->providers, i);
  
          sit_style_provider_changed (SIT_STYLE_PROVIDER (cascade));
          break;
        }
    }
}

void
_sit_style_cascade_set_scale (SitStyleCascade *cascade,
                              int              scale)
{
  sit_internal_return_if_fail (SIT_IS_STYLE_CASCADE (cascade));

  if (cascade->scale == scale)
    return;

  cascade->scale = scale;

  sit_style_provider_changed (SIT_STYLE_PROVIDER (cascade));
}

int
_sit_style_cascade_get_scale (SitStyleCascade *cascade)
{
  sit_internal_return_val_if_fail (SIT_IS_STYLE_CASCADE (cascade), 1);

  return cascade->scale;
}
