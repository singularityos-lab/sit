/* SPDX-License-Identifier: LGPL-2.1-or-later */

#include "config.h"

#include "siticoprivate.h"

#include <glib/gi18n-lib.h>
#include "sitbmpprivate.h"
#include "sitpngprivate.h"
#include "sitprofilerprivate.h"

#define DIRECTORY_SIZE 6
#define ENTRY_SIZE 16

static guint32
read32 (const guchar *data)
{
  return (guint32) data[0] |
         ((guint32) data[1] << 8) |
         ((guint32) data[2] << 16) |
         ((guint32) data[3] << 24);
}

static guint
entry_size (const guchar *entry)
{
  return entry[0] ? entry[0] : 256;
}

static gboolean
entry_is_better (const guchar *entry,
                 const guchar *best,
                 gboolean      icon)
{
  guint area = entry_size (entry) * entry_size (entry + 1);
  guint best_area = entry_size (best) * entry_size (best + 1);

  if (area != best_area)
    return area > best_area;

  if (icon && (entry[6] | entry[7] << 8) != (best[6] | best[7] << 8))
    return (entry[6] | entry[7] << 8) > (best[6] | best[7] << 8);

  return read32 (entry + 8) > read32 (best + 8);
}

SitTexture *
sit_load_ico (GBytes  *bytes,
              GError **error)
{
  const guchar *data, *best = NULL;
  SitTexture *texture;
  gsize size;
  guint count, i;
  guint32 offset, length;
  gboolean icon;
  G_GNUC_UNUSED guint64 before = SIT_PROFILER_CURRENT_TIME;

  data = g_bytes_get_data (bytes, &size);
  icon = data[2] == 1;
  count = data[4] | (data[5] << 8);

  for (i = 0; i < count; i++)
    {
      const guchar *entry = data + DIRECTORY_SIZE + (gsize) i * ENTRY_SIZE;

      if (DIRECTORY_SIZE + (gsize) (i + 1) * ENTRY_SIZE > size)
        break;

      offset = read32 (entry + 12);
      length = read32 (entry + 8);
      if (offset >= size || length > size - offset || length < 8)
        continue;

      if (best == NULL || entry_is_better (entry, best, icon))
        best = entry;
    }

  if (best == NULL)
    {
      g_set_error_literal (error,
                           SIT_TEXTURE_ERROR, SIT_TEXTURE_ERROR_CORRUPT_IMAGE,
                           _("Error reading ICO data"));
      return NULL;
    }

  offset = read32 (best + 12);
  length = read32 (best + 8);

  if (memcmp (data + offset, "\x89PNG", 4) == 0)
    {
      GBytes *png = g_bytes_new_from_bytes (bytes, offset, length);

      texture = sit_load_png (png, NULL, error);
      g_bytes_unref (png);
    }
  else
    texture = sit_load_dib (data + offset, length, 0, 0, TRUE, error);

  sit_profiler_end_mark (before, "Load ico", NULL);

  return texture;
}
