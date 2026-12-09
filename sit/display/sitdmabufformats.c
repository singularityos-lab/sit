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

#include <glib-object.h>
#include "sitdmabufformatsprivate.h"


/**
 * SitDmabufFormats:
 *
 * Provides information about supported DMA buffer formats.
 *
 * You can query whether a given format is supported with
 * [method@Sit.DmabufFormats.contains] and you can iterate
 * over the list of all supported formats with
 * [method@Sit.DmabufFormats.get_n_formats] and
 * [method@Sit.DmabufFormats.get_format].
 *
 * The list of supported formats is sorted by preference,
 * with the best formats coming first.
 *
 * The list may contains (format, modifier) pairs where the modifier
 * is `DMA_FORMAT_MOD_INVALID`, indicating that **_implicit modifiers_**
 * may be used with this format.
 *
 * See [class@Sit.DmabufTextureBuilder] for more information
 * about DMA buffers.
 *
 * Note that DMA buffers only exist on Linux.
 *
 * Since: 4.14
 */

struct _SitDmabufFormats
{
  int ref_count;

  gsize n_formats;
  SitDmabufFormat *formats;
};

G_DEFINE_BOXED_TYPE (SitDmabufFormats, sit_dmabuf_formats, sit_dmabuf_formats_ref, sit_dmabuf_formats_unref)

/**
 * sit_dmabuf_formats_ref:
 * @formats: a `SitDmabufFormats`
 *
 * Increases the reference count of @formats.
 *
 * Returns: the passed-in object
 *
 * Since: 4.14
 */
SitDmabufFormats *
sit_dmabuf_formats_ref (SitDmabufFormats *formats)
{
  formats->ref_count++;

  return formats;
}

/**
 * sit_dmabuf_formats_unref:
 * @formats: a `SitDmabufFormats`
 *
 * Decreases the reference count of @formats.
 *
 * When the reference count reaches zero,
 * the object is freed.
 *
 * Since: 4.14
 */
void
sit_dmabuf_formats_unref (SitDmabufFormats *formats)
{
  formats->ref_count--;

  if (formats->ref_count > 0)
    return;

   g_free (formats->formats);
   g_free (formats);
}

/**
 * sit_dmabuf_formats_get_n_formats:
 * @formats: a `SitDmabufFormats`
 *
 * Returns the number of formats that the @formats object
 * contains.
 *
 * Note that DMA buffers are a Linux concept, so on other
 * platforms, [method@Sit.DmabufFormats.get_n_formats] will
 * always return zero.
 *
 * Returns: the number of formats
 *
 * Since: 4.14
 */
gsize
sit_dmabuf_formats_get_n_formats (SitDmabufFormats *formats)
{
  return formats->n_formats;
}

/**
 * sit_dmabuf_formats_get_format:
 * @formats: a `SitDmabufFormats`
 * @idx: the index of the format to return
 * @fourcc: (out): return location for the format code
 * @modifier: (out): return location for the format modifier
 *
 * Gets the fourcc code and modifier for a format
 * that is contained in @formats.
 *
 * Since: 4.14
 */
void
sit_dmabuf_formats_get_format (SitDmabufFormats *formats,
                               gsize             idx,
                               guint32          *fourcc,
                               guint64          *modifier)
{
  SitDmabufFormat *format;

  g_return_if_fail (idx < formats->n_formats);
  g_return_if_fail (fourcc != NULL);
  g_return_if_fail (modifier != NULL);

  format = &formats->formats[idx];

  *fourcc = format->fourcc;
  *modifier = format->modifier;
}

/**
 * sit_dmabuf_formats_contains:
 * @formats: a `SitDmabufFormats`
 * @fourcc: a format code
 * @modifier: a format modifier
 *
 * Returns whether a given format is contained in @formats.
 *
 * Returns: `TRUE` if the format specified by the arguments
 *   is part of @formats
 *
 * Since: 4.14
 */
gboolean
sit_dmabuf_formats_contains (SitDmabufFormats *formats,
                             guint32           fourcc,
                             guint64           modifier)
{
  for (gsize i = 0; i < formats->n_formats; i++)
    {
      SitDmabufFormat *format = &formats->formats[i];

      if (format->fourcc == fourcc && format->modifier == modifier)
        return TRUE;
    }

  return FALSE;
}

/*< private >
 * sit_dmabuf_formats_new:
 * @formats: the formats
 * @n_formats: the length of @formats
 *
 * Creates a new `SitDmabufFormats struct for
 * the given formats.
 *
 * The @formats array is expected to be sorted
 * by preference.
 *
 * Returns: (transfer full): the new `SitDmabufFormats`
 *
 * Since: 4.14
 */
SitDmabufFormats *
sit_dmabuf_formats_new (SitDmabufFormat *formats,
                        gsize            n_formats)
{
  SitDmabufFormats *self;

  self = g_new0 (SitDmabufFormats, 1);

  self->ref_count = 1;
  self->n_formats = n_formats;
  self->formats = g_new (SitDmabufFormat, n_formats);

  if (n_formats != 0)
    memcpy (self->formats, formats, n_formats * sizeof (SitDmabufFormat));

  return self;
}

const SitDmabufFormat *
sit_dmabuf_formats_peek_formats (SitDmabufFormats *self)
{
  return self->formats;
}

/**
 * sit_dmabuf_formats_equal:
 * @formats1: (nullable): a `SitDmabufFormats`
 * @formats2: (nullable): another `SitDmabufFormats`
 *
 * Returns whether @formats1 and @formats2 contain the
 * same dmabuf formats, in the same order.
 *
 * Returns: `TRUE` if @formats1 and @formats2 are equal
 *
 * Since: 4.14
 */
gboolean
sit_dmabuf_formats_equal (const SitDmabufFormats *formats1,
                          const SitDmabufFormats *formats2)
{
  if (formats1 == formats2)
    return TRUE;

  if (formats1 == NULL || formats2 == NULL)
    return FALSE;

  if (formats1->n_formats != formats2->n_formats)
    return FALSE;

  for (gsize i = 0; i < formats1->n_formats; i++)
    {
      SitDmabufFormat *f1 = &formats1->formats[i];
      SitDmabufFormat *f2 = &formats2->formats[i];

      if (f1->fourcc != f2->fourcc ||
          f1->modifier != f2->modifier)
        return FALSE;
    }

  return TRUE;
}
