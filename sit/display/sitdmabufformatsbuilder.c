/* sitdmabufformats.c
 *
 * Copyright 2023 Red Hat, Inc.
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

#include <config.h>

#include "sitdmabufformatsbuilderprivate.h"

#include "sitdmabufformatsprivate.h"


#define SIT_ARRAY_NAME sit_dmabuf_formats_builder
#define SIT_ARRAY_TYPE_NAME SitDmabufFormatsBuilder
#define SIT_ARRAY_ELEMENT_TYPE SitDmabufFormat
#define SIT_ARRAY_BY_VALUE 1
#define SIT_ARRAY_PREALLOC 1024
#define SIT_ARRAY_NO_MEMSET 1
#include "sit/display/sitarrayimpl.c"

/* NB: We keep duplicates in the list for ease of use. Only when creating the final
 * SitDmabufFormats do we actually remove duplicates.
 */

SitDmabufFormatsBuilder *
sit_dmabuf_formats_builder_new (void)
{
  SitDmabufFormatsBuilder *result = g_new (SitDmabufFormatsBuilder, 1);

  sit_dmabuf_formats_builder_init (result);

  return result;
}

static int
sit_dmabuf_format_compare (gconstpointer data_a,
                           gconstpointer data_b)
{
  const SitDmabufFormat *a = data_a;
  const SitDmabufFormat *b = data_b;

  if (a->fourcc == b->fourcc)
    return (a->modifier - b->modifier) >> 8 * (sizeof (gint64) - sizeof (gint));
  else
    return a->fourcc - b->fourcc;

}

static gboolean
sit_dmabuf_format_equal (gconstpointer data_a,
                         gconstpointer data_b)
{
  const SitDmabufFormat *a = data_a;
  const SitDmabufFormat *b = data_b;

  return a->fourcc == b->fourcc &&
         a->modifier == b->modifier;
}

static void
sit_dmabuf_formats_builder_sort (SitDmabufFormatsBuilder *self)
{
  qsort (sit_dmabuf_formats_builder_get_data (self),
         sit_dmabuf_formats_builder_get_size (self),
         sizeof (SitDmabufFormat),
         sit_dmabuf_format_compare);
}

/* list must be sorted */
static void
sit_dmabuf_formats_builder_remove_duplicates (SitDmabufFormatsBuilder *self)
{
  gsize i, j;

  for (i = 1, j = 0; i < sit_dmabuf_formats_builder_get_size (self); i++)
    {
      if (sit_dmabuf_format_equal (sit_dmabuf_formats_builder_get (self, i),
                                   sit_dmabuf_formats_builder_get (self, j)))
        continue;

      j++;
      if (i != j)
        *sit_dmabuf_formats_builder_index (self, j) = *sit_dmabuf_formats_builder_index (self, i);
    }
}

SitDmabufFormats *
sit_dmabuf_formats_builder_free_to_formats (SitDmabufFormatsBuilder *self)
{
  SitDmabufFormats *formats;

  sit_dmabuf_formats_builder_sort (self);
  sit_dmabuf_formats_builder_remove_duplicates (self);

  formats = sit_dmabuf_formats_new (sit_dmabuf_formats_builder_get_data (self),
                                    sit_dmabuf_formats_builder_get_size (self));
  sit_dmabuf_formats_builder_clear (self);
  g_free (self);

  return formats;
}

void
sit_dmabuf_formats_builder_add_format (SitDmabufFormatsBuilder *self,
                                       guint32                  fourcc,
                                       guint64                  modifier)
{
  sit_dmabuf_formats_builder_append (self, &(SitDmabufFormat) { fourcc, modifier });
}

void
sit_dmabuf_formats_builder_add_formats (SitDmabufFormatsBuilder *self,
                                        SitDmabufFormats        *formats)
{
  sit_dmabuf_formats_builder_splice (self,
                                     sit_dmabuf_formats_builder_get_size (self),
                                     0,
                                     FALSE,
                                     sit_dmabuf_formats_peek_formats (formats),
                                     sit_dmabuf_formats_get_n_formats (formats));
}
