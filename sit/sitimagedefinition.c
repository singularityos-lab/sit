/* GTK - The GIMP Toolkit
 * Copyright (C) 2015 Benjamin Otte <otte@gnome.org>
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

#include "sitimagedefinitionprivate.h"

typedef struct _SitImageDefinitionEmpty SitImageDefinitionEmpty;
typedef struct _SitImageDefinitionIconName SitImageDefinitionIconName;
typedef struct _SitImageDefinitionGIcon SitImageDefinitionGIcon;
typedef struct _SitImageDefinitionPaintable SitImageDefinitionPaintable;

struct _SitImageDefinitionEmpty {
  SitImageType type;
  int ref_count;
};

struct _SitImageDefinitionIconName {
  SitImageType type;
  int ref_count;

  char *icon_name;
};

struct _SitImageDefinitionGIcon {
  SitImageType type;
  int ref_count;

  GIcon *gicon;
};

struct _SitImageDefinitionPaintable {
  SitImageType type;
  int ref_count;

  GdkPaintable *paintable;
};

union _SitImageDefinition
{
  SitImageType type;
  SitImageDefinitionEmpty empty;
  SitImageDefinitionIconName icon_name;
  SitImageDefinitionGIcon gicon;
  SitImageDefinitionPaintable paintable;
};

SitImageDefinition *
sit_image_definition_new_empty (void)
{
  static SitImageDefinitionEmpty empty = { SIT_IMAGE_EMPTY, 1 };

  return sit_image_definition_ref ((SitImageDefinition *) &empty);
}

static inline SitImageDefinition *
sit_image_definition_alloc (SitImageType type)
{
  static gsize sizes[] = {
    sizeof (SitImageDefinitionEmpty),
    sizeof (SitImageDefinitionIconName),
    sizeof (SitImageDefinitionGIcon),
    sizeof (SitImageDefinitionPaintable)
  };
  SitImageDefinition *def;

  g_assert (type < G_N_ELEMENTS (sizes));

  def = g_malloc0 (sizes[type]);
  def->type = type;
  def->empty.ref_count = 1;

  return def;
}

SitImageDefinition *
sit_image_definition_new_icon_name (const char *icon_name)
{
  SitImageDefinition *def;

  if (icon_name == NULL || icon_name[0] == '\0')
    return NULL;

  def = sit_image_definition_alloc (SIT_IMAGE_ICON_NAME);
  def->icon_name.icon_name = g_strdup (icon_name);

  return def;
}

SitImageDefinition *
sit_image_definition_new_gicon (GIcon *gicon)
{
  SitImageDefinition *def;

  if (gicon == NULL)
    return NULL;

  def = sit_image_definition_alloc (SIT_IMAGE_GICON);
  def->gicon.gicon = g_object_ref (gicon);

  return def;
}

SitImageDefinition *
sit_image_definition_new_paintable (GdkPaintable *paintable)
{
  SitImageDefinition *def;

  if (paintable == NULL)
    return NULL;

  def = sit_image_definition_alloc (SIT_IMAGE_PAINTABLE);
  def->paintable.paintable = g_object_ref (paintable);

  return def;
}

SitImageDefinition *
sit_image_definition_ref (SitImageDefinition *def)
{
  SitImageDefinitionEmpty *empty = (SitImageDefinitionEmpty *) def;

  empty->ref_count++;

  return def;
}

void
sit_image_definition_unref (SitImageDefinition *def)
{
  SitImageDefinitionEmpty *empty = (SitImageDefinitionEmpty *) def;

  empty->ref_count--;

  if (empty->ref_count > 0)
    return;

  switch (def->type)
    {
    default:
    case SIT_IMAGE_EMPTY:
      g_assert_not_reached ();
      break;
    case SIT_IMAGE_PAINTABLE:
      {
        SitImageDefinitionPaintable *paintable = (SitImageDefinitionPaintable *) def;
        g_object_unref (paintable->paintable);
      }
      break;
    case SIT_IMAGE_ICON_NAME:
      {
        SitImageDefinitionIconName *icon_name = (SitImageDefinitionIconName *) def;
        g_free (icon_name->icon_name);
      }
      break;
    case SIT_IMAGE_GICON:
      {
        SitImageDefinitionGIcon *gicon = (SitImageDefinitionGIcon *) def;
        g_object_unref (gicon->gicon);
      }
      break;
    }

  g_free (def);
}

SitImageType
sit_image_definition_get_storage_type (const SitImageDefinition *def)
{
  return def->type;
}

int
sit_image_definition_get_scale (const SitImageDefinition *def)
{
  switch (def->type)
    {
    default:
      g_assert_not_reached ();
    case SIT_IMAGE_EMPTY:
    case SIT_IMAGE_PAINTABLE:
    case SIT_IMAGE_ICON_NAME:
    case SIT_IMAGE_GICON:
      return 1;
    }
}

const char *
sit_image_definition_get_icon_name (const SitImageDefinition *def)
{
  const SitImageDefinitionIconName *icon_name = (const SitImageDefinitionIconName *) def;

  if (def->type != SIT_IMAGE_ICON_NAME)
    return NULL;

  return icon_name->icon_name;
}

GIcon *
sit_image_definition_get_gicon (const SitImageDefinition *def)
{
  const SitImageDefinitionGIcon *gicon = (const SitImageDefinitionGIcon *) def;

  if (def->type != SIT_IMAGE_GICON)
    return NULL;

  return gicon->gicon;
}

GdkPaintable *
sit_image_definition_get_paintable (const SitImageDefinition *def)
{
  const SitImageDefinitionPaintable *paintable = (const SitImageDefinitionPaintable *) def;

  if (def->type != SIT_IMAGE_PAINTABLE)
    return NULL;

  return paintable->paintable;
}
