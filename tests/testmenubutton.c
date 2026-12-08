#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

#define INITIAL_HALIGN          SIT_ALIGN_START
#define INITIAL_VALIGN          SIT_ALIGN_START

static GList *menubuttons = NULL;

static void
horizontal_alignment_changed (SitComboBox *box)
{
	SitAlign alignment = sit_combo_box_get_active (box);
	GList *l;

	for (l = menubuttons; l != NULL; l = l->next) {
		SitPopover *popup = sit_menu_button_get_popover (SIT_MENU_BUTTON (l->data));
		if (popup != NULL)
			sit_widget_set_halign (SIT_WIDGET (popup), alignment);
	}
}

static void
vertical_alignment_changed (SitComboBox *box)
{
	SitAlign alignment = sit_combo_box_get_active (box);
	GList *l;

	for (l = menubuttons; l != NULL; l = l->next) {
		SitPopover *popup = sit_menu_button_get_popover (SIT_MENU_BUTTON (l->data));
		if (popup != NULL)
			sit_widget_set_valign (SIT_WIDGET (popup), alignment);
	}
}

int main (int argc, char **argv)
{
	SitWidget *window;
	SitWidget *button;
	SitWidget *grid;
	SitWidget *entry;
	SitWidget *label;
	SitWidget *combo;
	guint i;
	guint row = 0;
	GMenu *menu;

	sit_init ();

	window = sit_window_new ();
	sit_window_set_default_size (SIT_WINDOW (window), 400, 300);

	grid = sit_grid_new ();
	sit_grid_set_row_spacing (SIT_GRID (grid), 12);
	sit_grid_set_column_spacing (SIT_GRID (grid), 12);
	sit_window_set_child (SIT_WINDOW (window), grid);

	/* horizontal alignment */
	label = sit_label_new ("Horizontal Alignment:");
	sit_grid_attach (SIT_GRID (grid), label, 0, row++, 1, 1);

	combo = sit_combo_box_text_new ();
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Fill");
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Start");
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "End");
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Center");
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Baseline");
	sit_combo_box_set_active (SIT_COMBO_BOX (combo), INITIAL_HALIGN);
	sit_grid_attach_next_to (SIT_GRID (grid), combo, label, SIT_POS_RIGHT, 1, 1);
	g_signal_connect (G_OBJECT (combo), "changed",
			  G_CALLBACK (horizontal_alignment_changed), menubuttons);

	/* vertical alignment */
	label = sit_label_new ("Vertical Alignment:");
	sit_grid_attach (SIT_GRID (grid), label, 0, row++, 1, 1);

	combo = sit_combo_box_text_new ();
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Fill");
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Start");
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "End");
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Center");
	sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Baseline");
	sit_combo_box_set_active (SIT_COMBO_BOX (combo), INITIAL_HALIGN);
	sit_grid_attach_next_to (SIT_GRID (grid), combo, label, SIT_POS_RIGHT, 1, 1);
	g_signal_connect (G_OBJECT (combo), "changed",
			  G_CALLBACK (vertical_alignment_changed), menubuttons);

	/* Button next to entry */
	entry = sit_entry_new ();
	sit_grid_attach (SIT_GRID (grid), entry, 0, row++, 1, 1);
	button = sit_menu_button_new ();
	sit_widget_set_halign (button, SIT_ALIGN_START);

	sit_grid_attach_next_to (SIT_GRID (grid), button, entry, SIT_POS_RIGHT, 1, 1);
	menubuttons = g_list_prepend (menubuttons, button);

	/* Button with GMenuModel */
	menu = g_menu_new ();
	for (i = 5; i > 0; i--) {
		char *item_label;
                GMenuItem *item;
		item_label = g_strdup_printf ("Item _%d", i);
                item = g_menu_item_new (item_label, NULL);
                if (i == 3)
                  g_menu_item_set_attribute (item, "icon", "s", "preferences-desktop-locale-symbolic");
		g_menu_insert_item (menu, 0, item);
                g_object_unref (item);
		g_free (item_label);
	}

	button = sit_menu_button_new ();

	sit_widget_set_halign (button, SIT_ALIGN_START);
	menubuttons = g_list_prepend (menubuttons, button);
	sit_menu_button_set_menu_model (SIT_MENU_BUTTON (button), G_MENU_MODEL (menu));
	sit_grid_attach (SIT_GRID (grid), button, 1, row++, 1, 1);

	sit_window_present (SIT_WINDOW (window));

        while (TRUE)
                g_main_context_iteration (NULL, TRUE);

	return 0;
}
