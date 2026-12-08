/* Printing/Page Setup
 * #Keywords: SitPageSetup
 *
 * SitPageSetupUnixDialog can be used if page setup is needed
 * independent of a full printing dialog.
 */

#include <math.h>
#include <sit/sit.h>
#include <sit/situnixprint.h>

static void
done_cb (SitDialog *dialog, int response, gpointer data)
{
  sit_window_destroy (SIT_WINDOW (dialog));
}

SitWidget *
do_pagesetup (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      window = sit_page_setup_unix_dialog_new ("Page Setup", SIT_WINDOW (do_widget));
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);
      g_signal_connect (window, "response", G_CALLBACK (done_cb), NULL);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
