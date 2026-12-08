/*  Copyright 2026 Red Hat, Inc.
 *
 * SIT is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * SIT is distributed in the hope that it will be useful,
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

#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <glib/gi18n-lib.h>
#include <glib/gprintf.h>
#include <glib/gstdio.h>
#include <sit/sit.h>
#include "sit-rendernode-tool.h"
#include "sit-tool-utils.h"

#define N_NODE_TYPES (SIT_ARITHMETIC_NODE + 1)

static int child_count[N_NODE_TYPES] = {
  [SIT_NOT_A_RENDER_NODE] = 0,
  [SIT_CONTAINER_NODE] = -1,
  [SIT_CAIRO_NODE] = 0,
  [SIT_COLOR_NODE] = 0,
  [SIT_LINEAR_GRADIENT_NODE] = 0,
  [SIT_REPEATING_LINEAR_GRADIENT_NODE] = 0,
  [SIT_RADIAL_GRADIENT_NODE] = 0,
  [SIT_REPEATING_RADIAL_GRADIENT_NODE] = 0,
  [SIT_CONIC_GRADIENT_NODE] = 0,
  [SIT_BORDER_NODE] = 0,
  [SIT_TEXTURE_NODE] = 0,
  [SIT_INSET_SHADOW_NODE] = 0,
  [SIT_OUTSET_SHADOW_NODE] = 0,
  [SIT_TRANSFORM_NODE] = 1,
  [SIT_OPACITY_NODE] = 1,
  [SIT_COLOR_MATRIX_NODE] = 1,
  [SIT_REPEAT_NODE] = 1,
  [SIT_CLIP_NODE] = 1,
  [SIT_ROUNDED_CLIP_NODE] = 1,
  [SIT_SHADOW_NODE] = 1,
  [SIT_BLEND_NODE] = 2,
  [SIT_CROSS_FADE_NODE] = 2,
  [SIT_TEXT_NODE] = 0,
  [SIT_BLUR_NODE] = 1,
  [SIT_RENDER_DEBUG_NODE] = 1,
  [SIT_TEXTURE_SCALE_NODE] = 0,
  [SIT_MASK_NODE] = 2,
  [SIT_STROKE_NODE] = 1,
  [SIT_FILL_NODE] = 1,
  [SIT_SUBSURFACE_NODE] = 1,
  [SIT_COMPONENT_TRANSFER_NODE] = 1,
  [SIT_COPY_NODE] = 1,
  [SIT_PASTE_NODE] = 0,
  [SIT_COMPOSITE_NODE] = 2,
  [SIT_ISOLATION_NODE] = 1,
  [SIT_DISPLACEMENT_NODE] = 2,
  [SIT_ARITHMETIC_NODE] = 2,
};

#define ANY_NODE 0xffff

typedef struct _NodePattern NodePattern;
struct _NodePattern
{
  SitRenderNodeType type;
  size_t count;
  NodePattern **children;
};

static void
node_pattern_free (NodePattern *pattern)
{
  if (pattern == NULL)
    return;

  for (size_t i = 0; i < pattern->count; i++)
    node_pattern_free (pattern->children[i]);
  g_free (pattern->children);
  g_free (pattern);
}

static SitRenderNodeType
find_render_node_type (const char *s,
                       size_t      len)
{
  for (unsigned int i = 1; i < N_NODE_TYPES; i++)
    {
      if (strncmp (s, get_node_name (i), len) == 0)
        return i;
    }

  return 0;
}

static NodePattern *
node_pattern_parse (const char **string)
{
  NodePattern *pattern;

  pattern = g_new0 (NodePattern, 1);

  if ((*string)[0] == '(')
    {
      const char *p;

      (*string)++;

      p = strchr (*string, ' ');
      if (!p)
        p = *string + strlen (*string);
      pattern->type = find_render_node_type (*string, p - *string);

      *string = p + 1;

      if (pattern->type == 0)
        {
          node_pattern_free (pattern);
          pattern = NULL;
        }
      else
        {
          if (pattern->type == SIT_CONTAINER_NODE)
            {
              p = strchr (*string, ' ');
              pattern->count = atoi (*string);
              *string = p + 1;
            }
          else
            pattern->count = child_count[pattern->type];

          pattern->children = g_new0 (NodePattern *, pattern->count);

          for (size_t i = 0; i < pattern->count; i++)
            {
              pattern->children[i] = node_pattern_parse (string);
              if (pattern->children[i] == NULL)
                {
                  node_pattern_free (pattern);
                  return NULL;
                }

              if (i + 1 < pattern->count)
                {
                  if ((*string)[0] != ' ')
                    {
                      node_pattern_free (pattern);
                      return NULL;
                    }

                  (*string)++;
                }
            }
        }

      if ((*string)[0] != ')')
        {
          node_pattern_free (pattern);
          return NULL;
        }
    }
  else if ((*string)[0] == '.')
    {
      pattern->type = ANY_NODE;
      pattern->count = 0;
      (*string)++;
    }
  else
    {
      const char *p;

      p = strpbrk (*string, " )");
      if (!p)
        p = *string + strlen (*string);

      pattern->type = find_render_node_type (*string, p - *string);
      if (pattern->type == 0)
        {
          node_pattern_free (pattern);
          return NULL;
        }
      pattern->count = 0;

      *string += strlen (get_node_name (pattern->type));
    }

  return pattern;
}

static gboolean
node_pattern_matches (NodePattern   *pattern,
                      SitRenderNode *node)
{
  SitRenderNode **children;
  size_t count;

  if (pattern->type == ANY_NODE)
    return TRUE;

  if (sit_render_node_get_node_type (node) != pattern->type)
    return FALSE;

  if (pattern->count == 0)
    return TRUE;

  children = sit_render_node_get_children (node, &count);
  if (count != pattern->count)
    return FALSE;

  for (size_t i = 0; i < count; i++)
    {
      if (!node_pattern_matches (pattern->children[i], children[i]))
        return FALSE;
    }

  return TRUE;
}

static void
node_pattern_count_matches (NodePattern   *pattern,
                            SitRenderNode *node,
                            size_t        *count)
{
  SitRenderNode **children;
  size_t n_children;

  if (node_pattern_matches (pattern, node))
    (*count)++;

  children = sit_render_node_get_children (node, &n_children);

  for (size_t i = 0; i < n_children; i++)
    node_pattern_count_matches (pattern, children[i], count);
}

static void
find_matches (const char *string,
              const char *filename)
{
  SitRenderNode *node;
  NodePattern *pattern;
  size_t count = 0;

  node = load_node_file (filename);
  pattern = node_pattern_parse (&string);
  if (pattern == NULL)
    {
      g_printerr (_("Failed to parse node pattern\n"));
      exit (1);
    }

  node_pattern_count_matches (pattern, node, &count);

  g_print ("found %zu matches\n", count);

  node_pattern_free (pattern);
  sit_render_node_unref (node);
}

void
do_match (int          *argc,
          const char ***argv)
{
  GOptionContext *context;
  char **filenames = NULL;
  const GOptionEntry entries[] = {
    { G_OPTION_REMAINING, 0, 0, G_OPTION_ARG_FILENAME_ARRAY, &filenames, NULL, N_("PATTERN FILE") },
    { NULL, }
  };
  GError *error = NULL;

  g_set_prgname ("sit-rendernode-tool match");
  context = g_option_context_new (NULL);
  g_option_context_set_translation_domain (context, GETTEXT_PACKAGE);
  g_option_context_add_main_entries (context, entries, NULL);
  g_option_context_set_summary (context, _("Match patterns in the render node."));

  if (!g_option_context_parse (context, argc, (char ***)argv, &error))
    {
      g_printerr ("%s\n", error->message);
      g_error_free (error);
      exit (1);
    }

  g_option_context_free (context);

  if (filenames == NULL)
    {
      g_printerr (_("No .node file specified\n"));
      exit (1);
    }

  if (g_strv_length (filenames) != 2)
    {
      g_printerr (_("Can only accept a pattern and a single .node file\n"));
      exit (1);
    }

  find_matches (filenames[0], filenames[1]);

  g_strfreev (filenames);
}
