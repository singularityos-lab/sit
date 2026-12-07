#include <sit/sit.h>
#include <glib/gstdio.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static void
show_message_dialog1 (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = SIT_WIDGET (sit_message_dialog_new (parent,
                                               SIT_DIALOG_MODAL|
                                               SIT_DIALOG_DESTROY_WITH_PARENT|
                                               SIT_DIALOG_USE_HEADER_BAR,
                                               SIT_MESSAGE_INFO,
                                               SIT_BUTTONS_OK,
                                               "Oops! Something went wrong."));
  sit_message_dialog_format_secondary_text (SIT_MESSAGE_DIALOG (dialog),
                                            "Unhandled error message: SSH program unexpectedly exited");

  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_message_dialog1a (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = SIT_WIDGET (sit_message_dialog_new (parent,
                                               SIT_DIALOG_MODAL|
                                               SIT_DIALOG_DESTROY_WITH_PARENT|
                                               SIT_DIALOG_USE_HEADER_BAR,
                                               SIT_MESSAGE_INFO,
                                               SIT_BUTTONS_OK,
                                               "The system network services are not compatible with this version."));

  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_message_dialog2 (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = SIT_WIDGET (sit_message_dialog_new (parent,
                                               SIT_DIALOG_MODAL|
                                               SIT_DIALOG_DESTROY_WITH_PARENT|
                                               SIT_DIALOG_USE_HEADER_BAR,
                                               SIT_MESSAGE_INFO,
                                               SIT_BUTTONS_NONE,
                                               "Empty all items from Wastebasket?"));
  sit_message_dialog_format_secondary_text (SIT_MESSAGE_DIALOG (dialog),
                                            "All items in the Wastebasket will be permanently deleted");
  sit_dialog_add_buttons (SIT_DIALOG (dialog), 
                          "Cancel", SIT_RESPONSE_CANCEL,
                          "Empty Wastebasket", SIT_RESPONSE_OK,
                          NULL);  

  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_color_chooser (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = sit_color_chooser_dialog_new ("Builtin", parent);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_color_chooser_generic (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = g_object_new (SIT_TYPE_COLOR_CHOOSER_DIALOG,
                         "title", "Generic Builtin",
                         "transient-for", parent,
                         NULL);

  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
add_content (SitWidget *dialog)
{
  SitWidget *label;

  label = sit_label_new ("content");
  sit_widget_set_margin_start (label, 50);
  sit_widget_set_margin_end (label, 50);
  sit_widget_set_margin_top (label, 50);
  sit_widget_set_margin_bottom (label, 50);
  sit_widget_set_hexpand (label, TRUE);
  sit_widget_set_vexpand (label, TRUE);

  sit_box_append (SIT_BOX (sit_dialog_get_content_area (SIT_DIALOG (dialog))), label);
}

static void
add_buttons (SitWidget *dialog)
{
  sit_dialog_add_button (SIT_DIALOG (dialog), "Done", SIT_RESPONSE_OK);
  sit_dialog_set_default_response (SIT_DIALOG (dialog), SIT_RESPONSE_OK);
}

static void
show_dialog (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = sit_dialog_new_with_buttons ("Simple", parent, 
					SIT_DIALOG_MODAL|SIT_DIALOG_DESTROY_WITH_PARENT,
				        "Close", SIT_RESPONSE_CLOSE,
                                        NULL);

  add_content (dialog);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_dialog_with_header (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = sit_dialog_new_with_buttons ("With Header", parent, 
					SIT_DIALOG_MODAL|SIT_DIALOG_DESTROY_WITH_PARENT|SIT_DIALOG_USE_HEADER_BAR,
				        "Close", SIT_RESPONSE_CLOSE,
                                        NULL);

  add_content (dialog);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_dialog_with_buttons (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = sit_dialog_new_with_buttons ("With Buttons", parent, 
					SIT_DIALOG_MODAL|SIT_DIALOG_DESTROY_WITH_PARENT,
				        "Close", SIT_RESPONSE_CLOSE,
				        "Frob", 25,
                                        NULL);

  add_content (dialog);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_dialog_with_header_buttons (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = sit_dialog_new_with_buttons ("Header & Buttons", parent, 
					SIT_DIALOG_MODAL|SIT_DIALOG_DESTROY_WITH_PARENT|SIT_DIALOG_USE_HEADER_BAR,
				        "Close", SIT_RESPONSE_CLOSE,
				        "Frob", 25,
                                        NULL);

  add_content (dialog);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_dialog_with_header_buttons2 (SitWindow *parent)
{
  SitBuilder *builder;
  SitWidget *dialog;

  builder = sit_builder_new_from_file ("dialog.ui");
  dialog = (SitWidget *)sit_builder_get_object (builder, "dialog");
  g_object_unref (builder);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

typedef struct {
  SitDialog parent;
} MyDialog;

typedef struct {
  SitDialogClass parent_class;
} MyDialogClass;

static GType my_dialog_get_type (void);
G_DEFINE_TYPE (MyDialog, my_dialog, SIT_TYPE_DIALOG);

static void
my_dialog_init (MyDialog *dialog)
{
  sit_widget_init_template (SIT_WIDGET (dialog));
}

static void
my_dialog_class_init (MyDialogClass *class)
{
  char *buffer;
  gsize size;
  GBytes *bytes;

  if (!g_file_get_contents ("mydialog.ui", &buffer, &size, NULL))
    g_error ("Template file mydialog.ui not found");

  bytes = g_bytes_new_static (buffer, size);
  sit_widget_class_set_template (SIT_WIDGET_CLASS (class), bytes);
  g_bytes_unref (bytes);
}

static void
show_dialog_from_template (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = g_object_new (my_dialog_get_type (),
                         "title", "Template",
                         "transient-for", parent,
                         NULL);

  add_content (dialog);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

static void
show_dialog_flex_template (SitWindow *parent)
{
  SitWidget *dialog;
  gboolean use_header;

  g_object_get (sit_settings_get_default (),
                "gtk-dialogs-use-header", &use_header,
                NULL);
  dialog = g_object_new (my_dialog_get_type (),
                         "title", "Flexible Template",
                         "transient-for", parent,
                         "use-header-bar", use_header,
                         NULL);

  add_content (dialog);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

typedef struct {
  SitDialog parent;

  SitWidget *content;
} MyDialog2;

typedef struct {
  SitDialogClass parent_class;
} MyDialog2Class;

static GType my_dialog2_get_type (void);
G_DEFINE_TYPE (MyDialog2, my_dialog2, SIT_TYPE_DIALOG);

static void
my_dialog2_init (MyDialog2 *dialog)
{
  sit_widget_init_template (SIT_WIDGET (dialog));
}

static void
my_dialog2_class_init (MyDialog2Class *class)
{
  char *buffer;
  gsize size;
  GBytes *bytes;

  if (!g_file_get_contents ("mydialog2.ui", &buffer, &size, NULL))
    g_error ("Template file mydialog2.ui not found");

  bytes = g_bytes_new_static (buffer, size);
  sit_widget_class_set_template (SIT_WIDGET_CLASS (class), bytes);
  g_bytes_unref (bytes);

  sit_widget_class_bind_template_child (SIT_WIDGET_CLASS (class), MyDialog2, content);
}

static void
show_dialog_from_template_with_header (SitWindow *parent)
{
  SitWidget *dialog;

  dialog = g_object_new (my_dialog2_get_type (),
                         "transient-for", parent,
                         "use-header-bar", TRUE,
                         NULL);

  add_buttons (dialog);
  add_content (dialog);
  sit_window_present (SIT_WINDOW (dialog));
  g_signal_connect (dialog, "response", G_CALLBACK (sit_window_destroy), NULL);
}

int
main (int argc, char *argv[])
{
  SitWidget *window;
  SitWidget *vbox;
  SitWidget *box;
  SitWidget *button;

#ifdef SIT_SRCDIR
  g_chdir (SIT_SRCDIR);
#endif

  sit_init ();

  window = sit_window_new ();
  sit_window_set_default_size (SIT_WINDOW (window), 600, 400);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 5);
  sit_widget_set_halign (vbox, SIT_ALIGN_FILL);
  sit_widget_set_valign (vbox, SIT_ALIGN_CENTER);
  sit_window_set_child (SIT_WINDOW (window), vbox);
  
  box = sit_flow_box_new ();
  sit_flow_box_set_selection_mode (SIT_FLOW_BOX (box), SIT_SELECTION_NONE);
  sit_widget_set_hexpand (box, TRUE);
  sit_box_append (SIT_BOX (vbox), box);

  button = sit_button_new_with_label ("Message dialog");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_message_dialog1), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Message with icon");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_message_dialog1a), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Confirmation dialog");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_message_dialog2), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Builtin");
  button = sit_button_new_with_label ("Builtin");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_color_chooser), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Generic Builtin");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_color_chooser_generic), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Simple");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_dialog), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("With Header");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_dialog_with_header), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("With Buttons");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_dialog_with_buttons), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Header & Buttons");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_dialog_with_header_buttons), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Header & Buttons & Builder");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_dialog_with_header_buttons2), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Template");
  button = sit_button_new_with_label ("Template");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_dialog_from_template), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Template With Header");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_dialog_from_template_with_header), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_button_new_with_label ("Flexible Template");
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (show_dialog_flex_template), window);
  sit_flow_box_insert (SIT_FLOW_BOX (box), button, -1);

  button = sit_check_button_new_with_label ("Dialogs have headers");
  g_object_bind_property (sit_settings_get_default (), "gtk-dialogs-use-header",
                          button, "active",
                          G_BINDING_BIDIRECTIONAL|G_BINDING_SYNC_CREATE);
  sit_widget_set_halign (button, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (vbox), button);

  button = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (button));
  sit_widget_set_halign (button, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (vbox), button);

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);
  
  return 0;
}

