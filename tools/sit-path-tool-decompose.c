/*  Copyright 2023 Red Hat, Inc.
 *
 * SIT is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * GLib is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with SIT; see the file COPYING.  If not,
 * see <http://www.gnu.org/licenses/>.
 *
 * Author: Matthias Clasen
 */

#include "config.h"

#include <sit/sit.h>
#include "sit-path-tool.h"

#include <glib/gi18n-lib.h>

static gboolean
foreach_cb (SitPathOperation        op,
            const graphene_point_t *pts,
            gsize                   n_pts,
            float                   weight,
            gpointer                user_data)
{
  SitPathBuilder *builder = user_data;

  switch (op)
    {
    case SIT_PATH_MOVE:
      sit_path_builder_move_to (builder, pts[0].x, pts[0].y);
      break;

    case SIT_PATH_CLOSE:
      sit_path_builder_close (builder);
      break;

    case SIT_PATH_LINE:
      sit_path_builder_line_to (builder, pts[1].x, pts[1].y);
      break;

    case SIT_PATH_QUAD:
      sit_path_builder_quad_to (builder, pts[1].x, pts[1].y,
                                         pts[2].x, pts[2].y);
      break;

    case SIT_PATH_CUBIC:
      sit_path_builder_cubic_to (builder, pts[1].x, pts[1].y,
                                          pts[2].x, pts[2].y,
                                          pts[3].x, pts[3].y);
      break;

    case SIT_PATH_CONIC:
      sit_path_builder_conic_to (builder, pts[1].x, pts[1].y,
                                          pts[2].x, pts[2].y,
                                          weight);
      break;

    default:
      g_assert_not_reached ();
    }

  return TRUE;
}

void
do_decompose (int *argc, const char ***argv)
{
  GError *error = NULL;
  gboolean allow_quad = FALSE;
  gboolean allow_cubic = FALSE;
  gboolean allow_conic = FALSE;
  char **args = NULL;
  GOptionContext *context;
  GOptionEntry entries[] = {
    { "allow-quad", 0, 0, G_OPTION_ARG_NONE, &allow_quad, N_("Allow quadratic Bézier curves"), NULL },
    { "allow-cubic", 0, 0, G_OPTION_ARG_NONE, &allow_cubic, N_("Allow cubic Bézier curves"), NULL },
    { "allow-conic", 0, 0, G_OPTION_ARG_NONE, &allow_conic, N_("Allow conic Bézier curves"), NULL },
    { G_OPTION_REMAINING, 0, 0, G_OPTION_ARG_FILENAME_ARRAY, &args, NULL, N_("PATH") },
    { NULL, },
  };
  SitPathForeachFlags flags;
  SitPath *path, *result;
  SitPathBuilder *builder;

  g_set_prgname ("sit-path-tool decompose");

  context = g_option_context_new (NULL);
  g_option_context_set_translation_domain (context, GETTEXT_PACKAGE);
  g_option_context_add_main_entries (context, entries, NULL);
  g_option_context_set_summary (context, _("Decompose a path."));

  if (!g_option_context_parse (context, argc, (char ***)argv, &error))
    {
      g_printerr ("%s\n", error->message);
      g_error_free (error);
      exit (1);
    }

  g_option_context_free (context);

  if (args == NULL)
    {
      g_printerr ("%s\n", _("No paths given."));
      exit (1);
    }

  path = get_path (args[0]);

  flags = 0;
  if (allow_quad)
    flags |= SIT_PATH_FOREACH_ALLOW_QUAD;
  if (allow_cubic)
    flags |= SIT_PATH_FOREACH_ALLOW_CUBIC;
  if (allow_conic)
    flags |= SIT_PATH_FOREACH_ALLOW_CONIC;

  builder = sit_path_builder_new ();

  sit_path_foreach (path, flags, foreach_cb, builder);

  result = sit_path_builder_free_to_path (builder);

  if (result)
    {
      char *str = sit_path_to_string (result);
      g_print ("%s\n", str);
      g_free (str);
    }
  else
    {
      g_printerr ("%s\n", _("That didn't work out."));
      exit (1);
    }
}
