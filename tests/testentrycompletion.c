/* testentrycompletion.c
 * Copyright (C) 2004  Red Hat, Inc.
 * Author: Matthias Clasen
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"
#include <stdlib.h>
#include <string.h>
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/* Don't copy this bad example; inline RGB data is always a better
 * idea than inline XPMs.
 */
static const char *book_closed_xpm[] = {
"16 16 6 1",
"       c None s None",
".      c black",
"X      c red",
"o      c yellow",
"O      c #808080",
"#      c white",
"                ",
"       ..       ",
"     ..XX.      ",
"   ..XXXXX.     ",
" ..XXXXXXXX.    ",
".ooXXXXXXXXX.   ",
"..ooXXXXXXXXX.  ",
".X.ooXXXXXXXXX. ",
".XX.ooXXXXXX..  ",
" .XX.ooXXX..#O  ",
"  .XX.oo..##OO. ",
"   .XX..##OO..  ",
"    .X.#OO..    ",
"     ..O..      ",
"      ..        ",
"                "
};

static SitWidget *window = NULL;


/* Creates a tree model containing the completions */
static SitTreeModel *
create_simple_completion_model (void)
{
  SitListStore *store;
  SitTreeIter iter;
  
  store = sit_list_store_new (1, G_TYPE_STRING);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "GNOME", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "gnominious", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Gnomonic projection", -1);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "total", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totally", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "toto", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "tottery", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totterer", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Totten trust", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totipotent", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totipotency", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totemism", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totem pole", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Totara", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totalizer", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totalizator", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "totalitarianism", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "total parenteral nutrition", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "total hysterectomy", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "total eclipse", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Totipresence", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "Totipalmi", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "zombie", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "a\303\246x", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "a\303\246y", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, "a\303\246z", -1);
 
  return SIT_TREE_MODEL (store);
}

/* Creates a tree model containing the completions */
static SitTreeModel *
create_completion_model (void)
{
  SitListStore *store;
  SitTreeIter iter;
  GdkPixbuf *pixbuf;

  pixbuf = gdk_pixbuf_new_from_xpm_data ((const char **)book_closed_xpm);

  store = sit_list_store_new (2, GDK_TYPE_PIXBUF, G_TYPE_STRING);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "ambient", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "ambidextrously", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "ambidexter", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "ambiguity", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "American Party", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "American mountain ash", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "amelioration", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "Amelia Earhart", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "Totten trust", -1);
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 0, pixbuf, 1, "Laminated arch", -1);
 
  return SIT_TREE_MODEL (store);
}

static gboolean
match_func (SitEntryCompletion *completion,
	    const char         *key,
	    SitTreeIter        *iter,
	    gpointer            user_data)
{
  char *item = NULL;
  SitTreeModel *model;

  gboolean ret = FALSE;

  model = sit_entry_completion_get_model (completion);

  sit_tree_model_get (model, iter, 1, &item, -1);

  if (item != NULL)
    {
      g_print ("compare %s %s\n", key, item);
      if (strncmp (key, item, strlen (key)) == 0)
	ret = TRUE;

      g_free (item);
    }

  return ret;
}

static int timer_count = 0;

static const char *dynamic_completions[] = {
  "GNOME",
  "gnominious",
  "Gnomonic projection",
  "total",
  "totally",
  "toto",
  "tottery",
  "totterer",
  "Totten trust",
  "totipotent",
  "totipotency",
  "totemism",
  "totem pole",
  "Totara",
  "totalizer",
  "totalizator",
  "totalitarianism",
  "total parenteral nutrition",
  "total hysterectomy",
  "total eclipse",
  "Totipresence",
  "Totipalmi",
  "zombie"
};

static int
animation_timer (SitEntryCompletion *completion)
{
  SitTreeIter iter;
  int n_completions = G_N_ELEMENTS (dynamic_completions);
  int n;
  static SitListStore *old_store = NULL;
  SitListStore *store = SIT_LIST_STORE (sit_entry_completion_get_model (completion));

  if (timer_count % 10 == 0)
    {
      if (!old_store)
	{
	  g_print ("removing model!\n");

	  old_store = g_object_ref (store);
	  sit_entry_completion_set_model (completion, NULL);
	}
      else
	{
	  g_print ("readding model!\n");
	  
	  sit_entry_completion_set_model (completion, SIT_TREE_MODEL (old_store));
	  g_object_unref (old_store);
	  old_store = NULL;
	}

      timer_count ++;
      return TRUE;
    }

  if (!old_store)
    {
      if ((timer_count / n_completions) % 2 == 0)
	{
	  n = timer_count % n_completions;
	  sit_list_store_append (store, &iter);
	  sit_list_store_set (store, &iter, 0, dynamic_completions[n], -1);
	  
	}
      else
	{
	  if (sit_tree_model_get_iter_first (SIT_TREE_MODEL (store), &iter))
	    sit_list_store_remove (store, &iter);
	}
    }
  
  timer_count++;
  return TRUE;
}

static gboolean
match_selected_cb (SitEntryCompletion *completion,
		   SitTreeModel       *model,
		   SitTreeIter        *iter)
{
  char *str;
  SitWidget *entry;

  entry = sit_entry_completion_get_entry (completion);
  sit_tree_model_get (SIT_TREE_MODEL (model), iter, 1, &str, -1);
  sit_editable_set_text (SIT_EDITABLE (entry), str);
  sit_editable_set_position (SIT_EDITABLE (entry), -1);
  g_free (str);

  return TRUE;
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char *argv[])
{
  SitWidget *vbox;
  SitWidget *label;
  SitWidget *entry;
  SitEntryCompletion *completion;
  SitTreeModel *completion_model;
  SitCellRenderer *cell;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);
  sit_widget_set_margin_start (vbox, 5);
  sit_widget_set_margin_end (vbox, 5);
  sit_widget_set_margin_top (vbox, 5);
  sit_widget_set_margin_bottom (vbox, 5);
  sit_window_set_child (SIT_WINDOW (window), vbox);
    
  label = sit_label_new (NULL);

  sit_label_set_markup (SIT_LABEL (label), "Completion demo, try writing <b>total</b> or <b>gnome</b> for example.");
  sit_box_append (SIT_BOX (vbox), label);

  /* Create our first entry */
  entry = sit_entry_new ();
  
  /* Create the completion object */
  completion = sit_entry_completion_new ();
  sit_entry_completion_set_inline_completion (completion, TRUE);
  
  /* Assign the completion to the entry */
  sit_entry_set_completion (SIT_ENTRY (entry), completion);
  g_object_unref (completion);
  
  sit_box_append (SIT_BOX (vbox), entry);

  /* Create a tree model and use it as the completion model */
  completion_model = create_simple_completion_model ();
  sit_entry_completion_set_model (completion, completion_model);
  g_object_unref (completion_model);
  
  /* Use model column 0 as the text column */
  sit_entry_completion_set_text_column (completion, 0);

  /* Create our second entry */
  entry = sit_entry_new ();

  /* Create the completion object */
  completion = sit_entry_completion_new ();
  
  /* Assign the completion to the entry */
  sit_entry_set_completion (SIT_ENTRY (entry), completion);
  g_object_unref (completion);
  
  sit_box_append (SIT_BOX (vbox), entry);

  /* Create a tree model and use it as the completion model */
  completion_model = create_completion_model ();
  sit_entry_completion_set_model (completion, completion_model);
  sit_entry_completion_set_minimum_key_length (completion, 2);
  g_object_unref (completion_model);
  
  /* Use model column 1 as the text column */
  cell = sit_cell_renderer_pixbuf_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (completion), cell, FALSE);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (completion), cell, 
				  "pixbuf", 0, NULL); 

  cell = sit_cell_renderer_text_new ();
  sit_cell_layout_pack_start (SIT_CELL_LAYOUT (completion), cell, FALSE);
  sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (completion), cell, 
				  "text", 1, NULL); 
  
  sit_entry_completion_set_match_func (completion, match_func, NULL, NULL);
  g_signal_connect (completion, "match-selected", 
		    G_CALLBACK (match_selected_cb), NULL);

  /* Create our third entry */
  entry = sit_entry_new ();

  /* Create the completion object */
  completion = sit_entry_completion_new ();
  
  /* Assign the completion to the entry */
  sit_entry_set_completion (SIT_ENTRY (entry), completion);
  g_object_unref (completion);
  
  sit_box_append (SIT_BOX (vbox), entry);

  /* Create a tree model and use it as the completion model */
  completion_model = SIT_TREE_MODEL (sit_list_store_new (1, G_TYPE_STRING));

  sit_entry_completion_set_model (completion, completion_model);
  g_object_unref (completion_model);

  /* Use model column 0 as the text column */
  sit_entry_completion_set_text_column (completion, 0);

  /* Fill the completion dynamically */
  g_timeout_add (1000, (GSourceFunc) animation_timer, completion);

  /* Fourth entry */
  sit_box_append (SIT_BOX (vbox), sit_label_new ("Model-less entry completion"));

  entry = sit_entry_new ();

  /* Create the completion object */
  completion = sit_entry_completion_new ();

  /* Assign the completion to the entry */
  sit_entry_set_completion (SIT_ENTRY (entry), completion);
  g_object_unref (completion);

  sit_box_append (SIT_BOX (vbox), entry);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}


