#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

/*******************************************************
 *                      Simple Test                    *
 *******************************************************/
enum {
  SIMPLE_COLUMN_NAME,
  SIMPLE_COLUMN_ICON,
  SIMPLE_COLUMN_DESCRIPTION,
  N_SIMPLE_COLUMNS
};

static SitCellRenderer *cell_1 = NULL, *cell_2 = NULL, *cell_3 = NULL;

static SitTreeModel *
simple_list_model (void)
{
  SitTreeIter   iter;
  SitListStore *store = 
    sit_list_store_new (N_SIMPLE_COLUMNS,
			G_TYPE_STRING,  /* name text */
			G_TYPE_STRING,  /* icon name */
			G_TYPE_STRING); /* description text */

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      SIMPLE_COLUMN_NAME, "Alice in wonderland",
		      SIMPLE_COLUMN_ICON, "system-run",
		      SIMPLE_COLUMN_DESCRIPTION, 
		      "Twas brillig, and the slithy toves "
		      "did gyre and gimble in the wabe; "
		      "all mimsy were the borogoves, "
		      "and the mome raths outgrabe",
		      -1);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      SIMPLE_COLUMN_NAME, "Marry Poppins",
		      SIMPLE_COLUMN_ICON, "dialog-information",
		      SIMPLE_COLUMN_DESCRIPTION, "Supercalifragilisticexpialidocious",
		      -1);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      SIMPLE_COLUMN_NAME, "George Bush",
		      SIMPLE_COLUMN_ICON, "dialog-warning",
		      SIMPLE_COLUMN_DESCRIPTION, "It's a very good question, very direct, "
		      "and I'm not going to answer it",
		      -1);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      SIMPLE_COLUMN_NAME, "Whinnie the pooh",
		      SIMPLE_COLUMN_ICON, "process-stop",
		      SIMPLE_COLUMN_DESCRIPTION, "The most wonderful thing about tiggers, "
		      "is tiggers are wonderful things",
		      -1);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      SIMPLE_COLUMN_NAME, "Aleister Crowley",
		      SIMPLE_COLUMN_ICON, "help-about",
		      SIMPLE_COLUMN_DESCRIPTION, 
		      "Thou shalt do what thou wilt shall be the whole of the law",
		      -1);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      SIMPLE_COLUMN_NAME, "Mark Twain",
		      SIMPLE_COLUMN_ICON, "application-exit",
		      SIMPLE_COLUMN_DESCRIPTION, 
		      "Giving up smoking is the easiest thing in the world. "
		      "I know because I've done it thousands of times.",
		      -1);


  return (SitTreeModel *)store;
}

static SitWidget *
simple_iconview (void)
{
  SitTreeModel *model;
  SitWidget *iconview;
  SitCellArea *area;
  SitCellRenderer *renderer;

  iconview = sit_icon_view_new ();

  model = simple_list_model ();

  sit_icon_view_set_model (SIT_ICON_VIEW (iconview), model);
  sit_icon_view_set_item_orientation (SIT_ICON_VIEW (iconview), SIT_ORIENTATION_HORIZONTAL);

  area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));

  cell_1 = renderer = sit_cell_renderer_text_new ();
  sit_cell_area_box_pack_start (SIT_CELL_AREA_BOX (area), renderer, FALSE, FALSE, FALSE);
  sit_cell_area_attribute_connect (area, renderer, "text", SIMPLE_COLUMN_NAME);

  cell_2 = renderer = sit_cell_renderer_pixbuf_new ();
  g_object_set (G_OBJECT (renderer), "xalign", 0.0F, NULL);
  sit_cell_area_box_pack_start (SIT_CELL_AREA_BOX (area), renderer, TRUE, FALSE, FALSE);
  sit_cell_area_attribute_connect (area, renderer, "icon-name", SIMPLE_COLUMN_ICON);

  cell_3 = renderer = sit_cell_renderer_text_new ();
  g_object_set (G_OBJECT (renderer), 
		"wrap-mode", PANGO_WRAP_WORD,
		"wrap-width", 215,
		NULL);
  sit_cell_area_box_pack_start (SIT_CELL_AREA_BOX (area), renderer, FALSE, TRUE, FALSE);
  sit_cell_area_attribute_connect (area, renderer, "text", SIMPLE_COLUMN_DESCRIPTION);

  return iconview;
}

static void
orientation_changed (SitComboBox      *combo,
		     SitIconView *iconview)
{
  SitOrientation orientation = sit_combo_box_get_active (combo);

  sit_icon_view_set_item_orientation (iconview, orientation);
}

static void
align_cell_2_toggled (SitCheckButton  *toggle,
		      SitIconView *iconview)
{
  SitCellArea *area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));
  gboolean     align = sit_check_button_get_active (toggle);

  sit_cell_area_cell_set (area, cell_2, "align", align, NULL);
}

static void
align_cell_3_toggled (SitCheckButton  *toggle,
		      SitIconView *iconview)
{
  SitCellArea *area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));
  gboolean     align = sit_check_button_get_active (toggle);

  sit_cell_area_cell_set (area, cell_3, "align", align, NULL);
}

static void
expand_cell_1_toggled (SitCheckButton  *toggle,
		       SitIconView *iconview)
{
  SitCellArea *area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));
  gboolean     expand = sit_check_button_get_active (toggle);

  sit_cell_area_cell_set (area, cell_1, "expand", expand, NULL);
}

static void
expand_cell_2_toggled (SitCheckButton  *toggle,
		       SitIconView *iconview)
{
  SitCellArea *area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));
  gboolean     expand = sit_check_button_get_active (toggle);

  sit_cell_area_cell_set (area, cell_2, "expand", expand, NULL);
}

static void
expand_cell_3_toggled (SitCheckButton  *toggle,
		       SitIconView *iconview)
{
  SitCellArea *area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));
  gboolean     expand = sit_check_button_get_active (toggle);

  sit_cell_area_cell_set (area, cell_3, "expand", expand, NULL);
}

static void
simple_cell_area (void)
{
  SitWidget *window, *widget;
  SitWidget *iconview, *frame, *vbox, *hbox;

  window = sit_window_new ();

  sit_window_set_title (SIT_WINDOW (window), "CellArea expand and alignments");

  iconview = simple_iconview ();

  hbox  = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
  frame = sit_frame_new (NULL);
  sit_widget_set_hexpand (frame, TRUE);

  sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
  sit_widget_set_halign (frame, SIT_ALIGN_FILL);

  sit_frame_set_child (SIT_FRAME (frame), iconview);

  /* Now add some controls */
  vbox  = sit_box_new (SIT_ORIENTATION_VERTICAL, 4);
  sit_box_append (SIT_BOX (hbox), vbox);

  sit_box_append (SIT_BOX (hbox), frame);

  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Horizontal");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Vertical");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (orientation_changed), iconview);

  widget = sit_check_button_new_with_label ("Align 2nd Cell");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), FALSE);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (align_cell_2_toggled), iconview);

  widget = sit_check_button_new_with_label ("Align 3rd Cell");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), TRUE);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (align_cell_3_toggled), iconview);


  widget = sit_check_button_new_with_label ("Expand 1st Cell");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), FALSE);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (expand_cell_1_toggled), iconview);

  widget = sit_check_button_new_with_label ("Expand 2nd Cell");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), TRUE);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (expand_cell_2_toggled), iconview);

  widget = sit_check_button_new_with_label ("Expand 3rd Cell");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), FALSE);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (expand_cell_3_toggled), iconview);

  sit_window_set_child (SIT_WINDOW (window), hbox);

  sit_window_present (SIT_WINDOW (window));
}

/*******************************************************
 *                      Focus Test                     *
 *******************************************************/
static SitCellRenderer *focus_renderer, *sibling_renderer;

enum {
  FOCUS_COLUMN_NAME,
  FOCUS_COLUMN_CHECK,
  FOCUS_COLUMN_STATIC_TEXT,
  N_FOCUS_COLUMNS
};

static SitTreeModel *
focus_list_model (void)
{
  SitTreeIter   iter;
  SitListStore *store = 
    sit_list_store_new (N_FOCUS_COLUMNS,
			G_TYPE_STRING,  /* name text */
			G_TYPE_BOOLEAN, /* check */
			G_TYPE_STRING); /* static text */

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      FOCUS_COLUMN_NAME, "Enter a string",
		      FOCUS_COLUMN_CHECK, TRUE,
		      FOCUS_COLUMN_STATIC_TEXT, "Does it fly ?",
		      -1);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      FOCUS_COLUMN_NAME, "Enter a string",
		      FOCUS_COLUMN_CHECK, FALSE,
		      FOCUS_COLUMN_STATIC_TEXT, "Would you put it in a toaster ?",
		      -1);

  sit_list_store_append (store, &iter);
  sit_list_store_set (store, &iter, 
		      FOCUS_COLUMN_NAME, "Type something",
		      FOCUS_COLUMN_CHECK, FALSE,
		      FOCUS_COLUMN_STATIC_TEXT, "Does it feed on cute kittens ?",
		      -1);

  return (SitTreeModel *)store;
}

static void
cell_toggled (SitCellRendererToggle *cell_renderer,
	      const char            *path,
	      SitIconView      *iconview)
{
  SitTreeModel *model = sit_icon_view_get_model (iconview);
  SitTreeIter   iter;
  gboolean      active;

  g_print ("Cell toggled !\n");

  if (!sit_tree_model_get_iter_from_string (model, &iter, path))
    return;

  sit_tree_model_get (model, &iter, FOCUS_COLUMN_CHECK, &active, -1);
  sit_list_store_set (SIT_LIST_STORE (model), &iter, FOCUS_COLUMN_CHECK, !active, -1);
}

static void
cell_edited (SitCellRendererToggle *cell_renderer,
	     const char            *path,
	     const char            *new_text,
	     SitIconView      *iconview)
{
  SitTreeModel *model = sit_icon_view_get_model (iconview);
  SitTreeIter   iter;

  g_print ("Cell edited with new text '%s' !\n", new_text);

  if (!sit_tree_model_get_iter_from_string (model, &iter, path))
    return;

  sit_list_store_set (SIT_LIST_STORE (model), &iter, FOCUS_COLUMN_NAME, new_text, -1);
}

static SitWidget *
focus_iconview (gboolean color_bg, SitCellRenderer **focus, SitCellRenderer **sibling)
{
  SitTreeModel *model;
  SitWidget *iconview;
  SitCellArea *area;
  SitCellRenderer *renderer, *toggle;

  iconview = sit_icon_view_new ();

  model = focus_list_model ();

  sit_icon_view_set_model (SIT_ICON_VIEW (iconview), model);
  sit_icon_view_set_item_orientation (SIT_ICON_VIEW (iconview), SIT_ORIENTATION_HORIZONTAL);

  area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));

  renderer = sit_cell_renderer_text_new ();
  g_object_set (G_OBJECT (renderer), "editable", TRUE, NULL);
  sit_cell_area_box_pack_start (SIT_CELL_AREA_BOX (area), renderer, TRUE, FALSE, FALSE);
  sit_cell_area_attribute_connect (area, renderer, "text", FOCUS_COLUMN_NAME);

  if (color_bg)
    g_object_set (G_OBJECT (renderer), "cell-background", "red", NULL);

  g_signal_connect (G_OBJECT (renderer), "edited",
		    G_CALLBACK (cell_edited), iconview);

  toggle = renderer = sit_cell_renderer_toggle_new ();
  g_object_set (G_OBJECT (renderer), "xalign", 0.0F, NULL);
  sit_cell_area_box_pack_start (SIT_CELL_AREA_BOX (area), renderer, FALSE, TRUE, FALSE);
  sit_cell_area_attribute_connect (area, renderer, "active", FOCUS_COLUMN_CHECK);

  if (color_bg)
    g_object_set (G_OBJECT (renderer), "cell-background", "green", NULL);

  if (focus)
    *focus = renderer;

  g_signal_connect (G_OBJECT (renderer), "toggled",
		    G_CALLBACK (cell_toggled), iconview);

  renderer = sit_cell_renderer_text_new ();
  g_object_set (G_OBJECT (renderer), 
		"wrap-mode", PANGO_WRAP_WORD,
		"wrap-width", 150,
		NULL);

  if (color_bg)
    g_object_set (G_OBJECT (renderer), "cell-background", "blue", NULL);

  if (sibling)
    *sibling = renderer;

  sit_cell_area_box_pack_start (SIT_CELL_AREA_BOX (area), renderer, FALSE, TRUE, FALSE);
  sit_cell_area_attribute_connect (area, renderer, "text", FOCUS_COLUMN_STATIC_TEXT);

  sit_cell_area_add_focus_sibling (area, toggle, renderer);

  return iconview;
}

static void
focus_sibling_toggled (SitCheckButton  *toggle,
		       SitIconView *iconview)
{
  SitCellArea *area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));
  gboolean     active = sit_check_button_get_active (toggle);

  if (active)
    sit_cell_area_add_focus_sibling (area, focus_renderer, sibling_renderer);
  else
    sit_cell_area_remove_focus_sibling (area, focus_renderer, sibling_renderer);

  sit_widget_queue_draw (SIT_WIDGET (iconview));
}


static void
focus_cell_area (void)
{
  SitWidget *window, *widget;
  SitWidget *iconview, *frame, *vbox, *hbox;

  window = sit_window_new ();
  hbox  = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);

  sit_window_set_title (SIT_WINDOW (window), "Focus and editable cells");

  iconview = focus_iconview (FALSE, &focus_renderer, &sibling_renderer);

  frame = sit_frame_new (NULL);
  sit_widget_set_hexpand (frame, TRUE);

  sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
  sit_widget_set_halign (frame, SIT_ALIGN_FILL);

  sit_frame_set_child (SIT_FRAME (frame), iconview);

  /* Now add some controls */
  vbox  = sit_box_new (SIT_ORIENTATION_VERTICAL, 4);
  sit_box_append (SIT_BOX (hbox), vbox);
  sit_box_append (SIT_BOX (hbox), frame);

  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Horizontal");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Vertical");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (orientation_changed), iconview);

  widget = sit_check_button_new_with_label ("Focus Sibling");
  sit_check_button_set_active (SIT_CHECK_BUTTON (widget), TRUE);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "toggled",
                    G_CALLBACK (focus_sibling_toggled), iconview);

  sit_window_set_child (SIT_WINDOW (window), hbox);

  sit_window_present (SIT_WINDOW (window));
}



/*******************************************************
 *                  Background Area                    *
 *******************************************************/
static void
cell_spacing_changed (SitSpinButton    *spin_button,
		      SitIconView *iconview)
{
  SitCellArea *area = sit_cell_layout_get_area (SIT_CELL_LAYOUT (iconview));
  int         value;

  value = (int)sit_spin_button_get_value (spin_button);

  sit_cell_area_box_set_spacing (SIT_CELL_AREA_BOX (area), value);
}

static void
row_spacing_changed (SitSpinButton    *spin_button,
		     SitIconView *iconview)
{
  int value;

  value = (int)sit_spin_button_get_value (spin_button);

  sit_icon_view_set_row_spacing (iconview, value);
}

static void
item_padding_changed (SitSpinButton    *spin_button,
		     SitIconView *iconview)
{
  int value;

  value = (int)sit_spin_button_get_value (spin_button);

  sit_icon_view_set_item_padding (iconview, value);
}

static void
background_area (void)
{
  SitWidget *window, *widget, *label, *main_vbox;
  SitWidget *iconview, *frame, *vbox, *hbox;

  window = sit_window_new ();
  hbox  = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
  main_vbox  = sit_box_new (SIT_ORIENTATION_VERTICAL, 4);
  sit_window_set_child (SIT_WINDOW (window), main_vbox);

  sit_window_set_title (SIT_WINDOW (window), "Background Area");

  label = sit_label_new ("In this example, row spacing gets divided into the background area, "
			 "column spacing is added between each background area, item_padding is "
			 "prepended space distributed to the background area.");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_label_set_width_chars (SIT_LABEL (label), 40);
  sit_box_append (SIT_BOX (main_vbox), label);

  iconview = focus_iconview (TRUE, NULL, NULL);

  frame = sit_frame_new (NULL);
  sit_widget_set_hexpand (frame, TRUE);

  sit_widget_set_valign (frame, SIT_ALIGN_CENTER);
  sit_widget_set_halign (frame, SIT_ALIGN_FILL);

  sit_frame_set_child (SIT_FRAME (frame), iconview);

  /* Now add some controls */
  vbox  = sit_box_new (SIT_ORIENTATION_VERTICAL, 4);
  sit_box_append (SIT_BOX (hbox), vbox);
  sit_box_append (SIT_BOX (hbox), frame);

  sit_box_append (SIT_BOX (main_vbox), hbox);

  widget = sit_combo_box_text_new ();
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Horizontal");
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (widget), "Vertical");
  sit_combo_box_set_active (SIT_COMBO_BOX (widget), 0);
  sit_box_append (SIT_BOX (vbox), widget);

  g_signal_connect (G_OBJECT (widget), "changed",
                    G_CALLBACK (orientation_changed), iconview);

  widget = sit_spin_button_new_with_range (0, 10, 1);
  label = sit_label_new ("Cell spacing");
  sit_widget_set_hexpand (label, TRUE);
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
  sit_box_append (SIT_BOX (hbox), label);
  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (vbox), hbox);

  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (cell_spacing_changed), iconview);


  widget = sit_spin_button_new_with_range (0, 10, 1);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (widget), sit_icon_view_get_row_spacing (SIT_ICON_VIEW (iconview)));
  label = sit_label_new ("Row spacing");
  sit_widget_set_hexpand (label, TRUE);
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
  sit_box_append (SIT_BOX (hbox), label);
  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (vbox), hbox);

  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (row_spacing_changed), iconview);

  widget = sit_spin_button_new_with_range (0, 30, 1);
  label = sit_label_new ("Item padding");
  sit_widget_set_hexpand (label, TRUE);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (widget), sit_icon_view_get_item_padding (SIT_ICON_VIEW (iconview)));
  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 4);
  sit_box_append (SIT_BOX (hbox), label);
  sit_box_append (SIT_BOX (hbox), widget);
  sit_box_append (SIT_BOX (vbox), hbox);

  g_signal_connect (G_OBJECT (widget), "value-changed",
                    G_CALLBACK (item_padding_changed), iconview);

  sit_window_present (SIT_WINDOW (window));
}






int
main (int argc, char *argv[])
{
  sit_init ();

  if (g_getenv ("RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  simple_cell_area ();
  focus_cell_area ();
  background_area ();

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
