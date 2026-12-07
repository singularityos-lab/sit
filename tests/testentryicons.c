#include <sit/sit.h>
#include <stdio.h>

static void
clear_pressed (SitEntry *entry, int icon, gpointer data)
{
   if (icon == SIT_ENTRY_ICON_SECONDARY)
     sit_editable_set_text (SIT_EDITABLE (entry), "");
}

static void
set_blank (SitWidget *button,
           SitEntry  *entry)
{
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (button)))
    sit_entry_set_icon_from_icon_name (entry, SIT_ENTRY_ICON_SECONDARY, NULL);
}

static void
set_icon_name (SitWidget *button,
               SitEntry  *entry)
{
  if (sit_check_button_get_active (SIT_CHECK_BUTTON (button)))
    sit_entry_set_icon_from_icon_name (entry, SIT_ENTRY_ICON_SECONDARY, "media-floppy");
}

static void
set_gicon (SitWidget *button,
           SitEntry  *entry)
{
  GIcon *icon;

  if (sit_check_button_get_active (SIT_CHECK_BUTTON (button)))
    {
      icon = g_themed_icon_new ("gtk-yes");
      sit_entry_set_icon_from_gicon (entry, SIT_ENTRY_ICON_SECONDARY, icon);
      g_object_unref (icon);
    }
}

static void
set_texture (SitWidget *button,
             SitEntry  *entry)
{
  GdkTexture *texture;

  if (sit_check_button_get_active (SIT_CHECK_BUTTON (button)))
    {
      texture = gdk_texture_new_from_resource ("/org/gtk/libgtk/icons/32x32/places/network-workgroup.png");
      sit_entry_set_icon_from_paintable (entry, SIT_ENTRY_ICON_SECONDARY, GDK_PAINTABLE (texture));
      g_object_unref (texture);
    }
}

static const char cssdata[] =
".entry-frame:not(:focus) { "
"  border: 2px solid alpha(gray,0.3);"
"}"
".entry-frame:focus { "
"  border: 2px solid red;"
"}"
".entry-frame entry { "
"  border: none; "
"  box-shadow: none; "
"}";

static void
icon_pressed_cb (SitGesture *gesture,
                 int         n_press,
                 double      x,
                 double      y,
                 gpointer    data)
{
  g_print ("You clicked me!\n");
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
  SitWidget *window;
  SitWidget *grid;
  SitWidget *label;
  SitWidget *entry;
  SitWidget *box;
  SitWidget *image;
  SitWidget *button1;
  SitWidget *button2;
  SitWidget *button3;
  SitWidget *button4;
  GIcon *icon;
  GdkContentProvider *content;
  gboolean done = FALSE;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Sit Entry Icons Test");

  g_signal_connect (G_OBJECT (window), "destroy",
		    G_CALLBACK (quit_cb), &done);

  grid = sit_grid_new ();
  sit_window_set_child (SIT_WINDOW (window), grid);
  sit_grid_set_row_spacing (SIT_GRID (grid), 6);
  sit_grid_set_column_spacing (SIT_GRID (grid), 6);
  sit_widget_set_margin_start (grid, 10);
  sit_widget_set_margin_end (grid, 10);
  sit_widget_set_margin_top (grid, 10);
  sit_widget_set_margin_bottom (grid, 10);

  /*
   * Open File - Sets the icon using a GIcon
   */
  label = sit_label_new ("Open File:");
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);

  entry = sit_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);
  sit_grid_attach (SIT_GRID (grid), entry, 1, 0, 1, 1);

  icon = g_themed_icon_new ("folder-symbolic");
  g_themed_icon_append_name (G_THEMED_ICON (icon), "folder-symbolic");

  sit_entry_set_icon_from_gicon (SIT_ENTRY (entry),
                                 SIT_ENTRY_ICON_PRIMARY,
                                 icon);
  g_object_unref (icon);
  sit_entry_set_icon_sensitive (SIT_ENTRY (entry),
			        SIT_ENTRY_ICON_PRIMARY,
				FALSE);

  sit_entry_set_icon_tooltip_text (SIT_ENTRY (entry),
				   SIT_ENTRY_ICON_PRIMARY,
				   "Open a file");

  /*
   * Save File - sets the icon using an icon name.
   */
  label = sit_label_new ("Save File:");
  sit_grid_attach (SIT_GRID (grid), label, 0, 1, 1, 1);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);

  entry = sit_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);
  sit_grid_attach (SIT_GRID (grid), entry, 1, 1, 1, 1);
  sit_editable_set_text (SIT_EDITABLE (entry), "‏Right-to-left");
  sit_widget_set_direction (entry, SIT_TEXT_DIR_RTL);

  sit_entry_set_icon_from_icon_name (SIT_ENTRY (entry),
                                     SIT_ENTRY_ICON_PRIMARY,
                                     "document-save-symbolic");
  sit_entry_set_icon_tooltip_text (SIT_ENTRY (entry),
				   SIT_ENTRY_ICON_PRIMARY,
				   "Save a file");

  content = gdk_content_provider_new_typed (G_TYPE_STRING, "Amazing");
  sit_entry_set_icon_drag_source (SIT_ENTRY (entry),
                                  SIT_ENTRY_ICON_PRIMARY,
                                  content, GDK_ACTION_COPY);
  g_object_unref (content);

  /*
   * Search - Uses a helper function
   */
  label = sit_label_new ("Search:");
  sit_grid_attach (SIT_GRID (grid), label, 0, 2, 1, 1);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);

  entry = sit_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);
  sit_grid_attach (SIT_GRID (grid), entry, 1, 2, 1, 1);

  sit_entry_set_placeholder_text (SIT_ENTRY (entry),
                                  "Type some text, then click an icon");

  sit_entry_set_icon_from_icon_name (SIT_ENTRY (entry),
                                     SIT_ENTRY_ICON_PRIMARY,
                                     "edit-find-symbolic");

  sit_entry_set_icon_tooltip_text (SIT_ENTRY (entry),
                                   SIT_ENTRY_ICON_PRIMARY,
                                   "Clicking the other icon is more interesting!");

  sit_entry_set_icon_from_icon_name (SIT_ENTRY (entry),
                                     SIT_ENTRY_ICON_SECONDARY,
                                     "edit-clear-symbolic");

  sit_entry_set_icon_tooltip_text (SIT_ENTRY (entry),
                                   SIT_ENTRY_ICON_SECONDARY,
                                   "Clear");

  g_signal_connect (entry, "icon-press", G_CALLBACK (clear_pressed), NULL);

  /*
   * Password - Sets the icon using an icon name
   */
  label = sit_label_new ("Password:");
  sit_grid_attach (SIT_GRID (grid), label, 0, 3, 1, 1);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);

  entry = sit_password_entry_new ();
  sit_password_entry_set_show_peek_icon (SIT_PASSWORD_ENTRY (entry), TRUE);
  sit_widget_set_hexpand (entry, TRUE);
  sit_grid_attach (SIT_GRID (grid), entry, 1, 3, 1, 1);

  /* Name - Does not set any icons. */
  label = sit_label_new ("Name:");
  sit_grid_attach (SIT_GRID (grid), label, 0, 4, 1, 1);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);

  entry = sit_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);
  sit_entry_set_placeholder_text (SIT_ENTRY (entry),
                                  "Use the RadioButtons to choose an icon");
  sit_entry_set_icon_tooltip_text (SIT_ENTRY (entry),
                                   SIT_ENTRY_ICON_SECONDARY,
                                   "Use the RadioButtons to change this icon");
  sit_grid_attach (SIT_GRID (grid), entry, 1, 4, 1, 1);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
  sit_widget_set_vexpand (SIT_WIDGET (box), TRUE);
  sit_grid_attach (SIT_GRID (grid), box, 0, 5, 3, 1);

  button1 = sit_check_button_new_with_label ("Blank");
  sit_widget_set_valign (button1, SIT_ALIGN_START);
  g_signal_connect (button1, "toggled", G_CALLBACK (set_blank), entry);
  sit_box_append (SIT_BOX (box), button1);
  button2 = sit_check_button_new_with_label ("Icon Name");
  sit_widget_set_valign (button2, SIT_ALIGN_START);
  sit_check_button_set_group (SIT_CHECK_BUTTON (button2), SIT_CHECK_BUTTON (button1));
  g_signal_connect (button2, "toggled", G_CALLBACK (set_icon_name), entry);
  sit_box_append (SIT_BOX (box), button2);
  button3 = sit_check_button_new_with_label ("GIcon");
  sit_widget_set_valign (button3, SIT_ALIGN_START);
  sit_check_button_set_group (SIT_CHECK_BUTTON (button3), SIT_CHECK_BUTTON (button1));
  g_signal_connect (button3, "toggled", G_CALLBACK (set_gicon), entry);
  sit_box_append (SIT_BOX (box), button3);
  button4 = sit_check_button_new_with_label ("Texture");
  sit_widget_set_valign (button4, SIT_ALIGN_START);
  sit_check_button_set_group (SIT_CHECK_BUTTON (button4), SIT_CHECK_BUTTON (button1));
  g_signal_connect (button4, "toggled", G_CALLBACK (set_texture), entry);
  sit_box_append (SIT_BOX (box), button4);

  label = sit_label_new ("Emoji:");
  sit_grid_attach (SIT_GRID (grid), label, 0, 6, 1, 1);
  sit_widget_set_halign (label, SIT_ALIGN_START);
  sit_widget_set_valign (label, SIT_ALIGN_CENTER);

  entry = sit_entry_new ();
  g_object_set (entry, "show-emoji-icon", TRUE, NULL);
  sit_widget_set_hexpand (entry, TRUE);
  sit_grid_attach (SIT_GRID (grid), entry, 1, 6, 1, 1);

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (box, "view");
  sit_widget_add_css_class (box, "entry-frame");
  sit_widget_set_cursor_from_name (box, "text");
  entry = sit_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);
  sit_box_append (SIT_BOX (box), entry);
  image = sit_image_new_from_icon_name ("edit-find-symbolic");
  sit_widget_set_cursor_from_name (image, "default");
  sit_widget_set_margin_start (image, 6);
  sit_widget_set_margin_end (image, 6);
  sit_widget_set_margin_top (image, 6);
  sit_widget_set_margin_bottom (image, 6);
  sit_widget_set_tooltip_text (image, "Click me");

  SitGesture *gesture;
  gesture = sit_gesture_click_new ();
  g_signal_connect (gesture, "pressed", G_CALLBACK (icon_pressed_cb), NULL);
  sit_widget_add_controller (image, SIT_EVENT_CONTROLLER (gesture));
  sit_box_append (SIT_BOX (box), image);
  image = sit_image_new_from_icon_name ("document-save-symbolic");
  sit_widget_set_margin_start (image, 6);
  sit_widget_set_margin_end (image, 6);
  sit_widget_set_margin_top (image, 6);
  sit_widget_set_margin_bottom (image, 6);
  sit_box_append (SIT_BOX (box), image);
  sit_grid_attach (SIT_GRID (grid), box, 1, 7, 1, 1);

  SitCssProvider *provider;
  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider, cssdata);
  sit_style_context_add_provider_for_display (gdk_display_get_default (), SIT_STYLE_PROVIDER (provider), 800);
  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
