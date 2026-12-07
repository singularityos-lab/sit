/*
 * Copyright (C) 2023 GNOME Foundation Inc.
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
 * Authors: Alice Mikhaylenko <alicem@gnome.org>
 */

#include "sitcsscustompropertypoolprivate.h"

struct _SitCssCustomPropertyPool
{
  GObject parent_instance;

  GArray *names;
  GHashTable *name_mappings;
};

struct _SitCssCustomPropertyName
{
  int ref_count;
  char *name;
};

typedef struct _SitCssCustomPropertyName SitCssCustomPropertyName;

static SitCssCustomPropertyPool *instance = NULL;

G_DEFINE_FINAL_TYPE (SitCssCustomPropertyPool, sit_css_custom_property_pool, G_TYPE_OBJECT)

static void
clear_custom_property_name (SitCssCustomPropertyName *name)
{
  g_clear_pointer (&name->name, g_free);
}

static void
sit_css_custom_property_pool_finalize (GObject *object)
{
  SitCssCustomPropertyPool *self = (SitCssCustomPropertyPool *)object;

  g_hash_table_unref (self->name_mappings);
  g_array_unref (self->names);

  G_OBJECT_CLASS (sit_css_custom_property_pool_parent_class)->finalize (object);
}

static void
sit_css_custom_property_pool_class_init (SitCssCustomPropertyPoolClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = sit_css_custom_property_pool_finalize;
}

static void
sit_css_custom_property_pool_init (SitCssCustomPropertyPool *self)
{
  self->name_mappings = g_hash_table_new (g_str_hash, g_str_equal);
  self->names = g_array_new (FALSE, FALSE, sizeof (SitCssCustomPropertyName));

  g_array_set_clear_func (self->names, (GDestroyNotify) clear_custom_property_name);
}

SitCssCustomPropertyPool *
sit_css_custom_property_pool_get (void)
{
  if (instance == NULL)
    instance = g_object_new (SIT_TYPE_CSS_CUSTOM_PROPERTY_POOL, NULL);

  return instance;
}

int
sit_css_custom_property_pool_add (SitCssCustomPropertyPool *self,
                                  const char               *str)
{
  SitCssCustomPropertyName name;
  int id;

  id = sit_css_custom_property_pool_lookup (self, str);
  if (id > 0)
    return sit_css_custom_property_pool_ref (self, id);

  name.ref_count = 1;
  name.name = g_strdup (str);

  // TODO reuse slots after they're gone
  g_array_append_val (self->names, name);

  id = self->names->len;

  g_hash_table_insert (self->name_mappings, (char *) name.name, GINT_TO_POINTER (id));

  return id;
}

int
sit_css_custom_property_pool_lookup (SitCssCustomPropertyPool *self,
                                     const char               *str)
{
  gpointer id;

  id = g_hash_table_lookup (self->name_mappings, str);

  return GPOINTER_TO_INT (id);
}

int
sit_css_custom_property_pool_ref (SitCssCustomPropertyPool *self,
                                  int                       id)
{
  SitCssCustomPropertyName *name;

  name = &g_array_index (self->names, SitCssCustomPropertyName, id - 1);

  name->ref_count++;

  return id;
}

void
sit_css_custom_property_pool_unref (SitCssCustomPropertyPool *self,
                                    int                       id)
{
  SitCssCustomPropertyName *name;

  name = &g_array_index (self->names, SitCssCustomPropertyName, id - 1);

  g_assert (name->ref_count > 0);

  name->ref_count--;

  if (name->ref_count == 0)
    {
      g_hash_table_remove (self->name_mappings, name->name);
      clear_custom_property_name (name);
    }
}

const char *
sit_css_custom_property_pool_get_name (SitCssCustomPropertyPool *self,
                                       int                       id)
{
  SitCssCustomPropertyName *name;

  name = &g_array_index (self->names, SitCssCustomPropertyName, id - 1);

  return name->name;
}
