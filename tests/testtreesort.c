/* testtreesort.c
 * Copyright (C) 2001 Red Hat, Inc
 * Author: Jonathan Blandford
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
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

typedef struct _ListSort ListSort;
struct _ListSort
{
  const char *word_1;
  const char *word_2;
  const char *word_3;
  const char *word_4;
  int number_1;
};

static ListSort data[] =
{
  { "Apples", "Transmogrify long word to demonstrate weirdness", "Exculpatory", "Gesundheit", 30 },
  { "Oranges", "Wicker", "Adamantine", "Convivial", 10 },
  { "Bovine Spongiform Encephilopathy", "Sleazebucket", "Mountaineer", "Pander", 40 },
  { "Foot and Mouth", "Lampshade", "Skim Milk\nFull Milk", "Viewless", 20 },
  { "Blood,\nsweat,\ntears", "The Man", "Horses", "Muckety-Muck", 435 },
  { "Rare Steak", "Siam", "Watchdog", "Xantippe" , 99999 },
  { "SIGINT", "Rabbit Breath", "Alligator", "Bloodstained", 4123 },
  { "Google", "Chrysanthemums", "Hobnob", "Leapfrog", 1 },
  { "Technology fibre optic", "Turtle", "Academe", "Lonely", 3 },
  { "Freon", "Harpes", "Quidditch", "Reagan", 6},
  { "Transposition", "Fruit Basket", "Monkey Wort", "Glogg", 54 },
  { "Fern", "Glasnost and Perestroika", "Latitude", "Bomberman!!!", 2 },
  {NULL, }
};

static ListSort childdata[] =
{
  { "Heineken", "Nederland", "Wanda de vis", "Electronische post", 2},
  { "Hottentottententententoonstelling", "Rotterdam", "Ionentransport", "Palm", 45},
  { "Fruitvlieg", "Eigenfrequentie", "Supernoodles", "Ramen", 2002},
  { "Gereedschapskist", "Stelsel van lineaire vergelijkingen", "Tulpen", "Badlaken", 1311},
  { "Stereoinstallatie", "Rood tapijt", "Het periodieke systeem der elementen", "Laaste woord", 200},
  {NULL, }
};
  

enum
{
  WORD_COLUMN_1 = 0,
  WORD_COLUMN_2,
  WORD_COLUMN_3,
  WORD_COLUMN_4,
  NUMBER_COLUMN_1,
  NUM_COLUMNS
};

static void
switch_search_method (SitWidget *button,
		      gpointer   tree_view)
{
  if (!sit_tree_view_get_search_entry (SIT_TREE_VIEW (tree_view)))
    {
      gpointer search_entry = g_object_get_data (tree_view, "my-search-entry");
      sit_tree_view_set_search_entry (SIT_TREE_VIEW (tree_view), SIT_EDITABLE (search_entry));
    }
  else
    sit_tree_view_set_search_entry (SIT_TREE_VIEW (tree_view), NULL);
}

static void
quit_cb (SitWidget *widget,
         gpointer   user_data)
{
  gboolean *done = user_data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *vbox;
  SitWidget *scrolled_window;
  SitWidget *tree_view;
  SitTreeStore *model;
  SitTreeModel *smodel = NULL;
  SitTreeModel *ssmodel = NULL;
  SitCellRenderer *renderer;
  SitTreeViewColumn *column;
  SitTreeIter iter;
  int i;

  SitWidget *entry, *button;
  SitWidget *window2, *vbox2, *scrolled_window2, *tree_view2;
  SitWidget *window3, *vbox3, *scrolled_window3, *tree_view3;
  gboolean done = FALSE;

  sit_init ();

  /**
   * First window - Just a SitTreeStore
   */

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Words, words, words - Window 1");
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
  sit_box_append (SIT_BOX (vbox), sit_label_new ("Jonathan and Kristian's list of cool words. (And Anders' cool list of numbers) \n\nThis is just a SitTreeStore"));
  sit_window_set_child (SIT_WINDOW (window), vbox);

  entry = sit_entry_new ();
  sit_box_append (SIT_BOX (vbox), entry);

  button = sit_button_new_with_label ("Switch search method");
  sit_box_append (SIT_BOX (vbox), button);

  scrolled_window = sit_scrolled_window_new ();
  sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (scrolled_window), TRUE);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window), SIT_POLICY_AUTOMATIC, SIT_POLICY_AUTOMATIC);
  sit_widget_set_vexpand (scrolled_window, TRUE);
  sit_box_append (SIT_BOX (vbox), scrolled_window);

  model = sit_tree_store_new (NUM_COLUMNS, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);

/*
  smodel = sit_tree_model_sort_new_with_model (SIT_TREE_MODEL (model));
  ssmodel = sit_tree_model_sort_new_with_model (SIT_TREE_MODEL (smodel));
*/
  tree_view = sit_tree_view_new_with_model (SIT_TREE_MODEL (model));

  sit_tree_view_set_search_entry (SIT_TREE_VIEW (tree_view), SIT_EDITABLE (entry));
  g_object_set_data (G_OBJECT (tree_view), "my-search-entry", entry);
  g_signal_connect (button, "clicked",
		    G_CALLBACK (switch_search_method), tree_view);

 /* sit_tree_selection_set_select_function (sit_tree_view_get_selection (SIT_TREE_VIEW (tree_view)), select_func, NULL, NULL);*/

  /* 12 iters now, 12 later... */
  for (i = 0; data[i].word_1 != NULL; i++)
    {
      int k;
      SitTreeIter child_iter;


      sit_tree_store_prepend (SIT_TREE_STORE (model), &iter, NULL);
      sit_tree_store_set (SIT_TREE_STORE (model), &iter,
			  WORD_COLUMN_1, data[i].word_1,
			  WORD_COLUMN_2, data[i].word_2,
			  WORD_COLUMN_3, data[i].word_3,
			  WORD_COLUMN_4, data[i].word_4,
			  NUMBER_COLUMN_1, data[i].number_1,
			  -1);

      sit_tree_store_append (SIT_TREE_STORE (model), &child_iter, &iter);
      sit_tree_store_set (SIT_TREE_STORE (model), &child_iter,
			  WORD_COLUMN_1, data[i].word_1,
			  WORD_COLUMN_2, data[i].word_2,
			  WORD_COLUMN_3, data[i].word_3,
			  WORD_COLUMN_4, data[i].word_4,
			  NUMBER_COLUMN_1, data[i].number_1,
			  -1);

      for (k = 0; childdata[k].word_1 != NULL; k++)
	{
	  sit_tree_store_append (SIT_TREE_STORE (model), &child_iter, &iter);
	  sit_tree_store_set (SIT_TREE_STORE (model), &child_iter,
			      WORD_COLUMN_1, childdata[k].word_1,
			      WORD_COLUMN_2, childdata[k].word_2,
			      WORD_COLUMN_3, childdata[k].word_3,
			      WORD_COLUMN_4, childdata[k].word_4,
			      NUMBER_COLUMN_1, childdata[k].number_1,
			      -1);

	}

    }
  
  smodel = sit_tree_model_sort_new_with_model (SIT_TREE_MODEL (model));
  ssmodel = sit_tree_model_sort_new_with_model (SIT_TREE_MODEL (smodel));
  g_object_unref (model);

  renderer = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("First Word", renderer,
						     "text", WORD_COLUMN_1,
						     NULL);
  sit_tree_view_append_column (SIT_TREE_VIEW (tree_view), column);
  sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_1);

  renderer = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("Second Word", renderer,
						     "text", WORD_COLUMN_2,
						     NULL);
  sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_2);
  sit_tree_view_append_column (SIT_TREE_VIEW (tree_view), column);

  renderer = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("Third Word", renderer,
						     "text", WORD_COLUMN_3,
						     NULL);
  sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_3);
  sit_tree_view_append_column (SIT_TREE_VIEW (tree_view), column);

  renderer = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("Fourth Word", renderer,
						     "text", WORD_COLUMN_4,
						     NULL);
  sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_4);
  sit_tree_view_append_column (SIT_TREE_VIEW (tree_view), column);
  
  renderer = sit_cell_renderer_text_new ();
  column = sit_tree_view_column_new_with_attributes ("First Number", renderer,
						     "text", NUMBER_COLUMN_1,
						     NULL);
  sit_tree_view_column_set_sort_column_id (column, NUMBER_COLUMN_1);
  sit_tree_view_append_column (SIT_TREE_VIEW (tree_view), column);

  /*  sit_tree_sortable_set_sort_column_id (SIT_TREE_SORTABLE (smodel),
					WORD_COLUMN_1,
					SIT_SORT_ASCENDING);*/

  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), tree_view);
  sit_window_set_default_size (SIT_WINDOW (window), 400, 400);
  sit_window_present (SIT_WINDOW (window));

  /**
   * Second window - SitTreeModelSort wrapping the SitTreeStore
   */

  if (smodel)
    {
      window2 = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window2), 
			    "Words, words, words - window 2");
      g_signal_connect (window2, "destroy", G_CALLBACK (quit_cb), &done);
      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_box_append (SIT_BOX (vbox2), 
			  sit_label_new ("Jonathan and Kristian's list of words.\n\nA SitTreeModelSort wrapping the SitTreeStore of window 1"));
      sit_window_set_child (SIT_WINDOW (window2), vbox2);
      
      scrolled_window2 = sit_scrolled_window_new ();
      sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (scrolled_window2), TRUE);
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window2),
				      SIT_POLICY_AUTOMATIC,
				      SIT_POLICY_AUTOMATIC);
      sit_widget_set_vexpand (scrolled_window2, TRUE);
      sit_box_append (SIT_BOX (vbox2), scrolled_window2);


      tree_view2 = sit_tree_view_new_with_model (smodel);
      
      renderer = sit_cell_renderer_text_new ();
      column = sit_tree_view_column_new_with_attributes ("First Word", renderer,
							 "text", WORD_COLUMN_1,
							 NULL);
      sit_tree_view_append_column (SIT_TREE_VIEW (tree_view2), column);
      sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_1);
      
      renderer = sit_cell_renderer_text_new ();
      column = sit_tree_view_column_new_with_attributes ("Second Word", renderer,
							 "text", WORD_COLUMN_2,
							 NULL);
      sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_2);
      sit_tree_view_append_column (SIT_TREE_VIEW (tree_view2), column);
      
      renderer = sit_cell_renderer_text_new ();
      column = sit_tree_view_column_new_with_attributes ("Third Word", renderer,
							 "text", WORD_COLUMN_3,
							 NULL);
      sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_3);
      sit_tree_view_append_column (SIT_TREE_VIEW (tree_view2), column);
      
      renderer = sit_cell_renderer_text_new ();
      column = sit_tree_view_column_new_with_attributes ("Fourth Word", renderer,
							 "text", WORD_COLUMN_4,
							 NULL);
      sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_4);
      sit_tree_view_append_column (SIT_TREE_VIEW (tree_view2), column);
      
      /*      sit_tree_sortable_set_default_sort_func (SIT_TREE_SORTABLE (smodel),
					       (SitTreeIterCompareFunc)sit_tree_data_list_compare_func,
					       NULL, NULL);
      sit_tree_sortable_set_sort_column_id (SIT_TREE_SORTABLE (smodel),
					    WORD_COLUMN_1,
					    SIT_SORT_DESCENDING);*/

      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window2), tree_view2);
      sit_window_set_default_size (SIT_WINDOW (window2), 400, 400);
      sit_window_present (SIT_WINDOW (window2));
    }
  
  /**
   * Third window - SitTreeModelSort wrapping the SitTreeModelSort which
   * is wrapping the SitTreeStore.
   */
  
  if (ssmodel)
    {
      window3 = sit_window_new ();
      sit_window_set_title (SIT_WINDOW (window3), 
			    "Words, words, words - Window 3");
      g_signal_connect (window3, "destroy", G_CALLBACK (quit_cb), &done);
      vbox3 = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_box_append (SIT_BOX (vbox3), 
			  sit_label_new ("Jonathan and Kristian's list of words.\n\nA SitTreeModelSort wrapping the SitTreeModelSort of window 2"));
      sit_window_set_child (SIT_WINDOW (window3), vbox3);
      
      scrolled_window3 = sit_scrolled_window_new ();
      sit_scrolled_window_set_has_frame (SIT_SCROLLED_WINDOW (scrolled_window3), TRUE);
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window3),
				      SIT_POLICY_AUTOMATIC,
				      SIT_POLICY_AUTOMATIC);
      sit_widget_set_vexpand (scrolled_window3, TRUE);
      sit_box_append (SIT_BOX (vbox3), scrolled_window3);


      tree_view3 = sit_tree_view_new_with_model (ssmodel);
      
      renderer = sit_cell_renderer_text_new ();
      column = sit_tree_view_column_new_with_attributes ("First Word", renderer,
							 "text", WORD_COLUMN_1,
							 NULL);
      sit_tree_view_append_column (SIT_TREE_VIEW (tree_view3), column);
      sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_1);
      
      renderer = sit_cell_renderer_text_new ();
      column = sit_tree_view_column_new_with_attributes ("Second Word", renderer,
							 "text", WORD_COLUMN_2,
							 NULL);
      sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_2);
      sit_tree_view_append_column (SIT_TREE_VIEW (tree_view3), column);
      
      renderer = sit_cell_renderer_text_new ();
      column = sit_tree_view_column_new_with_attributes ("Third Word", renderer,
							 "text", WORD_COLUMN_3,
							 NULL);
      sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_3);
      sit_tree_view_append_column (SIT_TREE_VIEW (tree_view3), column);
      
      renderer = sit_cell_renderer_text_new ();
      column = sit_tree_view_column_new_with_attributes ("Fourth Word", renderer,
							 "text", WORD_COLUMN_4,
							 NULL);
      sit_tree_view_column_set_sort_column_id (column, WORD_COLUMN_4);
      sit_tree_view_append_column (SIT_TREE_VIEW (tree_view3), column);
      
      /*      sit_tree_sortable_set_default_sort_func (SIT_TREE_SORTABLE (ssmodel),
					       (SitTreeIterCompareFunc)sit_tree_data_list_compare_func,
					       NULL, NULL);
      sit_tree_sortable_set_sort_column_id (SIT_TREE_SORTABLE (ssmodel),
					    WORD_COLUMN_1,
					    SIT_SORT_ASCENDING);*/

      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window3), tree_view3);
      sit_window_set_default_size (SIT_WINDOW (window3), 400, 400);
      sit_window_present (SIT_WINDOW (window3));
    }

  for (i = 0; data[i].word_1 != NULL; i++)
    {
      int k;
      
      sit_tree_store_prepend (SIT_TREE_STORE (model), &iter, NULL);
      sit_tree_store_set (SIT_TREE_STORE (model), &iter,
			  WORD_COLUMN_1, data[i].word_1,
			  WORD_COLUMN_2, data[i].word_2,
			  WORD_COLUMN_3, data[i].word_3,
			  WORD_COLUMN_4, data[i].word_4,
			  -1);
      for (k = 0; childdata[k].word_1 != NULL; k++)
	{
	  SitTreeIter child_iter;
	  
	  sit_tree_store_append (SIT_TREE_STORE (model), &child_iter, &iter);
	  sit_tree_store_set (SIT_TREE_STORE (model), &child_iter,
			      WORD_COLUMN_1, childdata[k].word_1,
			      WORD_COLUMN_2, childdata[k].word_2,
			      WORD_COLUMN_3, childdata[k].word_3,
			      WORD_COLUMN_4, childdata[k].word_4,
			      -1);
	}
    }

  while (!done)
    g_main_context_iteration (NULL, TRUE);
  
  return 0;
}
