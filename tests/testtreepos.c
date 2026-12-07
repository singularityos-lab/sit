#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static gboolean
clicked_icon (SitTreeView  *tv,
              int           x,
              int           y,
              SitTreePath **path)
{
  SitTreeViewColumn *col;
  int cell_x, cell_y;
  int cell_pos, cell_width;
  GList *cells, *l;
  int depth;
  int level_indentation;
  int expander_size;
  int indent;

  if (sit_tree_view_get_path_at_pos (tv, x, y, path, &col, &cell_x, &cell_y))
    {
      cells = sit_cell_layout_get_cells (SIT_CELL_LAYOUT (col));

#if 1
      /* ugly workaround to fix the problem:
       * manually calculate the indent for the row
       */
      depth = sit_tree_path_get_depth (*path);
      level_indentation = sit_tree_view_get_level_indentation (tv);
      expander_size = 16; /* Hardcoded in sittreeview.c */
      expander_size += 4;
      indent = (depth - 1) * level_indentation + depth * expander_size;
#else
      indent = 0;
#endif

      for (l = cells; l; l = l->next)
        {
          sit_tree_view_column_cell_get_position (col, l->data, &cell_pos, &cell_width);
          if (cell_pos + indent <= cell_x && cell_x <= cell_pos + indent + cell_width)
            {
              g_print ("clicked in %s\n", g_type_name_from_instance (l->data));
              if (SIT_IS_CELL_RENDERER_PIXBUF (l->data))
                {
                  g_list_free (cells);
                  return TRUE;
                }
            }
        }

      g_list_free (cells);
    }

  return FALSE;
}

static void
release_event (SitGestureClick *gesture,
               guint            n_press,
               double           x,
               double           y,
               SitTreeView     *tv)
{
  SitTreePath *path;
  int tx, ty;

  sit_tree_view_convert_widget_to_tree_coords (tv, x, y, &tx, &ty);

  if (clicked_icon (tv, tx, ty, &path))
    {
      SitTreeModel *model;
      SitTreeIter iter;
      char *text;

      model = sit_tree_view_get_model (tv);
      sit_tree_model_get_iter (model, &iter, path);
      sit_tree_model_get (model, &iter, 0, &text, -1);

      g_print ("text was: %s\n", text);
      g_free (text);
      sit_tree_path_free (path);
    }
}

int main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *sw;
  SitWidget *tv;
  SitTreeViewColumn *col;
  SitCellRenderer *cell;
  SitTreeStore *store;
  SitTreeIter iter;
  SitGesture *gesture;

  sit_init ();

  window = sit_window_new ();
  sw = sit_scrolled_window_new ();
  sit_window_set_child (SIT_WINDOW (window), sw);
  tv = sit_tree_view_new ();
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), tv);

  col = sit_tree_view_column_new ();
  cell = sit_cell_renderer_text_new ();
  sit_tree_view_column_pack_start (col, cell, TRUE);
  sit_tree_view_column_add_attribute (col, cell, "text", 0);

  cell = sit_cell_renderer_toggle_new ();
  sit_tree_view_column_pack_start (col, cell, FALSE);
  sit_tree_view_column_add_attribute (col, cell, "active", 1);

  cell = sit_cell_renderer_text_new ();
  sit_tree_view_column_pack_start (col, cell, TRUE);
  sit_tree_view_column_add_attribute (col, cell, "text", 0);

  cell = sit_cell_renderer_pixbuf_new ();
  sit_tree_view_column_pack_start (col, cell, FALSE);
  sit_tree_view_column_add_attribute (col, cell, "icon-name", 2);

  cell = sit_cell_renderer_toggle_new ();
  sit_tree_view_column_pack_start (col, cell, FALSE);
  sit_tree_view_column_add_attribute (col, cell, "active", 1);

  sit_tree_view_append_column (SIT_TREE_VIEW (tv), col);

  store = sit_tree_store_new (3, G_TYPE_STRING, G_TYPE_BOOLEAN, G_TYPE_STRING);
  sit_tree_store_insert_with_values (store, NULL, NULL, 0, 0, "One row", 1, FALSE, 2, "document-open", -1);
  sit_tree_store_insert_with_values (store, &iter, NULL, 1, 0, "Two row", 1, FALSE, 2, "dialog-warning", -1);
  sit_tree_store_insert_with_values (store, NULL, &iter, 0, 0, "Three row", 1, FALSE, 2, "dialog-error", -1);

  sit_tree_view_set_model (SIT_TREE_VIEW (tv), SIT_TREE_MODEL (store));

  gesture = sit_gesture_click_new ();
  sit_event_controller_set_propagation_phase (SIT_EVENT_CONTROLLER (gesture),
                                              SIT_PHASE_CAPTURE);
  g_signal_connect (gesture, "released",
                    G_CALLBACK (release_event), tv);
  sit_widget_add_controller (tv, SIT_EVENT_CONTROLLER (gesture));

  sit_window_present (SIT_WINDOW (window));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
