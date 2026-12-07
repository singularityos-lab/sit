/*
 * Copyright (C) 2005 Novell, Inc.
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
 *
 * Author: Anders Carlsson <andersca@imendio.com>
 *
 * Based on nautilus-query.c
 */

#include "config.h"
#include <string.h>

#include "sitquery.h"

struct _SitQueryPrivate
{
  char *text;
  GFile *location;
  GList *mime_types;
  char **words;
};

G_DEFINE_TYPE_WITH_PRIVATE (SitQuery, sit_query, G_TYPE_OBJECT)

static void
finalize (GObject *object)
{
  SitQuery *query = SIT_QUERY (object);
  SitQueryPrivate *priv = sit_query_get_instance_private (query);

  g_clear_object (&priv->location);
  g_free (priv->text);
  g_strfreev (priv->words);

  G_OBJECT_CLASS (sit_query_parent_class)->finalize (object);
}

static void
sit_query_class_init (SitQueryClass *class)
{
  GObjectClass *gobject_class;

  gobject_class = G_OBJECT_CLASS (class);
  gobject_class->finalize = finalize;
}

static void
sit_query_init (SitQuery *query)
{
}

SitQuery *
sit_query_new (void)
{
  return g_object_new (SIT_TYPE_QUERY,  NULL);
}


const char *
sit_query_get_text (SitQuery *query)
{
  SitQueryPrivate *priv = sit_query_get_instance_private (query);

  return priv->text;
}

void
sit_query_set_text (SitQuery    *query,
                    const char *text)
{
  SitQueryPrivate *priv = sit_query_get_instance_private (query);

  g_free (priv->text);
  priv->text = g_strdup (text);

  g_strfreev (priv->words);
  priv->words = NULL;
}

GFile *
sit_query_get_location (SitQuery *query)
{
  SitQueryPrivate *priv = sit_query_get_instance_private (query);

  return priv->location;
}

void
sit_query_set_location (SitQuery *query,
                        GFile    *file)
{
  SitQueryPrivate *priv = sit_query_get_instance_private (query);

  g_set_object (&priv->location, file);
}

static char *
prepare_string_for_compare (const char *string)
{
  char *normalized, *res;

  normalized = g_utf8_normalize (string, -1, G_NORMALIZE_NFD);
  res = g_utf8_strdown (normalized, -1);
  g_free (normalized);

  return res;
}

gboolean
sit_query_matches_string (SitQuery    *query,
                          const char *string)
{
  SitQueryPrivate *priv = sit_query_get_instance_private (query);
  char *prepared;
  gboolean found;
  int i;

  if (!priv->text)
    return FALSE;

  if (!priv->words)
    {
      prepared = prepare_string_for_compare (priv->text);
      priv->words = g_strsplit (prepared, " ", -1);
      g_free (prepared);
    }

  prepared = prepare_string_for_compare (string);

  found = TRUE;
  for (i = 0; priv->words[i]; i++)
    {
      if (strstr (prepared, priv->words[i]) == NULL)
        {
          found = FALSE;
          break;
        }
    }

  g_free (prepared);

  return found;
}
