/*
 * Copyright © 2018 Benjamin Otte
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
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#pragma once

#include <glib.h>

G_BEGIN_DECLS

typedef enum {
  SIT_DIFF_OK = 0,
  SIT_DIFF_ABORTED,
} SitDiffResult;

typedef SitDiffResult (* SitKeepFunc)   (gconstpointer elem1, gconstpointer elem2, gpointer data);
typedef SitDiffResult (* SitDeleteFunc) (gconstpointer elem, gsize idx, gpointer data);
typedef SitDiffResult (* SitInsertFunc) (gconstpointer elem, gsize idx, gpointer data);

typedef struct _SitDiffSettings SitDiffSettings;

SitDiffSettings *       sit_diff_settings_new                   (GCompareDataFunc        compare_func,
                                                                 SitKeepFunc             keep_func,
                                                                 SitDeleteFunc           delete_func,
                                                                 SitInsertFunc           insert_func);
void                    sit_diff_settings_free                  (SitDiffSettings        *settings);
void                    sit_diff_settings_set_allow_abort       (SitDiffSettings        *settings,
                                                                 gboolean                allow_abort);

SitDiffResult           sit_diff                                (gconstpointer          *elem1,
                                                                 gsize                   n1,
                                                                 gconstpointer          *elem2,
                                                                 gsize                   n2,
                                                                 const SitDiffSettings  *settings,
                                                                 gpointer                data);

G_END_DECLS

