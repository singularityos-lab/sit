#include <sit/sit.h>

static void
check_finalized (gpointer data,
                 GObject *where_the_object_was)
{
  gboolean *did_finalize = (gboolean *)data;

  *did_finalize = TRUE;
}

static void
popover (void)
{
  SitWidget *button = sit_menu_button_new ();
  SitWidget *p = sit_popover_new ();
  gboolean finalized = FALSE;

  sit_menu_button_set_popover (SIT_MENU_BUTTON (button), p);

  /* SitButton is a normal widget and thus floating */
  g_assert_true (g_object_is_floating (button));
  /* SitPopver sinks itself */
  g_assert_true (!g_object_is_floating (p));

  g_object_weak_ref (G_OBJECT (p), check_finalized, &finalized);

  g_object_ref_sink (button);
  g_object_unref (button);
  /* We do NOT unref p since the only reference held to it gets
   * removed when the button gets disposed. */
  g_assert_true (finalized);
}

static void
popover2 (void)
{
  SitWidget *button = sit_menu_button_new ();
  SitWidget *p = sit_popover_new ();
  gboolean finalized = FALSE;

  sit_menu_button_set_popover (SIT_MENU_BUTTON (button), p);

  g_assert_true (g_object_is_floating (button));
  g_assert_true (!g_object_is_floating (p));

  g_object_weak_ref (G_OBJECT (p), check_finalized, &finalized);

  g_object_ref_sink (button);

  sit_menu_button_set_popover (SIT_MENU_BUTTON (button), NULL);

  g_assert_true (finalized);

  g_object_unref (button);
}

static void
filechooserwidget (void)
{
  /* We use SitFileChooserWidget simply because it's a complex widget, that's it. */
G_GNUC_BEGIN_IGNORE_DEPRECATIONS
  SitWidget *w = sit_file_chooser_widget_new (SIT_FILE_CHOOSER_ACTION_OPEN);
G_GNUC_END_IGNORE_DEPRECATIONS
  gboolean finalized = FALSE;

  g_assert_true (g_object_is_floating (w));
  g_object_ref_sink (w);
  g_object_weak_ref (G_OBJECT (w), check_finalized, &finalized);

  g_object_unref (w);

  g_assert_true (finalized);
}

static void
window (void)
{
  SitWidget *w = sit_window_new ();
  gboolean finalized = FALSE;

  /* SIT holds a ref */
  g_assert_true (!g_object_is_floating (w));
  g_object_weak_ref (G_OBJECT (w), check_finalized, &finalized);

  sit_window_destroy (SIT_WINDOW (w));

  g_assert_true (finalized);
}

static void
notebook_labels (gconstpointer user_data)
{
  guint flags = GPOINTER_TO_UINT (user_data);
  guint action = flags >> 2;
  gboolean setters = flags & 1;
  gboolean floating = flags & 2;
  SitNotebook *notebook = SIT_NOTEBOOK (g_object_ref_sink (sit_notebook_new ()));
  SitWidget *child = sit_label_new ("child");
  SitWidget *tab = sit_label_new ("tab");
  SitWidget *menu = g_object_ref_sink (sit_label_new ("menu"));
  gboolean tab_finalized = FALSE;
  gboolean menu_finalized = FALSE;
  gboolean child_finalized = FALSE;
  gboolean notebook_finalized = FALSE;

  if (!floating)
    g_object_ref_sink (tab);

  g_object_weak_ref (G_OBJECT (tab), check_finalized, &tab_finalized);
  g_object_weak_ref (G_OBJECT (menu), check_finalized, &menu_finalized);
  g_object_weak_ref (G_OBJECT (child), check_finalized, &child_finalized);
  g_object_weak_ref (G_OBJECT (notebook), check_finalized, &notebook_finalized);

  if (setters)
    {
      sit_notebook_append_page (notebook, child, NULL);
      sit_notebook_set_tab_label (notebook, child, tab);
      sit_notebook_set_menu_label (notebook, child, menu);
    }
  else
    sit_notebook_append_page_menu (notebook, child, tab, menu);

  if (!floating)
    g_object_unref (tab);
  g_object_unref (menu);
  g_assert_false (tab_finalized);
  g_assert_false (menu_finalized);

  switch (action)
    {
    case 0:
      sit_notebook_remove_page (notebook, -1);
      break;
    case 1:
      sit_notebook_set_tab_label (notebook, child, NULL);
      sit_notebook_set_menu_label (notebook, child, NULL);
      g_assert_true (tab_finalized);
      g_assert_true (menu_finalized);
      sit_notebook_set_show_tabs (notebook, FALSE);
      sit_notebook_set_show_tabs (notebook, TRUE);
      sit_notebook_remove_page (notebook, -1);
      break;
    case 2:
      {
        gboolean replacement_finalized = FALSE;
        SitWidget *replacement = sit_label_new ("replacement");

        g_object_weak_ref (G_OBJECT (replacement), check_finalized, &replacement_finalized);
        sit_notebook_set_tab_label (notebook, child, replacement);
        sit_notebook_set_menu_label_text (notebook, child, "replacement");
        g_assert_true (tab_finalized);
        g_assert_true (menu_finalized);
        sit_notebook_remove_page (notebook, -1);
        g_assert_true (replacement_finalized);
      }
      break;
    case 3:
      g_clear_object (&notebook);
      break;
    default:
      g_assert_not_reached ();
    }

  g_assert_true (tab_finalized);
  g_assert_true (menu_finalized);
  g_assert_true (child_finalized);
  g_clear_object (&notebook);
  g_assert_true (notebook_finalized);
}

static void
notebook_default_label (void)
{
  SitNotebook *notebook = SIT_NOTEBOOK (g_object_ref_sink (sit_notebook_new ()));
  SitWidget *child = sit_label_new ("child");
  SitNotebookPage *page;

  sit_notebook_append_page (notebook, child, NULL);
  page = sit_notebook_get_page (notebook, child);

  for (guint i = 0; i < 3; i++)
    {
      SitWidget *tab;
      gboolean finalized = FALSE;

      g_object_get (page, "tab", &tab, NULL);
      g_assert_true (SIT_IS_LABEL (tab));
      g_object_weak_ref (G_OBJECT (tab), check_finalized, &finalized);
      g_object_unref (tab);
      sit_notebook_set_show_tabs (notebook, FALSE);
      g_assert_true (finalized);
      sit_notebook_set_show_tabs (notebook, TRUE);
    }

  g_object_unref (notebook);
}

static void
notebook_floating_menu (gconstpointer user_data)
{
  SitNotebook *notebook = SIT_NOTEBOOK (g_object_ref_sink (sit_notebook_new ()));
  SitWidget *child = sit_label_new ("child");
  SitWidget *menu = sit_label_new ("menu");
  gboolean finalized = FALSE;

  if (GPOINTER_TO_UINT (user_data))
    sit_notebook_popup_enable (notebook);

  g_object_weak_ref (G_OBJECT (menu), check_finalized, &finalized);
  sit_notebook_append_page_menu (notebook, child, NULL, menu);
  sit_notebook_remove_page (notebook, -1);
  g_assert_true (finalized);
  g_object_unref (notebook);
}

static void
notebook_same_menu (void)
{
  SitNotebook *notebook = SIT_NOTEBOOK (g_object_ref_sink (sit_notebook_new ()));
  SitWidget *child = sit_label_new ("child");
  SitWidget *menu = sit_label_new ("menu");
  gboolean finalized = FALSE;

  g_object_weak_ref (G_OBJECT (menu), check_finalized, &finalized);
  sit_notebook_append_page (notebook, child, NULL);
  sit_notebook_set_menu_label (notebook, child, menu);
  sit_notebook_set_menu_label (notebook, child, sit_notebook_get_menu_label (notebook, child));
  g_assert_false (finalized);
  sit_notebook_remove_page (notebook, -1);
  g_assert_true (finalized);
  g_object_unref (notebook);
}

static void
emoji_completion_lifecycle (gconstpointer user_data)
{
  guint flags = GPOINTER_TO_UINT (user_data);

  for (guint i = 0; i < 16; i++)
    {
      SitWidget *entry = g_object_ref_sink (sit_entry_new ());
      SitWidget *text = sit_widget_get_first_child (entry);
      SitWidget *completion = NULL;
      gboolean entry_finalized = FALSE;
      gboolean text_finalized = FALSE;
      gboolean completion_finalized = FALSE;

      g_object_weak_ref (G_OBJECT (entry), check_finalized, &entry_finalized);
      g_object_weak_ref (G_OBJECT (text), check_finalized, &text_finalized);
      if (flags & 1)
        {
          g_object_set (entry, "enable-emoji-completion", TRUE, NULL);
          completion = sit_widget_get_last_child (text);
          g_assert_true (SIT_IS_POPOVER (completion));
          g_object_weak_ref (G_OBJECT (completion), check_finalized, &completion_finalized);
          if (flags & 4)
            g_object_ref (completion);
          if (flags & 8)
            g_object_freeze_notify (G_OBJECT (completion));
          if (flags & 2)
            g_object_set (entry, "enable-emoji-completion", FALSE, NULL);
        }

      g_object_unref (entry);
      g_assert_true (entry_finalized);
      g_assert_true (text_finalized);
      if (flags & 4)
        {
          g_assert_false (completion_finalized);
          g_assert_null (sit_widget_get_parent (completion));
          if (flags & 8)
            g_object_thaw_notify (G_OBJECT (completion));
          g_object_run_dispose (G_OBJECT (completion));
          g_object_run_dispose (G_OBJECT (completion));
          g_object_unref (completion);
        }
      if (flags & 1)
        g_assert_true (completion_finalized);
    }
}

typedef struct {
  SitWidget *entry;
  SitWindow *window;
  gboolean called;
} EmojiActivation;

static void
emoji_closed_cb (SitPopover      *popover,
                 EmojiActivation *data)
{
  data->called = TRUE;
  sit_window_destroy (data->window);
}

static void
emoji_changed_cb (SitEditable     *editable,
                  EmojiActivation *data)
{
  data->called = TRUE;
  g_object_set (data->entry, "enable-emoji-completion", FALSE, NULL);
}

static void
emoji_completion_activation (gconstpointer user_data)
{
  gboolean close_window = GPOINTER_TO_UINT (user_data);
  SitWidget *entry = sit_entry_new ();
  SitWidget *text = sit_widget_get_first_child (entry);
  SitWindow *window = SIT_WINDOW (sit_window_new ());
  SitWidget *completion;
  SitWidget *list;
  SitListBoxRow *row;
  gboolean entry_finalized = FALSE;
  gboolean text_finalized = FALSE;
  gboolean completion_finalized = FALSE;
  EmojiActivation data = { entry, window, FALSE };
  gint64 deadline;

  g_object_set (sit_settings_get_default (), "sit-enable-animations", FALSE, NULL);
  g_object_weak_ref (G_OBJECT (entry), check_finalized, &entry_finalized);
  g_object_weak_ref (G_OBJECT (text), check_finalized, &text_finalized);
  g_object_set (entry, "enable-emoji-completion", TRUE, NULL);
  completion = g_object_ref (sit_widget_get_last_child (text));
  g_object_weak_ref (G_OBJECT (completion), check_finalized, &completion_finalized);
  sit_window_set_child (window, entry);
  sit_window_present (window);
  sit_widget_grab_focus (entry);

  deadline = g_get_monotonic_time () + G_USEC_PER_SEC;
  while (!sit_widget_get_mapped (SIT_WIDGET (window)) && g_get_monotonic_time () < deadline)
    g_main_context_iteration (NULL, FALSE);
  g_assert_true (sit_widget_get_mapped (SIT_WIDGET (window)));

  sit_editable_set_text (SIT_EDITABLE (entry), ":grin");
  list = sit_popover_get_child (SIT_POPOVER (completion));
  row = sit_list_box_get_row_at_index (SIT_LIST_BOX (list), 0);
  g_assert_nonnull (row);
  if (close_window)
    g_signal_connect (completion, "closed", G_CALLBACK (emoji_closed_cb), &data);
  else
    g_signal_connect (entry, "changed", G_CALLBACK (emoji_changed_cb), &data);

  g_signal_emit_by_name (list, "row-activated", row);
  g_assert_true (data.called);
  if (!close_window)
    {
      g_assert_cmpstr (sit_editable_get_text (SIT_EDITABLE (entry)), !=, ":grin");
      sit_window_destroy (window);
    }

  g_assert_true (entry_finalized);
  g_assert_true (text_finalized);
  g_signal_handlers_disconnect_by_data (completion, &data);
  g_object_unref (completion);
  g_assert_true (completion_finalized);
}

int
main (int argc, char **argv)
{
  (g_test_init) (&argc, &argv, NULL);
  sit_init ();

  g_test_add_func ("/sit/widget-refcount/popover", popover);
  g_test_add_func ("/sit/widget-refcount/popover2", popover2);
  g_test_add_func ("/sit/widget-refcount/filechoosewidget", filechooserwidget);
  g_test_add_func ("/sit/widget-refcount/window", window);

  for (guint flags = 0; flags < 16; flags++)
    {
      char *name = g_strdup_printf ("/sit/widget-refcount/notebook/labels-%u", flags);

      g_test_add_data_func (name, GUINT_TO_POINTER (flags), notebook_labels);
      g_free (name);
    }

  g_test_add_func ("/sit/widget-refcount/notebook/default", notebook_default_label);
  g_test_add_data_func ("/sit/widget-refcount/notebook/menu-floating", GUINT_TO_POINTER (0), notebook_floating_menu);
  g_test_add_data_func ("/sit/widget-refcount/notebook/menu-floating-popup", GUINT_TO_POINTER (1), notebook_floating_menu);
  g_test_add_func ("/sit/widget-refcount/notebook/menu-same", notebook_same_menu);

  guint emoji_flags[] = { 0, 1, 3, 5, 7, 13, 15 };
  for (guint i = 0; i < G_N_ELEMENTS (emoji_flags); i++)
    {
      char *name = g_strdup_printf ("/sit/widget-refcount/emoji/lifecycle-%u", emoji_flags[i]);

      g_test_add_data_func (name, GUINT_TO_POINTER (emoji_flags[i]), emoji_completion_lifecycle);
      g_free (name);
    }
  g_test_add_data_func ("/sit/widget-refcount/emoji/close-on-activation", GUINT_TO_POINTER (1), emoji_completion_activation);
  g_test_add_data_func ("/sit/widget-refcount/emoji/disable-on-activation", GUINT_TO_POINTER (0), emoji_completion_activation);

  return g_test_run ();
}
