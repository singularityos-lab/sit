/* 
 * GTK - The GIMP Toolkit
 * Copyright (C) 1999  Red Hat, Inc.
 * Copyright (C) 2002  Anders Carlsson <andersca@gnu.org>
 * Copyright (C) 2003  Matthias Clasen <mclasen@redhat.com>
 * Copyright (C) 2005  Carlos Garnacho Parro <carlosg@gnome.org>
 *
 * All rights reserved.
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

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitWidget*
get_test_page (const char *text)
{
  return sit_label_new (text);
}

typedef struct {
  SitAssistant *assistant;
  SitWidget    *page;
} PageData;

static void
complete_cb (SitWidget *check, 
	     gpointer   data)
{
  PageData *pdata = data;
  gboolean complete;

  complete = sit_check_button_get_active (SIT_CHECK_BUTTON (check));

  sit_assistant_set_page_complete (pdata->assistant,
				   pdata->page,
				   complete);
}
	     
static SitWidget *
add_completion_test_page (SitWidget   *assistant,
			  const char *text, 
			  gboolean     visible,
			  gboolean     complete)
{
  SitWidget *page;
  SitWidget *check;
  PageData *pdata;

  page = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  check = sit_check_button_new_with_label ("Complete");

  sit_box_append (SIT_BOX (page), sit_label_new (text));
  sit_box_append (SIT_BOX (page), check);
  
  sit_check_button_set_active (SIT_CHECK_BUTTON (check), complete);

  pdata = g_new (PageData, 1);
  pdata->assistant = SIT_ASSISTANT (assistant);
  pdata->page = page;
  g_signal_connect (G_OBJECT (check), "toggled", 
		    G_CALLBACK (complete_cb), pdata);


  sit_widget_set_visible (page, visible);

  sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
  sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, text);
  sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, complete);

  return page;
}

static void
cancel_callback (SitWidget *widget)
{
  g_print ("cancel\n");

  sit_widget_hide (widget);
}

static void
close_callback (SitWidget *widget)
{
  g_print ("close\n");

  sit_widget_hide (widget);
}

static void
apply_callback (SitWidget *widget)
{
  g_print ("apply\n");
}

static gboolean
progress_timeout (SitWidget *assistant)
{
  SitWidget *progress;
  int current_page;
  double value;

  current_page = sit_assistant_get_current_page (SIT_ASSISTANT (assistant));
  progress = sit_assistant_get_nth_page (SIT_ASSISTANT (assistant), current_page);

  value  = sit_progress_bar_get_fraction (SIT_PROGRESS_BAR (progress));
  value += 0.1;
  sit_progress_bar_set_fraction (SIT_PROGRESS_BAR (progress), value);

  if (value >= 1.0)
    {
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), progress, TRUE);
      return FALSE;
    }

  return TRUE;
}

static void
prepare_callback (SitWidget *widget, SitWidget *page)
{
  if (SIT_IS_LABEL (page))
    g_print ("prepare: %s\n", sit_label_get_text (SIT_LABEL (page)));
  else if (sit_assistant_get_page_type (SIT_ASSISTANT (widget), page) == SIT_ASSISTANT_PAGE_PROGRESS)
    {
      sit_assistant_set_page_complete (SIT_ASSISTANT (widget), page, FALSE);
      sit_progress_bar_set_fraction (SIT_PROGRESS_BAR (page), 0.0);
      g_timeout_add (300, (GSourceFunc) progress_timeout, widget);
    }
  else
    g_print ("prepare: %d\n", sit_assistant_get_current_page (SIT_ASSISTANT (widget)));
}

static void
create_simple_assistant (SitWidget *widget)
{
  static SitWidget *assistant = NULL;

  if (!assistant)
    {
      SitWidget *page;

      assistant = sit_assistant_new ();
      sit_window_set_default_size (SIT_WINDOW (assistant), 400, 300);

      g_signal_connect (G_OBJECT (assistant), "cancel",
			G_CALLBACK (cancel_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "close",
			G_CALLBACK (close_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "apply",
			G_CALLBACK (apply_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "prepare",
			G_CALLBACK (prepare_callback), NULL);

      page = get_test_page ("Page 1");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 1");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Page 2");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 2");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_CONFIRM);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);
    }

  if (!sit_widget_get_visible (assistant))
    sit_window_present (SIT_WINDOW (assistant));
  else
    {
      sit_window_destroy (SIT_WINDOW (assistant));
      assistant = NULL;
    }
}

static void
create_anonymous_assistant (SitWidget *widget)
{
  static SitWidget *assistant = NULL;

  if (!assistant)
    {
      SitWidget *page;

      assistant = sit_assistant_new ();
      sit_window_set_default_size (SIT_WINDOW (assistant), 400, 300);

      g_signal_connect (G_OBJECT (assistant), "cancel",
			G_CALLBACK (cancel_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "close",
			G_CALLBACK (close_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "apply",
			G_CALLBACK (apply_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "prepare",
			G_CALLBACK (prepare_callback), NULL);

      page = get_test_page ("Page 1");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Page 2");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_CONFIRM);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);
    }

  if (!sit_widget_get_visible (assistant))
    sit_widget_show (assistant);
  else
    {
      sit_window_destroy (SIT_WINDOW (assistant));
      assistant = NULL;
    }
}

static void
visible_cb (SitWidget *check, 
	    gpointer   data)
{
  SitWidget *page = data;
  gboolean visible;

  visible = sit_check_button_get_active (SIT_CHECK_BUTTON (check));

  g_object_set (G_OBJECT (page), "visible", visible, NULL);
}

static void
create_generous_assistant (SitWidget *widget)
{
  static SitWidget *assistant = NULL;

  if (!assistant)
    {
      SitWidget *page, *next, *check;
      PageData  *pdata;

      assistant = sit_assistant_new ();
      sit_window_set_default_size (SIT_WINDOW (assistant), 400, 300);

      g_signal_connect (G_OBJECT (assistant), "cancel",
			G_CALLBACK (cancel_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "close",
			G_CALLBACK (close_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "apply",
			G_CALLBACK (apply_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "prepare",
			G_CALLBACK (prepare_callback), NULL);

      page = get_test_page ("Introduction");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Introduction");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_INTRO);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = add_completion_test_page (assistant, "Content", TRUE, FALSE);
      next = add_completion_test_page (assistant, "More Content", TRUE, TRUE);

      check = sit_check_button_new_with_label ("Next page visible");
      sit_check_button_set_active (SIT_CHECK_BUTTON (check), TRUE);
      g_signal_connect (G_OBJECT (check), "toggled", 
                        G_CALLBACK (visible_cb), next);
      sit_box_append (SIT_BOX (page), check);
      
      add_completion_test_page (assistant, "Even More Content", TRUE, TRUE);

      page = get_test_page ("Confirmation");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Confirmation");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_CONFIRM);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = sit_progress_bar_new ();
      sit_widget_set_halign (page, SIT_ALIGN_FILL);
      sit_widget_set_valign (page, SIT_ALIGN_CENTER);
      sit_widget_set_margin_start (page, 20);
      sit_widget_set_margin_end (page, 20);
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Progress");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_PROGRESS);

      page = sit_check_button_new_with_label ("Summary complete");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Summary");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_SUMMARY);

      sit_check_button_set_active (SIT_CHECK_BUTTON (page),
                                   sit_assistant_get_page_complete (SIT_ASSISTANT (assistant),
                                                                    page));

      pdata = g_new (PageData, 1);
      pdata->assistant = SIT_ASSISTANT (assistant);
      pdata->page = page;
      g_signal_connect (page, "toggled",
                      G_CALLBACK (complete_cb), pdata);
    }

  if (!sit_widget_get_visible (assistant))
    sit_widget_show (assistant);
  else
    {
      sit_window_destroy (SIT_WINDOW (assistant));
      assistant = NULL;
    }
}

static char selected_branch = 'A';

static void
select_branch (SitWidget *widget, char branch)
{
  selected_branch = branch;
}

static int
nonlinear_assistant_forward_page (int current_page, gpointer data)
{
  switch (current_page)
    {
    case 0:
      if (selected_branch == 'A')
	return 1;
      else
	return 2;
    case 1:
    case 2:
      return 3;
    default:
      return -1;
    }
}

static void
create_nonlinear_assistant (SitWidget *widget)
{
  static SitWidget *assistant = NULL;

  if (!assistant)
    {
      SitWidget *page, *button, *group;

      assistant = sit_assistant_new ();
      sit_window_set_default_size (SIT_WINDOW (assistant), 400, 300);

      g_signal_connect (G_OBJECT (assistant), "cancel",
			G_CALLBACK (cancel_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "close",
			G_CALLBACK (close_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "apply",
			G_CALLBACK (apply_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "prepare",
			G_CALLBACK (prepare_callback), NULL);

      sit_assistant_set_forward_page_func (SIT_ASSISTANT (assistant),
					   nonlinear_assistant_forward_page,
					   NULL, NULL);

      page = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);

      button = sit_check_button_new_with_label ("branch A");
      sit_box_append (SIT_BOX (page), button);
      g_signal_connect (G_OBJECT (button), "toggled", G_CALLBACK (select_branch), GINT_TO_POINTER ('A'));
      sit_check_button_set_active (SIT_CHECK_BUTTON (button), TRUE);
      group = button;

      button = sit_check_button_new_with_label ("branch B");
      sit_check_button_set_group (SIT_CHECK_BUTTON (button), SIT_CHECK_BUTTON (group));
      sit_box_append (SIT_BOX (page), button);
      g_signal_connect (G_OBJECT (button), "toggled", G_CALLBACK (select_branch), GINT_TO_POINTER ('B'));

      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 1");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Page 2A");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 2");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Page 2B");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 2");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Confirmation");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Confirmation");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_CONFIRM);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);
    }

  if (!sit_widget_get_visible (assistant))
    sit_widget_show (assistant);
  else
    {
      sit_window_destroy (SIT_WINDOW (assistant));
      assistant = NULL;
    }
}

static int
looping_assistant_forward_page (int current_page, gpointer data)
{
  switch (current_page)
    {
    case 0:
      return 1;
    case 1:
      return 2;
    case 2:
      return 3;
    case 3:
      {
	SitAssistant *assistant;
	SitWidget *page;

	assistant = (SitAssistant*) data;
	page = sit_assistant_get_nth_page (assistant, current_page);

	if (sit_check_button_get_active (SIT_CHECK_BUTTON (page)))
	  return 0;
	else
	  return 4;
      }
    case 4:
    default:
      return -1;
    }
}

static void
create_looping_assistant (SitWidget *widget)
{
  static SitWidget *assistant = NULL;

  if (!assistant)
    {
      SitWidget *page;

      assistant = sit_assistant_new ();
      sit_window_set_default_size (SIT_WINDOW (assistant), 400, 300);

      g_signal_connect (G_OBJECT (assistant), "cancel",
			G_CALLBACK (cancel_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "close",
			G_CALLBACK (close_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "apply",
			G_CALLBACK (apply_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "prepare",
			G_CALLBACK (prepare_callback), NULL);

      sit_assistant_set_forward_page_func (SIT_ASSISTANT (assistant),
					   looping_assistant_forward_page,
					   assistant, NULL);

      page = get_test_page ("Introduction");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Introduction");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_INTRO);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Content");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Content");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("More content");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "More content");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = sit_check_button_new_with_label ("Loop?");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Loop?");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);
      
      page = get_test_page ("Confirmation");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Confirmation");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_CONFIRM);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);
    }

  if (!sit_widget_get_visible (assistant))
    sit_widget_show (assistant);
  else
    {
      sit_window_destroy (SIT_WINDOW (assistant));
      assistant = NULL;
    }
}

static void
toggle_invisible (SitButton *button, SitAssistant *assistant)
{
  SitWidget *page;

  page = sit_assistant_get_nth_page (assistant, 1);

  sit_widget_set_visible (page, !sit_widget_get_visible (page));
}

static void
create_full_featured_assistant (SitWidget *widget)
{
  static SitWidget *assistant = NULL;

  if (!assistant)
    {
      SitWidget *page, *button;

      assistant = sit_assistant_new ();
      sit_window_set_default_size (SIT_WINDOW (assistant), 400, 300);

      button = sit_button_new_with_label ("_Stop");
      sit_button_set_use_underline (SIT_BUTTON (button), TRUE);
      sit_assistant_add_action_widget (SIT_ASSISTANT (assistant), button);
      g_signal_connect (button, "clicked",
                        G_CALLBACK (toggle_invisible), assistant);

      g_signal_connect (G_OBJECT (assistant), "cancel",
			G_CALLBACK (cancel_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "close",
			G_CALLBACK (close_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "apply",
			G_CALLBACK (apply_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "prepare",
			G_CALLBACK (prepare_callback), NULL);

      page = get_test_page ("Page 1");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 1");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Invisible page");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 2");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = sit_file_chooser_widget_new (SIT_FILE_CHOOSER_ACTION_OPEN);
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Filechooser");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Page 3");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 3");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_CONFIRM);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);
    }

  if (!sit_widget_get_visible (assistant))
    sit_widget_show (assistant);
  else
    {
      sit_window_destroy (SIT_WINDOW (assistant));
      assistant = NULL;
    }
}

static void
flip_pages (SitButton *button, SitAssistant *assistant)
{
  SitWidget *page;
  char *title;

  page = sit_assistant_get_nth_page (assistant, 1);

  g_object_ref (page);

  title = g_strdup (sit_assistant_get_page_title (assistant, page));

  sit_assistant_remove_page (assistant, 1);
  sit_assistant_insert_page (assistant, page, 2);

  sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, title);
  sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

  g_object_unref (page);
  g_free (title);
}


static void
create_page_flipping_assistant (SitWidget *widget)
{
  static SitWidget *assistant = NULL;

  if (!assistant)
    {
      SitWidget *page, *button;

      assistant = sit_assistant_new ();
      sit_window_set_default_size (SIT_WINDOW (assistant), 400, 300);

      button = sit_button_new_with_label ("_Flip");
      sit_button_set_use_underline (SIT_BUTTON (button), TRUE);
      sit_assistant_add_action_widget (SIT_ASSISTANT (assistant), button);
      g_signal_connect (button, "clicked",
                        G_CALLBACK (flip_pages), assistant);

      g_signal_connect (G_OBJECT (assistant), "cancel",
			G_CALLBACK (cancel_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "close",
			G_CALLBACK (close_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "apply",
			G_CALLBACK (apply_callback), NULL);
      g_signal_connect (G_OBJECT (assistant), "prepare",
			G_CALLBACK (prepare_callback), NULL);

      page = get_test_page ("Page 1");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 1");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_box_append (SIT_BOX (page),
                          get_test_page ("Page 2"));
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 2");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Page 3");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Page 3");
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);

      page = get_test_page ("Summary");
      sit_assistant_append_page (SIT_ASSISTANT (assistant), page);
      sit_assistant_set_page_title (SIT_ASSISTANT (assistant), page, "Summary");
      sit_assistant_set_page_type  (SIT_ASSISTANT (assistant), page, SIT_ASSISTANT_PAGE_SUMMARY);
      sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), page, TRUE);
    }

  if (!sit_widget_get_visible (assistant))
    sit_widget_show (assistant);
  else
    {
      sit_window_destroy (SIT_WINDOW (assistant));
      assistant = NULL;
    }
}

struct {
  const char *text;
  void  (*func) (SitWidget *widget);
} buttons[] =
  {
    { "simple assistant",        create_simple_assistant },
    { "anonymous assistant",        create_anonymous_assistant },
    { "generous assistant",      create_generous_assistant },
    { "nonlinear assistant",     create_nonlinear_assistant },
    { "looping assistant",       create_looping_assistant },
    { "full featured assistant", create_full_featured_assistant },
    { "page-flipping assistant", create_page_flipping_assistant },
  };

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
  SitWidget *window, *box, *button;
  int i;
  gboolean done = FALSE;

  sit_init ();

  if (g_getenv ("RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  window = sit_window_new ();
  sit_window_set_hide_on_close (SIT_WINDOW (window), TRUE);

  g_signal_connect (G_OBJECT (window), "destroy", G_CALLBACK (quit_cb), &done);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
  sit_window_set_child (SIT_WINDOW (window), box);

  for (i = 0; i < G_N_ELEMENTS (buttons); i++)
    {
      button = sit_button_new_with_label (buttons[i].text);

      if (buttons[i].func)
	g_signal_connect (G_OBJECT (button), "clicked",
			  G_CALLBACK (buttons[i].func), NULL);

      sit_box_append (SIT_BOX (box), button);
    }

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
