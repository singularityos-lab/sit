  /* GTK - The GIMP Toolkit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/. 
 */


#include "config.h"

#undef	G_LOG_DOMAIN

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <math.h>
#include <time.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include <glib/gstdio.h>

#include "sit/sit.h"
#include "gdk/gdk.h"
#include "gdk/gdkkeysyms.h"

#ifdef G_OS_WIN32
#define sleep(n) _sleep(n)
#endif

#include "test.xpm"

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static gboolean done = FALSE;

static gboolean
file_exists (const char *filename)
{
  struct stat statbuf;

  return stat (filename, &statbuf) == 0;
}

static SitWidget *
build_option_menu (const char           *items[],
		   int              num_items,
		   int              history,
		   void           (*func) (SitWidget *widget, gpointer data),
		   gpointer         data);

/* macro, structure and variables used by tree window demos */
#define DEFAULT_NUMBER_OF_ITEM  3
#define DEFAULT_RECURSION_LEVEL 3

struct {
  GSList* selection_mode_group;
  SitWidget* single_button;
  SitWidget* browse_button;
  SitWidget* multiple_button;
  SitWidget* draw_line_button;
  SitWidget* view_line_button;
  SitWidget* no_root_item_button;
  SitWidget* nb_item_spinner;
  SitWidget* recursion_spinner;
} sTreeSampleSelection;

typedef struct sTreeButtons {
  guint nb_item_add;
  SitWidget* add_button;
  SitWidget* remove_button;
  SitWidget* subtree_button;
} sTreeButtons;
/* end of tree section */

static SitWidget *
build_option_menu (const char           *items[],
		   int              num_items,
		   int              history,
		   void           (*func)(SitWidget *widget, gpointer data),
		   gpointer         data)
{
  SitWidget *omenu;
  int i;

  omenu = sit_combo_box_text_new ();
  g_signal_connect (omenu, "changed",
		    G_CALLBACK (func), data);
      
  for (i = 0; i < num_items; i++)
      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (omenu), items[i]);

  sit_combo_box_set_active (SIT_COMBO_BOX (omenu), history);
  
  return omenu;
}

/*
 * Windows with an alpha channel
 */
static SitWidget *
build_alpha_widgets (void)
{
  SitWidget *grid;
  SitWidget *radio_button;
  SitWidget *check_button;
  SitWidget *hbox;
  SitWidget *label;
  SitWidget *entry;
  SitWidget *group;

  grid = sit_grid_new ();
  sit_widget_set_vexpand (grid, TRUE);

  radio_button = sit_check_button_new_with_label ("Red");
  sit_widget_set_hexpand (radio_button, TRUE);
  sit_grid_attach (SIT_GRID (grid), radio_button, 0, 0, 1, 1);
  group = radio_button;

  radio_button = sit_check_button_new_with_label ("Green");
  sit_widget_set_hexpand (radio_button, TRUE);
  sit_grid_attach (SIT_GRID (grid), radio_button, 0, 1, 1, 1);
  sit_check_button_set_group (SIT_CHECK_BUTTON (radio_button), SIT_CHECK_BUTTON (group));

  radio_button = sit_check_button_new_with_label ("Blue"),
  sit_widget_set_hexpand (radio_button, TRUE);
  sit_grid_attach (SIT_GRID (grid), radio_button, 0, 2, 1, 1);
  sit_check_button_set_group (SIT_CHECK_BUTTON (radio_button), SIT_CHECK_BUTTON (group));
  sit_check_button_set_active (SIT_CHECK_BUTTON (group), TRUE);

  check_button = sit_check_button_new_with_label ("Sedentary"),
  sit_widget_set_hexpand (check_button, TRUE);
  sit_grid_attach (SIT_GRID (grid), check_button, 1, 0, 1, 1);

  check_button = sit_check_button_new_with_label ("Nocturnal"),
  sit_widget_set_hexpand (check_button, TRUE);
  sit_grid_attach (SIT_GRID (grid), check_button, 1, 1, 1, 1);

  check_button = sit_check_button_new_with_label ("Compulsive"),
  sit_widget_set_hexpand (check_button, TRUE);
  sit_grid_attach (SIT_GRID (grid), check_button, 1, 2, 1, 1);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  label = sit_label_new (NULL);
  sit_label_set_markup (SIT_LABEL (label), "<i>Entry: </i>");
  sit_box_append (SIT_BOX (hbox), label);
  entry = sit_entry_new ();
  sit_widget_set_hexpand (entry, TRUE);
  sit_box_append (SIT_BOX (hbox), entry);
  sit_widget_set_hexpand (hbox, TRUE);
  sit_grid_attach (SIT_GRID (grid), hbox, 0, 3, 2, 1);

  return grid;
}

static void
on_composited_changed (GdkDisplay *display,
                       GParamSpec *pspec,
                       SitLabel   *label)
{
  gboolean is_composited = gdk_display_is_composited (display);

  if (is_composited)
    sit_label_set_text (label, "Composited");
  else
    sit_label_set_text (label, "Not composited");

  /* We draw a different background on the GdkSurface */
  sit_widget_queue_draw (SIT_WIDGET (sit_widget_get_root (SIT_WIDGET (label))));
}

static void
create_alpha_window (SitWidget *widget)
{
  static SitWidget *window;

  if (!window)
    {
      static SitCssProvider *provider = NULL;
      SitWidget *content_area;
      SitWidget *vbox;
      SitWidget *label;
      GdkDisplay *display;
      
      window = sit_dialog_new_with_buttons ("Alpha Window",
					    SIT_WINDOW (sit_widget_get_root (widget)), 0,
					    "_Close", 0,
					    NULL);
      sit_widget_add_css_class (window, "alpha");
      if (provider == NULL)
        {
          provider = sit_css_provider_new ();
          sit_css_provider_load_from_data (provider,
                                           "dialog.alpha {\n"
                                           "  background: radial-gradient(ellipse at center, #FFBF00, #FFBF0000);\n"
                                           "}\n",
                                           -1);
          sit_style_context_add_provider_for_display (sit_widget_get_display (window),
                                                      SIT_STYLE_PROVIDER (provider),
                                                      SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
          g_object_unref (provider);
        }

      content_area = sit_dialog_get_content_area (SIT_DIALOG (window));

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 8);
      sit_widget_set_margin_top (vbox, 12);
      sit_widget_set_margin_bottom (vbox, 12);
      sit_widget_set_margin_start (vbox, 12);
      sit_widget_set_margin_end (vbox, 12);
      sit_widget_set_vexpand (vbox, TRUE);
      label = sit_label_new (NULL);
      sit_box_append (SIT_BOX (content_area), vbox);
      sit_box_append (SIT_BOX (vbox), label);
      display = sit_widget_get_display (window);
      on_composited_changed (display, NULL, SIT_LABEL (label));
      g_signal_connect (display, "notify::composited", G_CALLBACK (on_composited_changed), label);

      sit_box_append (SIT_BOX (vbox), build_alpha_widgets ());
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      g_signal_connect (window, "response",
                        G_CALLBACK (sit_window_destroy),
                        NULL);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitButton
 */

static void
button_window (SitWidget *widget,
              SitWidget *button)
{
  sit_widget_set_visible (button, !sit_widget_get_visible (button));
}

static void
create_buttons (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *grid;
  SitWidget *separator;
  SitWidget *button[10];
  int button_x[9] = { 0, 1, 2, 0, 2, 1, 1, 2, 0 };
  int button_y[9] = { 0, 1, 2, 2, 0, 2, 0, 1, 1 };
  guint i;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "SitButton");

      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      grid = sit_grid_new ();
      sit_grid_set_row_spacing (SIT_GRID (grid), 5);
      sit_grid_set_column_spacing (SIT_GRID (grid), 5);

      sit_widget_set_margin_top (grid, 10);
      sit_widget_set_margin_bottom (grid, 10);
      sit_widget_set_margin_start (grid, 10);
      sit_widget_set_margin_end (grid, 10);
      sit_box_append (SIT_BOX (box1), grid);

      button[0] = sit_button_new_with_label ("button1");
      button[1] = sit_button_new_with_mnemonic ("_button2");
      button[2] = sit_button_new_with_mnemonic ("_button3");
      button[3] = sit_button_new_with_mnemonic ("_button4");
      button[4] = sit_button_new_with_label ("button5");
      button[5] = sit_button_new_with_label ("button6");
      button[6] = sit_button_new_with_label ("button7");
      button[7] = sit_button_new_with_label ("button8");
      button[8] = sit_button_new_with_label ("button9");

      for (i = 0; i < 9; i++)
        {
          g_signal_connect (button[i], "clicked",
                            G_CALLBACK (button_window),
                            button[(i + 1) % 9]);
          sit_widget_set_hexpand (button[i], TRUE);
          sit_widget_set_vexpand (button[i], TRUE);

          sit_grid_attach (SIT_GRID (grid), button[i],
                           button_x[i], button_y[i] + 1, 1, 1);
        }

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button[9] = sit_button_new_with_label ("close");
      sit_widget_set_margin_top (button[9], 10);
      sit_widget_set_margin_bottom (button[9], 10);
      sit_widget_set_margin_start (button[9], 10);
      sit_widget_set_margin_end (button[9], 10);
      g_signal_connect_swapped (button[9], "clicked",
				G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (box2), button[9]);
      sit_window_set_default_widget (SIT_WINDOW (window), button[9]);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitToggleButton
 */

static void
create_toggle_buttons (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *button;
  SitWidget *separator;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "SitToggleButton");

      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_toggle_button_new_with_label ("button1");
      sit_box_append (SIT_BOX (box2), button);

      button = sit_toggle_button_new_with_label ("button2");
      sit_box_append (SIT_BOX (box2), button);

      button = sit_toggle_button_new_with_label ("button3");
      sit_box_append (SIT_BOX (box2), button);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_button_new_with_label ("close");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (box2), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

static SitWidget *
create_widget_grid (gboolean group)
{
  SitWidget *grid;
  SitWidget *group_widget = NULL;
  int i, j;
  
  grid = sit_grid_new ();
  
  for (i = 0; i < 5; i++)
    {
      for (j = 0; j < 5; j++)
	{
	  SitWidget *widget;
	  char *tmp;
	  
	  if (i == 0 && j == 0)
	    {
	      widget = NULL;
	    }
	  else if (i == 0)
	    {
	      tmp = g_strdup_printf ("%d", j);
	      widget = sit_label_new (tmp);
	      g_free (tmp);
	    }
	  else if (j == 0)
	    {
	      tmp = g_strdup_printf ("%c", 'A' + i - 1);
	      widget = sit_label_new (tmp);
	      g_free (tmp);
	    }
	  else
	    {
	      widget = sit_check_button_new ();
              if (group)
		{
		  if (!group_widget)
		    group_widget = widget;
		  else
                    sit_check_button_set_group (SIT_CHECK_BUTTON (widget), SIT_CHECK_BUTTON (group_widget));
		}
	    }
	  
	  if (widget)
	    sit_grid_attach (SIT_GRID (grid), widget, i, j, 1, 1);
	}
    }

  return grid;
}

/*
 * SitCheckButton
 */

static void
create_check_buttons (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *button;
  SitWidget *separator;
  SitWidget *table;
  
  if (!window)
    {
      window = sit_dialog_new_with_buttons ("Check Buttons",
                                            NULL, 0,
                                            "_Close",
                                            SIT_RESPONSE_NONE,
                                            NULL);

      sit_window_set_display (SIT_WINDOW (window), 
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
      g_signal_connect (window, "response",
                        G_CALLBACK (sit_window_destroy),
                        NULL);

      box1 = sit_dialog_get_content_area (SIT_DIALOG (window));

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_widget_set_hexpand (box2, TRUE);
      sit_widget_set_margin_start (box2, 10);
      sit_widget_set_margin_end (box2, 10);
      sit_widget_set_margin_top (box2, 10);
      sit_widget_set_margin_bottom (box2, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_check_button_new_with_mnemonic ("_button1");
      sit_box_append (SIT_BOX (box2), button);

      button = sit_check_button_new_with_label ("button2");
      sit_box_append (SIT_BOX (box2), button);

      button = sit_check_button_new_with_label ("button3");
      sit_box_append (SIT_BOX (box2), button);

      button = sit_check_button_new_with_label ("inconsistent");
      sit_check_button_set_inconsistent (SIT_CHECK_BUTTON (button), TRUE);
      sit_box_append (SIT_BOX (box2), button);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      table = create_widget_grid (FALSE);
      sit_widget_set_vexpand (table, TRUE);
      sit_box_append (SIT_BOX (box2), table);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

static void
create_radio_buttons (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *button;
  SitWidget *separator;
  SitWidget *table;
  SitWidget *group;

  if (!window)
    {
      window = sit_dialog_new_with_buttons ("Radio Buttons",
                                            NULL, 0,
                                            "_Close",
                                            SIT_RESPONSE_NONE,
                                            NULL);

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
      g_signal_connect (window, "response",
                        G_CALLBACK (sit_window_destroy),
                        NULL);

      box1 = sit_dialog_get_content_area (SIT_DIALOG (window));

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_check_button_new_with_label ("button1");
      sit_box_append (SIT_BOX (box2), button);
      group = button;

      button = sit_check_button_new_with_label ("button2");
      sit_check_button_set_active (SIT_CHECK_BUTTON (button), TRUE);
      sit_check_button_set_group (SIT_CHECK_BUTTON (button), SIT_CHECK_BUTTON (group));
      sit_box_append (SIT_BOX (box2), button);

      button = sit_check_button_new_with_label ("button3");
      sit_check_button_set_group (SIT_CHECK_BUTTON (button), SIT_CHECK_BUTTON (group));
      sit_box_append (SIT_BOX (box2), button);

      button = sit_check_button_new_with_label ("inconsistent");
      sit_check_button_set_group (SIT_CHECK_BUTTON (button), SIT_CHECK_BUTTON (group));
      sit_check_button_set_inconsistent (SIT_CHECK_BUTTON (button), TRUE);
      sit_box_append (SIT_BOX (box2), button);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_check_button_new_with_label ("button4");
      sit_box_append (SIT_BOX (box2), button);
      group = button;

      button = sit_check_button_new_with_label ("button5");
      sit_check_button_set_active (SIT_CHECK_BUTTON (button), TRUE);
      sit_check_button_set_group (SIT_CHECK_BUTTON (button), SIT_CHECK_BUTTON (group));
      sit_box_append (SIT_BOX (box2), button);

      button = sit_check_button_new_with_label ("button6");
      sit_check_button_set_group (SIT_CHECK_BUTTON (button), SIT_CHECK_BUTTON (group));
      sit_box_append (SIT_BOX (box2), button);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      table = create_widget_grid (TRUE);
      sit_box_append (SIT_BOX (box1), table);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitToolBar
 */

static SitWidget*
new_pixbuf (const char *filename,
            GdkSurface *window)
{
  SitWidget *widget;
  GdkPixbuf *pixbuf;

  if (strcmp (filename, "test.xpm") == 0)
    pixbuf = NULL;
  else
    pixbuf = gdk_pixbuf_new_from_file (filename, NULL);

  if (pixbuf == NULL)
    pixbuf = gdk_pixbuf_new_from_xpm_data ((const char **) openfile);
  
  widget = sit_image_new_from_pixbuf (pixbuf);

  g_object_unref (pixbuf);

  return widget;
}

/*
 * SitStatusBar
 */

static guint statusbar_counter = 1;

static void
statusbar_push (SitWidget *button,
		SitStatusbar *statusbar)
{
  char text[1024];

  sprintf (text, "something %d", statusbar_counter++);

  sit_statusbar_push (statusbar, 1, text);
}

static void
statusbar_push_long (SitWidget *button,
                     SitStatusbar *statusbar)
{
  char text[1024];

  sprintf (text, "Just because a system has menu choices written with English words, phrases or sentences, that is no guarantee, that it is comprehensible. Individual words may not be familiar to some users (for example, \"repaginate\"), and two menu items may appear to satisfy the users's needs, whereas only one does (for example, \"put away\" or \"eject\").");

  sit_statusbar_push (statusbar, 1, text);
}

static void
statusbar_pop (SitWidget *button,
	       SitStatusbar *statusbar)
{
  sit_statusbar_pop (statusbar, 1);
}

static void
statusbar_steal (SitWidget *button,
	         SitStatusbar *statusbar)
{
  sit_statusbar_remove (statusbar, 1, 4);
}

static void
statusbar_popped (SitStatusbar  *statusbar,
		  guint          context_id,
		  const char	*text)
{
  if (!text)
    statusbar_counter = 1;
}

static void
statusbar_contexts (SitStatusbar *statusbar)
{
  const char *string;

  string = "any context";
  g_print ("SitStatusBar: context=\"%s\", context_id=%d\n",
	   string,
	   sit_statusbar_get_context_id (statusbar, string));
  
  string = "idle messages";
  g_print ("SitStatusBar: context=\"%s\", context_id=%d\n",
	   string,
	   sit_statusbar_get_context_id (statusbar, string));
  
  string = "some text";
  g_print ("SitStatusBar: context=\"%s\", context_id=%d\n",
	   string,
	   sit_statusbar_get_context_id (statusbar, string));

  string = "hit the mouse";
  g_print ("SitStatusBar: context=\"%s\", context_id=%d\n",
	   string,
	   sit_statusbar_get_context_id (statusbar, string));

  string = "hit the mouse2";
  g_print ("SitStatusBar: context=\"%s\", context_id=%d\n",
	   string,
	   sit_statusbar_get_context_id (statusbar, string));
}

static void
create_statusbar (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *button;
  SitWidget *separator;
  SitWidget *statusbar;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "statusbar");

      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      statusbar = sit_statusbar_new ();
      g_signal_connect (statusbar,
			"text_popped",
			G_CALLBACK (statusbar_popped),
			NULL);

      button = g_object_new (sit_button_get_type (),
			       "label", "push something",
			       NULL);
      sit_box_append (SIT_BOX (box2), button);
      g_object_connect (button,
			"signal::clicked", statusbar_push, statusbar,
			NULL);

      button = g_object_connect (g_object_new (sit_button_get_type (),
						 "label", "pop",
						 NULL),
				 "signal_after::clicked", statusbar_pop, statusbar,
				 NULL);
      sit_box_append (SIT_BOX (box2), button);

      button = g_object_connect (g_object_new (sit_button_get_type (),
						 "label", "steal #4",
						 NULL),
				 "signal_after::clicked", statusbar_steal, statusbar,
				 NULL);
      sit_box_append (SIT_BOX (box2), button);

      button = g_object_connect (g_object_new (sit_button_get_type (),
						 "label", "test contexts",
						 NULL),
				 "swapped_signal_after::clicked", statusbar_contexts, statusbar,
				 NULL);
      sit_box_append (SIT_BOX (box2), button);

      button = g_object_connect (g_object_new (sit_button_get_type (),
						 "label", "push something long",
						 NULL),
				 "signal_after::clicked", statusbar_push_long, statusbar,
				 NULL);
      sit_box_append (SIT_BOX (box2), button);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);
      sit_box_append (SIT_BOX (box1), statusbar);

      button = sit_button_new_with_label ("close");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (box2), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/* 
 * Label Demo
 */
static void
sensitivity_toggled (SitWidget *toggle,
                     SitWidget *widget)
{
  sit_widget_set_sensitive (widget,
                            sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (toggle)));
}

static SitWidget*
create_sensitivity_control (SitWidget *widget)
{
  SitWidget *button;

  button = sit_toggle_button_new_with_label ("Sensitive");  

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button),
                                sit_widget_is_sensitive (widget));
  
  g_signal_connect (button,
                    "toggled",
                    G_CALLBACK (sensitivity_toggled),
                    widget);

  return button;
}

static void
set_selectable_recursive (SitWidget *widget,
                          gboolean   setting)
{
  if (SIT_IS_LABEL (widget))
    sit_label_set_selectable (SIT_LABEL (widget), setting);
  else
    {
      SitWidget *child;

      for (child = sit_widget_get_first_child (widget);
           child != NULL;
           child = sit_widget_get_next_sibling (child))
        set_selectable_recursive (child, setting);
    }
}

static void
selectable_toggled (SitWidget *toggle,
                    SitWidget *widget)
{
  set_selectable_recursive (widget,
                            sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (toggle)));
}

static SitWidget*
create_selectable_control (SitWidget *widget)
{
  SitWidget *button;

  button = sit_toggle_button_new_with_label ("Selectable");  

  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button),
                                FALSE);
  
  g_signal_connect (button,
                    "toggled",
                    G_CALLBACK (selectable_toggled),
                    widget);

  return button;
}

static void
dialog_response (SitWidget *dialog, int response_id, SitLabel *label)
{
  const char *text;

  sit_window_destroy (SIT_WINDOW (dialog));

  text = "Some <a href=\"http://en.wikipedia.org/wiki/Text\" title=\"plain text\">text</a> may be marked up\n"
         "as hyperlinks, which can be clicked\n"
         "or activated via <a href=\"keynav\">keynav</a>.\n"
         "The links remain the same.";
  sit_label_set_markup (label, text);
}

static gboolean
activate_link (SitWidget *label, const char *uri, gpointer data)
{
  if (g_strcmp0 (uri, "keynav") == 0)
    {
      SitWidget *dialog;

      dialog = sit_message_dialog_new_with_markup (SIT_WINDOW (sit_widget_get_root (label)),
                                       SIT_DIALOG_DESTROY_WITH_PARENT,
                                       SIT_MESSAGE_INFO,
                                       SIT_BUTTONS_OK,
                                       "The term <i>keynav</i> is a shorthand for "
                                       "keyboard navigation and refers to the process of using a program "
                                       "(exclusively) via keyboard input.");

      sit_window_present (SIT_WINDOW (dialog));

      g_signal_connect (dialog, "response", G_CALLBACK (dialog_response), label);

      return TRUE;
    }

  return FALSE;
}

static void create_labels (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *hbox;
  SitWidget *vbox;
  SitWidget *frame;
  SitWidget *label;
  SitWidget *button;

  if (!window)
    {
      window = sit_window_new ();

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "Label");

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
      sit_window_set_child (SIT_WINDOW (window), vbox);


      button = create_sensitivity_control (hbox);

      sit_box_append (SIT_BOX (vbox), button);

      button = create_selectable_control (hbox);

      sit_box_append (SIT_BOX (vbox), button);
      sit_box_append (SIT_BOX (vbox), hbox);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);

      sit_box_append (SIT_BOX (hbox), vbox);

      frame = sit_frame_new ("Normal Label");
      label = sit_label_new ("This is a Normal label");
      sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_START);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Multi-line Label");
      label = sit_label_new ("This is a Multi-line label.\nSecond line\nThird line");
      sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_END);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Left Justified Label");
      label = sit_label_new ("This is a Left-Justified\nMulti-line label.\nThird      line");
      sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_MIDDLE);
      sit_label_set_justify (SIT_LABEL (label), SIT_JUSTIFY_LEFT);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Right Justified Label");
      sit_label_set_ellipsize (SIT_LABEL (label), PANGO_ELLIPSIZE_START);
      label = sit_label_new ("This is a Right-Justified\nMulti-line label.\nFourth line, (j/k)");
      sit_label_set_justify (SIT_LABEL (label), SIT_JUSTIFY_RIGHT);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Internationalized Label");
      label = sit_label_new (NULL);
      sit_label_set_markup (SIT_LABEL (label),
			    "French (Fran\303\247ais) Bonjour, Salut\n"
			    "Korean (\355\225\234\352\270\200)   \354\225\210\353\205\225\355\225\230\354\204\270\354\232\224, \354\225\210\353\205\225\355\225\230\354\213\255\353\213\210\352\271\214\n"
			    "Russian (\320\240\321\203\321\201\321\201\320\272\320\270\320\271) \320\227\320\264\321\200\320\260\320\262\321\201\321\202\320\262\321\203\320\271\321\202\320\265!\n"
			    "Chinese (Simplified) <span lang=\"zh-cn\">\345\205\203\346\260\224	\345\274\200\345\217\221</span>\n"
			    "Chinese (Traditional) <span lang=\"zh-tw\">\345\205\203\346\260\243	\351\226\213\347\231\274</span>\n"
			    "Japanese <span lang=\"ja\">\345\205\203\346\260\227	\351\226\213\347\231\272</span>");
      sit_label_set_justify (SIT_LABEL (label), SIT_JUSTIFY_LEFT);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Bidirection Label");
      label = sit_label_new ("\342\200\217Arabic	\330\247\331\204\330\263\331\204\330\247\331\205 \330\271\331\204\331\212\331\203\331\205\n"
			     "\342\200\217Hebrew	\327\251\327\234\327\225\327\235");
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Links in a label");
      label = sit_label_new ("Some <a href=\"http://en.wikipedia.org/wiki/Text\" title=\"plain text\">text</a> may be marked up\n"
                             "as hyperlinks, which can be clicked\n"
                             "or activated via <a href=\"keynav\">keynav</a>");
      sit_label_set_use_markup (SIT_LABEL (label), TRUE);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);
      g_signal_connect (label, "activate-link", G_CALLBACK (activate_link), NULL);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_box_append (SIT_BOX (hbox), vbox);
      frame = sit_frame_new ("Line wrapped label");
      label = sit_label_new ("This is an example of a line-wrapped label.  It should not be taking "\
			     "up the entire             "/* big space to test spacing */\
			     "width allocated to it, but automatically wraps the words to fit.  "\
			     "The time has come, for all good men, to come to the aid of their party.  "\
			     "The sixth sheik's six sheep's sick.\n"\
			     "     It supports multiple paragraphs correctly, and  correctly   adds "\
			     "many          extra  spaces. ");

      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Filled, wrapped label");
      label = sit_label_new ("This is an example of a line-wrapped, filled label.  It should be taking "\
			     "up the entire              width allocated to it.  Here is a seneance to prove "\
			     "my point.  Here is another sentence. "\
			     "Here comes the sun, do de do de do.\n"\
			     "    This is a new paragraph.\n"\
			     "    This is another newer, longer, better paragraph.  It is coming to an end, "\
			     "unfortunately.");
      sit_label_set_justify (SIT_LABEL (label), SIT_JUSTIFY_FILL);
      sit_label_set_wrap (SIT_LABEL (label), TRUE);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Underlined label");
      label = sit_label_new ("This label is underlined!\n"
			     "This one is underlined (\343\201\223\343\202\223\343\201\253\343\201\241\343\201\257) in quite a funky fashion");
      sit_label_set_justify (SIT_LABEL (label), SIT_JUSTIFY_LEFT);
      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);

      frame = sit_frame_new ("Markup label");
      label = sit_label_new (NULL);

      /* There's also a sit_label_set_markup() without accel if you
       * don't have an accelerator key
       */
      sit_label_set_markup_with_mnemonic (SIT_LABEL (label),
					  "This <span foreground=\"blue\" background=\"orange\">label</span> has "
					  "<b>markup</b> _such as "
					  "<big><i>Big Italics</i></big>\n"
					  "<tt>Monospace font</tt>\n"
					  "<u>Underline!</u>\n"
					  "foo\n"
					  "<span foreground=\"green\" background=\"red\">Ugly colors</span>\n"
					  "and nothing on this line,\n"
					  "or this.\n"
					  "or this either\n"
					  "or even on this one\n"
					  "la <big>la <big>la <big>la <big>la</big></big></big></big>\n"
					  "but this _word is <span foreground=\"purple\"><big>purple</big></span>\n"
					  "<span underline=\"double\">We like <sup>superscript</sup> and <sub>subscript</sub> too</span>");

      g_assert (sit_label_get_mnemonic_keyval (SIT_LABEL (label)) == GDK_KEY_s);

      sit_frame_set_child (SIT_FRAME (frame), label);
      sit_box_append (SIT_BOX (vbox), frame);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

#define DEFAULT_TEXT_RADIUS 200

static void
on_rotated_text_unrealize (SitWidget *widget)
{
  g_object_set_data (G_OBJECT (widget), "text-gc", NULL);
}

static void
on_rotated_text_draw (SitDrawingArea *drawing_area,
                      cairo_t        *cr,
                      int             width,
                      int             height,
                      gpointer        tile_pixbuf)
{
  static const char *words[] = { "The", "grand", "old", "Duke", "of", "York",
                                  "had", "10,000", "men" };
  int n_words;
  int i;
  double radius;
  PangoLayout *layout;
  PangoContext *context;
  PangoFontDescription *desc;

  cairo_set_source_rgb (cr, 1, 1, 1);
  cairo_paint (cr);

  if (tile_pixbuf)
    {
      gdk_cairo_set_source_pixbuf (cr, tile_pixbuf, 0, 0);
      cairo_pattern_set_extend (cairo_get_source (cr), CAIRO_EXTEND_REPEAT);
    }
  else
    cairo_set_source_rgb (cr, 0, 0, 0);

  radius = MIN (width, height) / 2.;

  cairo_translate (cr,
                   radius + (width - 2 * radius) / 2,
                   radius + (height - 2 * radius) / 2);
  cairo_scale (cr, radius / DEFAULT_TEXT_RADIUS, radius / DEFAULT_TEXT_RADIUS);

  context = sit_widget_get_pango_context (SIT_WIDGET (drawing_area));
  layout = pango_layout_new (context);
  desc = pango_font_description_from_string ("Sans Bold 30");
  pango_layout_set_font_description (layout, desc);
  pango_font_description_free (desc);
    
  n_words = G_N_ELEMENTS (words);
  for (i = 0; i < n_words; i++)
    {
      int layout_width, layout_height;

      cairo_save (cr);

      cairo_rotate (cr, 2 * G_PI * i / n_words);
      pango_cairo_update_layout (cr, layout);

      pango_layout_set_text (layout, words[i], -1);
      pango_layout_get_size (layout, &layout_width, &layout_height);

      cairo_move_to (cr, - layout_width / 2 / PANGO_SCALE, - DEFAULT_TEXT_RADIUS);
      pango_cairo_show_layout (cr, layout);

      cairo_restore (cr);
    }
  
  g_object_unref (layout);
}

static void
create_rotated_text (SitWidget *widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *content_area;
      SitWidget *drawing_area;
      GdkPixbuf *tile_pixbuf;

      window = sit_dialog_new_with_buttons ("Rotated Text",
					    SIT_WINDOW (sit_widget_get_root (widget)), 0,
					    "_Close", SIT_RESPONSE_CLOSE,
					    NULL);

      sit_window_set_resizable (SIT_WINDOW (window), TRUE);

      sit_window_set_display (SIT_WINDOW (window),
			      sit_widget_get_display (widget));

      g_signal_connect (window, "response",
			G_CALLBACK (sit_window_destroy), NULL);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      content_area = sit_dialog_get_content_area (SIT_DIALOG (window));

      drawing_area = sit_drawing_area_new ();
      sit_widget_set_hexpand (drawing_area, TRUE);
      sit_widget_set_vexpand (drawing_area, TRUE);
      sit_box_append (SIT_BOX (content_area), drawing_area);

      tile_pixbuf = gdk_pixbuf_new_from_file ("marble.xpm", NULL);

      sit_drawing_area_set_draw_func (SIT_DRAWING_AREA (drawing_area),
			              on_rotated_text_draw,
                                      tile_pixbuf,
                                      g_object_unref);
      g_signal_connect (drawing_area, "unrealize",
			G_CALLBACK (on_rotated_text_unrealize), NULL);

      sit_drawing_area_set_content_width (SIT_DRAWING_AREA (drawing_area), DEFAULT_TEXT_RADIUS * 2);
      sit_drawing_area_set_content_height (SIT_DRAWING_AREA (drawing_area), DEFAULT_TEXT_RADIUS * 2);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}


/*
 * SitPixmap
 */

static void
create_pixbuf (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *box3;
  SitWidget *button;
  SitWidget *label;
  SitWidget *separator;
  SitWidget *pixbufwid;
  GdkSurface *gdk_surface;

  if (!window)
    {
      window = sit_window_new ();

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "SitPixmap");
      sit_widget_realize(window);

      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_button_new ();
      sit_box_append (SIT_BOX (box2), button);

      gdk_surface = sit_native_get_surface (SIT_NATIVE (window));

      pixbufwid = new_pixbuf ("test.xpm", gdk_surface);

      label = sit_label_new ("Pixbuf\ntest");
      box3 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (box3), pixbufwid);
      sit_box_append (SIT_BOX (box3), label);
      sit_button_set_child (SIT_BUTTON (button), box3);

      button = sit_button_new ();
      sit_box_append (SIT_BOX (box2), button);

      pixbufwid = new_pixbuf ("test.xpm", gdk_surface);

      label = sit_label_new ("Pixbuf\ntest");
      box3 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (box3), pixbufwid);
      sit_box_append (SIT_BOX (box3), label);
      sit_button_set_child (SIT_BUTTON (button), box3);

      sit_widget_set_sensitive (button, FALSE);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_button_new_with_label ("close");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (box2), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

static void
create_tooltips (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *box3;
  SitWidget *button;
  SitWidget *toggle;
  SitWidget *frame;
  SitWidget *separator;

  if (!window)
    {
      window =
	g_object_new (sit_window_get_type (),
			"SitWindow::title", "Tooltips",
			"SitWindow::resizable", FALSE,
			NULL);

      sit_window_set_display (SIT_WINDOW (window),
			      sit_widget_get_display (widget));

      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_toggle_button_new_with_label ("button1");
      sit_box_append (SIT_BOX (box2), button);

      sit_widget_set_tooltip_text (button, "This is button 1");

      button = sit_toggle_button_new_with_label ("button2");
      sit_box_append (SIT_BOX (box2), button);

      sit_widget_set_tooltip_text (button,
        "This is button 2. This is also a really long tooltip which probably "
        "won't fit on a single line and will therefore need to be wrapped. "
        "Hopefully the wrapping will work correctly.");

      toggle = sit_toggle_button_new_with_label ("Override TipsQuery Label");
      sit_box_append (SIT_BOX (box2), toggle);

      sit_widget_set_tooltip_text (toggle, "Toggle TipsQuery view.");

      box3 =
	g_object_new (SIT_TYPE_BOX,
                      "orientation", SIT_ORIENTATION_VERTICAL,
			"homogeneous", FALSE,
			"spacing", 5,
			NULL);

      button =
	g_object_new (sit_button_get_type (),
			"label", "[?]",
			NULL);
      sit_box_append (SIT_BOX (box3), button);
      sit_widget_set_tooltip_text (button, "Start the Tooltips Inspector");

      frame = g_object_new (sit_frame_get_type (),
			      "label", "ToolTips Inspector",
			      "label_xalign", (double) 0.5,
			      NULL);
      sit_box_append (SIT_BOX (box2), frame);
      sit_frame_set_child (SIT_FRAME (frame), box3);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_button_new_with_label ("close");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (box2), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);

      sit_widget_set_tooltip_text (button, "Push this button to close window");
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitImage
 */

static void
pack_image (SitWidget *box,
            const char *text,
            SitWidget *image)
{
  sit_box_append (SIT_BOX (box),
                      sit_label_new (text));

  sit_box_append (SIT_BOX (box),
                      image);
}

static void
create_image (SitWidget *widget)
{
  static SitWidget *window = NULL;

  if (window == NULL)
    {
      SitWidget *vbox;
      GdkPixbuf *pixbuf;
        
      window = sit_window_new ();
      
      sit_window_set_display (SIT_WINDOW (window),
			      sit_widget_get_display (widget));

      /* this is bogus for testing drawing when allocation < request,
       * don't copy into real code
       */
      sit_window_set_resizable (SIT_WINDOW (window), TRUE);

      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);

      sit_window_set_child (SIT_WINDOW (window), vbox);

      pack_image (vbox, "Stock Warning Dialog", sit_image_new_from_icon_name ("dialog-warning"));

      pixbuf = gdk_pixbuf_new_from_xpm_data ((const char **) openfile);
      
      pack_image (vbox, "Pixbuf",
                  sit_image_new_from_pixbuf (pixbuf));

      g_object_unref (pixbuf);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * ListBox demo
 */

static int
list_sort_cb (SitListBoxRow *a, SitListBoxRow *b, gpointer data)
{
  int aa = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (a), "value"));
  int bb = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (b), "value"));
  return aa - bb;
}

static gboolean
list_filter_all_cb (SitListBoxRow *row, gpointer data)
{
  return FALSE;
}

static gboolean
list_filter_odd_cb (SitListBoxRow *row, gpointer data)
{
  int value = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (row), "value"));

  return value % 2 == 0;
}

static void
list_sort_clicked_cb (SitButton *button,
                      gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_sort_func (list, list_sort_cb, NULL, NULL);
}

static void
list_filter_odd_clicked_cb (SitButton *button,
                            gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_filter_func (list, list_filter_odd_cb, NULL, NULL);
}

static void
list_filter_all_clicked_cb (SitButton *button,
                            gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_filter_func (list, list_filter_all_cb, NULL, NULL);
}


static void
list_unfilter_clicked_cb (SitButton *button,
                          gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_filter_func (list, NULL, NULL, NULL);
}

static void
add_placeholder_clicked_cb (SitButton *button,
                            gpointer data)
{
  SitListBox *list = data;
  SitWidget *label;

  label = sit_label_new ("You filtered everything!!!");
  sit_list_box_set_placeholder (SIT_LIST_BOX (list), label);
}

static void
remove_placeholder_clicked_cb (SitButton *button,
                            gpointer data)
{
  SitListBox *list = data;

  sit_list_box_set_placeholder (SIT_LIST_BOX (list), NULL);
}


static void
create_listbox (SitWidget *widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *hbox, *vbox, *scrolled, *scrolled_box, *list, *label, *button;
      GdkDisplay *display = sit_widget_get_display (widget);
      int i;

      window = sit_window_new ();
      sit_window_set_hide_on_close (SIT_WINDOW (window), TRUE);
      sit_window_set_display (SIT_WINDOW (window), display);

      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "listbox");

      hbox = sit_box_new(SIT_ORIENTATION_HORIZONTAL, 0);
      sit_window_set_child (SIT_WINDOW (window), hbox);

      scrolled = sit_scrolled_window_new ();
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled), SIT_POLICY_NEVER, SIT_POLICY_AUTOMATIC);
      sit_box_append (SIT_BOX (hbox), scrolled);

      scrolled_box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled), scrolled_box);

      label = sit_label_new ("This is \na LABEL\nwith rows");
      sit_box_append (SIT_BOX (scrolled_box), label);

      list = sit_list_box_new();
      sit_list_box_set_adjustment (SIT_LIST_BOX (list), sit_scrolled_window_get_vadjustment (SIT_SCROLLED_WINDOW (scrolled)));
      sit_box_append (SIT_BOX (scrolled_box), list);

      for (i = 0; i < 1000; i++)
        {
          int value = g_random_int_range (0, 10000);
          label = sit_label_new (g_strdup_printf ("Value %u", value));
          sit_list_box_insert (SIT_LIST_BOX (list), label, -1);
          g_object_set_data (G_OBJECT (sit_widget_get_parent (label)), "value", GINT_TO_POINTER (value));
        }

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_box_append (SIT_BOX (hbox), vbox);

      button = sit_button_new_with_label ("sort");
      sit_box_append (SIT_BOX (vbox), button);
      g_signal_connect (button, "clicked", G_CALLBACK (list_sort_clicked_cb), list);

      button = sit_button_new_with_label ("filter odd");
      sit_box_append (SIT_BOX (vbox), button);
      g_signal_connect (button, "clicked", G_CALLBACK (list_filter_odd_clicked_cb), list);

      button = sit_button_new_with_label ("filter all");
      sit_box_append (SIT_BOX (vbox), button);
      g_signal_connect (button, "clicked", G_CALLBACK (list_filter_all_clicked_cb), list);

      button = sit_button_new_with_label ("unfilter");
      sit_box_append (SIT_BOX (vbox), button);
      g_signal_connect (button, "clicked", G_CALLBACK (list_unfilter_clicked_cb), list);

      button = sit_button_new_with_label ("add placeholder");
      sit_box_append (SIT_BOX (vbox), button);
      g_signal_connect (button, "clicked", G_CALLBACK (add_placeholder_clicked_cb), list);

      button = sit_button_new_with_label ("remove placeholder");
      sit_box_append (SIT_BOX (vbox), button);
      g_signal_connect (button, "clicked", G_CALLBACK (remove_placeholder_clicked_cb), list);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 create_modal_window
 */

static gboolean
cmw_destroy_cb(SitWidget *widget)
{
  done = TRUE;
  g_main_context_wakeup (NULL);

  return FALSE;
}

static void
cmw_color (SitWidget *widget, SitWidget *parent)
{
    SitWidget *csd;

    csd = sit_color_chooser_dialog_new ("This is a modal color selection dialog", SIT_WINDOW (parent));

    /* Set as modal */
    sit_window_set_modal (SIT_WINDOW(csd),TRUE);

    g_signal_connect (csd, "destroy",
		      G_CALLBACK (cmw_destroy_cb), NULL);
    g_signal_connect (csd, "response",
                      G_CALLBACK (sit_window_destroy), NULL);
    
    /* wait until destroy calls sit_main_quit */
    sit_window_present (SIT_WINDOW (csd));
    while (!done)
      g_main_context_iteration (NULL, TRUE);
}

static void
cmw_file (SitWidget *widget, SitWidget *parent)
{
    SitWidget *fs;

    fs = sit_file_chooser_dialog_new ("This is a modal file selection dialog",
                                      SIT_WINDOW (parent),
                                      SIT_FILE_CHOOSER_ACTION_OPEN,
                                      "_Open", SIT_RESPONSE_ACCEPT,
                                      "_Cancel", SIT_RESPONSE_CANCEL,
                                      NULL);
    sit_window_set_display (SIT_WINDOW (fs), sit_widget_get_display (parent));
    sit_window_set_modal (SIT_WINDOW (fs), TRUE);

    g_signal_connect (fs, "destroy",
                      G_CALLBACK (cmw_destroy_cb), NULL);
    g_signal_connect_swapped (fs, "response",
                      G_CALLBACK (sit_window_destroy), fs);

    /* wait until destroy calls sit_main_quit */
    sit_widget_show (fs);
    while (!done)
      g_main_context_iteration (NULL, TRUE);
}


static void
create_modal_window (SitWidget *widget)
{
  SitWidget *window = NULL;
  SitWidget *box1,*box2;
  SitWidget *frame1;
  SitWidget *btnColor,*btnFile,*btnClose;

  /* Create modal window (Here you can use any window descendent )*/
  window = sit_window_new ();
  sit_window_set_display (SIT_WINDOW (window),
			  sit_widget_get_display (widget));

  sit_window_set_title (SIT_WINDOW(window),"This window is modal");

  /* Set window as modal */
  sit_window_set_modal (SIT_WINDOW(window),TRUE);

  /* Create widgets */
  box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  frame1 = sit_frame_new ("Standard dialogs in modal form");
  box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  sit_box_set_homogeneous (SIT_BOX (box2), TRUE);
  btnColor = sit_button_new_with_label ("Color");
  btnFile = sit_button_new_with_label ("File Selection");
  btnClose = sit_button_new_with_label ("Close");

  /* Pack widgets */
  sit_window_set_child (SIT_WINDOW (window), box1);
  sit_box_append (SIT_BOX (box1), frame1);
  sit_frame_set_child (SIT_FRAME (frame1), box2);
  sit_box_append (SIT_BOX (box2), btnColor);
  sit_box_append (SIT_BOX (box2), btnFile);
  sit_box_append (SIT_BOX (box1), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
  sit_box_append (SIT_BOX (box1), btnClose);

  /* connect signals */
  g_signal_connect_swapped (btnClose, "clicked",
			    G_CALLBACK (sit_window_destroy), window);

  g_signal_connect (window, "destroy",
                    G_CALLBACK (cmw_destroy_cb), NULL);

  g_signal_connect (btnColor, "clicked",
                    G_CALLBACK (cmw_color), window);
  g_signal_connect (btnFile, "clicked",
                    G_CALLBACK (cmw_file), window);

  /* Show widgets */
  sit_window_present (SIT_WINDOW (window));

  /* wait until dialog get destroyed */
  while (!done)
    g_main_context_iteration (NULL, TRUE);
}

/*
 * SitMessageDialog
 */

static void
make_message_dialog (GdkDisplay     *display,
		     SitWidget     **dialog,
                     SitMessageType  type,
                     SitButtonsType  buttons,
		     guint           default_response)
{
  if (*dialog)
    {
      sit_window_destroy (SIT_WINDOW (*dialog));

      return;
    }

  *dialog = sit_message_dialog_new (NULL, 0, type, buttons,
                                    "This is a message dialog; it can wrap long lines. This is a long line. La la la. Look this line is wrapped. Blah blah blah blah blah blah. (Note: testgtk has a nonstandard gtkrc that changes some of the message dialog icons.)");

  sit_window_set_display (SIT_WINDOW (*dialog), display);

  g_signal_connect_swapped (*dialog,
			    "response",
			    G_CALLBACK (sit_window_destroy),
			    *dialog);
  
  g_object_add_weak_pointer (G_OBJECT (*dialog), (gpointer)dialog);

  sit_dialog_set_default_response (SIT_DIALOG (*dialog), default_response);

  sit_widget_show (*dialog);
}

static void
create_message_dialog (SitWidget *widget)
{
  static SitWidget *info = NULL;
  static SitWidget *warning = NULL;
  static SitWidget *error = NULL;
  static SitWidget *question = NULL;
  GdkDisplay *display = sit_widget_get_display (widget);

  make_message_dialog (display, &info, SIT_MESSAGE_INFO, SIT_BUTTONS_OK, SIT_RESPONSE_OK);
  make_message_dialog (display, &warning, SIT_MESSAGE_WARNING, SIT_BUTTONS_CLOSE, SIT_RESPONSE_CLOSE);
  make_message_dialog (display, &error, SIT_MESSAGE_ERROR, SIT_BUTTONS_OK_CANCEL, SIT_RESPONSE_OK);
  make_message_dialog (display, &question, SIT_MESSAGE_QUESTION, SIT_BUTTONS_YES_NO, SIT_RESPONSE_NO);
}

/*
 * SitScrolledWindow
 */

static SitWidget *sw_parent = NULL;
static SitWidget *sw_float_parent;
static gulong sw_destroyed_handler = 0;

static gboolean
scrolled_windows_delete_cb (SitWidget *widget,
                            SitWidget *scrollwin)
{
  g_object_ref (scrollwin);
  sit_box_remove (SIT_BOX (sit_widget_get_parent (scrollwin)), scrollwin);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw_parent), scrollwin);
  g_object_unref (scrollwin);

  g_signal_handler_disconnect (sw_parent, sw_destroyed_handler);
  sw_float_parent = NULL;
  sw_parent = NULL;
  sw_destroyed_handler = 0;

  return FALSE;
}

static void
scrolled_windows_destroy_cb (SitWidget *widget, SitWidget *scrollwin)
{
  sit_window_destroy (SIT_WINDOW (sw_float_parent));

  sw_float_parent = NULL;
  sw_parent = NULL;
  sw_destroyed_handler = 0;
}

static void
scrolled_windows_remove (SitWidget *dialog, int response, SitWidget *scrollwin)
{
  if (response != SIT_RESPONSE_APPLY)
    {
      sit_window_destroy (SIT_WINDOW (dialog));
      return;
    }

  if (sw_parent)
    {
      g_object_ref (scrollwin);
      sit_box_remove (SIT_BOX (sit_widget_get_parent (scrollwin)), scrollwin);
      sit_window_set_child (SIT_WINDOW (sw_float_parent), scrollwin);
      g_object_unref (scrollwin);


      sit_window_destroy (SIT_WINDOW (sw_float_parent));

      g_signal_handler_disconnect (sw_parent, sw_destroyed_handler);
      sw_float_parent = NULL;
      sw_parent = NULL;
      sw_destroyed_handler = 0;
    }
  else
    {
      sw_parent = sit_widget_get_parent (scrollwin);
      sw_float_parent = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (sw_float_parent),
			      sit_widget_get_display (dialog));
      
      sit_window_set_default_size (SIT_WINDOW (sw_float_parent), 200, 200);
      
      g_object_ref (scrollwin);
      sit_box_remove (SIT_BOX (sit_widget_get_parent (scrollwin)), scrollwin);
      sit_window_set_child (SIT_WINDOW (sw_float_parent), scrollwin);
      g_object_unref (scrollwin);


      sit_widget_show (sw_float_parent);

      sw_destroyed_handler =
	g_signal_connect (sw_parent, "destroy",
			  G_CALLBACK (scrolled_windows_destroy_cb), scrollwin);
      g_signal_connect (sw_float_parent, "close-request",
			G_CALLBACK (scrolled_windows_delete_cb), scrollwin);
    }
}

static void
create_scrolled_windows (SitWidget *widget)
{
  static SitWidget *window;
  SitWidget *content_area;
  SitWidget *scrolled_window;
  SitWidget *button;
  SitWidget *grid;
  char buffer[32];
  int i, j;

  if (!window)
    {
      window = sit_dialog_new ();

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      content_area = sit_dialog_get_content_area (SIT_DIALOG (window));

      sit_window_set_title (SIT_WINDOW (window), "dialog");

      scrolled_window = sit_scrolled_window_new ();
      sit_widget_set_hexpand (scrolled_window, TRUE);
      sit_widget_set_vexpand (scrolled_window, TRUE);
      sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
				      SIT_POLICY_AUTOMATIC,
				      SIT_POLICY_AUTOMATIC);
      sit_box_append (SIT_BOX (content_area), scrolled_window);

      grid = sit_grid_new ();
      sit_grid_set_row_spacing (SIT_GRID (grid), 10);
      sit_grid_set_column_spacing (SIT_GRID (grid), 10);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), grid);
      sit_viewport_set_scroll_to_focus (SIT_VIEWPORT (sit_widget_get_parent (grid)), TRUE);

      for (i = 0; i < 20; i++)
	for (j = 0; j < 20; j++)
	  {
	    sprintf (buffer, "button (%d,%d)\n", i, j);
	    button = sit_toggle_button_new_with_label (buffer);
	    sit_grid_attach (SIT_GRID (grid), button, i, j, 1, 1);
	  }

      sit_dialog_add_button (SIT_DIALOG (window),
                             "Close",
                             SIT_RESPONSE_CLOSE);

      sit_dialog_add_button (SIT_DIALOG (window),
                             "Reparent Out",
                             SIT_RESPONSE_APPLY);

      g_signal_connect (window, "response",
			G_CALLBACK (scrolled_windows_remove),
			scrolled_window);

      sit_window_set_default_size (SIT_WINDOW (window), 300, 300);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitEntry
 */

static void
entry_toggle_frame (SitWidget *checkbutton,
                    SitWidget *entry)
{
   sit_entry_set_has_frame (SIT_ENTRY(entry),
                            sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (checkbutton)));
}

static void
entry_toggle_sensitive (SitWidget *checkbutton,
			SitWidget *entry)
{
   sit_widget_set_sensitive (entry,
                             sit_toggle_button_get_active (SIT_TOGGLE_BUTTON(checkbutton)));
}

static gboolean
entry_progress_timeout (gpointer data)
{
  if (GPOINTER_TO_INT (g_object_get_data (G_OBJECT (data), "progress-pulse")))
    {
      sit_entry_progress_pulse (SIT_ENTRY (data));
    }
  else
    {
      double fraction;

      fraction = sit_entry_get_progress_fraction (SIT_ENTRY (data));

      fraction += 0.05;
      if (fraction > 1.0001)
        fraction = 0.0;

      sit_entry_set_progress_fraction (SIT_ENTRY (data), fraction);
    }

  return G_SOURCE_CONTINUE;
}

static void
entry_remove_timeout (gpointer data)
{
  g_source_remove (GPOINTER_TO_UINT (data));
}

static void
entry_toggle_progress (SitWidget *checkbutton,
                       SitWidget *entry)
{
  if (sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (checkbutton)))
    {
      guint timeout = g_timeout_add (100, entry_progress_timeout, entry);
      g_object_set_data_full (G_OBJECT (entry), "timeout-id",
                              GUINT_TO_POINTER (timeout),
                              entry_remove_timeout);
    }
  else
    {
      g_object_set_data (G_OBJECT (entry), "timeout-id",
                         GUINT_TO_POINTER (0));

      sit_entry_set_progress_fraction (SIT_ENTRY (entry), 0.0);
    }
}

static void
entry_toggle_pulse (SitWidget *checkbutton,
                    SitWidget *entry)
{
  g_object_set_data (G_OBJECT (entry), "progress-pulse",
                     GUINT_TO_POINTER ((guint) sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (checkbutton))));
}

static void
create_entry (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *hbox;
  SitWidget *has_frame_check;
  SitWidget *sensitive_check;
  SitWidget *progress_check;
  SitWidget *entry;
  SitComboBoxText *cb;
  SitWidget *cb_entry;
  SitWidget *button;
  SitWidget *separator;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "entry");


      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);


      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_widget_set_margin_top (box2, 10);
      sit_widget_set_margin_bottom (box2, 10);
      sit_widget_set_margin_start (box2, 10);
      sit_widget_set_margin_end (box2, 10);
      sit_box_append (SIT_BOX (box1), box2);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
      sit_box_append (SIT_BOX (box2), hbox);

      entry = sit_entry_new ();
      sit_editable_set_text (SIT_EDITABLE (entry), "hello world \330\247\331\204\330\263\331\204\330\247\331\205 \330\271\331\204\331\212\331\203\331\205");
      sit_editable_select_region (SIT_EDITABLE (entry), 0, 5);
      sit_widget_set_hexpand (entry, TRUE);
      sit_box_append (SIT_BOX (hbox), entry);

      cb = SIT_COMBO_BOX_TEXT (sit_combo_box_text_new_with_entry ());

      sit_combo_box_text_append_text (cb, "item0");
      sit_combo_box_text_append_text (cb, "item0");
      sit_combo_box_text_append_text (cb, "item1 item1");
      sit_combo_box_text_append_text (cb, "item2 item2 item2");
      sit_combo_box_text_append_text (cb, "item3 item3 item3 item3");
      sit_combo_box_text_append_text (cb, "item4 item4 item4 item4 item4");
      sit_combo_box_text_append_text (cb, "item5 item5 item5 item5 item5 item5");
      sit_combo_box_text_append_text (cb, "item6 item6 item6 item6 item6");
      sit_combo_box_text_append_text (cb, "item7 item7 item7 item7");
      sit_combo_box_text_append_text (cb, "item8 item8 item8");
      sit_combo_box_text_append_text (cb, "item9 item9");

      cb_entry = sit_combo_box_get_child (SIT_COMBO_BOX (cb));
      sit_editable_set_text (SIT_EDITABLE (cb_entry), "hello world \n\n\n foo");
      sit_editable_select_region (SIT_EDITABLE (cb_entry), 0, -1);
      sit_box_append (SIT_BOX (box2), SIT_WIDGET (cb));

      sensitive_check = sit_check_button_new_with_label ("Sensitive");
      sit_box_append (SIT_BOX (box2), sensitive_check);
      g_signal_connect (sensitive_check, "toggled",
			G_CALLBACK (entry_toggle_sensitive), entry);
      sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (sensitive_check), TRUE);

      has_frame_check = sit_check_button_new_with_label("Has Frame");
      sit_box_append (SIT_BOX (box2), has_frame_check);
      g_signal_connect (has_frame_check, "toggled",
			G_CALLBACK (entry_toggle_frame), entry);
      sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (has_frame_check), TRUE);

      progress_check = sit_check_button_new_with_label("Show Progress");
      sit_box_append (SIT_BOX (box2), progress_check);
      g_signal_connect (progress_check, "toggled",
			G_CALLBACK (entry_toggle_progress), entry);

      progress_check = sit_check_button_new_with_label("Pulse Progress");
      sit_box_append (SIT_BOX (box2), progress_check);
      g_signal_connect (progress_check, "toggled",
			G_CALLBACK (entry_toggle_pulse), entry);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_widget_set_margin_top (box2, 10);
      sit_widget_set_margin_bottom (box2, 10);
      sit_widget_set_margin_start (box2, 10);
      sit_widget_set_margin_end (box2, 10);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_button_new_with_label ("close");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (box2), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

static void
create_expander (SitWidget *widget)
{
  SitWidget *box1;
  SitWidget *expander;
  SitWidget *hidden;
  static SitWidget *window = NULL;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "expander");

      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      expander = sit_expander_new ("The Hidden");

      sit_box_append (SIT_BOX (box1), expander);

      hidden = sit_label_new ("Revealed!");

      sit_expander_set_child (SIT_EXPANDER (expander), hidden);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}


/*
 * SitSizeGroup
 */

#define SIZE_GROUP_INITIAL_SIZE 50

static void
size_group_hsize_changed (SitSpinButton *spin_button,
			  SitWidget     *button)
{
  sit_widget_set_size_request (sit_button_get_child (SIT_BUTTON (button)),
			       sit_spin_button_get_value_as_int (spin_button),
			       -1);
}

static void
size_group_vsize_changed (SitSpinButton *spin_button,
			  SitWidget     *button)
{
  sit_widget_set_size_request (sit_button_get_child (SIT_BUTTON (button)),
			       -1,
			       sit_spin_button_get_value_as_int (spin_button));
}

static SitWidget *
create_size_group_window (GdkDisplay   *display,
			  SitSizeGroup *master_size_group)
{
  SitWidget *content_area;
  SitWidget *window;
  SitWidget *vbox;
  SitWidget *grid;
  SitWidget *main_button;
  SitWidget *button;
  SitWidget *spin_button;
  SitWidget *hbox;
  SitSizeGroup *hgroup1;
  SitSizeGroup *hgroup2;
  SitSizeGroup *vgroup1;
  SitSizeGroup *vgroup2;

  window = sit_dialog_new_with_buttons ("SitSizeGroup",
					NULL, 0,
					"_Close",
					SIT_RESPONSE_NONE,
					NULL);

  sit_window_set_display (SIT_WINDOW (window), display);

  sit_window_set_resizable (SIT_WINDOW (window), TRUE);

  g_signal_connect (window, "response",
		    G_CALLBACK (sit_window_destroy),
		    NULL);

  content_area = sit_dialog_get_content_area (SIT_DIALOG (window));

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_box_append (SIT_BOX (content_area), vbox);

  grid = sit_grid_new ();
  sit_box_append (SIT_BOX (content_area), grid);

  sit_grid_set_row_spacing (SIT_GRID (grid), 5);
  sit_grid_set_column_spacing (SIT_GRID (grid), 5);
  sit_widget_set_size_request (grid, 250, 250);

  hgroup1 = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
  hgroup2 = sit_size_group_new (SIT_SIZE_GROUP_HORIZONTAL);
  vgroup1 = sit_size_group_new (SIT_SIZE_GROUP_VERTICAL);
  vgroup2 = sit_size_group_new (SIT_SIZE_GROUP_VERTICAL);

  main_button = sit_button_new_with_label ("X");
  sit_widget_set_hexpand (main_button, TRUE);
  sit_widget_set_vexpand (main_button, TRUE);
  sit_widget_set_halign (main_button, SIT_ALIGN_CENTER);
  sit_widget_set_valign (main_button, SIT_ALIGN_CENTER);
  sit_grid_attach (SIT_GRID (grid), main_button, 0, 0, 1, 1);
  
  sit_size_group_add_widget (master_size_group, main_button);
  sit_size_group_add_widget (hgroup1, main_button);
  sit_size_group_add_widget (vgroup1, main_button);
  sit_widget_set_size_request (sit_button_get_child (SIT_BUTTON (main_button)),
			       SIZE_GROUP_INITIAL_SIZE,
			       SIZE_GROUP_INITIAL_SIZE);

  button = sit_button_new ();
  sit_widget_set_hexpand (button, TRUE);
  sit_widget_set_vexpand (button, TRUE);
  sit_widget_set_halign (button, SIT_ALIGN_CENTER);
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);
  sit_grid_attach (SIT_GRID (grid), button, 1, 0, 1, 1);

  sit_size_group_add_widget (vgroup1, button);
  sit_size_group_add_widget (vgroup2, button);

  button = sit_button_new ();
  sit_widget_set_hexpand (button, TRUE);
  sit_widget_set_vexpand (button, TRUE);
  sit_widget_set_halign (button, SIT_ALIGN_CENTER);
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);
  sit_grid_attach (SIT_GRID (grid), button, 0, 1, 1, 1);

  sit_size_group_add_widget (hgroup1, button);
  sit_size_group_add_widget (hgroup2, button);

  button = sit_button_new ();
  sit_widget_set_hexpand (button, TRUE);
  sit_widget_set_vexpand (button, TRUE);
  sit_widget_set_halign (button, SIT_ALIGN_CENTER);
  sit_widget_set_valign (button, SIT_ALIGN_CENTER);
  sit_grid_attach (SIT_GRID (grid), button, 1, 1, 1, 1);

  sit_size_group_add_widget (hgroup2, button);
  sit_size_group_add_widget (vgroup2, button);

  g_object_unref (hgroup1);
  g_object_unref (hgroup2);
  g_object_unref (vgroup1);
  g_object_unref (vgroup2);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
  sit_box_append (SIT_BOX (content_area), hbox);

  spin_button = sit_spin_button_new_with_range (1, 100, 1);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (spin_button), SIZE_GROUP_INITIAL_SIZE);
  sit_widget_set_hexpand (spin_button, TRUE);
  sit_box_append (SIT_BOX (hbox), spin_button);
  g_signal_connect (spin_button, "value_changed",
		    G_CALLBACK (size_group_hsize_changed), main_button);

  spin_button = sit_spin_button_new_with_range (1, 100, 1);
  sit_spin_button_set_value (SIT_SPIN_BUTTON (spin_button), SIZE_GROUP_INITIAL_SIZE);
  sit_widget_set_hexpand (spin_button, TRUE);
  sit_box_append (SIT_BOX (hbox), spin_button);
  g_signal_connect (spin_button, "value_changed",
		    G_CALLBACK (size_group_vsize_changed), main_button);

  return window;
}

static void
create_size_groups (SitWidget *widget)
{
  static SitWidget *window1 = NULL;
  static SitWidget *window2 = NULL;
  static SitSizeGroup *master_size_group;

  if (!master_size_group)
    master_size_group = sit_size_group_new (SIT_SIZE_GROUP_BOTH);

  if (!window1)
    {
      window1 = create_size_group_window (sit_widget_get_display (widget),
                                          master_size_group);
      g_object_add_weak_pointer (G_OBJECT (window1), (gpointer *)&window1);
    }

  if (!window2)
    {
      window2 = create_size_group_window (sit_widget_get_display (widget),
                                          master_size_group);
      g_object_add_weak_pointer (G_OBJECT (window2), (gpointer *)&window2);
    }

  if (sit_widget_get_visible (window1) && sit_widget_get_visible (window2))
    {
      sit_window_destroy (SIT_WINDOW (window1));
      sit_window_destroy (SIT_WINDOW (window2));
    }
  else
    {
      if (!sit_widget_get_visible (window1))
	sit_widget_show (window1);
      if (!sit_widget_get_visible (window2))
	sit_widget_show (window2);
    }
}

/*
 * SitSpinButton
 */

static SitWidget *spinner1;

static void
toggle_snap (SitWidget *widget, SitSpinButton *spin)
{
  sit_spin_button_set_snap_to_ticks (spin,
                                     sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget)));
}

static void
toggle_numeric (SitWidget *widget, SitSpinButton *spin)
{
  sit_spin_button_set_numeric (spin,
                               sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget)));
}

static void
change_digits (SitWidget *widget, SitSpinButton *spin)
{
  sit_spin_button_set_digits (SIT_SPIN_BUTTON (spinner1),
			      sit_spin_button_get_value_as_int (spin));
}

static void
get_value (SitWidget *widget, gpointer data)
{
  char buf[32];
  SitLabel *label;
  SitSpinButton *spin;

  spin = SIT_SPIN_BUTTON (spinner1);
  label = SIT_LABEL (g_object_get_data (G_OBJECT (widget), "user_data"));
  if (GPOINTER_TO_INT (data) == 1)
    sprintf (buf, "%d", sit_spin_button_get_value_as_int (spin));
  else
    sprintf (buf, "%0.*f",
             sit_spin_button_get_digits (spin),
             sit_spin_button_get_value (spin));

  sit_label_set_text (label, buf);
}

static void
get_spin_value (SitWidget *widget, gpointer data)
{
  char *buffer;
  SitLabel *label;
  SitSpinButton *spin;

  spin = SIT_SPIN_BUTTON (widget);
  label = SIT_LABEL (data);

  buffer = g_strdup_printf ("%0.*f",
                            sit_spin_button_get_digits (spin),
			    sit_spin_button_get_value (spin));
  sit_label_set_text (label, buffer);

  g_free (buffer);
}

static int
spin_button_time_output_func (SitSpinButton *spin_button)
{
  SitAdjustment *adjustment;
  static char buf[6];
  double hours;
  double minutes;

  adjustment = sit_spin_button_get_adjustment (spin_button);
  hours = sit_adjustment_get_value (adjustment) / 60.0;
  minutes = (fabs(floor (hours) - hours) < 1e-5) ? 0.0 : 30;
  sprintf (buf, "%02.0f:%02.0f", floor (hours), minutes);
  if (strcmp (buf, sit_editable_get_text (SIT_EDITABLE (spin_button))))
    sit_editable_set_text (SIT_EDITABLE (spin_button), buf);
  return TRUE;
}

static int
spin_button_month_input_func (SitSpinButton *spin_button,
			      double        *new_val)
{
  int i;
  static const char *month[12] = { "January", "February", "March", "April",
			      "May", "June", "July", "August",
			      "September", "October", "November", "December" };
  char *tmp1, *tmp2;
  gboolean found = FALSE;

  for (i = 1; i <= 12; i++)
    {
      tmp1 = g_ascii_strup (month[i - 1], -1);
      tmp2 = g_ascii_strup (sit_editable_get_text (SIT_EDITABLE (spin_button)), -1);
      if (strstr (tmp1, tmp2) == tmp1)
	found = TRUE;
      g_free (tmp1);
      g_free (tmp2);
      if (found)
	break;
    }
  if (!found)
    {
      *new_val = 0.0;
      return SIT_INPUT_ERROR;
    }
  *new_val = (double) i;
  return TRUE;
}

static int
spin_button_month_output_func (SitSpinButton *spin_button)
{
  SitAdjustment *adjustment;
  double value;
  int i;
  static const char *month[12] = { "January", "February", "March", "April",
			      "May", "June", "July", "August", "September",
			      "October", "November", "December" };

  adjustment = sit_spin_button_get_adjustment (spin_button);
  value = sit_adjustment_get_value (adjustment);
  for (i = 1; i <= 12; i++)
    if (fabs (value - (double)i) < 1e-5)
      {
        if (strcmp (month[i-1], sit_editable_get_text (SIT_EDITABLE (spin_button))))
          sit_editable_set_text (SIT_EDITABLE (spin_button), month[i-1]);
      }
  return TRUE;
}

static int
spin_button_hex_input_func (SitSpinButton *spin_button,
			    double        *new_val)
{
  const char *buf;
  char *err;
  double res;

  buf = sit_editable_get_text (SIT_EDITABLE (spin_button));
  res = strtol(buf, &err, 16);
  *new_val = res;
  if (*err)
    return SIT_INPUT_ERROR;
  else
    return TRUE;
}

static int
spin_button_hex_output_func (SitSpinButton *spin_button)
{
  SitAdjustment *adjustment;
  static char buf[7];
  double val;

  adjustment = sit_spin_button_get_adjustment (spin_button);
  val = sit_adjustment_get_value (adjustment);
  if (fabs (val) < 1e-5)
    sprintf (buf, "0x00");
  else
    sprintf (buf, "0x%.2X", (int) val);
  if (strcmp (buf, sit_editable_get_text (SIT_EDITABLE (spin_button))))
    sit_editable_set_text (SIT_EDITABLE (spin_button), buf);

  return TRUE;
}

static void
create_spins (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *frame;
  SitWidget *hbox;
  SitWidget *main_vbox;
  SitWidget *vbox;
  SitWidget *vbox2;
  SitWidget *spinner2;
  SitWidget *spinner;
  SitWidget *button;
  SitWidget *label;
  SitWidget *val_label;
  SitAdjustment *adjustment;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "SitSpinButton");

      main_vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_window_set_child (SIT_WINDOW (window), main_vbox);

      frame = sit_frame_new ("Not accelerated");
      sit_box_append (SIT_BOX (main_vbox), frame);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_frame_set_child (SIT_FRAME (frame), vbox);

      /* Time, month, hex spinners */

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (vbox), hbox);

      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_widget_set_hexpand (vbox2, TRUE);
      sit_box_append (SIT_BOX (hbox), vbox2);

      label = sit_label_new ("Time :");
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox2), label);

      adjustment = sit_adjustment_new (0, 0, 1410, 30, 60, 0);
      spinner = sit_spin_button_new (adjustment, 0, 0);
      sit_editable_set_editable (SIT_EDITABLE (spinner), FALSE);
      g_signal_connect (spinner,
			"output",
			G_CALLBACK (spin_button_time_output_func),
			NULL);
      sit_spin_button_set_wrap (SIT_SPIN_BUTTON (spinner), TRUE);
      sit_editable_set_width_chars (SIT_EDITABLE (spinner), 5);
      sit_box_append (SIT_BOX (vbox2), spinner);

      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_widget_set_hexpand (vbox2, TRUE);
      sit_box_append (SIT_BOX (hbox), vbox2);

      label = sit_label_new ("Month :");
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox2), label);

      adjustment = sit_adjustment_new (1.0, 1.0, 12.0, 1.0,
						  5.0, 0.0);
      spinner = sit_spin_button_new (adjustment, 0, 0);
      sit_spin_button_set_update_policy (SIT_SPIN_BUTTON (spinner),
					 SIT_UPDATE_IF_VALID);
      g_signal_connect (spinner,
			"input",
			G_CALLBACK (spin_button_month_input_func),
			NULL);
      g_signal_connect (spinner,
			"output",
			G_CALLBACK (spin_button_month_output_func),
			NULL);
      sit_spin_button_set_wrap (SIT_SPIN_BUTTON (spinner), TRUE);
      sit_editable_set_width_chars (SIT_EDITABLE (spinner), 9);
      sit_box_append (SIT_BOX (vbox2), spinner);

      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_widget_set_hexpand (vbox2, TRUE);
      sit_box_append (SIT_BOX (hbox), vbox2);

      label = sit_label_new ("Hex :");
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox2), label);

      adjustment = sit_adjustment_new (0, 0, 255, 1, 16, 0);
      spinner = sit_spin_button_new (adjustment, 0, 0);
      sit_editable_set_editable (SIT_EDITABLE (spinner), TRUE);
      g_signal_connect (spinner,
			"input",
			G_CALLBACK (spin_button_hex_input_func),
			NULL);
      g_signal_connect (spinner,
			"output",
			G_CALLBACK (spin_button_hex_output_func),
			NULL);
      sit_spin_button_set_wrap (SIT_SPIN_BUTTON (spinner), TRUE);
      sit_editable_set_width_chars (SIT_EDITABLE (spinner), 4);
      sit_box_append (SIT_BOX (vbox2), spinner);

      frame = sit_frame_new ("Accelerated");
      sit_box_append (SIT_BOX (main_vbox), frame);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_frame_set_child (SIT_FRAME (frame), vbox);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (vbox), hbox);

      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_box_append (SIT_BOX (hbox), vbox2);

      label = sit_label_new ("Value :");
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox2), label);

      adjustment = sit_adjustment_new (0.0, -10000.0, 10000.0,
						  0.5, 100.0, 0.0);
      spinner1 = sit_spin_button_new (adjustment, 1.0, 2);
      sit_spin_button_set_wrap (SIT_SPIN_BUTTON (spinner1), TRUE);
      sit_box_append (SIT_BOX (vbox2), spinner1);

      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_box_append (SIT_BOX (hbox), vbox2);

      label = sit_label_new ("Digits :");
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox2), label);

      adjustment = sit_adjustment_new (2, 1, 15, 1, 1, 0);
      spinner2 = sit_spin_button_new (adjustment, 0.0, 0);
      g_signal_connect (adjustment, "value_changed",
			G_CALLBACK (change_digits),
			spinner2);
      sit_box_append (SIT_BOX (vbox2), spinner2);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (vbox), hbox);

      button = sit_check_button_new_with_label ("Snap to 0.5-ticks");
      g_signal_connect (button, "clicked",
			G_CALLBACK (toggle_snap),
			spinner1);
      sit_box_append (SIT_BOX (vbox), button);
      sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), TRUE);

      button = sit_check_button_new_with_label ("Numeric only input mode");
      g_signal_connect (button, "clicked",
			G_CALLBACK (toggle_numeric),
			spinner1);
      sit_box_append (SIT_BOX (vbox), button);
      sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), TRUE);

      val_label = sit_label_new ("");

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (vbox), hbox);

      button = sit_button_new_with_label ("Value as Int");
      sit_widget_set_hexpand (button, TRUE);
      g_object_set_data (G_OBJECT (button), "user_data", val_label);
      g_signal_connect (button, "clicked",
			G_CALLBACK (get_value),
			GINT_TO_POINTER (1));
      sit_box_append (SIT_BOX (hbox), button);

      button = sit_button_new_with_label ("Value as Float");
      sit_widget_set_hexpand (button, TRUE);
      g_object_set_data (G_OBJECT (button), "user_data", val_label);
      g_signal_connect (button, "clicked",
			G_CALLBACK (get_value),
			GINT_TO_POINTER (2));
      sit_box_append (SIT_BOX (hbox), button);

      sit_box_append (SIT_BOX (vbox), val_label);
      sit_label_set_text (SIT_LABEL (val_label), "0");

      frame = sit_frame_new ("Using Convenience Constructor");
      sit_box_append (SIT_BOX (main_vbox), frame);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_frame_set_child (SIT_FRAME (frame), hbox);

      val_label = sit_label_new ("0.0");
      sit_widget_set_hexpand (val_label, TRUE);

      spinner = sit_spin_button_new_with_range (0.0, 10.0, 0.009);
      sit_widget_set_hexpand (spinner, TRUE);
      sit_spin_button_set_value (SIT_SPIN_BUTTON (spinner), 0.0);
      g_signal_connect (spinner, "value_changed",
			G_CALLBACK (get_spin_value), val_label);
      sit_box_append (SIT_BOX (hbox), spinner);
      sit_box_append (SIT_BOX (hbox), val_label);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_append (SIT_BOX (main_vbox), hbox);

      button = sit_button_new_with_label ("Close");
      sit_widget_set_hexpand (button, TRUE);
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (hbox), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}


/*
 * Cursors
 */

static void
cursor_draw (SitDrawingArea *darea,
	     cairo_t        *cr,
             int             width,
             int             height,
	     gpointer        user_data)
{
  cairo_set_fill_rule (cr, CAIRO_FILL_RULE_EVEN_ODD);
  cairo_rectangle (cr, 0, 0, width, height);
  cairo_rectangle (cr, width / 3, height / 3, width / 3, height / 3);
  cairo_clip (cr);

  cairo_set_source_rgb (cr, 1, 1, 1);
  cairo_rectangle (cr, 0, 0, width, height / 2);
  cairo_fill (cr);

  cairo_set_source_rgb (cr, 0, 0, 0);
  cairo_rectangle (cr, 0, height / 2, width, height / 2);
  cairo_fill (cr);
}

static const char *cursor_names[] = {
  "none",
  "default",
  "help",
  "pointer",
  "context-menu",
  "progress",
  "wait",
  "cell",
  "crosshair",
  "text",
  "vertical-text",
  "alias",
  "copy",
  "no-drop",
  "move",
  "not-allowed",
  "grab",
  "grabbing",
  "all-scroll",
  "col-resize",
  "row-resize",
  "n-resize",
  "e-resize",
  "s-resize",
  "w-resize",
  "ne-resize",
  "nw-resize",
  "sw-resize",
  "se-resize",
  "ew-resize",
  "ns-resize",
  "nesw-resize",
  "nwse-resize",
  "zoom-in",
  "zoom-out",
  NULL
};

static SitTreeModel *
cursor_model (void)
{
  SitListStore *store;
  int i;
  store = sit_list_store_new (1, G_TYPE_STRING);

  for (i = 0; i < G_N_ELEMENTS (cursor_names); i++)
    sit_list_store_insert_with_values (store, NULL, -1, 0, cursor_names[i], -1);

  return (SitTreeModel *)store;
}

static void
cursor_pressed_cb (SitGesture *gesture,
                   int         n_pressed,
                   double      x,
                   double      y,
                   SitWidget  *entry)
{
  SitWidget *widget;
  const char *name;
  int i;
  const int n = G_N_ELEMENTS (cursor_names);
  int button;

  widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (gesture));

  name = (const char *)g_object_get_data (G_OBJECT (widget), "name");
  if (name != NULL)
    {
      for (i = 0; i < n; i++)
        if (strcmp (name, cursor_names[i]) == 0)
          break;
    }
  else
    i = 0;

  button = sit_gesture_single_get_current_button (SIT_GESTURE_SINGLE (gesture));
  if (button == GDK_BUTTON_PRIMARY)
    i = (i + 1) % n;
  else
    i = (i + n - 1) % n;

  sit_editable_set_text (SIT_EDITABLE (entry), cursor_names[i]);
}

static void
set_cursor_from_name (SitWidget *entry,
                      SitWidget *widget)
{
  const char *name;

  name = sit_editable_get_text (SIT_EDITABLE (entry));
  sit_widget_set_cursor_from_name (widget, name);

  g_object_set_data_full (G_OBJECT (widget), "name", g_strdup (name), g_free);
}

#ifdef GDK_WINDOWING_X11
#include "x11/gdkx.h"
#endif
#ifdef GDK_WINDOWING_WAYLAND
#include "wayland/gdkwayland.h"
#endif

static void
change_cursor_theme (SitWidget *widget,
                     gpointer   data)
{
#if defined(GDK_WINDOWING_X11) || defined (GDK_WINDOWING_WAYLAND)
  const char *theme;
  int size;
  GdkDisplay *display;
  SitWidget *entry;
  SitWidget *spin;

  entry = sit_widget_get_next_sibling (sit_widget_get_first_child (SIT_WIDGET (data)));
  spin = sit_widget_get_next_sibling (entry);

  theme = sit_editable_get_text (SIT_EDITABLE (entry));
  size = (int) sit_spin_button_get_value (SIT_SPIN_BUTTON (spin));

  display = sit_widget_get_display (widget);
#ifdef GDK_WINDOWING_X11
  if (GDK_IS_X11_DISPLAY (display))
    gdk_x11_display_set_cursor_theme (display, theme, size);
#endif
#ifdef GDK_WINDOWING_WAYLAND
  if (GDK_IS_WAYLAND_DISPLAY (display))
    gdk_wayland_display_set_cursor_theme (display, theme, size);
#endif
#endif
}


static void
create_cursors (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *frame;
  SitWidget *hbox;
  SitWidget *main_vbox;
  SitWidget *vbox;
  SitWidget *darea;
  SitWidget *button;
  SitWidget *label;
  SitWidget *any;
  SitWidget *entry;
  SitWidget *size;
  SitEntryCompletion *completion;
  SitTreeModel *model;
  gboolean cursor_demo = FALSE;
  SitGesture *gesture;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "Cursors");

      main_vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_window_set_child (SIT_WINDOW (window), main_vbox);

      vbox = g_object_new (SIT_TYPE_BOX,
                           "orientation", SIT_ORIENTATION_VERTICAL,
                           "homogeneous", FALSE,
                           "spacing", 5,
                           NULL);
      sit_box_append (SIT_BOX (main_vbox), vbox);

#ifdef GDK_WINDOWING_X11
      if (GDK_IS_X11_DISPLAY (sit_widget_get_display (vbox)))
        cursor_demo = TRUE;
#endif
#ifdef GDK_WINDOWING_WAYLAND
      if (GDK_IS_WAYLAND_DISPLAY (sit_widget_get_display (vbox)))
        cursor_demo = TRUE;
#endif

    if (cursor_demo)
        {
          hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
          sit_widget_set_margin_top (hbox, 5);
          sit_widget_set_margin_bottom (hbox, 5);
          sit_widget_set_margin_start (hbox, 5);
          sit_widget_set_margin_end (hbox, 5);
          sit_box_append (SIT_BOX (vbox), hbox);

          label = sit_label_new ("Cursor Theme:");
          sit_widget_set_halign (label, SIT_ALIGN_START);
          sit_widget_set_valign (label, SIT_ALIGN_CENTER);
          sit_box_append (SIT_BOX (hbox), label);

          entry = sit_entry_new ();
          sit_editable_set_text (SIT_EDITABLE (entry), "default");
          sit_box_append (SIT_BOX (hbox), entry);

          size = sit_spin_button_new_with_range (1.0, 128.0, 1.0);
          sit_spin_button_set_value (SIT_SPIN_BUTTON (size), 24.0);
          sit_widget_set_hexpand (size, TRUE);
          sit_box_append (SIT_BOX (hbox), size);

          g_signal_connect (entry, "changed",
                            G_CALLBACK (change_cursor_theme), hbox);
          g_signal_connect (size, "value-changed",
                            G_CALLBACK (change_cursor_theme), hbox);
        }

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
      sit_widget_set_margin_top (hbox, 5);
      sit_widget_set_margin_bottom (hbox, 5);
      sit_widget_set_margin_start (hbox, 5);
      sit_widget_set_margin_end (hbox, 5);
      sit_box_append (SIT_BOX (vbox), hbox);

      label = sit_label_new ("Cursor Name:");
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (hbox), label);

      entry = sit_entry_new ();

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

      completion = sit_entry_completion_new ();
      model = cursor_model ();
      sit_entry_completion_set_model (completion, model);
      sit_entry_completion_set_text_column (completion, 0);
      sit_entry_set_completion (SIT_ENTRY (entry), completion);

G_GNUC_END_IGNORE_DEPRECATIONS

      g_object_unref (model);
      sit_widget_set_hexpand (entry, TRUE);
      sit_box_append (SIT_BOX (hbox), entry);

      frame =
	g_object_new (sit_frame_get_type (),
			"label_xalign", 0.5,
			"label", "Cursor Area",
			NULL);
      sit_box_append (SIT_BOX (vbox), frame);

      darea = sit_drawing_area_new ();
      sit_drawing_area_set_content_width (SIT_DRAWING_AREA (darea), 80);
      sit_drawing_area_set_content_height (SIT_DRAWING_AREA (darea), 80);
      sit_drawing_area_set_draw_func (SIT_DRAWING_AREA (darea), cursor_draw, NULL, NULL);
      sit_frame_set_child (SIT_FRAME (frame), darea);
      gesture = sit_gesture_click_new ();
      sit_gesture_single_set_button (SIT_GESTURE_SINGLE (gesture), 0);
      g_signal_connect (gesture, "pressed", G_CALLBACK (cursor_pressed_cb), entry);
      sit_widget_add_controller (darea, SIT_EVENT_CONTROLLER (gesture));

      g_signal_connect (entry, "changed",
                        G_CALLBACK (set_cursor_from_name), darea);


      any = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (main_vbox), any);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_widget_set_margin_top (hbox, 10);
      sit_widget_set_margin_bottom (hbox, 10);
      sit_widget_set_margin_start (hbox, 10);
      sit_widget_set_margin_end (hbox, 10);
      sit_box_append (SIT_BOX (main_vbox), hbox);

      button = sit_button_new_with_label ("Close");
      sit_widget_set_hexpand (button, TRUE);
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (hbox), button);

      sit_window_present (SIT_WINDOW (window));

      sit_editable_set_text (SIT_EDITABLE (entry), "arrow");
    }
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitColorSelection
 */

static void
create_color_selection (SitWidget *widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitColorDialog *dialog;
      SitWidget *picker;
      SitWidget *hbox;
      SitWidget *label;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "SitColorDialogButton");

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
      sit_widget_set_margin_top (hbox, 5);
      sit_widget_set_margin_bottom (hbox, 5);
      sit_widget_set_margin_start (hbox, 5);
      sit_widget_set_margin_end (hbox, 5);
      sit_window_set_child (SIT_WINDOW (window), hbox);
      
      label = sit_label_new ("Pick a color");
      sit_box_append (SIT_BOX (hbox), label);

      dialog = sit_color_dialog_new ();
      sit_color_dialog_set_with_alpha (dialog, TRUE);
      picker = sit_color_dialog_button_new (dialog);
      sit_box_append (SIT_BOX (hbox), picker);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

static void
flipping_toggled_cb (SitWidget *widget, gpointer data)
{
  int state = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget));
  int new_direction = state ? SIT_TEXT_DIR_RTL : SIT_TEXT_DIR_LTR;

  sit_widget_set_default_direction (new_direction);
}

static void
orientable_toggle_orientation (SitOrientable *orientable)
{
  SitOrientation orientation;
  SitWidget *child;

  orientation = sit_orientable_get_orientation (orientable);
  sit_orientable_set_orientation (orientable,
                                  orientation == SIT_ORIENTATION_HORIZONTAL ?
                                  SIT_ORIENTATION_VERTICAL :
                                  SIT_ORIENTATION_HORIZONTAL);


  for (child = sit_widget_get_first_child (SIT_WIDGET (orientable));
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    {
      if (SIT_IS_ORIENTABLE (child))
        orientable_toggle_orientation (SIT_ORIENTABLE (child));
    }
}

static void
flipping_orientation_toggled_cb (SitWidget *widget, gpointer data)
{
  SitWidget *content_area;
  SitWidget *toplevel;

  toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  content_area = sit_dialog_get_content_area (SIT_DIALOG (toplevel));
  orientable_toggle_orientation (SIT_ORIENTABLE (content_area));
}

static void
set_direction_recurse (SitWidget *widget,
                       gpointer   data)
{
  SitTextDirection *dir = data;
  SitWidget *child;

  sit_widget_set_direction (widget, *dir);
  for (child = sit_widget_get_first_child (widget);
       child != NULL;
       child = sit_widget_get_next_sibling (child))
    set_direction_recurse (child, data);
}

static SitWidget *
create_forward_back (const char       *title,
		     SitTextDirection  text_dir)
{
  SitWidget *frame = sit_frame_new (title);
  SitWidget *bbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  SitWidget *back_button = sit_button_new_with_label ("Back");
  SitWidget *forward_button = sit_button_new_with_label ("Forward");

  sit_frame_set_child (SIT_FRAME (frame), bbox);
  sit_box_append (SIT_BOX (bbox), back_button);
  sit_box_append (SIT_BOX (bbox), forward_button);

  set_direction_recurse (frame, &text_dir);

  return frame;
}

static void
create_flipping (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *check_button;
  SitWidget *content_area;

  if (!window)
    {
      window = sit_dialog_new ();

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      content_area = sit_dialog_get_content_area (SIT_DIALOG (window));

      sit_window_set_title (SIT_WINDOW (window), "Bidirectional Flipping");

      check_button = sit_check_button_new_with_label ("Right-to-left global direction");
      sit_box_append (SIT_BOX (content_area), check_button);

      if (sit_widget_get_default_direction () == SIT_TEXT_DIR_RTL)
	sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (check_button), TRUE);

      g_signal_connect (check_button, "toggled",
			G_CALLBACK (flipping_toggled_cb), NULL);

      check_button = sit_check_button_new_with_label ("Toggle orientation of all boxes");
      sit_box_append (SIT_BOX (content_area), check_button);

      g_signal_connect (check_button, "toggled",
			G_CALLBACK (flipping_orientation_toggled_cb), NULL);

      sit_box_append (SIT_BOX (content_area),
			  create_forward_back ("Default", SIT_TEXT_DIR_NONE));

      sit_box_append (SIT_BOX (content_area),
			  create_forward_back ("Left-to-Right", SIT_TEXT_DIR_LTR));

      sit_box_append (SIT_BOX (content_area),
			  create_forward_back ("Right-to-Left", SIT_TEXT_DIR_RTL));

      sit_dialog_add_button (SIT_DIALOG (window), "Close", SIT_RESPONSE_CLOSE);
      g_signal_connect (window, "response", G_CALLBACK (sit_window_destroy), NULL);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitFontSelection
 */

static void
create_font_selection (SitWidget *widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *picker;
      SitWidget *hbox;
      SitWidget *label;
      
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "SitFontDialogButton");

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 8);
      sit_widget_set_margin_top (hbox, 8);
      sit_widget_set_margin_bottom (hbox, 8);
      sit_widget_set_margin_start (hbox, 8);
      sit_widget_set_margin_end (hbox, 8);
      sit_window_set_child (SIT_WINDOW (window), hbox);
      
      label = sit_label_new ("Pick a font");
      sit_box_append (SIT_BOX (hbox), label);

      picker = sit_font_dialog_button_new (sit_font_dialog_new ());
      sit_font_dialog_button_set_use_font (SIT_FONT_DIALOG_BUTTON (picker), TRUE);
      sit_box_append (SIT_BOX (hbox), picker);
    }
  
  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitDialog
 */

static SitWidget *dialog_window = NULL;

static void
dialog_response_cb (SitWidget *widget, int response, gpointer unused)
{
  SitWidget *content_area;
  SitWidget *child;

  if (response == SIT_RESPONSE_APPLY)
    {
      content_area = sit_dialog_get_content_area (SIT_DIALOG (dialog_window));

      for (child = sit_widget_get_first_child (content_area);
           child != NULL;
           child = sit_widget_get_next_sibling (child))
        {
          if (SIT_IS_LABEL (child))
            {
              sit_box_remove (SIT_BOX (content_area), child);
              break;
            }
        }

      /* no label removed, so add one */
      if (child == NULL)
        {
          SitWidget *label;

          label = sit_label_new ("Dialog Test");
          sit_widget_set_margin_start (label, 10);
          sit_widget_set_margin_end (label, 10);
          sit_widget_set_margin_top (label, 10);
          sit_widget_set_margin_bottom (label, 10);
          sit_box_append (SIT_BOX (content_area), label);
        }
    }
}

static void
create_dialog (SitWidget *widget)
{
  if (!dialog_window)
    {
      /* This is a terrible example; it's much simpler to create
       * dialogs than this. Don't use testgtk for example code,
       * use gtk-demo ;-)
       */
      
      dialog_window = sit_dialog_new ();
      sit_window_set_display (SIT_WINDOW (dialog_window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (dialog_window), (gpointer *)&dialog_window);

      sit_window_set_title (SIT_WINDOW (dialog_window), "SitDialog");

      sit_dialog_add_button (SIT_DIALOG (dialog_window),
                             "OK",
                             SIT_RESPONSE_OK);

      sit_dialog_add_button (SIT_DIALOG (dialog_window),
                             "Toggle",
                             SIT_RESPONSE_APPLY);
      
      g_signal_connect (dialog_window, "response",
			G_CALLBACK (dialog_response_cb),
			NULL);
    }

  if (!sit_widget_get_visible (dialog_window))
    sit_widget_show (dialog_window);
  else
    sit_window_destroy (SIT_WINDOW (dialog_window));
}

/* Display & Screen test 
 */

typedef struct
{
  SitWidget *combo;
  SitWidget *entry;
  SitWidget *toplevel;
  SitWidget *dialog_window;
} ScreenDisplaySelection;

static void
screen_display_check (SitWidget *widget, ScreenDisplaySelection *data)
{
  const char *display_name;
  GdkDisplay *display;
  SitWidget *dialog;
  GdkDisplay *new_display = NULL;
  GdkDisplay *current_display = sit_widget_get_display (widget);
  
  display_name = sit_editable_get_text (SIT_EDITABLE (data->entry));
  display = gdk_display_open (display_name);
      
  if (!display)
    {
      dialog = sit_message_dialog_new (SIT_WINDOW (sit_widget_get_root (widget)),
                                       SIT_DIALOG_DESTROY_WITH_PARENT,
                                       SIT_MESSAGE_ERROR,
                                       SIT_BUTTONS_OK,
                                       "The display :\n%s\ncannot be opened",
                                       display_name);
      sit_window_set_display (SIT_WINDOW (dialog), current_display);
      sit_widget_show (dialog);
      g_signal_connect (dialog, "response",
                        G_CALLBACK (sit_window_destroy),
                        NULL);
    }
  else
    {
      SitTreeModel *model = sit_combo_box_get_model (SIT_COMBO_BOX (data->combo));
      int i = 0;
      SitTreeIter iter;
      gboolean found = FALSE;
      while (sit_tree_model_iter_nth_child (model, &iter, NULL, i++))
        {
          char *name;
          sit_tree_model_get (model, &iter, 0, &name, -1);
          found = !g_ascii_strcasecmp (display_name, name);
          g_free (name);

          if (found)
            break;
        }
      if (!found)
        sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (data->combo), display_name);
      new_display = display;

      sit_window_set_display (SIT_WINDOW (data->toplevel), new_display);
      sit_window_destroy (SIT_WINDOW (data->dialog_window));
    }
}

static void
screen_display_destroy_diag (SitWidget *widget, SitWidget *data)
{
  sit_window_destroy (SIT_WINDOW (data));
}

static void
create_display_screen (SitWidget *widget)
{
  SitWidget *grid, *frame, *window, *combo_dpy, *vbox;
  SitWidget *label_dpy, *applyb, *cancelb;
  SitWidget *bbox;
  ScreenDisplaySelection *scr_dpy_data;
  GdkDisplay *display = sit_widget_get_display (widget);

  window = g_object_new (sit_window_get_type (),
			 "display", display,
			 "title", "Screen or Display selection",
                         NULL);
  g_signal_connect (window, "destroy", 
		    G_CALLBACK (sit_window_destroy), NULL);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 3);
  sit_window_set_child (SIT_WINDOW (window), vbox);
  
  frame = sit_frame_new ("Select display");
  sit_box_append (SIT_BOX (vbox), frame);
  
  grid = sit_grid_new ();
  sit_grid_set_row_spacing (SIT_GRID (grid), 3);
  sit_grid_set_column_spacing (SIT_GRID (grid), 3);

  sit_frame_set_child (SIT_FRAME (frame), grid);

  label_dpy = sit_label_new ("move to another X display");
  combo_dpy = sit_combo_box_text_new_with_entry ();
  sit_widget_set_hexpand (combo_dpy, TRUE);
  sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo_dpy), "diabolo:0.0");
  sit_editable_set_text (SIT_EDITABLE (sit_combo_box_get_child (SIT_COMBO_BOX (combo_dpy))),
                         "<hostname>:<X Server Num>.<Screen Num>");

  sit_grid_attach (SIT_GRID (grid), label_dpy, 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), combo_dpy, 0, 1, 1, 1);

  bbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_halign (bbox, SIT_ALIGN_END);
  applyb = sit_button_new_with_mnemonic ("_Apply");
  cancelb = sit_button_new_with_mnemonic ("_Cancel");

  sit_box_append (SIT_BOX (vbox), bbox);

  sit_box_append (SIT_BOX (bbox), applyb);
  sit_box_append (SIT_BOX (bbox), cancelb);

  scr_dpy_data = g_new0 (ScreenDisplaySelection, 1);

  scr_dpy_data->entry = sit_combo_box_get_child (SIT_COMBO_BOX (combo_dpy));
  scr_dpy_data->toplevel = SIT_WIDGET (sit_widget_get_root (widget));
  scr_dpy_data->dialog_window = window;

  g_signal_connect (cancelb, "clicked", 
		    G_CALLBACK (screen_display_destroy_diag), window);
  g_signal_connect (applyb, "clicked", 
		    G_CALLBACK (screen_display_check), scr_dpy_data);
  sit_window_present (SIT_WINDOW (window));
}

/*
 * SitRange
 */

static char *
reformat_value (SitScale *scale,
                double    value)
{
  return g_strdup_printf ("-->%0.*g<--",
                          sit_scale_get_digits (scale), value);
}

static void
create_range_controls (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *button;
  SitWidget *scrollbar;
  SitWidget *scale;
  SitWidget *separator;
  SitAdjustment *adjustment;
  SitWidget *hbox;

  if (!window)
    {
      window = sit_window_new ();

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "range controls");


      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);


      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);


      adjustment = sit_adjustment_new (0.0, 0.0, 101.0, 0.1, 1.0, 1.0);

      scale = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, SIT_ADJUSTMENT (adjustment));
      sit_widget_set_size_request (SIT_WIDGET (scale), 150, -1);
      sit_scale_set_digits (SIT_SCALE (scale), 1);
      sit_scale_set_draw_value (SIT_SCALE (scale), TRUE);
      sit_box_append (SIT_BOX (box2), scale);

      scrollbar = sit_scrollbar_new (SIT_ORIENTATION_HORIZONTAL, SIT_ADJUSTMENT (adjustment));
      sit_box_append (SIT_BOX (box2), scrollbar);

      scale = sit_scale_new (SIT_ORIENTATION_HORIZONTAL, SIT_ADJUSTMENT (adjustment));
      sit_scale_set_draw_value (SIT_SCALE (scale), TRUE);
      sit_scale_set_format_value_func (SIT_SCALE (scale),
                                       (SitScaleFormatValueFunc) reformat_value,
                                       NULL, NULL);
      sit_box_append (SIT_BOX (box2), scale);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);

      scale = sit_scale_new (SIT_ORIENTATION_VERTICAL, SIT_ADJUSTMENT (adjustment));
      sit_widget_set_size_request (scale, -1, 200);
      sit_scale_set_digits (SIT_SCALE (scale), 2);
      sit_scale_set_draw_value (SIT_SCALE (scale), TRUE);
      sit_box_append (SIT_BOX (hbox), scale);

      scale = sit_scale_new (SIT_ORIENTATION_VERTICAL, SIT_ADJUSTMENT (adjustment));
      sit_widget_set_size_request (scale, -1, 200);
      sit_scale_set_digits (SIT_SCALE (scale), 2);
      sit_scale_set_draw_value (SIT_SCALE (scale), TRUE);
      sit_range_set_inverted (SIT_RANGE (scale), TRUE);
      sit_box_append (SIT_BOX (hbox), scale);

      scale = sit_scale_new (SIT_ORIENTATION_VERTICAL, SIT_ADJUSTMENT (adjustment));
      sit_scale_set_draw_value (SIT_SCALE (scale), TRUE);
      sit_scale_set_format_value_func (SIT_SCALE (scale),
                                       (SitScaleFormatValueFunc) reformat_value,
                                       NULL, NULL);
      sit_box_append (SIT_BOX (hbox), scale);


      sit_box_append (SIT_BOX (box2), hbox);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);


      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);


      button = sit_button_new_with_label ("close");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (box2), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitNotebook
 */

static const char * book_open_xpm[] = {
"16 16 4 1",
"       c None s None",
".      c black",
"X      c #808080",
"o      c white",
"                ",
"  ..            ",
" .Xo.    ...    ",
" .Xoo. ..oo.    ",
" .Xooo.Xooo...  ",
" .Xooo.oooo.X.  ",
" .Xooo.Xooo.X.  ",
" .Xooo.oooo.X.  ",
" .Xooo.Xooo.X.  ",
" .Xooo.oooo.X.  ",
"  .Xoo.Xoo..X.  ",
"   .Xo.o..ooX.  ",
"    .X..XXXXX.  ",
"    ..X.......  ",
"     ..         ",
"                "};

static const char * book_closed_xpm[] = {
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
"                "};

GdkPixbuf *book_open;
GdkPixbuf *book_closed;
SitWidget *sample_notebook;

static void
set_page_image (SitNotebook *notebook, int page_num, GdkPixbuf *pixbuf)
{
  SitWidget *page_widget;
  SitWidget *pixwid;

  page_widget = sit_notebook_get_nth_page (notebook, page_num);

  pixwid = g_object_get_data (G_OBJECT (page_widget), "tab_pixmap");
  sit_image_set_from_pixbuf (SIT_IMAGE (pixwid), pixbuf);
  
  pixwid = g_object_get_data (G_OBJECT (page_widget), "menu_pixmap");
  sit_image_set_from_pixbuf (SIT_IMAGE (pixwid), pixbuf);
}

static void
page_switch (SitWidget *widget, gpointer *page, int page_num)
{
  SitNotebook *notebook = SIT_NOTEBOOK (widget);
  int old_page_num = sit_notebook_get_current_page (notebook);
 
  if (page_num == old_page_num)
    return;

  set_page_image (notebook, page_num, book_open);

  if (old_page_num != -1)
    set_page_image (notebook, old_page_num, book_closed);
}

static void
tab_fill (SitToggleButton *button, SitWidget *child)
{
  SitNotebookPage *page = sit_notebook_get_page (SIT_NOTEBOOK (sample_notebook), child);
  g_object_set (page, "tab-fill", sit_toggle_button_get_active (button), NULL);
}

static void
tab_expand (SitToggleButton *button, SitWidget *child)
{
  SitNotebookPage *page = sit_notebook_get_page (SIT_NOTEBOOK (sample_notebook), child);
  g_object_set (page, "tab-expand", sit_toggle_button_get_active (button), NULL);
}

static void
create_pages (SitNotebook *notebook, int start, int end)
{
  SitWidget *child = NULL;
  SitWidget *button;
  SitWidget *label;
  SitWidget *hbox;
  SitWidget *vbox;
  SitWidget *label_box;
  SitWidget *menu_box;
  SitWidget *pixwid;
  int i;
  char buffer[32];
  char accel_buffer[32];

  for (i = start; i <= end; i++)
    {
      sprintf (buffer, "Page %d", i);
      sprintf (accel_buffer, "Page _%d", i);

      child = sit_frame_new (buffer);

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_box_set_homogeneous (SIT_BOX (vbox), TRUE);
      sit_frame_set_child (SIT_FRAME (child), vbox);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_box_set_homogeneous (SIT_BOX (hbox), TRUE);
      sit_box_append (SIT_BOX (vbox), hbox);

      button = sit_check_button_new_with_label ("Fill Tab");
      sit_box_append (SIT_BOX (hbox), button);
      sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), TRUE);
      g_signal_connect (button, "toggled",
			G_CALLBACK (tab_fill), child);

      button = sit_check_button_new_with_label ("Expand Tab");
      sit_box_append (SIT_BOX (hbox), button);
      g_signal_connect (button, "toggled",
			G_CALLBACK (tab_expand), child);

      button = sit_button_new_with_label ("Hide Page");
      g_signal_connect_swapped (button, "clicked",
				G_CALLBACK (sit_widget_hide),
				child);

      label_box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      pixwid = sit_image_new_from_pixbuf (book_closed);
      g_object_set_data (G_OBJECT (child), "tab_pixmap", pixwid);

      sit_box_append (SIT_BOX (label_box), pixwid);
      sit_widget_set_margin_start (pixwid, 3);
      sit_widget_set_margin_end (pixwid, 3);
      sit_widget_set_margin_bottom (pixwid, 1);
      sit_widget_set_margin_top (pixwid, 1);
      label = sit_label_new_with_mnemonic (accel_buffer);
      sit_box_append (SIT_BOX (label_box), label);


      menu_box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      pixwid = sit_image_new_from_pixbuf (book_closed);
      g_object_set_data (G_OBJECT (child), "menu_pixmap", pixwid);

      sit_box_append (SIT_BOX (menu_box), pixwid);
      sit_widget_set_margin_start (pixwid, 3);
      sit_widget_set_margin_end (pixwid, 3);
      sit_widget_set_margin_bottom (pixwid, 1);
      sit_widget_set_margin_top (pixwid, 1);
      label = sit_label_new (buffer);
      sit_box_append (SIT_BOX (menu_box), label);

      sit_notebook_append_page_menu (notebook, child, label_box, menu_box);
    }
}

static void
rotate_notebook (SitButton   *button,
		 SitNotebook *notebook)
{
  sit_notebook_set_tab_pos (notebook, (sit_notebook_get_tab_pos (notebook) + 1) % 4);
}

static void
show_all_pages (SitButton   *button,
		SitNotebook *notebook)
{
  int i;

  for (i = 0; i < sit_notebook_get_n_pages (notebook); i++)
    sit_widget_show (sit_notebook_get_nth_page (notebook, i)); 
}

static void
notebook_type_changed (SitWidget *optionmenu,
		       gpointer   data)
{
  SitNotebook *notebook;
  int i, c;

  enum {
    STANDARD,
    NOTABS,
    BORDERLESS,
    SCROLLABLE
  };

  notebook = SIT_NOTEBOOK (data);

  c = sit_combo_box_get_active (SIT_COMBO_BOX (optionmenu));

  switch (c)
    {
    case STANDARD:
      /* standard notebook */
      sit_notebook_set_show_tabs (notebook, TRUE);
      sit_notebook_set_show_border (notebook, TRUE);
      sit_notebook_set_scrollable (notebook, FALSE);
      break;

    case NOTABS:
      /* notabs notebook */
      sit_notebook_set_show_tabs (notebook, FALSE);
      sit_notebook_set_show_border (notebook, TRUE);
      break;

    case BORDERLESS:
      /* borderless */
      sit_notebook_set_show_tabs (notebook, FALSE);
      sit_notebook_set_show_border (notebook, FALSE);
      break;

    case SCROLLABLE:  
      /* scrollable */
      sit_notebook_set_show_tabs (notebook, TRUE);
      sit_notebook_set_show_border (notebook, TRUE);
      sit_notebook_set_scrollable (notebook, TRUE);
      if (sit_notebook_get_n_pages (notebook) == 5)
	create_pages (notebook, 6, 15);

      return;
      break;
    default:
      g_assert_not_reached ();
    }

  if (sit_notebook_get_n_pages (notebook) == 15)
    for (i = 0; i < 10; i++)
      sit_notebook_remove_page (notebook, 5);
}

static void
notebook_popup (SitToggleButton *button,
		SitNotebook     *notebook)
{
  if (sit_toggle_button_get_active (button))
    sit_notebook_popup_enable (notebook);
  else
    sit_notebook_popup_disable (notebook);
}

static void
create_notebook (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *button;
  SitWidget *separator;
  SitWidget *omenu;
  SitWidget *label;

  static const char *items[] =
  {
    "Standard",
    "No tabs",
    "Borderless",
    "Scrollable"
  };
  
  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "notebook");

      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      sample_notebook = sit_notebook_new ();
      g_signal_connect (sample_notebook, "switch_page",
                        G_CALLBACK (page_switch), NULL);
      sit_notebook_set_tab_pos (SIT_NOTEBOOK (sample_notebook), SIT_POS_TOP);
      sit_widget_set_vexpand (sample_notebook, TRUE);
      sit_box_append (SIT_BOX (box1), sample_notebook);

      sit_widget_realize (sample_notebook);

      if (!book_open)
	book_open = gdk_pixbuf_new_from_xpm_data (book_open_xpm);

      if (!book_closed)
	book_closed = gdk_pixbuf_new_from_xpm_data (book_closed_xpm);

      create_pages (SIT_NOTEBOOK (sample_notebook), 1, 5);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_check_button_new_with_label ("popup menu");
      sit_box_append (SIT_BOX (box2), button);
      g_signal_connect (button, "clicked",
			G_CALLBACK (notebook_popup),
			sample_notebook);

      box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
      sit_box_append (SIT_BOX (box1), box2);

      label = sit_label_new ("Notebook Style :");
      sit_box_append (SIT_BOX (box2), label);

      omenu = build_option_menu (items, G_N_ELEMENTS (items), 0,
				 notebook_type_changed,
				 sample_notebook);
      sit_box_append (SIT_BOX (box2), omenu);

      button = sit_button_new_with_label ("Show all Pages");
      sit_box_append (SIT_BOX (box2), button);
      g_signal_connect (button, "clicked",
			G_CALLBACK (show_all_pages), sample_notebook);

      box2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 10);
      sit_box_set_homogeneous (SIT_BOX (box2), TRUE);
      sit_box_append (SIT_BOX (box1), box2);

      button = sit_button_new_with_label ("prev");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_notebook_prev_page),
				sample_notebook);
      sit_box_append (SIT_BOX (box2), button);

      button = sit_button_new_with_label ("next");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_notebook_next_page),
				sample_notebook);
      sit_box_append (SIT_BOX (box2), button);

      button = sit_button_new_with_label ("rotate");
      g_signal_connect (button, "clicked",
			G_CALLBACK (rotate_notebook), sample_notebook);
      sit_box_append (SIT_BOX (box2), button);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);

      button = sit_button_new_with_label ("close");
      g_signal_connect_swapped (button, "clicked",
			        G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (box1), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitPanes
 */

static void
toggle_resize (SitWidget *widget, SitWidget *child)
{
  SitPaned *paned = SIT_PANED (sit_widget_get_parent (child));

  if (child == sit_paned_get_start_child (paned))
    sit_paned_set_resize_start_child (paned, !sit_paned_get_resize_start_child (paned));
  else
    sit_paned_set_resize_end_child (paned, !sit_paned_get_resize_end_child (paned));
}

static void
toggle_shrink (SitWidget *widget, SitWidget *child)
{
  SitPaned *paned = SIT_PANED (sit_widget_get_parent (child));

  if (child == sit_paned_get_start_child (paned))
    sit_paned_set_shrink_start_child (paned, !sit_paned_get_shrink_start_child (paned));
  else
    sit_paned_set_shrink_end_child (paned, !sit_paned_get_shrink_end_child (paned));
}

static SitWidget *
create_pane_options (SitPaned    *paned,
		     const char *frame_label,
		     const char *label1,
		     const char *label2)
{
  SitWidget *child1, *child2;
  SitWidget *frame;
  SitWidget *grid;
  SitWidget *label;
  SitWidget *check_button;

  child1 = sit_paned_get_start_child (paned);
  child2 = sit_paned_get_end_child (paned);

  frame = sit_frame_new (frame_label);
  
  grid = sit_grid_new ();
  sit_frame_set_child (SIT_FRAME (frame), grid);
  
  label = sit_label_new (label1);
  sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);
  
  check_button = sit_check_button_new_with_label ("Resize");
  sit_grid_attach (SIT_GRID (grid), check_button, 0, 1, 1, 1);
  g_signal_connect (check_button, "toggled",
		    G_CALLBACK (toggle_resize),
                    child1);

  check_button = sit_check_button_new_with_label ("Shrink");
  sit_grid_attach (SIT_GRID (grid), check_button, 0, 2, 1, 1);
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (check_button),
			       TRUE);
  g_signal_connect (check_button, "toggled",
		    G_CALLBACK (toggle_shrink),
                    child1);

  label = sit_label_new (label2);
  sit_grid_attach (SIT_GRID (grid), label, 1, 0, 1, 1);
  
  check_button = sit_check_button_new_with_label ("Resize");
  sit_grid_attach (SIT_GRID (grid), check_button, 1, 1, 1, 1);
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (check_button),
			       TRUE);
  g_signal_connect (check_button, "toggled",
		    G_CALLBACK (toggle_resize),
                    child2);

  check_button = sit_check_button_new_with_label ("Shrink");
  sit_grid_attach (SIT_GRID (grid), check_button, 1, 2, 1, 1);
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (check_button),
			       TRUE);
  g_signal_connect (check_button, "toggled",
		    G_CALLBACK (toggle_shrink),
                    child2);

  return frame;
}

static void
create_panes (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *frame;
  SitWidget *hpaned;
  SitWidget *vpaned;
  SitWidget *button;
  SitWidget *vbox;

  if (!window)
    {
      window = sit_window_new ();

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "Panes");

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), vbox);

      vpaned = sit_paned_new (SIT_ORIENTATION_VERTICAL);
      sit_box_append (SIT_BOX (vbox), vpaned);

      hpaned = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
      sit_paned_set_start_child (SIT_PANED (vpaned), hpaned);

      frame = sit_frame_new (NULL);
      sit_widget_set_size_request (frame, 60, 60);
      sit_paned_set_start_child (SIT_PANED (hpaned), frame);
      
      button = sit_button_new_with_label ("Hi there");
      sit_frame_set_child (SIT_FRAME (frame), button);

      frame = sit_frame_new (NULL);
      sit_widget_set_size_request (frame, 80, 60);
      sit_paned_set_end_child (SIT_PANED (hpaned), frame);

      frame = sit_frame_new (NULL);
      sit_widget_set_size_request (frame, 60, 80);
      sit_paned_set_end_child (SIT_PANED (vpaned), frame);

      /* Now create toggle buttons to control sizing */

      sit_box_append (SIT_BOX (vbox),
			  create_pane_options (SIT_PANED (hpaned),
					       "Horizontal",
					       "Left",
					       "Right"));

      sit_box_append (SIT_BOX (vbox),
			  create_pane_options (SIT_PANED (vpaned),
					       "Vertical",
					       "Top",
					       "Bottom"));
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * Paned keyboard navigation
 */

static SitWidget*
paned_keyboard_window1 (SitWidget *widget)
{
  SitWidget *window1;
  SitWidget *hpaned1;
  SitWidget *frame1;
  SitWidget *vbox1;
  SitWidget *button7;
  SitWidget *button8;
  SitWidget *button9;
  SitWidget *vpaned1;
  SitWidget *frame2;
  SitWidget *frame5;
  SitWidget *hbox1;
  SitWidget *button5;
  SitWidget *button6;
  SitWidget *frame3;
  SitWidget *frame4;
  SitWidget *grid1;
  SitWidget *button1;
  SitWidget *button2;
  SitWidget *button3;
  SitWidget *button4;

  window1 = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window1), "Basic paned navigation");
  sit_window_set_display (SIT_WINDOW (window1), 
			  sit_widget_get_display (widget));

  hpaned1 = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_window_set_child (SIT_WINDOW (window1), hpaned1);

  frame1 = sit_frame_new (NULL);
  sit_paned_set_start_child (SIT_PANED (hpaned1), frame1);
  sit_paned_set_resize_start_child (SIT_PANED (hpaned1), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (hpaned1), TRUE);

  vbox1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_frame_set_child (SIT_FRAME (frame1), vbox1);

  button7 = sit_button_new_with_label ("button7");
  sit_box_append (SIT_BOX (vbox1), button7);

  button8 = sit_button_new_with_label ("button8");
  sit_box_append (SIT_BOX (vbox1), button8);

  button9 = sit_button_new_with_label ("button9");
  sit_box_append (SIT_BOX (vbox1), button9);

  vpaned1 = sit_paned_new (SIT_ORIENTATION_VERTICAL);
  sit_paned_set_end_child (SIT_PANED (hpaned1), vpaned1);
  sit_paned_set_resize_end_child (SIT_PANED (hpaned1), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (hpaned1), TRUE);

  frame2 = sit_frame_new (NULL);
  sit_paned_set_start_child (SIT_PANED (vpaned1), frame2);
  sit_paned_set_resize_start_child (SIT_PANED (vpaned1), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (vpaned1), TRUE);

  frame5 = sit_frame_new (NULL);
  sit_frame_set_child (SIT_FRAME (frame2), frame5);

  hbox1 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_frame_set_child (SIT_FRAME (frame5), hbox1);

  button5 = sit_button_new_with_label ("button5");
  sit_box_append (SIT_BOX (hbox1), button5);

  button6 = sit_button_new_with_label ("button6");
  sit_box_append (SIT_BOX (hbox1), button6);

  frame3 = sit_frame_new (NULL);
  sit_paned_set_end_child (SIT_PANED (vpaned1), frame3);
  sit_paned_set_resize_end_child (SIT_PANED (vpaned1), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (vpaned1), TRUE);

  frame4 = sit_frame_new ("Buttons");
  sit_frame_set_child (SIT_FRAME (frame3), frame4);

  grid1 = sit_grid_new ();
  sit_frame_set_child (SIT_FRAME (frame4), grid1);

  button1 = sit_button_new_with_label ("button1");
  sit_grid_attach (SIT_GRID (grid1), button1, 0, 0, 1, 1);

  button2 = sit_button_new_with_label ("button2");
  sit_grid_attach (SIT_GRID (grid1), button2, 1, 0, 1, 1);

  button3 = sit_button_new_with_label ("button3");
  sit_grid_attach (SIT_GRID (grid1), button3, 0, 1, 1, 1);

  button4 = sit_button_new_with_label ("button4");
  sit_grid_attach (SIT_GRID (grid1), button4, 1, 1, 1, 1);

  return window1;
}

static SitWidget*
paned_keyboard_window2 (SitWidget *widget)
{
  SitWidget *window2;
  SitWidget *hpaned2;
  SitWidget *frame6;
  SitWidget *button13;
  SitWidget *hbox2;
  SitWidget *vpaned2;
  SitWidget *frame7;
  SitWidget *button12;
  SitWidget *frame8;
  SitWidget *button11;
  SitWidget *button10;

  window2 = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window2), "\"button 10\" is not inside the horizontal pane");

  sit_window_set_display (SIT_WINDOW (window2), 
			  sit_widget_get_display (widget));

  hpaned2 = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_window_set_child (SIT_WINDOW (window2), hpaned2);

  frame6 = sit_frame_new (NULL);
  sit_paned_set_start_child (SIT_PANED (hpaned2), frame6);
  sit_paned_set_resize_start_child (SIT_PANED (hpaned2), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (hpaned2), TRUE);

  button13 = sit_button_new_with_label ("button13");
  sit_frame_set_child (SIT_FRAME (frame6), button13);

  hbox2 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_paned_set_end_child (SIT_PANED (hpaned2), hbox2);
  sit_paned_set_resize_end_child (SIT_PANED (hpaned2), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (hpaned2), TRUE);

  vpaned2 = sit_paned_new (SIT_ORIENTATION_VERTICAL);
  sit_box_append (SIT_BOX (hbox2), vpaned2);

  frame7 = sit_frame_new (NULL);
  sit_paned_set_start_child (SIT_PANED (vpaned2), frame7);
  sit_paned_set_resize_start_child (SIT_PANED (vpaned2), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (vpaned2), TRUE);

  button12 = sit_button_new_with_label ("button12");
  sit_frame_set_child (SIT_FRAME (frame7), button12);

  frame8 = sit_frame_new (NULL);
  sit_paned_set_end_child (SIT_PANED (vpaned2), frame8);
  sit_paned_set_resize_end_child (SIT_PANED (vpaned2), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (vpaned2), TRUE);

  button11 = sit_button_new_with_label ("button11");
  sit_frame_set_child (SIT_FRAME (frame8), button11);

  button10 = sit_button_new_with_label ("button10");
  sit_box_append (SIT_BOX (hbox2), button10);

  return window2;
}

static SitWidget*
paned_keyboard_window3 (SitWidget *widget)
{
  SitWidget *window3;
  SitWidget *vbox2;
  SitWidget *label1;
  SitWidget *hpaned3;
  SitWidget *frame9;
  SitWidget *button14;
  SitWidget *hpaned4;
  SitWidget *frame10;
  SitWidget *button15;
  SitWidget *hpaned5;
  SitWidget *frame11;
  SitWidget *button16;
  SitWidget *frame12;
  SitWidget *button17;

  window3 = sit_window_new ();
  g_object_set_data (G_OBJECT (window3), "window3", window3);
  sit_window_set_title (SIT_WINDOW (window3), "Nested panes");

  sit_window_set_display (SIT_WINDOW (window3),
			  sit_widget_get_display (widget));


  vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window3), vbox2);

  label1 = sit_label_new ("Three panes nested inside each other");
  sit_box_append (SIT_BOX (vbox2), label1);

  hpaned3 = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_box_append (SIT_BOX (vbox2), hpaned3);

  frame9 = sit_frame_new (NULL);
  sit_paned_set_start_child (SIT_PANED (hpaned3), frame9);
  sit_paned_set_resize_start_child (SIT_PANED (hpaned3), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (hpaned3), TRUE);

  button14 = sit_button_new_with_label ("button14");
  sit_frame_set_child (SIT_FRAME (frame9), button14);

  hpaned4 = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_paned_set_end_child (SIT_PANED (hpaned3), hpaned4);
  sit_paned_set_resize_end_child (SIT_PANED (hpaned3), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (hpaned3), TRUE);

  frame10 = sit_frame_new (NULL);
  sit_paned_set_start_child (SIT_PANED (hpaned4), frame10);
  sit_paned_set_resize_start_child (SIT_PANED (hpaned4), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (hpaned4), TRUE);

  button15 = sit_button_new_with_label ("button15");
  sit_frame_set_child (SIT_FRAME (frame10), button15);

  hpaned5 = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_paned_set_end_child (SIT_PANED (hpaned4), hpaned5);
  sit_paned_set_resize_end_child (SIT_PANED (hpaned4), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (hpaned4), TRUE);

  frame11 = sit_frame_new (NULL);
  sit_paned_set_start_child (SIT_PANED (hpaned5), frame11);
  sit_paned_set_resize_start_child (SIT_PANED (hpaned5), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (hpaned5), TRUE);

  button16 = sit_button_new_with_label ("button16");
  sit_frame_set_child (SIT_FRAME (frame11), button16);

  frame12 = sit_frame_new (NULL);
  sit_paned_set_end_child (SIT_PANED (hpaned5), frame12);
  sit_paned_set_resize_end_child (SIT_PANED (hpaned5), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (hpaned5), TRUE);

  button17 = sit_button_new_with_label ("button17");
  sit_frame_set_child (SIT_FRAME (frame12), button17);

  return window3;
}

static SitWidget*
paned_keyboard_window4 (SitWidget *widget)
{
  SitWidget *window4;
  SitWidget *vbox3;
  SitWidget *label2;
  SitWidget *hpaned6;
  SitWidget *vpaned3;
  SitWidget *button19;
  SitWidget *button18;
  SitWidget *hbox3;
  SitWidget *vpaned4;
  SitWidget *button21;
  SitWidget *button20;
  SitWidget *vpaned5;
  SitWidget *button23;
  SitWidget *button22;
  SitWidget *vpaned6;
  SitWidget *button25;
  SitWidget *button24;

  window4 = sit_window_new ();
  g_object_set_data (G_OBJECT (window4), "window4", window4);
  sit_window_set_title (SIT_WINDOW (window4), "window4");

  sit_window_set_display (SIT_WINDOW (window4),
                          sit_widget_get_display (widget));

  vbox3 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window4), vbox3);

  label2 = sit_label_new ("Widget tree:\n\nhpaned \n - vpaned\n - hbox\n    - vpaned\n    - vpaned\n    - vpaned\n");
  sit_box_append (SIT_BOX (vbox3), label2);
  sit_label_set_justify (SIT_LABEL (label2), SIT_JUSTIFY_LEFT);

  hpaned6 = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_box_append (SIT_BOX (vbox3), hpaned6);

  vpaned3 = sit_paned_new (SIT_ORIENTATION_VERTICAL);
  sit_paned_set_start_child (SIT_PANED (hpaned6), vpaned3);
  sit_paned_set_resize_start_child (SIT_PANED (hpaned6), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (hpaned6), TRUE);

  button19 = sit_button_new_with_label ("button19");
  sit_paned_set_start_child (SIT_PANED (vpaned3), button19);
  sit_paned_set_resize_start_child (SIT_PANED (vpaned3), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (vpaned3), TRUE);

  button18 = sit_button_new_with_label ("button18");
  sit_paned_set_end_child (SIT_PANED (vpaned3), button18);
  sit_paned_set_resize_end_child (SIT_PANED (vpaned3), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (vpaned3), TRUE);

  hbox3 = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_paned_set_end_child (SIT_PANED (hpaned6), hbox3);
  sit_paned_set_resize_end_child (SIT_PANED (hpaned6), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (hpaned6), TRUE);

  vpaned4 = sit_paned_new (SIT_ORIENTATION_VERTICAL);
  sit_box_append (SIT_BOX (hbox3), vpaned4);

  button21 = sit_button_new_with_label ("button21");
  sit_paned_set_start_child (SIT_PANED (vpaned4), button21);
  sit_paned_set_resize_start_child (SIT_PANED (vpaned4), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (vpaned4), TRUE);

  button20 = sit_button_new_with_label ("button20");
  sit_paned_set_end_child (SIT_PANED (vpaned4), button20);
  sit_paned_set_resize_end_child (SIT_PANED (vpaned4), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (vpaned4), TRUE);

  vpaned5 = sit_paned_new (SIT_ORIENTATION_VERTICAL);
  sit_box_append (SIT_BOX (hbox3), vpaned5);

  button23 = sit_button_new_with_label ("button23");
  sit_paned_set_start_child (SIT_PANED (vpaned5), button23);
  sit_paned_set_resize_start_child (SIT_PANED (vpaned5), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (vpaned5), TRUE);

  button22 = sit_button_new_with_label ("button22");
  sit_paned_set_end_child (SIT_PANED (vpaned5), button22);
  sit_paned_set_resize_end_child (SIT_PANED (vpaned5), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (vpaned5), TRUE);

  vpaned6 = sit_paned_new (SIT_ORIENTATION_VERTICAL);
  sit_box_append (SIT_BOX (hbox3), vpaned6);

  button25 = sit_button_new_with_label ("button25");
  sit_paned_set_start_child (SIT_PANED (vpaned6), button25);
  sit_paned_set_resize_start_child (SIT_PANED (vpaned6), FALSE);
  sit_paned_set_shrink_start_child (SIT_PANED (vpaned6), TRUE);

  button24 = sit_button_new_with_label ("button24");
  sit_paned_set_end_child (SIT_PANED (vpaned6), button24);
  sit_paned_set_resize_end_child (SIT_PANED (vpaned6), TRUE);
  sit_paned_set_shrink_end_child (SIT_PANED (vpaned6), TRUE);

  return window4;
}

static void
create_paned_keyboard_navigation (SitWidget *widget)
{
  static SitWidget *window1 = NULL;
  static SitWidget *window2 = NULL;
  static SitWidget *window3 = NULL;
  static SitWidget *window4 = NULL;

  if (window1 && 
     (sit_widget_get_display (window1) != sit_widget_get_display (widget)))
    {
      sit_window_destroy (SIT_WINDOW (window1));
      sit_window_destroy (SIT_WINDOW (window2));
      sit_window_destroy (SIT_WINDOW (window3));
      sit_window_destroy (SIT_WINDOW (window4));
    }
  
  if (!window1)
    {
      window1 = paned_keyboard_window1 (widget);
      g_object_add_weak_pointer (G_OBJECT (window1), (gpointer *)&window1);
    }

  if (!window2)
    {
      window2 = paned_keyboard_window2 (widget);
      g_object_add_weak_pointer (G_OBJECT (window2), (gpointer *)&window2);
    }

  if (!window3)
    {
      window3 = paned_keyboard_window3 (widget);
      g_object_add_weak_pointer (G_OBJECT (window3), (gpointer *)&window3);
    }

  if (!window4)
    {
      window4 = paned_keyboard_window4 (widget);
      g_object_add_weak_pointer (G_OBJECT (window4), (gpointer *)&window4);
    }

  if (sit_widget_get_visible (window1))
    sit_window_destroy (SIT_WINDOW (window1));
  else
    sit_widget_show (SIT_WIDGET (window1));

  if (sit_widget_get_visible (window2))
    sit_window_destroy (SIT_WINDOW (window2));
  else
    sit_widget_show (SIT_WIDGET (window2));

  if (sit_widget_get_visible (window3))
    sit_window_destroy (SIT_WINDOW (window3));
  else
    sit_widget_show (SIT_WIDGET (window3));

  if (sit_widget_get_visible (window4))
    sit_window_destroy (SIT_WINDOW (window4));
  else
    sit_widget_show (SIT_WIDGET (window4));
}

/*
 * WM Hints demo
 */

static void
create_wmhints (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *label;
  SitWidget *separator;
  SitWidget *button;
  SitWidget *box1;
  SitWidget *box2;
  GdkPixbuf *pixbuf;
  GdkTexture *texture;
  GList *list;

  if (!window)
    {
      window = sit_window_new ();

      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "WM Hints");

      sit_widget_realize (window);

      pixbuf = gdk_pixbuf_new_from_xpm_data ((const char **) openfile);
      texture = gdk_texture_new_for_pixbuf (pixbuf);

      list = g_list_prepend (NULL, texture);

      g_list_free (list);
      g_object_unref (texture);
      g_object_unref (pixbuf);

      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      label = sit_label_new ("Try iconizing me!");
      sit_widget_set_size_request (label, 150, 50);

      sit_box_append (SIT_BOX (box1), label);

      separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
      sit_box_append (SIT_BOX (box1), separator);


      box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
      sit_box_append (SIT_BOX (box1), box2);


      button = sit_button_new_with_label ("close");

      g_signal_connect_swapped (button, "clicked",
				G_CALLBACK (sit_window_destroy),
				window);

      sit_box_append (SIT_BOX (box2), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * Window state tracking
 */

static void
surface_state_callback (GdkSurface  *window,
                       GParamSpec *pspec,
                       SitWidget  *label)
{
  char *msg;
  GdkToplevelState new_state;

  new_state = gdk_toplevel_get_state (GDK_TOPLEVEL (window));
  msg = g_strconcat ((const char *)g_object_get_data (G_OBJECT (label), "title"), ": ",
                     (new_state & GDK_TOPLEVEL_STATE_MINIMIZED) ?
                     "minimized" : "not minimized", ", ",
                     (new_state & GDK_TOPLEVEL_STATE_SUSPENDED) ?
                     "suspended" : "not suspended", ", ",
                     (new_state & GDK_TOPLEVEL_STATE_STICKY) ?
                     "sticky" : "not sticky", ", ",
                     (new_state & GDK_TOPLEVEL_STATE_MAXIMIZED) ?
                     "maximized" : "not maximized", ", ",
                     (new_state & GDK_TOPLEVEL_STATE_FULLSCREEN) ?
                     "fullscreen" : "not fullscreen", ", ",
                     (new_state & GDK_TOPLEVEL_STATE_ABOVE) ?
                     "above" : "not above", ", ",
                     (new_state & GDK_TOPLEVEL_STATE_BELOW) ?
                     "below" : "not below", ", ",
                     NULL);

  sit_label_set_text (SIT_LABEL (label), msg);

  g_free (msg);
}

static SitWidget*
tracking_label (SitWidget *window)
{
  SitWidget *label;
  SitWidget *hbox;
  SitWidget *button;

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);

  g_signal_connect_object (hbox,
			   "destroy",
			   G_CALLBACK (sit_window_destroy),
			   window,
			   G_CONNECT_SWAPPED);

  label = sit_label_new ("<no window state events received>");
  sit_label_set_wrap (SIT_LABEL (label), TRUE);
  sit_box_append (SIT_BOX (hbox), label);

  g_object_set_data (G_OBJECT (label), "title", (gpointer)sit_window_get_title (SIT_WINDOW (window)));
  g_signal_connect_object (sit_native_get_surface (SIT_NATIVE (window)), "notify::state",
                           G_CALLBACK (surface_state_callback),
                           label,
                           0);

  button = sit_button_new_with_label ("Unminimize");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_unminimize),
                           window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (hbox), button);

  button = sit_button_new_with_label ("Minimize");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_minimize),
                           window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (hbox), button);

  button = sit_button_new_with_label ("Fullscreen");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_fullscreen),
                           window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (hbox), button);

  button = sit_button_new_with_label ("Unfullscreen");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_unfullscreen),
                           window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (hbox), button);

  button = sit_button_new_with_label ("Present");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_present),
                           window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (hbox), button);

  button = sit_button_new_with_label ("Show");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_widget_show),
                           window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (hbox), button);

  return hbox;
}

static SitWidget*
get_state_controls (SitWidget *window)
{
  SitWidget *vbox;
  SitWidget *button;

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);

  button = sit_button_new_with_label ("Maximize");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_maximize),
			   window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Unmaximize");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_unmaximize),
			   window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Minimize");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_minimize),
			   window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Fullscreen");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_window_fullscreen),
                           window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Unfullscreen");
  g_signal_connect_object (button,
			   "clicked",
                           G_CALLBACK (sit_window_unfullscreen),
			   window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Hide (withdraw)");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_widget_hide),
			   window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  return vbox;
}

static void
create_surface_states (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *label;
  SitWidget *box1;
  SitWidget *iconified;
  SitWidget *normal;
  SitWidget *controls;

  if (!window)
    {
      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (window), "Surface states");
      
      box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_window_set_child (SIT_WINDOW (window), box1);

      iconified = sit_window_new ();

      sit_window_set_display (SIT_WINDOW (iconified),
			      sit_widget_get_display (widget));
      
      g_signal_connect_object (iconified, "destroy",
			       G_CALLBACK (sit_window_destroy),
			       window,
			       G_CONNECT_SWAPPED);
      sit_window_minimize (SIT_WINDOW (iconified));
      sit_window_set_title (SIT_WINDOW (iconified), "Minimized initially");
      controls = get_state_controls (iconified);
      sit_window_set_child (SIT_WINDOW (iconified), controls);
      
      normal = sit_window_new ();

      sit_window_set_display (SIT_WINDOW (normal),
			      sit_widget_get_display (widget));
      
      g_signal_connect_object (normal, "destroy",
			       G_CALLBACK (sit_window_destroy),
			       window,
			       G_CONNECT_SWAPPED);
      
      sit_window_set_title (SIT_WINDOW (normal), "Unminimized initially");
      controls = get_state_controls (normal);
      sit_window_set_child (SIT_WINDOW (normal), controls);
      
      sit_widget_realize (iconified);
      sit_widget_realize (normal);

      label = tracking_label (iconified);
      sit_box_append (SIT_BOX (box1), label);

      label = tracking_label (normal);
      sit_box_append (SIT_BOX (box1), label);

      sit_widget_show (iconified);
      sit_widget_show (normal);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * Window sizing
 */

static void
get_ints (SitWidget *window,
          int       *a,
          int       *b)
{
  SitWidget *spin1;
  SitWidget *spin2;

  spin1 = g_object_get_data (G_OBJECT (window), "spin1");
  spin2 = g_object_get_data (G_OBJECT (window), "spin2");

  *a = sit_spin_button_get_value_as_int (SIT_SPIN_BUTTON (spin1));
  *b = sit_spin_button_get_value_as_int (SIT_SPIN_BUTTON (spin2));
}

static void
unset_default_size_callback (SitWidget *widget,
                             gpointer   data)
{
  sit_window_set_default_size (g_object_get_data (data, "target"),
                               -1, -1);
}

static void
set_default_size_callback (SitWidget *widget,
                           gpointer   data)
{
  int w, h;
  
  get_ints (data, &w, &h);

  sit_window_set_default_size (g_object_get_data (data, "target"),
                               w, h);
}

static void
unset_size_request_callback (SitWidget *widget,
			     gpointer   data)
{
  sit_widget_set_size_request (g_object_get_data (data, "target"),
                               -1, -1);
}

static void
set_size_request_callback (SitWidget *widget,
			   gpointer   data)
{
  int w, h;
  
  get_ints (data, &w, &h);

  sit_widget_set_size_request (g_object_get_data (data, "target"),
                               w, h);
}

static void
resizable_callback (SitWidget *widget,
                     gpointer   data)
{
  g_object_set (g_object_get_data (data, "target"),
                "resizable", sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget)),
                NULL);
}

static SitWidget*
window_controls (SitWidget *window)
{
  SitWidget *control_window;
  SitWidget *label;
  SitWidget *vbox;
  SitWidget *button;
  SitWidget *spin;
  SitAdjustment *adjustment;
  
  control_window = sit_window_new ();

  sit_window_set_display (SIT_WINDOW (control_window),
			  sit_widget_get_display (window));

  sit_window_set_title (SIT_WINDOW (control_window), "Size controls");
  
  g_object_set_data (G_OBJECT (control_window),
                     "target",
                     window);
  
  g_signal_connect_object (control_window,
			   "destroy",
			   G_CALLBACK (sit_window_destroy),
                           window,
			   G_CONNECT_SWAPPED);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);

  sit_window_set_child (SIT_WINDOW (control_window), vbox);

  label = sit_label_new ("<no size>");
  sit_box_append (SIT_BOX (vbox), label);

  adjustment = sit_adjustment_new (10.0, -2000.0, 2000.0, 1.0, 5.0, 0.0);
  spin = sit_spin_button_new (adjustment, 0, 0);

  sit_box_append (SIT_BOX (vbox), spin);

  g_object_set_data (G_OBJECT (control_window), "spin1", spin);

  adjustment = sit_adjustment_new (10.0, -2000.0, 2000.0, 1.0, 5.0, 0.0);
  spin = sit_spin_button_new (adjustment, 0, 0);

  sit_box_append (SIT_BOX (vbox), spin);

  g_object_set_data (G_OBJECT (control_window), "spin2", spin);

  button = sit_button_new_with_label ("Queue resize");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_widget_queue_resize),
			   window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Set default size");
  g_signal_connect (button,
		    "clicked",
		    G_CALLBACK (set_default_size_callback),
		    control_window);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Unset default size");
  g_signal_connect (button,
		    "clicked",
		    G_CALLBACK (unset_default_size_callback),
                    control_window);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Set size request");
  g_signal_connect (button,
		    "clicked",
		    G_CALLBACK (set_size_request_callback),
		    control_window);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_label ("Unset size request");
  g_signal_connect (button,
		    "clicked",
		    G_CALLBACK (unset_size_request_callback),
                    control_window);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_check_button_new_with_label ("Allow resize");
  sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (button), TRUE);
  g_signal_connect (button,
		    "toggled",
		    G_CALLBACK (resizable_callback),
                    control_window);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_mnemonic ("_Show");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_widget_show),
			   window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_button_new_with_mnemonic ("_Hide");
  g_signal_connect_object (button,
			   "clicked",
			   G_CALLBACK (sit_widget_hide),
                           window,
			   G_CONNECT_SWAPPED);
  sit_box_append (SIT_BOX (vbox), button);

  return control_window;
}

static void
create_window_sizing (SitWidget *widget)
{
  static SitWidget *window = NULL;
  static SitWidget *target_window = NULL;

  if (!target_window)
    {
      SitWidget *label;
      
      target_window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (target_window),
			      sit_widget_get_display (widget));
      label = sit_label_new (NULL);
      sit_label_set_markup (SIT_LABEL (label), "<span foreground=\"purple\"><big>Window being resized</big></span>\nBlah blah blah blah\nblah blah blah\nblah blah blah blah blah");
      sit_window_set_child (SIT_WINDOW (target_window), label);
      sit_widget_show (target_window);

      g_object_add_weak_pointer (G_OBJECT (target_window), (gpointer *)&target_window);

      window = window_controls (target_window);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      sit_window_set_title (SIT_WINDOW (target_window), "Window to size");
    }

  /* don't show target window by default, we want to allow testing
   * of behavior on first show.
   */
  
  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * SitProgressBar
 */

typedef struct _ProgressData {
  SitWidget *window;
  SitWidget *pbar;
  SitWidget *block_spin;
  SitWidget *x_align_spin;
  SitWidget *y_align_spin;
  SitWidget *step_spin;
  SitWidget *act_blocks_spin;
  SitWidget *label;
  SitWidget *omenu1;
  SitWidget *elmenu;
  SitWidget *omenu2;
  SitWidget *entry;
  int timer;
  gboolean activity;
} ProgressData;

static gboolean
progress_timeout (gpointer data)
{
  ProgressData *pdata = data;
  double new_val;
  char *text;

  if (pdata->activity)
    {
      sit_progress_bar_pulse (SIT_PROGRESS_BAR (pdata->pbar));

      text = g_strdup_printf ("%s", "???");
    }
  else
    {
      new_val = sit_progress_bar_get_fraction (SIT_PROGRESS_BAR (pdata->pbar)) + 0.01;
      if (new_val > 1.00)
        new_val = 0.00;
      sit_progress_bar_set_fraction (SIT_PROGRESS_BAR (pdata->pbar), new_val);

      text = g_strdup_printf ("%.0f%%", 100 * new_val);
    }

  sit_label_set_text (SIT_LABEL (pdata->label), text);
  g_free (text);

  return TRUE;
}

static void
destroy_progress (SitWidget     *widget,
		  ProgressData **pdata)
{
  if ((*pdata)->timer)
    {
      g_source_remove ((*pdata)->timer);
      (*pdata)->timer = 0;
    }
  (*pdata)->window = NULL;
  g_free (*pdata);
  *pdata = NULL;
}

static void
progressbar_toggle_orientation (SitWidget *widget, gpointer data)
{
  ProgressData *pdata;
  int i;

  pdata = (ProgressData *) data;

  if (!sit_widget_get_mapped (widget))
    return;

  i = sit_combo_box_get_active (SIT_COMBO_BOX (widget));

  if (i == 0 || i == 1)
    sit_orientable_set_orientation (SIT_ORIENTABLE (pdata->pbar), SIT_ORIENTATION_HORIZONTAL);
  else
    sit_orientable_set_orientation (SIT_ORIENTABLE (pdata->pbar), SIT_ORIENTATION_VERTICAL);
 
  if (i == 1 || i == 2)
    sit_progress_bar_set_inverted (SIT_PROGRESS_BAR (pdata->pbar), TRUE);
  else
    sit_progress_bar_set_inverted (SIT_PROGRESS_BAR (pdata->pbar), FALSE);
}

static void
toggle_show_text (SitWidget *widget, ProgressData *pdata)
{
  gboolean active;

  active = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget));
  sit_progress_bar_set_show_text (SIT_PROGRESS_BAR (pdata->pbar), active);
}

static void
progressbar_toggle_ellipsize (SitWidget *widget,
                              gpointer   data)
{
  ProgressData *pdata = data;
  if (sit_widget_is_drawable (widget))
    {
      int i = sit_combo_box_get_active (SIT_COMBO_BOX (widget));
      sit_progress_bar_set_ellipsize (SIT_PROGRESS_BAR (pdata->pbar), i);
    }
}

static void
toggle_activity_mode (SitWidget *widget, ProgressData *pdata)
{
  pdata->activity = sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget));
}

static void
toggle_running (SitWidget *widget, ProgressData *pdata)
{
  if (sit_toggle_button_get_active (SIT_TOGGLE_BUTTON (widget)))
    {
      if (pdata->timer == 0)
        pdata->timer = g_timeout_add (100, (GSourceFunc)progress_timeout, pdata);
    }
  else
    {
      if (pdata->timer != 0)
        {
          g_source_remove (pdata->timer);
          pdata->timer = 0;
        }
    }
}

static void
entry_changed (SitWidget *widget, ProgressData *pdata)
{
  sit_progress_bar_set_text (SIT_PROGRESS_BAR (pdata->pbar),
			  sit_editable_get_text (SIT_EDITABLE (pdata->entry)));
}

static void
create_progress_bar (SitWidget *widget)
{
  SitWidget *content_area;
  SitWidget *vbox;
  SitWidget *vbox2;
  SitWidget *hbox;
  SitWidget *check;
  SitWidget *frame;
  SitWidget *grid;
  SitWidget *label;
  static ProgressData *pdata = NULL;

  static const char *items1[] =
  {
    "Left-Right",
    "Right-Left",
    "Bottom-Top",
    "Top-Bottom"
  };

    static const char *ellipsize_items[] = {
    "None",     // PANGO_ELLIPSIZE_NONE,
    "Start",    // PANGO_ELLIPSIZE_START,
    "Middle",   // PANGO_ELLIPSIZE_MIDDLE,
    "End",      // PANGO_ELLIPSIZE_END
  };
  
  if (!pdata)
    pdata = g_new0 (ProgressData, 1);

  if (!pdata->window)
    {
      pdata->window = sit_dialog_new ();

      sit_window_set_display (SIT_WINDOW (pdata->window),
	 		      sit_widget_get_display (widget));

      sit_window_set_resizable (SIT_WINDOW (pdata->window), TRUE);

      g_signal_connect (pdata->window, "destroy",
			G_CALLBACK (destroy_progress),
			&pdata);
      pdata->timer = 0;

      content_area = sit_dialog_get_content_area (SIT_DIALOG (pdata->window));

      sit_window_set_title (SIT_WINDOW (pdata->window), "SitProgressBar");

      vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_box_append (SIT_BOX (content_area), vbox);

      frame = sit_frame_new ("Progress");
      sit_box_append (SIT_BOX (vbox), frame);

      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_frame_set_child (SIT_FRAME (frame), vbox2);

      pdata->pbar = sit_progress_bar_new ();
      sit_progress_bar_set_ellipsize (SIT_PROGRESS_BAR (pdata->pbar),
                                      PANGO_ELLIPSIZE_MIDDLE);
      sit_widget_set_halign (pdata->pbar, SIT_ALIGN_CENTER);
      sit_widget_set_valign (pdata->pbar, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox2), pdata->pbar);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 5);
      sit_widget_set_halign (hbox, SIT_ALIGN_CENTER);
      sit_widget_set_valign (hbox, SIT_ALIGN_CENTER);
      sit_box_append (SIT_BOX (vbox2), hbox);
      label = sit_label_new ("Label updated by user :");
      sit_box_append (SIT_BOX (hbox), label);
      pdata->label = sit_label_new ("");
      sit_box_append (SIT_BOX (hbox), pdata->label);

      frame = sit_frame_new ("Options");
      sit_box_append (SIT_BOX (vbox), frame);

      vbox2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_frame_set_child (SIT_FRAME (frame), vbox2);

      grid = sit_grid_new ();
      sit_grid_set_row_spacing (SIT_GRID (grid), 10);
      sit_grid_set_column_spacing (SIT_GRID (grid), 10);
      sit_box_append (SIT_BOX (vbox2), grid);

      label = sit_label_new ("Orientation :");
      sit_grid_attach (SIT_GRID (grid), label, 0, 0, 1, 1);
      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);

      pdata->omenu1 = build_option_menu (items1, 4, 0,
					 progressbar_toggle_orientation,
					 pdata);
      sit_grid_attach (SIT_GRID (grid), pdata->omenu1, 1, 0, 1, 1);
      
      check = sit_check_button_new_with_label ("Running");
      g_signal_connect (check, "toggled",
			G_CALLBACK (toggle_running),
			pdata);
      sit_grid_attach (SIT_GRID (grid), check, 0, 1, 2, 1);
      sit_toggle_button_set_active (SIT_TOGGLE_BUTTON (check), TRUE);

      check = sit_check_button_new_with_label ("Show text");
      g_signal_connect (check, "clicked",
			G_CALLBACK (toggle_show_text),
			pdata);
      sit_grid_attach (SIT_GRID (grid), check, 0, 2, 1, 1);

      hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
      sit_grid_attach (SIT_GRID (grid), hbox, 1, 2, 1, 1);

      label = sit_label_new ("Text: ");
      sit_box_append (SIT_BOX (hbox), label);

      pdata->entry = sit_entry_new ();
      sit_widget_set_hexpand (pdata->entry, TRUE);
      g_signal_connect (pdata->entry, "changed",
			G_CALLBACK (entry_changed),
			pdata);
      sit_box_append (SIT_BOX (hbox), pdata->entry);
      sit_widget_set_size_request (pdata->entry, 100, -1);

      label = sit_label_new ("Ellipsize text :");
      sit_grid_attach (SIT_GRID (grid), label, 0, 10, 1, 1);

      sit_widget_set_halign (label, SIT_ALIGN_START);
      sit_widget_set_valign (label, SIT_ALIGN_CENTER);
      pdata->elmenu = build_option_menu (ellipsize_items,
                                         sizeof (ellipsize_items) / sizeof (ellipsize_items[0]),
                                         2, // PANGO_ELLIPSIZE_MIDDLE
					 progressbar_toggle_ellipsize,
					 pdata);
      sit_grid_attach (SIT_GRID (grid), pdata->elmenu, 1, 10, 1, 1);

      check = sit_check_button_new_with_label ("Activity mode");
      g_signal_connect (check, "clicked",
			G_CALLBACK (toggle_activity_mode), pdata);
      sit_grid_attach (SIT_GRID (grid), check, 0, 15, 1, 1);

      sit_dialog_add_button (SIT_DIALOG (pdata->window), "Close", SIT_RESPONSE_CLOSE);
      g_signal_connect (pdata->window, "response",
			G_CALLBACK (sit_window_destroy),
			NULL);
    }

  if (!sit_widget_get_visible (pdata->window))
    sit_widget_show (pdata->window);
  else
    sit_window_destroy (SIT_WINDOW (pdata->window));
}

/*
 * Timeout Test
 */

static int timer = 0;

static int
timeout_test (SitWidget *label)
{
  static int count = 0;
  static char buffer[32];

  sprintf (buffer, "count: %d", ++count);
  sit_label_set_text (SIT_LABEL (label), buffer);

  return TRUE;
}

static void
start_timeout_test (SitWidget *widget,
		    SitWidget *label)
{
  if (!timer)
    {
      timer = g_timeout_add (100, (GSourceFunc)timeout_test, label);
    }
}

static void
stop_timeout_test (SitWidget *widget,
		   gpointer   data)
{
  if (timer)
    {
      g_source_remove (timer);
      timer = 0;
    }
}

static void
destroy_timeout_test (SitWidget  *widget,
		      SitWidget **window)
{
  stop_timeout_test (NULL, NULL);

  *window = NULL;
}

static void
create_timeout_test (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *action_area, *content_area;
  SitWidget *button;
  SitWidget *label;

  if (!window)
    {
      window = sit_dialog_new ();

      sit_window_set_display (SIT_WINDOW (window),
			      sit_widget_get_display (widget));

      g_signal_connect (window, "destroy",
			G_CALLBACK (destroy_timeout_test),
			&window);

      content_area = sit_dialog_get_content_area (SIT_DIALOG (window));
      action_area = sit_dialog_get_content_area (SIT_DIALOG (window));

      sit_window_set_title (SIT_WINDOW (window), "Timeout Test");

      label = sit_label_new ("count: 0");
      sit_widget_set_margin_start (label, 10);
      sit_widget_set_margin_end (label, 10);
      sit_widget_set_margin_top (label, 10);
      sit_widget_set_margin_bottom (label, 10);
      sit_box_append (SIT_BOX (content_area), label);

      button = sit_button_new_with_label ("close");
      g_signal_connect_swapped (button, "clicked",
				G_CALLBACK (sit_window_destroy),
				window);
      sit_box_append (SIT_BOX (action_area), button);
      sit_window_set_default_widget (SIT_WINDOW (window), button);

      button = sit_button_new_with_label ("start");
      g_signal_connect (button, "clicked",
			G_CALLBACK(start_timeout_test),
			label);
      sit_box_append (SIT_BOX (action_area), button);

      button = sit_button_new_with_label ("stop");
      g_signal_connect (button, "clicked",
			G_CALLBACK (stop_timeout_test),
			NULL);
      sit_box_append (SIT_BOX (action_area), button);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

static void
show_native (SitWidget *button,
             SitFileChooserNative *native)
{
  sit_native_dialog_show (SIT_NATIVE_DIALOG (native));
}

static void
hide_native (SitWidget *button,
             SitFileChooserNative *native)
{
  sit_native_dialog_hide (SIT_NATIVE_DIALOG (native));
}

static void
native_response (SitNativeDialog *self,
                 int response_id,
                 SitWidget *label)
{
  static int count = 0;
  char *res;
  GString *s;
  char *response;
  SitFileFilter *filter;
  GListModel *files;
  guint i, n;

  files = sit_file_chooser_get_files (SIT_FILE_CHOOSER (self));
  filter = sit_file_chooser_get_filter (SIT_FILE_CHOOSER (self));
  s = g_string_new ("");
  n = g_list_model_get_n_items (files);
  for (i = 0; i < n; i++)
    {
      GFile *file = g_list_model_get_item (files, i);
      char *uri = g_file_get_uri (file);
      g_string_prepend (s, uri);
      g_string_prepend (s, "\n");
      g_free (uri);
      g_object_unref (file);
    }
  g_object_unref (files);

  switch (response_id)
    {
    case SIT_RESPONSE_NONE:
      response = g_strdup ("SIT_RESPONSE_NONE");
      break;
    case SIT_RESPONSE_ACCEPT:
      response = g_strdup ("SIT_RESPONSE_ACCEPT");
      break;
    case SIT_RESPONSE_CANCEL:
      response = g_strdup ("SIT_RESPONSE_CANCEL");
      break;
    case SIT_RESPONSE_DELETE_EVENT:
      response = g_strdup ("SIT_RESPONSE_DELETE_EVENT");
      break;
    default:
      response = g_strdup_printf ("%d", response_id);
      break;
    }

  if (filter)
    res = g_strdup_printf ("Response #%d: %s\n"
                           "Filter: %s\n"
                           "Files:\n"
                           "%s",
                           ++count,
                           response,
                           sit_file_filter_get_name (filter),
                           s->str);
  else
    res = g_strdup_printf ("Response #%d: %s\n"
                           "NO Filter\n"
                           "Files:\n"
                           "%s",
                           ++count,
                           response,
                           s->str);
  sit_label_set_text (SIT_LABEL (label), res);
  g_free (response);
  g_string_free (s, TRUE);
}

static void
native_modal_toggle (SitWidget *checkbutton,
                     SitFileChooserNative *native)
{
  sit_native_dialog_set_modal (SIT_NATIVE_DIALOG (native),
                               sit_toggle_button_get_active (SIT_TOGGLE_BUTTON(checkbutton)));
}

static void
native_multi_select_toggle (SitWidget *checkbutton,
                            SitFileChooserNative *native)
{
  sit_file_chooser_set_select_multiple (SIT_FILE_CHOOSER (native),
                                        sit_toggle_button_get_active (SIT_TOGGLE_BUTTON(checkbutton)));
}

static void
native_visible_notify_show (GObject	*object,
                            GParamSpec	*pspec,
                            SitWidget   *show_button)
{
  SitFileChooserNative *native = SIT_FILE_CHOOSER_NATIVE (object);
  gboolean visible;

  visible = sit_native_dialog_get_visible (SIT_NATIVE_DIALOG (native));
  sit_widget_set_sensitive (show_button, !visible);
}

static void
native_visible_notify_hide (GObject	*object,
                            GParamSpec	*pspec,
                            SitWidget   *hide_button)
{
  SitFileChooserNative *native = SIT_FILE_CHOOSER_NATIVE (object);
  gboolean visible;

  visible = sit_native_dialog_get_visible (SIT_NATIVE_DIALOG (native));
  sit_widget_set_sensitive (hide_button, visible);
}

static GFile *
get_some_file (void)
{
  GFile *dir = g_file_new_for_path (g_get_current_dir ());
  GFileEnumerator *e;
  GFile *res = NULL;

  e = g_file_enumerate_children (dir, "*", 0, NULL, NULL);
  if (e)
    {
      GFileInfo *info;

      while (res == NULL)
        {
          info = g_file_enumerator_next_file (e, NULL, NULL);
          if (info)
            {
              if (g_file_info_get_file_type (info) == G_FILE_TYPE_REGULAR)
                {
                  GFile *child = g_file_enumerator_get_child (e, info);
                  res = g_steal_pointer (&child);
                }
              g_object_unref (info);
            }
          else
            break;
        }
    }

  return res;
}

static void
native_action_changed (SitWidget *combo,
                       SitFileChooserNative *native)
{
  int i;
  gboolean save_as = FALSE;
  i = sit_combo_box_get_active (SIT_COMBO_BOX (combo));

  if (i == 4) /* Save as */
    {
      save_as = TRUE;
      i = SIT_FILE_CHOOSER_ACTION_SAVE;
    }

  sit_file_chooser_set_action (SIT_FILE_CHOOSER (native),
                               (SitFileChooserAction) i);


  if (i == SIT_FILE_CHOOSER_ACTION_SAVE)
    {
      if (save_as)
        {
          GFile *file = get_some_file ();
          sit_file_chooser_set_file (SIT_FILE_CHOOSER (native), file, NULL);
        }
      else
        sit_file_chooser_set_current_name (SIT_FILE_CHOOSER (native), "newname.txt");
    }
}

static void
native_filter_changed (SitWidget *combo,
                       SitFileChooserNative *native)
{
  int i;
  GListModel *filters;
  SitFileFilter *filter;

  i = sit_combo_box_get_active (SIT_COMBO_BOX (combo));

  filters = sit_file_chooser_get_filters (SIT_FILE_CHOOSER (native));
  while (g_list_model_get_n_items (filters) > 0)
    {
      SitFileFilter *f = g_list_model_get_item (filters, 0);
      sit_file_chooser_remove_filter (SIT_FILE_CHOOSER (native), f);
      g_object_unref (f);
    }
  g_object_unref (filters);

  switch (i)
    {
    case 0:
      break;
    case 1:   /* pattern */
      filter = sit_file_filter_new ();
      sit_file_filter_set_name (filter, "Text");
      sit_file_filter_add_suffix (filter, "doc");
      sit_file_filter_add_suffix (filter, "txt");
      sit_file_chooser_add_filter (SIT_FILE_CHOOSER (native), filter);
      g_object_unref (filter);

      filter = sit_file_filter_new ();
      sit_file_filter_set_name (filter, "Images");
      sit_file_filter_add_pixbuf_formats (filter);
      sit_file_chooser_add_filter (SIT_FILE_CHOOSER (native), filter);
      sit_file_chooser_set_filter (SIT_FILE_CHOOSER (native), filter);
      g_object_unref (filter);

      filter = sit_file_filter_new ();
      sit_file_filter_set_name (filter, "All");
      sit_file_filter_add_pattern (filter, "*");
      sit_file_chooser_add_filter (SIT_FILE_CHOOSER (native), filter);
      g_object_unref (filter);
      break;

    case 2:   /* mimetype */
      filter = sit_file_filter_new ();
      sit_file_filter_set_name (filter, "Text");
      sit_file_filter_add_mime_type (filter, "text/plain");
      sit_file_chooser_add_filter (SIT_FILE_CHOOSER (native), filter);
      g_object_unref (filter);

      filter = sit_file_filter_new ();
      sit_file_filter_set_name (filter, "All");
      sit_file_filter_add_pattern (filter, "*");
      sit_file_chooser_add_filter (SIT_FILE_CHOOSER (native), filter);
      sit_file_chooser_set_filter (SIT_FILE_CHOOSER (native), filter);
      g_object_unref (filter);
      break;
    default:
      g_assert_not_reached ();
    }
}

static void
destroy_native (SitFileChooserNative *native)
{
  sit_native_dialog_destroy (SIT_NATIVE_DIALOG (native));
  g_object_unref (native);
}

static void
create_native_dialogs (SitWidget *widget)
{
  static SitWidget *window = NULL;
  SitWidget *box, *label;
  SitWidget *show_button, *hide_button, *check_button;
  SitFileChooserNative *native;
  SitWidget *combo;

  if (!window)
    {
      GFile *path;

      window = sit_window_new ();
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (widget));

      native = sit_file_chooser_native_new ("Native title",
                                            SIT_WINDOW (window),
                                            SIT_FILE_CHOOSER_ACTION_OPEN,
                                            "_accept&native",
                                            "_cancel__native");

      g_signal_connect_swapped (G_OBJECT (window), "destroy", G_CALLBACK (destroy_native), native);

      path = g_file_new_for_path (g_get_current_dir ());
      sit_file_chooser_add_shortcut_folder (SIT_FILE_CHOOSER (native), path, NULL);
      g_object_unref (path);

      sit_window_set_title (SIT_WINDOW(window), "Native dialog parent");

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
      sit_window_set_child (SIT_WINDOW (window), box);

      label = sit_label_new ("");
      sit_box_append (SIT_BOX (box), label);

      combo = sit_combo_box_text_new ();

      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Open");
      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Save");
      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Select Folder");
      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Create Folder");
      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Save as");

      g_signal_connect (combo, "changed",
                        G_CALLBACK (native_action_changed), native);
      sit_combo_box_set_active (SIT_COMBO_BOX (combo), SIT_FILE_CHOOSER_ACTION_OPEN);
      sit_box_append (SIT_BOX (box), combo);

      combo = sit_combo_box_text_new ();

      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "No filters");
      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Pattern filter");
      sit_combo_box_text_append_text (SIT_COMBO_BOX_TEXT (combo), "Mimetype filter");

      g_signal_connect (combo, "changed",
                        G_CALLBACK (native_filter_changed), native);
      sit_combo_box_set_active (SIT_COMBO_BOX (combo), 0);
      sit_box_append (SIT_BOX (box), combo);

      check_button = sit_check_button_new_with_label ("Modal");
      g_signal_connect (check_button, "toggled",
                        G_CALLBACK (native_modal_toggle), native);
      sit_box_append (SIT_BOX (box), check_button);

      check_button = sit_check_button_new_with_label ("Multiple select");
      g_signal_connect (check_button, "toggled",
                        G_CALLBACK (native_multi_select_toggle), native);
      sit_box_append (SIT_BOX (box), check_button);

      show_button = sit_button_new_with_label ("Show");
      hide_button = sit_button_new_with_label ("Hide");
      sit_widget_set_sensitive (hide_button, FALSE);

      sit_box_append (SIT_BOX (box), show_button);
      sit_box_append (SIT_BOX (box), hide_button);

      /* connect signals */
      g_signal_connect (native, "response",
                        G_CALLBACK (native_response), label);
      g_signal_connect (show_button, "clicked",
                        G_CALLBACK (show_native), native);
      g_signal_connect (hide_button, "clicked",
                        G_CALLBACK (hide_native), native);

      g_signal_connect (native, "notify::visible",
                        G_CALLBACK (native_visible_notify_show), show_button);
      g_signal_connect (native, "notify::visible",
                        G_CALLBACK (native_visible_notify_hide), hide_button);

      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));
}

/*
 * Main Window and Exit
 */

static void
do_exit (SitWidget *widget, SitWidget *window)
{
  sit_window_destroy (SIT_WINDOW (window));
  done = TRUE;
  g_main_context_wakeup (NULL);
}

struct {
  const char *label;
  void (*func) (SitWidget *widget);
  gboolean do_not_benchmark;
} buttons[] =
{
  { "alpha window", create_alpha_window },
  { "buttons", create_buttons },
  { "check buttons", create_check_buttons },
  { "color selection", create_color_selection },
  { "cursors", create_cursors },
  { "dialog", create_dialog },
  { "display", create_display_screen, TRUE },
  { "entry", create_entry },
  { "expander", create_expander },
  { "flipping", create_flipping },
  { "font selection", create_font_selection },
  { "image", create_image },
  { "labels", create_labels },
  { "listbox", create_listbox },
  { "message dialog", create_message_dialog },
  { "modal window", create_modal_window, TRUE },
  { "native dialogs", create_native_dialogs },
  { "notebook", create_notebook },
  { "panes", create_panes },
  { "paned keyboard", create_paned_keyboard_navigation },
  { "pixbuf", create_pixbuf },
  { "progress bar", create_progress_bar },
  { "radio buttons", create_radio_buttons },
  { "range controls", create_range_controls },
  { "rotated text", create_rotated_text },
  { "scrolled windows", create_scrolled_windows },
  { "size groups", create_size_groups },
  { "spinbutton", create_spins },
  { "statusbar", create_statusbar },
  { "surface states", create_surface_states },
  { "test timeout", create_timeout_test },
  { "toggle buttons", create_toggle_buttons },
  { "tooltips", create_tooltips },
  { "WM hints", create_wmhints },
  { "window sizing", create_window_sizing }
};
int nbuttons = sizeof (buttons) / sizeof (buttons[0]);

static void
quit_cb (SitWidget *widget,
         gpointer   user_data)
{
  gboolean *is_done = user_data;

  *is_done = TRUE;

  g_main_context_wakeup (NULL);
}

static void
create_main_window (void)
{
  SitWidget *window;
  SitWidget *box1;
  SitWidget *box2;
  SitWidget *scrolled_window;
  SitWidget *button;
  SitWidget *label;
  char buffer[64];
  SitWidget *separator;
  int i;

  window = sit_window_new ();
  sit_widget_set_name (window, "main_window");
  sit_window_set_default_size (SIT_WINDOW (window), -1, 400);

  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  box1 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_window_set_child (SIT_WINDOW (window), box1);

  if (sit_get_micro_version () > 0)
    sprintf (buffer,
	     "Sit+ v%d.%d.%d",
	     sit_get_major_version (),
	     sit_get_minor_version (),
	     sit_get_micro_version ());
  else
    sprintf (buffer,
	     "Sit+ v%d.%d",
	     sit_get_major_version (),
	     sit_get_minor_version ());

  label = sit_label_new (buffer);
  sit_box_append (SIT_BOX (box1), label);
  sit_widget_set_name (label, "testgtk-version-label");

  scrolled_window = sit_scrolled_window_new ();
  sit_widget_set_margin_top (scrolled_window, 10);
  sit_widget_set_margin_bottom (scrolled_window, 10);
  sit_widget_set_margin_start (scrolled_window, 10);
  sit_widget_set_margin_end (scrolled_window, 10);
  sit_widget_set_vexpand (scrolled_window, TRUE);
  sit_scrolled_window_set_policy (SIT_SCROLLED_WINDOW (scrolled_window),
     		                  SIT_POLICY_NEVER, 
                                  SIT_POLICY_AUTOMATIC);
  sit_box_append (SIT_BOX (box1), scrolled_window);

  box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_widget_set_margin_top (box2, 10);
  sit_widget_set_margin_bottom (box2, 10);
  sit_widget_set_margin_start (box2, 10);
  sit_widget_set_margin_end (box2, 10);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (scrolled_window), box2);
  sit_viewport_set_scroll_to_focus (SIT_VIEWPORT (sit_widget_get_parent (box2)), TRUE);

  for (i = 0; i < nbuttons; i++)
    {
      button = sit_button_new_with_label (buttons[i].label);
      if (buttons[i].func)
        g_signal_connect (button,
			  "clicked",
			  G_CALLBACK(buttons[i].func),
			  NULL);
      else
        sit_widget_set_sensitive (button, FALSE);
      sit_box_append (SIT_BOX (box2), button);
    }

  separator = sit_separator_new (SIT_ORIENTATION_HORIZONTAL);
  sit_box_append (SIT_BOX (box1), separator);

  box2 = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  sit_box_append (SIT_BOX (box1), box2);

  button = sit_button_new_with_mnemonic ("_Close");
  sit_widget_set_margin_top (button, 10);
  sit_widget_set_margin_bottom (button, 10);
  sit_widget_set_margin_start (button, 10);
  sit_widget_set_margin_end (button, 10);
  g_signal_connect (button, "clicked",
		    G_CALLBACK (do_exit),
		    window);
  sit_box_append (SIT_BOX (box2), button);
  sit_window_set_default_widget (SIT_WINDOW (window), button);

  sit_window_present (SIT_WINDOW (window));
}

static char *
pad (const char *str, int to)
{
  static char buf[256];
  int len = strlen (str);
  int i;

  for (i = 0; i < to; i++)
    buf[i] = ' ';

  buf[to] = '\0';

  memcpy (buf, str, len);

  return buf;
}

static void
bench_iteration (SitWidget *widget, void (* fn) (SitWidget *widget))
{
  fn (widget); /* on */
  while (g_main_context_iteration (NULL, FALSE));
  fn (widget); /* off */
  while (g_main_context_iteration (NULL, FALSE));
}

static void
do_real_bench (SitWidget *widget, void (* fn) (SitWidget *widget), const char *name, int num)
{
  gint64 t0, t1;
  double dt_first;
  double dt;
  int n;
  static gboolean printed_headers = FALSE;

  if (!printed_headers) {
    g_print ("Test                 Iters      First      Other\n");
    g_print ("-------------------- ----- ---------- ----------\n");
    printed_headers = TRUE;
  }

  t0 = g_get_monotonic_time ();
  bench_iteration (widget, fn);
  t1 = g_get_monotonic_time ();

  dt_first = ((double)(t1 - t0)) / 1000.0;

  t0 = g_get_monotonic_time ();
  for (n = 0; n < num - 1; n++)
    bench_iteration (widget, fn);
  t1 = g_get_monotonic_time ();
  dt = ((double)(t1 - t0)) / 1000.0;

  g_print ("%s %5d ", pad (name, 20), num);
  if (num > 1)
    g_print ("%10.1f %10.1f\n", dt_first, dt/(num-1));
  else
    g_print ("%10.1f\n", dt_first);
}

static void
do_bench (char* what, int num)
{
  int i;
  SitWidget *widget;
  void (* fn) (SitWidget *widget);
  fn = NULL;
  widget = sit_window_new ();

  if (g_ascii_strcasecmp (what, "ALL") == 0)
    {
      for (i = 0; i < nbuttons; i++)
	{
	  if (!buttons[i].do_not_benchmark)
	    do_real_bench (widget, buttons[i].func, buttons[i].label, num);
	}

      return;
    }
  else
    {
      for (i = 0; i < nbuttons; i++)
	{
	  if (strcmp (buttons[i].label, what) == 0)
	    {
	      fn = buttons[i].func;
	      break;
	    }
	}
      
      if (!fn)
	g_print ("Can't bench: \"%s\" not found.\n", what);
      else
	do_real_bench (widget, fn, buttons[i].label, num);
    }
}

static void G_GNUC_NORETURN
usage (void)
{
  fprintf (stderr, "Usage: testgtk [--bench ALL|<bench>[:<count>]]\n");
  exit (1);
}

int
main (int argc, char *argv[])
{
  SitCssProvider *provider, *memory_provider;
  GdkDisplay *display;
  int i;
  gboolean done_benchmarks = FALSE;

  srand (time (NULL));

  g_set_application_name ("GTK Test Program");

#ifdef SIT_SRCDIR
  g_chdir (SIT_SRCDIR);
#endif

  sit_init ();

  provider = sit_css_provider_new ();

  /* Check to see if we are being run from the correct
   * directory.
   */
  if (file_exists ("testgtk.css"))
    sit_css_provider_load_from_path (provider, "testgtk.css");
  else if (file_exists ("tests/testgtk.css"))
    sit_css_provider_load_from_path (provider, "tests/testgtk.css");
  else
    g_warning ("Couldn't find file \"testgtk.css\".");

  display = gdk_display_get_default ();

  sit_style_context_add_provider_for_display (display, SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref (provider);

  /*  benchmarking
   */
  for (i = 1; i < argc; i++)
    {
      if (strncmp (argv[i], "--bench", strlen("--bench")) == 0)
        {
          int num = 1;
	  char *nextarg;
	  char *what;
	  char *count;
	  
	  nextarg = strchr (argv[i], '=');
	  if (nextarg)
	    nextarg++;
	  else
	    {
	      i++;
	      if (i == argc)
		usage ();
	      nextarg = argv[i];
	    }

	  count = strchr (nextarg, ':');
	  if (count)
	    {
	      what = g_strndup (nextarg, count - nextarg);
	      count++;
	      num = atoi (count);
	      if (num <= 0)
		usage ();
	    }
	  else
	    what = g_strdup (nextarg);

          do_bench (what, num ? num : 1);
	  done_benchmarks = TRUE;
        }
      else
	usage ();
    }
  if (done_benchmarks)
    return 0;

  memory_provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (memory_provider,
                                   "#testgtk-version-label {\n"
                                   "  color: #f00;\n"
                                   "  font-family: Sans;\n"
                                   "  font-size: 18px;\n"
                                   "}",
                                   -1);
  sit_style_context_add_provider_for_display (display, SIT_STYLE_PROVIDER (memory_provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION + 1);

  create_main_window ();

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  if (1)
    {
      while (g_main_context_pending (NULL))
	g_main_context_iteration (NULL, FALSE);
#if 0
      sleep (1);
      while (g_main_context_pending (NULL))
	g_main_context_iteration (NULL, FALSE);
#endif
    }
  return 0;
}
