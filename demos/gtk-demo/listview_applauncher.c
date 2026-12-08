/* Lists/Application launcher
 * #Keywords: SitListItemFactory, GListModel
 *
 * This demo uses the SitListView widget as a fancy application launcher.
 *
 * It is also a very small introduction to listviews.
 */

#include <sit/sit.h>

/* This is the function that creates the GListModel that we need.
 * GTK list widgets need a GListModel to display, as models support change
 * notifications.
 * Unfortunately various older APIs do not provide list models, so we create
 * our own.
 */
static GListModel *
create_application_list (void)
{
  GListStore *store;
  GList *apps, *l;

  /* We use a GListStore here, which is a simple array-like list implementation
   * for manual management.
   * List models need to know what type of data they provide, so we need to
   * provide the type here. As we want to do a list of applications, GAppInfo
   * is the object we provide.
   */
  store = g_list_store_new (G_TYPE_APP_INFO);

  apps = g_app_info_get_all ();

  for (l = apps; l; l = l->next)
    g_list_store_append (store, l->data);

  g_list_free_full (apps, g_object_unref);

  return G_LIST_MODEL (store);
}

/* This is the function we use for setting up new listitems to display.
 * We add just an SitImage and a SitLabel here to display the application's
 * icon and name, as this is just a simple demo.
 */
static void
setup_listitem_cb (SitListItemFactory *factory,
                   SitListItem        *list_item)
{
  SitWidget *box;
  SitWidget *image;
  SitWidget *label;

  box = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 12);
  image = sit_image_new ();
  sit_accessible_update_property (SIT_ACCESSIBLE (image),
                                  SIT_ACCESSIBLE_PROPERTY_LABEL,
                                  "App icon",
                                  -1);
  sit_image_set_icon_size (SIT_IMAGE (image), SIT_ICON_SIZE_LARGE);
  sit_box_append (SIT_BOX (box), image);
  label = sit_label_new ("");
  sit_box_append (SIT_BOX (box), label);
  sit_list_item_set_child (list_item, box);
}

/* Here we need to prepare the listitem for displaying its item. We get the
 * listitem already set up from the previous function, so we can reuse the
 * SitImage widget we set up above.
 * We get the item - which we know is a GAppInfo because it comes out of
 * the model we set up above, grab its icon and display it.
 */
static void
bind_listitem_cb (SitListItemFactory *factory,
                  SitListItem        *list_item)
{
  SitWidget *image;
  SitWidget *label;
  GAppInfo *app_info;

  image = sit_widget_get_first_child (sit_list_item_get_child (list_item));
  label = sit_widget_get_next_sibling (image);
  app_info = sit_list_item_get_item (list_item);

  sit_image_set_from_gicon (SIT_IMAGE (image), g_app_info_get_icon (app_info));
  sit_label_set_label (SIT_LABEL (label), g_app_info_get_display_name (app_info));
  sit_list_item_set_accessible_label (list_item, g_app_info_get_display_name (app_info));
}

/* In more complex code, we would also need functions to unbind and teardown
 * the listitem, but this is simple code, so the default implementations are
 * enough. If we had connected signals, this step would have been necessary.
 *
 * The SitSignalListItemFactory documentation contains more information about
 * this step.
 */

/* This function is called whenever an item in the list is activated. This is
 * the simple way to allow reacting to the Enter key or double-clicking on a
 * listitem.
 * Of course, it is possible to use far more complex interactions by turning
 * off activation and adding buttons or other widgets in the setup function
 * above, but this is a simple demo, so we'll use the simple way.
 */
static void
activate_cb (SitListView  *list,
             guint         position,
             gpointer      unused)
{
  GAppInfo *app_info;
  GdkAppLaunchContext *context;
  GError *error = NULL;

  app_info = g_list_model_get_item (G_LIST_MODEL (sit_list_view_get_model (list)), position);

  /* Prepare the context for launching the application and launch it. This
   * code is explained in detail in the documentation for GdkAppLaunchContext
   * and GAppInfo.
   */
  context = gdk_display_get_app_launch_context (sit_widget_get_display (SIT_WIDGET (list)));
  if (!g_app_info_launch (app_info,
                          NULL,
                          G_APP_LAUNCH_CONTEXT (context),
                          &error))
    {
      SitAlertDialog *dialog;

      /* And because error handling is important, even a simple demo has it:
       * We display an error dialog that something went wrong.
       */
      dialog = sit_alert_dialog_new ("Could not launch %s", g_app_info_get_display_name (app_info));
      sit_alert_dialog_set_detail (dialog, error->message);
      sit_alert_dialog_show (dialog, SIT_WINDOW (sit_widget_get_root (SIT_WIDGET (list))));
      g_object_unref (dialog);
      g_clear_error (&error);
    }

  g_object_unref (context);
  g_object_unref (app_info);
}

static SitWidget *window = NULL;

SitWidget *
do_listview_applauncher (SitWidget *do_widget)
{
  if (window == NULL)
    {
      SitWidget *list, *sw;
      GListModel *model;
      SitListItemFactory *factory;

      /* Create a window and set a few defaults */
      window = sit_window_new ();
      sit_window_set_default_size (SIT_WINDOW (window), 640, 320);
      sit_window_set_display (SIT_WINDOW (window),
                              sit_widget_get_display (do_widget));
      sit_window_set_title (SIT_WINDOW (window), "Application Launcher");
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *) &window);

      /* The SitListitemFactory is what is used to create SitListItems
       * to display the data from the model. So it is absolutely necessary
       * to create one.
       * We will use a SitSignalListItemFactory because it is the simplest
       * one to use. Different ones are available for different use cases.
       * The most powerful one is SitBuilderListItemFactory which uses
       * SitBuilder .ui files, so it requires little code.
       */
      factory = sit_signal_list_item_factory_new ();
      g_signal_connect (factory, "setup", G_CALLBACK (setup_listitem_cb), NULL);
      g_signal_connect (factory, "bind", G_CALLBACK (bind_listitem_cb), NULL);

      /* And of course we need to set the data model. Here we call the function
       * we wrote above that gives us the list of applications. Then we set
       * it on the list widget.
       * The list will now take items from the model and use the factory
       * to create as many listitems as it needs to show itself to the user.
       */
      model = create_application_list ();

      /* Create the list widget here.
       */
      list = sit_list_view_new (SIT_SELECTION_MODEL (sit_single_selection_new (model)), factory);

      /* We connect the activate signal here. It's the function we defined
       * above for launching the selected application.
       */
      g_signal_connect (list, "activate", G_CALLBACK (activate_cb), NULL);

      /* List widgets should always be contained in a SitScrolledWindow,
       * because otherwise they might get too large or they might not
       * be scrollable.
       */
      sw = sit_scrolled_window_new ();
      sit_window_set_child (SIT_WINDOW (window), sw);
      sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), list);
    }

  if (!sit_widget_get_visible (window))
    sit_widget_set_visible (window, TRUE);
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
