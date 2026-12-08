/* testcombo.c
 * Copyright (C) 2003  Kristian Rietveld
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
#include <sit/sit.h>

#include <string.h>
#include <stdio.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/**
 * oh yes, this test app surely has a lot of ugly code
 */

/* blaat */
static SitTreeModel *
create_tree_blaat (void)
{
        SitWidget *cellview;
        SitTreeIter iter, iter2;
        SitTreeStore *store;

        cellview = sit_cell_view_new ();

	store = sit_tree_store_new (3, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_BOOLEAN);

        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter,
                            0, "dialog-warning",
                            1, "dialog-warning",
			    2, FALSE,
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "process-stop",
                            1, "process-stop",
			    2, FALSE,
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "document-new",
                            1, "document-new",
			    2, FALSE,
                            -1);

        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter,
                            0, "edit-clear",
                            1, "edit-clear",
			    2, FALSE,
                            -1);

#if 0
        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter,
                            0, NULL,
                            1, "separator",
			    2, TRUE,
                            -1);
#endif

        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter,
                            0, "document-open",
                            1, "document-open",
			    2, FALSE,
                            -1);

        g_object_unref (g_object_ref_sink (cellview));

        return SIT_TREE_MODEL (store);
}

static SitTreeModel *
create_empty_list_blaat (void)
{
        SitWidget *cellview;
        SitTreeIter iter;
        SitListStore *store;

        cellview = sit_cell_view_new ();

        store = sit_list_store_new (2, G_TYPE_STRING, G_TYPE_STRING);

        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "dialog-warning",
                            1, "dialog-warning",
                            -1);

        g_object_unref (g_object_ref_sink (cellview));

        return SIT_TREE_MODEL (store);
}

static void
populate_list_blaat (gpointer data)
{
  SitComboBox *combo_box = SIT_COMBO_BOX (data);
  SitListStore *store;
  SitWidget *cellview;
  SitTreeIter iter;
  
  store = SIT_LIST_STORE (sit_combo_box_get_model (combo_box));

  sit_tree_model_get_iter_first (SIT_TREE_MODEL (store), &iter);

  if (sit_tree_model_iter_next (SIT_TREE_MODEL (store), &iter))
    return;

  cellview = sit_cell_view_new ();
  
  sit_list_store_append (store, &iter);			       
  sit_list_store_set (store, &iter,
		      0, "process-stop",
		      1, "process-stop",
		      -1);
  
  sit_list_store_append (store, &iter);			       
  sit_list_store_set (store, &iter,
		      0, "document-new",
		      1, "document-new",
		      -1);
  
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter,
		      0, "edit-clear",
		      1, "edit-clear",
		      -1);
  
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter,
		      0, NULL,
		      1, "separator",
		      -1);
  
  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter,
		      0, "document-open",
		      1, "document-open",
		      -1);
  
  g_object_unref (g_object_ref_sink (cellview));
}

static SitTreeModel *
create_list_blaat (void)
{
        SitWidget *cellview;
        SitTreeIter iter;
        SitListStore *store;

        cellview = sit_cell_view_new ();

        store = sit_list_store_new (2, G_TYPE_STRING, G_TYPE_STRING);

        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "dialog-warning",
                            1, "dialog-warning",
                            -1);

        sit_list_store_append (store, &iter);			       
        sit_list_store_set (store, &iter,
                            0, "process-stop",
                            1, "process-stop",
                            -1);

        sit_list_store_append (store, &iter);			       
        sit_list_store_set (store, &iter,
                            0, "document-new",
                            1, "document-new",
                            -1);

        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "edit-clear",
                            1, "edit-clear",
                            -1);

        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, NULL,
                            1, "separator",
                            -1);

        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "document-open",
                            1, "document-open",
                            -1);

        g_object_unref (g_object_ref_sink (cellview));

        return SIT_TREE_MODEL (store);
}


static SitTreeModel *
create_list_long (void)
{
        SitTreeIter iter;
        SitListStore *store;

        store = sit_list_store_new (1, G_TYPE_STRING);

        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "here is some long long text that grows out of the combo's allocation",
                            -1);


        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "with at least a few of these rows",
                            -1);

        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "so that we can get some ellipsized text here",
                            -1);

        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "and see the combo box menu being allocated without any constraints",
                            -1);

        return SIT_TREE_MODEL (store);
}

static SitTreeModel *
create_food_list (void)
{
        SitTreeIter iter;
        SitListStore *store;

        store = sit_list_store_new (2, G_TYPE_STRING, G_TYPE_STRING);
        sit_list_store_append (store, &iter);
        sit_list_store_set (store, &iter,
                            0, "Pepperoni",
                            1, "Pizza",
                            -1);

        sit_list_store_append (store, &iter);			       
        sit_list_store_set (store, &iter,
                            0, "Cheese",
                            1, "Burger",
                            -1);

        sit_list_store_append (store, &iter);			       
        sit_list_store_set (store, &iter,
                            0, "Pineapple",
                            1, "Milkshake",
                            -1);

        sit_list_store_append (store, &iter);			       
        sit_list_store_set (store, &iter,
                            0, "Orange",
                            1, "Soda",
                            -1);

        sit_list_store_append (store, &iter);			       
        sit_list_store_set (store, &iter,
                            0, "Club",
                            1, "Sandwich",
                            -1);

        return SIT_TREE_MODEL (store);
}


/* blaat */
static SitTreeModel *
create_phylogenetic_tree (void)
{
        SitTreeIter iter, iter2, iter3;
        SitTreeStore *store;

	store = sit_tree_store_new (1,G_TYPE_STRING);

        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter,
                            0, "Eubacteria",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Aquifecales",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Thermotogales",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Thermodesulfobacterium",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Thermus-Deinococcus group",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Chloroflecales",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Cyanobacteria",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Firmicutes",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Leptospirillium Group",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Synergistes",
                            -1);
        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Chlorobium-Flavobacteria group",
                            -1);
        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Chlamydia-Verrucomicrobia group",
                            -1);

        sit_tree_store_append (store, &iter3, &iter2);			       
        sit_tree_store_set (store, &iter3,
                            0, "Verrucomicrobia",
                            -1);
        sit_tree_store_append (store, &iter3, &iter2);			       
        sit_tree_store_set (store, &iter3,
                            0, "Chlamydia",
                            -1);

        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Flexistipes",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Fibrobacter group",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "spirocheteus",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Proteobacteria",
                            -1);


        sit_tree_store_append (store, &iter3, &iter2);			       
        sit_tree_store_set (store, &iter3,
                            0, "alpha",
                            -1);


        sit_tree_store_append (store, &iter3, &iter2);			       
        sit_tree_store_set (store, &iter3,
                            0, "beta",
                            -1);


        sit_tree_store_append (store, &iter3, &iter2);			       
        sit_tree_store_set (store, &iter3,
                            0, "delta ",
                            -1);


        sit_tree_store_append (store, &iter3, &iter2);			       
        sit_tree_store_set (store, &iter3,
                            0, "epsilon",
                            -1);


        sit_tree_store_append (store, &iter3, &iter2);  
        sit_tree_store_set (store, &iter3,
                            0, "gamma ",
                            -1);


        sit_tree_store_append (store, &iter, NULL);			       
        sit_tree_store_set (store, &iter,
                            0, "Eukaryotes",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Metazoa",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Bilateria",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Myxozoa",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Cnidaria",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Ctenophora",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Placozoa",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Porifera",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "choanoflagellates",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Fungi",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Microsporidia",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Aleveolates",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Stramenopiles",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Rhodophyta",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Viridaeplantae",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "crytomonads et al",
                            -1);


        sit_tree_store_append (store, &iter, NULL);			       
        sit_tree_store_set (store, &iter,
                            0, "Archaea ",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Korarchaeota",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Crenarchaeota",
                            -1);


        sit_tree_store_append (store, &iter2, &iter);			       
        sit_tree_store_set (store, &iter2,
                            0, "Buryarchaeota",
                            -1);

        return SIT_TREE_MODEL (store);
}


/* blaat */
static SitTreeModel *
create_capital_tree (void)
{
        SitTreeIter iter, iter2;
        SitTreeStore *store;

	store = sit_tree_store_new (1, G_TYPE_STRING);

        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter, 0, "A - B", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Albany", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Annapolis", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Atlanta", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Augusta", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Austin", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Baton Rouge", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Bismarck", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Boise", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Boston", -1);

        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter, 0, "C - D", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Carson City", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Charleston", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Cheyenne", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Columbia", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Columbus", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Concord", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Denver", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Des Moines", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Dover", -1);


        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter, 0, "E - J", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Frankfort", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Harrisburg", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Hartford", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Helena", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Honolulu", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Indianapolis", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Jackson", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Jefferson City", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Juneau", -1);


        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter, 0, "K - O", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Lansing", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Lincoln", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Little Rock", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Madison", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Montgomery", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Montpelier", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Nashville", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Oklahoma City", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Olympia", -1);


        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter, 0, "P - S", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Phoenix", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Pierre", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Providence", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Raleigh", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Richmond", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Sacramento", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Salem", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Salt Lake City", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Santa Fe", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Springfield", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "St. Paul", -1);


        sit_tree_store_append (store, &iter, NULL);
        sit_tree_store_set (store, &iter, 0, "T - Z", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Tallahassee", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Topeka", -1);

        sit_tree_store_append (store, &iter2, &iter);
        sit_tree_store_set (store, &iter2, 0, "Trenton", -1);

        return SIT_TREE_MODEL (store);
}

static void
capital_sensitive (SitCellLayout   *cell_layout,
		   SitCellRenderer *cell,
		   SitTreeModel    *tree_model,
		   SitTreeIter     *iter,
		   gpointer         data)
{
  gboolean sensitive;

  sensitive = !sit_tree_model_iter_has_child (tree_model, iter);

  g_object_set (cell, "sensitive", sensitive, NULL);
}

static gboolean
capital_animation (gpointer data)
{
  static int insert_count = 0;
  SitTreeModel *model = SIT_TREE_MODEL (data);
  SitTreePath *path;
  SitTreeIter iter, parent;

  switch (insert_count % 8)
    {
    case 0:
      sit_tree_store_insert (SIT_TREE_STORE (model), &iter, NULL, 0);
      sit_tree_store_set (SIT_TREE_STORE (model), 
			  &iter,
			  0, "Europe", -1);
      break;

    case 1:
      path = sit_tree_path_new_from_indices (0, -1);
      sit_tree_model_get_iter (model, &parent, path);
      sit_tree_path_free (path);
      sit_tree_store_insert (SIT_TREE_STORE (model), &iter, &parent, 0);
      sit_tree_store_set (SIT_TREE_STORE (model), 
			  &iter,
			  0, "Berlin", -1);
      break;

    case 2:
      path = sit_tree_path_new_from_indices (0, -1);
      sit_tree_model_get_iter (model, &parent, path);
      sit_tree_path_free (path);
      sit_tree_store_insert (SIT_TREE_STORE (model), &iter, &parent, 1);
      sit_tree_store_set (SIT_TREE_STORE (model), 
			  &iter,
			  0, "London", -1);
      break;

    case 3:
      path = sit_tree_path_new_from_indices (0, -1);
      sit_tree_model_get_iter (model, &parent, path);
      sit_tree_path_free (path);
      sit_tree_store_insert (SIT_TREE_STORE (model), &iter, &parent, 2);
      sit_tree_store_set (SIT_TREE_STORE (model), 
			  &iter,
			  0, "Paris", -1);
      break;

    case 4:
      path = sit_tree_path_new_from_indices (0, 2, -1);
      sit_tree_model_get_iter (model, &iter, path);
      sit_tree_path_free (path);
      sit_tree_store_remove (SIT_TREE_STORE (model), &iter);
      break;

    case 5:
      path = sit_tree_path_new_from_indices (0, 1, -1);
      sit_tree_model_get_iter (model, &iter, path);
      sit_tree_path_free (path);
      sit_tree_store_remove (SIT_TREE_STORE (model), &iter);
      break;

    case 6:
      path = sit_tree_path_new_from_indices (0, 0, -1);
      sit_tree_model_get_iter (model, &iter, path);
      sit_tree_path_free (path);
      sit_tree_store_remove (SIT_TREE_STORE (model), &iter);
      break;

    case 7:
      path = sit_tree_path_new_from_indices (0, -1);
      sit_tree_model_get_iter (model, &iter, path);
      sit_tree_path_free (path);
      sit_tree_store_remove (SIT_TREE_STORE (model), &iter);
      break;

    default: ;

    }
  insert_count++;

  return TRUE;
}

static void
setup_combo_entry (SitComboBoxText *combo)
{
  sit_combo_box_text_append_text (combo,
				   "dum de dum");
  sit_combo_box_text_append_text (combo,
				   "la la la");
  sit_combo_box_text_append_text (combo,
				   "la la la dum de dum la la la la la la boom de da la la");
  sit_combo_box_text_append_text (combo,
				   "bloop");
  sit_combo_box_text_append_text (combo,
				   "bleep");
  sit_combo_box_text_append_text (combo,
				   "klaas");
  sit_combo_box_text_append_text (combo,
				   "klaas0");
  sit_combo_box_text_append_text (combo,
				   "klaas1");
  sit_combo_box_text_append_text (combo,
				   "klaas2");
  sit_combo_box_text_append_text (combo,
				   "klaas3");
  sit_combo_box_text_append_text (combo,
				   "klaas4");
  sit_combo_box_text_append_text (combo,
				   "klaas5");
  sit_combo_box_text_append_text (combo,
				   "klaas6");
  sit_combo_box_text_append_text (combo,
				   "klaas7");
  sit_combo_box_text_append_text (combo,
				   "klaas8");
  sit_combo_box_text_append_text (combo,
				   "klaas9");
  sit_combo_box_text_append_text (combo,
				   "klaasa");
  sit_combo_box_text_append_text (combo,
				   "klaasb");
  sit_combo_box_text_append_text (combo,
				   "klaasc");
  sit_combo_box_text_append_text (combo,
				   "klaasd");
  sit_combo_box_text_append_text (combo,
				   "klaase");
  sit_combo_box_text_append_text (combo,
				   "klaasf");
  sit_combo_box_text_append_text (combo,
				   "klaas10");
  sit_combo_box_text_append_text (combo,
				   "klaas11");
  sit_combo_box_text_append_text (combo,
				   "klaas12");
}

static void
set_sensitive (SitCellLayout   *cell_layout,
	       SitCellRenderer *cell,
	       SitTreeModel    *tree_model,
	       SitTreeIter     *iter,
	       gpointer         data)
{
  SitTreePath *path;
  int *indices;
  gboolean sensitive;

  path = sit_tree_model_get_path (tree_model, iter);
  indices = sit_tree_path_get_indices (path);
  sensitive = indices[0] != 1;
  sit_tree_path_free (path);

  g_object_set (cell, "sensitive", sensitive, NULL);
}

static gboolean
is_separator (SitTreeModel *model,
	      SitTreeIter  *iter,
	      gpointer      data)
{
  SitTreePath *path;
  gboolean result;

  path = sit_tree_model_get_path (model, iter);
  result = sit_tree_path_get_indices (path)[0] == 4;
  sit_tree_path_free (path);

  return result;
  
}

static void
displayed_row_changed (SitComboBox *combo,
                       SitCellView *cell)
{
  int row;
  SitTreePath *path;

  row = sit_combo_box_get_active (combo);
  path = sit_tree_path_new_from_indices (row, -1);
  sit_cell_view_set_displayed_row (cell, path);
  sit_tree_path_free (path);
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
main (int argc, char **argv)
{
        SitWidget *window, *cellview, *mainbox;
        SitWidget *combobox, *comboboxtext;
        SitWidget *tmp, *boom;
        SitCellRenderer *renderer;
        SitTreeModel *model;
	SitTreePath *path;
	SitTreeIter iter;
	SitCellArea *area;
        char *text;
        int i;
        gboolean done = FALSE;

        sit_init ();

	if (g_getenv ("RTL"))
	  sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

        window = sit_window_new ();
        g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

        mainbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 2);
        sit_window_set_child (SIT_WINDOW (window), mainbox);

        /* SitCellView */
        tmp = sit_frame_new ("SitCellView");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        cellview = sit_cell_view_new ();
        renderer = sit_cell_renderer_pixbuf_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (cellview),
                                    renderer,
                                    FALSE);
        g_object_set (renderer, "icon-name", "dialog-warning", NULL);

        renderer = sit_cell_renderer_text_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (cellview),
                                    renderer,
                                    TRUE);
        g_object_set (renderer, "text", "la la la", NULL);
        sit_box_append (SIT_BOX (boom), cellview);

        /* SitComboBox list */
        tmp = sit_frame_new ("SitComboBox (list)");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        model = create_list_blaat ();
        combobox = sit_combo_box_new_with_model (model);
        g_object_unref (model);
        sit_box_append (SIT_BOX (boom), combobox);

        renderer = sit_cell_renderer_pixbuf_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    FALSE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "icon-name", 0,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    set_sensitive,
					    NULL, NULL);

        renderer = sit_cell_renderer_text_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    TRUE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 1,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    set_sensitive,
					    NULL, NULL);
	sit_combo_box_set_row_separator_func (SIT_COMBO_BOX (combobox),
					      is_separator, NULL, NULL);

        sit_combo_box_set_active (SIT_COMBO_BOX (combobox), 0);

        /* SitComboBox dynamic list */
        tmp = sit_frame_new ("SitComboBox (dynamic list)");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        model = create_empty_list_blaat ();
        combobox = sit_combo_box_new_with_model (model);
	g_signal_connect (combobox, "notify::popup-shown", 
			  G_CALLBACK (populate_list_blaat), combobox);

        g_object_unref (model);
        sit_box_append (SIT_BOX (boom), combobox);

        renderer = sit_cell_renderer_pixbuf_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    FALSE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "icon-name", 0,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    set_sensitive,
					    NULL, NULL);

        renderer = sit_cell_renderer_text_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    TRUE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 1,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    set_sensitive,
					    NULL, NULL);
	sit_combo_box_set_row_separator_func (SIT_COMBO_BOX (combobox),
					      is_separator, NULL, NULL);

        sit_combo_box_set_active (SIT_COMBO_BOX (combobox), 0);

        /* SitComboBox custom entry */
        tmp = sit_frame_new ("SitComboBox (custom)");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        model = create_list_blaat ();
        combobox = sit_combo_box_new_with_model (model);
        g_object_unref (model);
        sit_box_append (SIT_BOX (boom), combobox);

        renderer = sit_cell_renderer_pixbuf_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    FALSE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "icon-name", 0,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    set_sensitive,
					    NULL, NULL);

        renderer = sit_cell_renderer_text_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    TRUE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 1,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    set_sensitive,
					    NULL, NULL);
	sit_combo_box_set_row_separator_func (SIT_COMBO_BOX (combobox), 
					      is_separator, NULL, NULL);
						
        sit_combo_box_set_active (SIT_COMBO_BOX (combobox), 0);

        tmp = sit_cell_view_new ();
        sit_cell_view_set_model (SIT_CELL_VIEW (tmp), model);

        renderer = sit_cell_renderer_text_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (tmp), renderer, TRUE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (tmp), renderer,
                                        "text", 1,
                                        NULL);
        displayed_row_changed (SIT_COMBO_BOX (combobox), SIT_CELL_VIEW (tmp));
        g_signal_connect (combobox, "changed", G_CALLBACK (displayed_row_changed), tmp);

        sit_combo_box_set_child (SIT_COMBO_BOX (combobox), tmp);

        /* SitComboBox tree */
        tmp = sit_frame_new ("SitComboBox (tree)");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        model = create_tree_blaat ();
        combobox = sit_combo_box_new_with_model (model);
        g_object_unref (model);
        sit_box_append (SIT_BOX (boom), combobox);

        renderer = sit_cell_renderer_pixbuf_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    FALSE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "icon-name", 0,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    set_sensitive,
					    NULL, NULL);

        renderer = sit_cell_renderer_text_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    TRUE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 1,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    set_sensitive,
					    NULL, NULL);
	sit_combo_box_set_row_separator_func (SIT_COMBO_BOX (combobox), 
					      is_separator, NULL, NULL);
						
        sit_combo_box_set_active (SIT_COMBO_BOX (combobox), 0);
#if 0
	g_timeout_add (1000, (GSourceFunc) animation_timer, model);
#endif

        /* SitComboBox (grid mode) */
        tmp = sit_frame_new ("SitComboBox (grid mode)");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);


        /* SitComboBoxEntry */
        tmp = sit_frame_new ("SitComboBox with entry");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        comboboxtext = sit_combo_box_text_new_with_entry ();
        setup_combo_entry (SIT_COMBO_BOX_TEXT (comboboxtext));
        sit_box_append (SIT_BOX (boom), comboboxtext);


        /* Phylogenetic tree */
        tmp = sit_frame_new ("What are you ?");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        model = create_phylogenetic_tree ();
        combobox = sit_combo_box_new_with_model (model);
        g_object_unref (model);
        sit_box_append (SIT_BOX (boom), combobox);

        renderer = sit_cell_renderer_text_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    TRUE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 0,
                                        NULL);

        sit_combo_box_set_active (SIT_COMBO_BOX (combobox), 0);

        /* Capitals */
        tmp = sit_frame_new ("Where are you ?");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        model = create_capital_tree ();
	combobox = sit_combo_box_new_with_model (model);
        g_object_unref (model);
        sit_box_append (SIT_BOX (boom), combobox);
        renderer = sit_cell_renderer_text_new ();
        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox),
                                    renderer,
                                    TRUE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 0,
                                        NULL);
	sit_cell_layout_set_cell_data_func (SIT_CELL_LAYOUT (combobox),
					    renderer,
					    capital_sensitive,
					    NULL, NULL);
	path = sit_tree_path_new_from_indices (0, 8, -1);
	sit_tree_model_get_iter (model, &iter, path);
	sit_tree_path_free (path);
        sit_combo_box_set_active_iter (SIT_COMBO_BOX (combobox), &iter);

#if 1
	g_timeout_add (1000, (GSourceFunc) capital_animation, model);
#endif

        /* Aligned Food */
        tmp = sit_frame_new ("Hungry ?");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

        model = create_food_list ();
	combobox = sit_combo_box_new_with_model (model);
        g_object_unref (model);
        sit_box_append (SIT_BOX (boom), combobox);

	area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (combobox));

        renderer = sit_cell_renderer_text_new ();
	sit_cell_area_add_with_properties (area, renderer, 
					   "align", TRUE, 
					   "expand", TRUE, 
					   NULL);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 0,
                                        NULL);

        renderer = sit_cell_renderer_text_new ();
	sit_cell_area_add_with_properties (area, renderer, 
					   "align", TRUE, 
					   "expand", TRUE, 
					   NULL);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 1,
                                        NULL);

        sit_combo_box_set_active (SIT_COMBO_BOX (combobox), 0);

	/* Ellipsizing growing combos */
        tmp = sit_frame_new ("Unconstrained Menu");
        sit_box_append (SIT_BOX (mainbox), tmp);

        boom = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
        sit_frame_set_child (SIT_FRAME (tmp), boom);

	model = create_list_long ();
	combobox = sit_combo_box_new_with_model (model);
        g_object_unref (model);
        sit_box_append (SIT_BOX (boom), combobox);
        renderer = sit_cell_renderer_text_new ();
	g_object_set (G_OBJECT (renderer), "ellipsize", PANGO_ELLIPSIZE_END, NULL);

        sit_cell_layout_pack_start (SIT_CELL_LAYOUT (combobox), renderer, TRUE);
        sit_cell_layout_set_attributes (SIT_CELL_LAYOUT (combobox), renderer,
                                        "text", 0, NULL);
        sit_combo_box_set_active (SIT_COMBO_BOX (combobox), 0);
	sit_combo_box_set_popup_fixed_width (SIT_COMBO_BOX (combobox), FALSE);

        tmp = sit_frame_new ("Looong");
        sit_box_append (SIT_BOX (mainbox), tmp);
        combobox = sit_combo_box_text_new ();
        for (i = 0; i < 200; i++)
          {
            text = g_strdup_printf ("Item %d", i);
            sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combobox), text);
            g_free (text);
          }
        sit_combo_box_set_active (SIT_COMBO_BOX (combobox), 53);
        sit_frame_set_child (SIT_FRAME (tmp), combobox);

        sit_window_present (SIT_WINDOW (window));

        while (!done)
          g_main_context_iteration (NULL, TRUE);

        return 0;
}
