
#include<sit/sit.h>

static const char *css =
".one {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"   border-left:   50px solid #0f0;"
"   border-top:    10px solid red;"
"   border-bottom: 50px solid teal;"
"   border-right:  100px solid pink;"
"   border-radius: 100px;"
"}"
".two {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"   border-left:   50px solid #0f0;"
"   border-top:    10px solid red;"
"   border-bottom: 50px solid teal;"
"   border-right:  100px solid pink;"
"   border-radius: 50%;"
"}"
".three {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"   border-left:   50px solid #0f0;"
"   border-top:    10px solid red;"
"   border-bottom: 50px solid teal;"
"   border-right:  100px solid pink;"
"   border-radius: 0px;"
"}"
".four {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border: 10px solid black;"
"  border-radius: 999px;"
"}"
".five {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border: 30px solid black;"
"  border-radius: 0px;"
"}"
".b1 {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border-top: 30px solid black;"
"  border-radius: 0px;"
"}"
".b2 {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border-bottom: 30px solid black;"
"  border-radius: 0px;"
"}"
".b3 {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border-right: 30px solid blue;"
"  border-radius: 40px;"
"}"
".b4 {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border-bottom: 30px solid blue;"
"  border-radius: 40px;"
"}"
;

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
  SitWidget *box;
  SitWidget *top;
  SitWidget *bottom;
  SitWidget *w;
  SitCssProvider *provider;
  gboolean done = FALSE;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider, css);
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  window = sit_window_new ();
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 40);
  top = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 40);
  bottom = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 40);
  sit_widget_set_margin_start (box, 40);
  sit_widget_set_margin_end (box, 40);
  sit_widget_set_margin_top (box, 40);
  sit_widget_set_margin_bottom (box, 40);

  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "one");
  sit_box_append (SIT_BOX (top), w);

  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "two");
  sit_box_append (SIT_BOX (top), w);

  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "three");
  sit_box_append (SIT_BOX (top), w);

  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "four");
  sit_box_append (SIT_BOX (top), w);

  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "five");
  sit_box_append (SIT_BOX (top), w);


  /* Bottom */
  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "b1");
  sit_box_append (SIT_BOX (bottom), w);

  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "b2");
  sit_box_append (SIT_BOX (bottom), w);

  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "b3");
  sit_box_append (SIT_BOX (bottom), w);

  w = sit_button_new ();
  sit_widget_set_valign (w, SIT_ALIGN_CENTER);
  sit_widget_add_css_class (w, "b4");
  sit_box_append (SIT_BOX (bottom), w);

  sit_box_append (SIT_BOX (box), top);
  sit_box_append (SIT_BOX (box), bottom);
  sit_window_set_child (SIT_WINDOW (window), box);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);
}
