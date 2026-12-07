/* Assistant
 *
 * Demonstrates a sample multi-step assistant with SitAssistant. Assistants
 * are used to divide an operation into several simpler sequential steps,
 * and to guide the user through these steps.
 */

#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static SitWidget *progress_bar = NULL;

static gboolean
apply_changes_gradually (gpointer data)
{
  double fraction;

  /* Work, work, work... */
  fraction = sit_progress_bar_get_fraction (SIT_PROGRESS_BAR (progress_bar));
  fraction += 0.05;

  if (fraction < 1.0)
    {
      sit_progress_bar_set_fraction (SIT_PROGRESS_BAR (progress_bar), fraction);
      return G_SOURCE_CONTINUE;
    }
  else
    {
      /* Close automatically once changes are fully applied. */
      sit_window_destroy (SIT_WINDOW (data));
      return G_SOURCE_REMOVE;
    }
}

static void
on_assistant_apply (SitWidget *widget, gpointer data)
{
  /* Start a timer to simulate changes taking a few seconds to apply. */
  g_timeout_add (100, apply_changes_gradually, widget);
}

static void
on_assistant_close_cancel (SitWidget *widget, gpointer data)
{
  sit_window_destroy (SIT_WINDOW (widget));
}

static void
on_assistant_prepare (SitWidget *widget, SitWidget *page, gpointer data)
{
  int current_page, n_pages;
  char *title;

  current_page = sit_assistant_get_current_page (SIT_ASSISTANT (widget));
  n_pages = sit_assistant_get_n_pages (SIT_ASSISTANT (widget));

  title = g_strdup_printf ("Sample assistant (%d of %d)", current_page + 1, n_pages);
  sit_window_set_title (SIT_WINDOW (widget), title);
  g_free (title);

  /* The fourth page (counting from zero) is the progress page.  The
  * user clicked Apply to get here so we tell the assistant to commit,
  * which means the changes up to this point are permanent and cannot
  * be cancelled or revisited. */
  if (current_page == 3)
      sit_assistant_commit (SIT_ASSISTANT (widget));
}

static void
on_entry_changed (SitWidget *widget, gpointer data)
{
  SitAssistant *assistant = SIT_ASSISTANT (data);
  SitWidget *current_page;
  int page_number;
  const char *text;

  page_number = sit_assistant_get_current_page (assistant);
  current_page = sit_assistant_get_nth_page (assistant, page_number);
  text = sit_editable_get_text (SIT_EDITABLE (widget));

  if (text && *text)
    sit_assistant_set_page_complete (assistant, current_page, TRUE);
  else
    sit_assistant_set_page_complete (assistant, current_page, FALSE);
}

static void
create_page1 (SitWidget *assistant)
{
  SitWidget *box, *label, *entry;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
  sit_widget_set_margin_start (box, 12);
  sit_widget_set_margin_end (box, 12);
  sit_widget_set_margin_top (box, 12);
  sit_widget_set_margin_bottom (box, 12);

  label = sit_label_new ("You must fill out this entry to continue:");
  sit_box_append (SIT_BOX (box), label);

  entry = sit_entry_new ();
  sit_accessible_update_relation (SIT_ACCESSIBLE (entry),
                                  SIT_ACCESSIBLE_RELATION_LABELLED_BY, label, NULL,
                                  -1);
  sit_entry_set_activates_default (SIT_ENTRY (entry), TRUE);
  sit_widget_set_valign (entry, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (box), entry);
  g_signal_connect (G_OBJECT (entry), "changed",
                    G_CALLBACK (on_entry_changed), assistant);

  sit_assistant_append_page (SIT_ASSISTANT (assistant), box);
  sit_assistant_set_page_title (SIT_ASSISTANT (assistant), box, "Page 1");
  sit_assistant_set_page_type (SIT_ASSISTANT (assistant), box, SIT_ASSISTANT_PAGE_INTRO);
}

static void
create_page2 (SitWidget *assistant)
{
  SitWidget *box, *checkbutton;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
  sit_widget_set_margin_start (box, 12);
  sit_widget_set_margin_end (box, 12);
  sit_widget_set_margin_top (box, 12);
  sit_widget_set_margin_bottom (box, 12);

  checkbutton = sit_check_button_new_with_label ("This is optional data, you may continue "
                                                 "even if you do not check this");
  sit_widget_set_valign (checkbutton, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (box), checkbutton);

  sit_assistant_append_page (SIT_ASSISTANT (assistant), box);
  sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), box, TRUE);
  sit_assistant_set_page_title (SIT_ASSISTANT (assistant), box, "Page 2");
}

static void
create_page3 (SitWidget *assistant)
{
  SitWidget *label;

  label = sit_label_new ("This is a confirmation page, press 'Apply' to apply changes");

  sit_assistant_append_page (SIT_ASSISTANT (assistant), label);
  sit_assistant_set_page_type (SIT_ASSISTANT (assistant), label, SIT_ASSISTANT_PAGE_CONFIRM);
  sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), label, TRUE);
  sit_assistant_set_page_title (SIT_ASSISTANT (assistant), label, "Confirmation");
}

static void
create_page4 (SitWidget *assistant)
{
  progress_bar = sit_progress_bar_new ();
  sit_widget_set_halign (progress_bar, SIT_ALIGN_FILL);
  sit_widget_set_valign (progress_bar, SIT_ALIGN_CENTER);
  sit_widget_set_hexpand (progress_bar, TRUE);
  sit_widget_set_margin_start (progress_bar, 40);
  sit_widget_set_margin_end (progress_bar, 40);

  sit_assistant_append_page (SIT_ASSISTANT (assistant), progress_bar);
  sit_assistant_set_page_type (SIT_ASSISTANT (assistant), progress_bar, SIT_ASSISTANT_PAGE_PROGRESS);
  sit_assistant_set_page_title (SIT_ASSISTANT (assistant), progress_bar, "Applying changes");

  sit_accessible_update_property (SIT_ACCESSIBLE (progress_bar),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL, "Applying changes",
                                  -1);

  /* This prevents the assistant window from being
   * closed while we're "busy" applying changes.
   */
  sit_assistant_set_page_complete (SIT_ASSISTANT (assistant), progress_bar, FALSE);
}

SitWidget*
do_assistant (SitWidget *do_widget)
{
  static SitWidget *assistant;

  if (!assistant)
    {
      assistant = sit_assistant_new ();

      sit_window_set_default_size (SIT_WINDOW (assistant), -1, 300);

      sit_window_set_display (SIT_WINDOW (assistant),
                              sit_widget_get_display (do_widget));
      g_object_add_weak_pointer (G_OBJECT (assistant), (gpointer *)&assistant);

      create_page1 (assistant);
      create_page2 (assistant);
      create_page3 (assistant);
      create_page4 (assistant);

      g_signal_connect (G_OBJECT (assistant), "cancel",
                        G_CALLBACK (on_assistant_close_cancel), NULL);
      g_signal_connect (G_OBJECT (assistant), "close",
                        G_CALLBACK (on_assistant_close_cancel), NULL);
      g_signal_connect (G_OBJECT (assistant), "apply",
                        G_CALLBACK (on_assistant_apply), NULL);
      g_signal_connect (G_OBJECT (assistant), "prepare",
                        G_CALLBACK (on_assistant_prepare), NULL);
    }

  if (!sit_widget_get_visible (assistant))
    sit_widget_set_visible (assistant, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (assistant));

  return assistant;
}
