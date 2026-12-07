#include <string.h>
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

static const char *css =
".overlay-green {"
"  background-image: none;"
"  background-color: green;"
"}\n"
".overlay-white {"
"  background-image: none;"
"  background-color: white;"
"}\n"
".transparent-red {"
"  background-image: none;"
"  background-color: rgba(255, 0, 0, 0.8);"
"}\n"
".transparent-green {"
"  background-image: none;"
"  background-color: rgba(0, 255, 0, 0.8);"
"}\n"
".transparent-blue {"
"  background-image: none;"
"  background-color: rgba(0, 0, 255, 0.8);"
"}\n"
".transparent-purple {"
"  background-image: none;"
"  background-color: rgba(255, 0, 255, 0.8);"
"}\n"
;


/* test that margins and non-zero allocation x/y
 * of the main widget are handled correctly
 */
static SitWidget *
test_nonzerox (void)
{
  SitWidget *win;
  SitWidget *grid;
  SitWidget *overlay;
  SitWidget *text;
  SitWidget *child;

  win = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (win), "Non-zero X");

  grid = sit_grid_new ();
  sit_widget_set_margin_start (grid, 5);
  sit_widget_set_margin_end (grid, 5);
  sit_widget_set_margin_top (grid, 5);
  sit_widget_set_margin_bottom (grid, 5);

  sit_window_set_child (SIT_WINDOW (win), grid);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Above"), 1, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Below"), 1, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Left"), 0, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Right"), 2, 1, 1, 1);

  overlay = sit_overlay_new ();
  sit_grid_attach (SIT_GRID (grid), overlay, 1, 1, 1, 1);

  text = sit_text_view_new ();
  sit_widget_set_size_request (text, 200, 200);
  sit_widget_set_hexpand (text, TRUE);
  sit_widget_set_vexpand (text, TRUE);
  sit_overlay_set_child (SIT_OVERLAY (overlay), text);

  child = sit_label_new ("I'm the overlay");
  sit_widget_set_halign (child, SIT_ALIGN_START);
  sit_widget_set_valign (child, SIT_ALIGN_START);
  sit_widget_set_margin_start (child, 3);
  sit_widget_set_margin_end (child, 3);
  sit_widget_set_margin_top (child, 3);
  sit_widget_set_margin_bottom (child, 3);

  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);

  child = sit_label_new ("No, I'm the overlay");
  sit_widget_set_halign (child, SIT_ALIGN_END);
  sit_widget_set_valign (child, SIT_ALIGN_END);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);
  sit_widget_set_margin_start (child, 3);
  sit_widget_set_margin_end (child, 3);
  sit_widget_set_margin_top (child, 3);
  sit_widget_set_margin_bottom (child, 3);

  return win;
}

static gboolean
get_child_position (SitOverlay    *overlay,
                    SitWidget     *widget,
                    SitAllocation *alloc,
                    SitWidget     *relative)
{
  SitRequisition req;
  SitWidget *child;
  SitAllocation main_alloc;
  double x, y;

  child = sit_overlay_get_child (SIT_OVERLAY (overlay));

  sit_widget_translate_coordinates (relative, child, 0, 0, &x, &y);
  main_alloc.x = x;
  main_alloc.y = y;
  main_alloc.width = sit_widget_get_allocated_width (relative);
  main_alloc.height = sit_widget_get_allocated_height (relative);

  sit_widget_get_preferred_size (widget, NULL, &req);

  alloc->x = main_alloc.x;
  alloc->width = MIN (main_alloc.width, req.width);
  if (sit_widget_get_halign (widget) == SIT_ALIGN_END)
    alloc->x += main_alloc.width - req.width;

  alloc->y = main_alloc.y;
  alloc->height = MIN (main_alloc.height, req.height);
  if (sit_widget_get_valign (widget) == SIT_ALIGN_END)
    alloc->y += main_alloc.height - req.height;

  return TRUE;
}

/* test custom positioning */
static SitWidget *
test_relative (void)
{
  SitWidget *win;
  SitWidget *grid;
  SitWidget *overlay;
  SitWidget *text;
  SitWidget *child;

  win = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (win), "Custom positioning");

  overlay = sit_overlay_new ();
  sit_window_set_child (SIT_WINDOW (win), overlay);

  grid = sit_grid_new ();
  sit_overlay_set_child (SIT_OVERLAY (overlay), grid);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Above"), 1, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Below"), 1, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Left"), 0, 1, 1, 1);
  sit_grid_attach (SIT_GRID (grid), sit_label_new ("Right"), 2, 1, 1, 1);

  text = sit_text_view_new ();
  sit_widget_set_size_request (text, 200, 200);
  sit_widget_set_margin_start (text, 5);
  sit_widget_set_margin_end (text, 5);
  sit_widget_set_margin_top (text, 5);
  sit_widget_set_margin_bottom (text, 5);
  sit_widget_set_hexpand (text, TRUE);
  sit_widget_set_vexpand (text, TRUE);
  sit_grid_attach (SIT_GRID (grid), text, 1, 1, 1, 1);
  g_signal_connect (overlay, "get-child-position",
                    G_CALLBACK (get_child_position), text);

  child = sit_label_new ("Top left overlay");
  sit_widget_set_halign (child, SIT_ALIGN_START);
  sit_widget_set_valign (child, SIT_ALIGN_START);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);
  sit_widget_set_margin_start (child, 1);
  sit_widget_set_margin_end (child, 1);
  sit_widget_set_margin_top (child, 1);
  sit_widget_set_margin_bottom (child, 1);

  child = sit_label_new ("Bottom right overlay");
  sit_widget_set_halign (child, SIT_ALIGN_END);
  sit_widget_set_valign (child, SIT_ALIGN_END);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);
  sit_widget_set_margin_start (child, 1);
  sit_widget_set_margin_end (child, 1);
  sit_widget_set_margin_top (child, 1);
  sit_widget_set_margin_bottom (child, 1);

  return win;
}

/* test SIT_ALIGN_FILL handling */
static SitWidget *
test_fullwidth (void)
{
  SitWidget *win;
  SitWidget *overlay;
  SitWidget *text;
  SitWidget *child;

  win = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (win), "Full-width");

  overlay = sit_overlay_new ();
  sit_window_set_child (SIT_WINDOW (win), overlay);

  text = sit_text_view_new ();
  sit_widget_set_size_request (text, 200, 200);
  sit_widget_set_hexpand (text, TRUE);
  sit_widget_set_vexpand (text, TRUE);
  sit_overlay_set_child (SIT_OVERLAY (overlay), text);

  child = sit_label_new ("Fullwidth top overlay");
  sit_widget_set_halign (child, SIT_ALIGN_FILL);
  sit_widget_set_valign (child, SIT_ALIGN_START);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);
  sit_widget_set_margin_start (child, 4);
  sit_widget_set_margin_end (child, 4);
  sit_widget_set_margin_top (child, 4);
  sit_widget_set_margin_bottom (child, 4);

  return win;
}

/* test that scrolling works as expected */
static SitWidget *
test_scrolling (void)
{
  SitWidget *win;
  SitWidget *overlay;
  SitWidget *sw;
  SitWidget *text;
  SitWidget *child;
  SitTextBuffer *buffer;
  char *contents;
  gsize len;

  win = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (win), "Scrolling");

  overlay = sit_overlay_new ();
  sit_window_set_child (SIT_WINDOW (win), overlay);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_min_content_width (SIT_SCROLLED_WINDOW (sw), 200);
  sit_scrolled_window_set_min_content_height (SIT_SCROLLED_WINDOW (sw), 200);
  sit_overlay_set_child (SIT_OVERLAY (overlay), sw);

  text = sit_text_view_new ();
  buffer = sit_text_buffer_new (NULL);
  if (!g_file_get_contents ("testoverlay.c", &contents, &len, NULL))
    {
      contents = g_strdup ("Text should go here...");
      len = strlen (contents);
    }
  sit_text_buffer_set_text (buffer, contents, len);
  g_free (contents);
  sit_text_view_set_buffer (SIT_TEXT_VIEW (text), buffer);

  sit_widget_set_hexpand (text, TRUE);
  sit_widget_set_vexpand (text, TRUE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), text);

  child = sit_label_new ("This should be visible");
  sit_widget_set_halign (child, SIT_ALIGN_CENTER);
  sit_widget_set_valign (child, SIT_ALIGN_END);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);
  sit_widget_set_margin_start (child, 4);
  sit_widget_set_margin_end (child, 4);
  sit_widget_set_margin_top (child, 4);
  sit_widget_set_margin_bottom (child, 4);

  return win;
}

static const char *buffer =
"<interface>"
"  <object class='SitWindow' id='window'>"
"    <property name='title'>SitBuilder support</property>"
"    <child>"
"      <object class='SitOverlay' id='overlay'>"
"        <child type='overlay'>"
"          <object class='SitLabel' id='overlay-child'>"
"            <property name='label'>Witty remark goes here</property>"
"            <property name='halign'>end</property>"
"            <property name='valign'>end</property>"
"            <property name='margin-top'>4</property>"
"            <property name='margin-bottom'>4</property>"
"            <property name='margin-start'>4</property>"
"            <property name='margin-end'>4</property>"
"          </object>"
"        </child>"
"        <child>"
"          <object class='SitGrid' id='grid'>"
"            <child>"
"              <object class='SitLabel' id='left'>"
"                <property name='label'>Left</property>"
"                <layout>"
"                  <property name='column'>0</property>"
"                  <property name='row'>0</property>"
"                </layout>"
"              </object>"
"            </child>"
"            <child>"
"              <object class='SitLabel' id='right'>"
"                <property name='label'>Right</property>"
"                <layout>"
"                  <property name='column'>2</property>"
"                  <property name='row'>0</property>"
"                </layout>"
"              </object>"
"            </child>"
"            <child>"
"              <object class='SitTextView' id='text'>"
"                 <property name='width-request'>200</property>"
"                 <property name='height-request'>200</property>"
"                 <property name='hexpand'>True</property>"
"                 <property name='vexpand'>True</property>"
"                <layout>"
"                  <property name='column'>1</property>"
"                  <property name='row'>0</property>"
"                </layout>"
"              </object>"
"            </child>"
"          </object>"
"        </child>"
"      </object>"
"    </child>"
"  </object>"
"</interface>";

/* test that overlays can be constructed with SitBuilder */
static SitWidget *
test_builder (void)
{
  SitBuilder *builder;
  SitWidget *win;
  GError *error;

  builder = sit_builder_new ();

  error = NULL;
  if (!sit_builder_add_from_string (builder, buffer, -1, &error))
    {
      g_warning ("%s", error->message);
      g_error_free (error);
      return NULL;
    }

  win = (SitWidget *)sit_builder_get_object (builder, "window");
  g_object_ref (win);

  g_object_unref (builder);

  return win;
}

static void
on_enter (SitEventController *controller,
          double              x,
          double              y,
          SitWidget          *overlay)
{
  SitWidget *child = sit_event_controller_get_widget (controller);

  if (sit_widget_get_halign (child) == SIT_ALIGN_START)
    sit_widget_set_halign (child, SIT_ALIGN_END);
  else
    sit_widget_set_halign (child, SIT_ALIGN_START);

  sit_widget_queue_resize (overlay);
}

static SitWidget *
test_chase (void)
{
  SitWidget *win;
  SitWidget *overlay;
  SitWidget *sw;
  SitWidget *text;
  SitWidget *child;
  SitTextBuffer *text_buffer;
  char *contents;
  gsize len;
  SitEventController *controller;

  win = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (win), "Chase");

  overlay = sit_overlay_new ();
  sit_window_set_child (SIT_WINDOW (win), overlay);

  sw = sit_scrolled_window_new ();
  sit_scrolled_window_set_min_content_width (SIT_SCROLLED_WINDOW (sw), 200);
  sit_scrolled_window_set_min_content_height (SIT_SCROLLED_WINDOW (sw), 200);
  sit_overlay_set_child (SIT_OVERLAY (overlay), sw);

  text = sit_text_view_new ();
  text_buffer = sit_text_buffer_new (NULL);
  if (!g_file_get_contents ("testoverlay.c", &contents, &len, NULL))
    {
      contents = g_strdup ("Text should go here...");
      len = strlen (contents);
    }
  sit_text_buffer_set_text (text_buffer, contents, len);
  g_free (contents);
  sit_text_view_set_buffer (SIT_TEXT_VIEW (text), text_buffer);

  sit_widget_set_hexpand (text, TRUE);
  sit_widget_set_vexpand (text, TRUE);
  sit_scrolled_window_set_child (SIT_SCROLLED_WINDOW (sw), text);

  child = sit_label_new ("Try to enter");
  sit_widget_set_halign (child, SIT_ALIGN_START);
  sit_widget_set_valign (child, SIT_ALIGN_END);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);
  sit_widget_set_margin_start (child, 4);
  sit_widget_set_margin_end (child, 4);
  sit_widget_set_margin_top (child, 4);
  sit_widget_set_margin_bottom (child, 4);

  controller = sit_event_controller_motion_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (on_enter), overlay);
  sit_widget_add_controller (child, controller);

  return win;
}

static SitWidget *
test_stacking (void)
{
  SitWidget *win;
  SitWidget *overlay;
  SitWidget *main_child;
  SitWidget *label;
  SitWidget *child;
  SitWidget *grid;
  SitWidget *check1;
  SitWidget *check2;

  win = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (win), "Stacking");

  grid = sit_grid_new ();
  overlay = sit_overlay_new ();
  main_child = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_add_css_class (main_child, "overlay-green");
  sit_widget_set_hexpand (main_child, TRUE);
  sit_widget_set_vexpand (main_child, TRUE);
  label = sit_label_new ("Main child");
  child = sit_label_new ("Overlay");
  sit_widget_set_halign (child, SIT_ALIGN_END);
  sit_widget_set_valign (child, SIT_ALIGN_END);

  check1 = sit_check_button_new_with_label ("Show main");
  g_object_bind_property (main_child, "visible", check1, "active", G_BINDING_BIDIRECTIONAL);

  check2 = sit_check_button_new_with_label ("Show overlay");
  g_object_bind_property (child, "visible", check2, "active", G_BINDING_BIDIRECTIONAL);
  sit_box_append (SIT_BOX (main_child), label);
  sit_overlay_set_child (SIT_OVERLAY (overlay), main_child);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), child);
  sit_grid_attach (SIT_GRID (grid), overlay, 1, 0, 1, 3);
  sit_window_set_child (SIT_WINDOW (win), grid);

  sit_grid_attach (SIT_GRID (grid), check1, 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), check2, 0, 1, 1, 1);
  child = sit_label_new ("");
  sit_widget_set_vexpand (child, TRUE);
  sit_grid_attach (SIT_GRID (grid), child, 0, 2, 1, 1);

  return win;
}

static SitWidget *
test_input_stacking (void)
{
  SitWidget *win;
  SitWidget *overlay;
  SitWidget *label, *entry;
  SitWidget *grid;
  SitWidget *button;
  SitWidget *vbox;
  int i,j;

  win = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (win), "Input Stacking");

  overlay = sit_overlay_new ();
  grid = sit_grid_new ();
  sit_overlay_set_child (SIT_OVERLAY (overlay), grid);

  for (j = 0; j < 5; j++)
    {
      for (i = 0; i < 5; i++)
	{
	  button = sit_button_new_with_label ("     ");
	  sit_widget_set_hexpand (button, TRUE);
	  sit_widget_set_vexpand (button, TRUE);
	  sit_grid_attach (SIT_GRID (grid), button, i, j, 1, 1);
	}
    }

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 10);
  sit_overlay_add_overlay (SIT_OVERLAY (overlay), vbox);
  sit_widget_set_can_target (vbox, FALSE);
  sit_widget_set_halign (vbox, SIT_ALIGN_CENTER);
  sit_widget_set_valign (vbox, SIT_ALIGN_CENTER);

  label = sit_label_new ("This is some overlaid text\n"
			 "It does not get input\n"
			 "But the entry does");
  sit_widget_set_margin_top (label, 8);
  sit_widget_set_margin_bottom (label, 8);
  sit_box_append (SIT_BOX (vbox), label);

  entry = sit_entry_new ();
  sit_widget_set_margin_top (entry, 8);
  sit_widget_set_margin_bottom (entry, 8);
  sit_box_append (SIT_BOX (vbox), entry);


  sit_window_set_child (SIT_WINDOW (win), overlay);

  return win;
}

int
main (int argc, char *argv[])
{
  SitWidget *win1;
  SitWidget *win2;
  SitWidget *win3;
  SitWidget *win4;
  SitWidget *win5;
  SitWidget *win6;
  SitWidget *win7;
  SitWidget *win8;
  SitCssProvider *css_provider;

  sit_init ();

  if (g_getenv ("RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  css_provider = sit_css_provider_new ();
  sit_css_provider_load_from_data (css_provider, css, -1);
  sit_style_context_add_provider_for_display (gdk_display_get_default (),
                                              SIT_STYLE_PROVIDER (css_provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  win1 = test_nonzerox ();
  sit_window_present (SIT_WINDOW (win1));

  win2 = test_relative ();
  sit_window_present (SIT_WINDOW (win2));

  win3 = test_fullwidth ();
  sit_window_present (SIT_WINDOW (win3));

  win4 = test_scrolling ();
  sit_window_present (SIT_WINDOW (win4));

  win5 = test_builder ();
  sit_window_present (SIT_WINDOW (win5));

  win6 = test_chase ();
  sit_window_present (SIT_WINDOW (win6));

  win7 = test_stacking ();
  sit_window_present (SIT_WINDOW (win7));

  win8 = test_input_stacking ();
  sit_window_present (SIT_WINDOW (win8));

  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
