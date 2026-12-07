
#include<sit/sit.h>

/*#define COLOR " #0f0;"*/
#define COLOR " red;"

static const char *css =
" window { background-color: white; }\n"
".one {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  box-shadow: -10px -20px 5px 40px" COLOR
"}"
".two {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  box-shadow: -10px -20px 0px 40px" COLOR
"}"
".three {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border-radius: 0px;"
"  box-shadow: 0px 0px 10px 20px" COLOR
"}"
".four {"
"  all: unset;"
"  min-width: 100px;"
"  min-height: 100px;"
"  box-shadow: 10px 20px 5px 40px" COLOR
"  border-radius: 30px; "
"  margin-right: 50px;"
"}"
".five {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border-radius: 30px; "
"  box-shadow: 10px 20px 0px 40px" COLOR
"}"
/* This is the default CSD drop shadow from (current) Adwaita */
".b1 {"
"  all: unset;"
"  min-width: 100px;"
"  min-height: 100px;"
"  border-radius: 7px 7px 0px 0px;"
"  box-shadow: 0px 0px 9px 0px rgba(0, 0, 0, 0.5);"
"}"
#if 0
".b2 {"
"  all: unset;"
"  min-width: 100px;"
"  min-height:100px;"
"  border-radius: 7px 7px 0 0;"
"  box-shadow: 0 0 0 30px green;"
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
#endif
""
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
  sit_style_context_add_provider_for_display (gdk_display_get_default (),
                                              SIT_STYLE_PROVIDER (provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  window = sit_window_new ();
  sit_window_set_decorated (SIT_WINDOW (window), FALSE);
  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 120);
  top = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 120);
  bottom = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 120);
  sit_widget_set_margin_start (box, 120);
  sit_widget_set_margin_end (box, 120);
  sit_widget_set_margin_top (box, 120);
  sit_widget_set_margin_bottom (box, 120);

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
  sit_widget_set_opacity (w, 0.7);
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

  /*w = sit_button_new ();*/
  /*sit_widget_set_valign (w, SIT_ALIGN_CENTER);*/
  /*sit_widget_add_css_class (w, "b2");*/
  /*sit_box_append (SIT_BOX (bottom), w);*/

  /*w = sit_button_new ();*/
  /*sit_widget_set_valign (w, SIT_ALIGN_CENTER);*/
  /*sit_widget_add_css_class (w, "b3");*/
  /*sit_box_append (SIT_BOX (bottom), w);*/

  /*w = sit_button_new ();*/
  /*sit_widget_set_valign (w, SIT_ALIGN_CENTER);*/
  /*sit_widget_add_css_class (w, "b4");*/
  /*sit_box_append (SIT_BOX (bottom), w);*/

  sit_box_append (SIT_BOX (box), top);
  sit_box_append (SIT_BOX (box), bottom);
  sit_window_set_child (SIT_WINDOW (window), box);
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);
}
