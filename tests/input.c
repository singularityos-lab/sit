/* Demonstrates hooking up an input method context to a custom widget.
 */
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

G_DECLARE_FINAL_TYPE (DemoWidget, demo_widget, DEMO, WIDGET, SitWidget)

struct _DemoWidget
{
  SitWidget parent_instance;

  SitIMContext *im_context;
  PangoLayout *layout;
};

struct _DemoWidgetClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (DemoWidget, demo_widget, SIT_TYPE_WIDGET)

static void
commit_cb (SitIMContext *context,
           const char   *str,
           DemoWidget   *demo)
{
  pango_layout_set_text (demo->layout, str, -1);
  pango_layout_set_attributes (demo->layout, NULL);
  sit_widget_queue_draw (SIT_WIDGET (demo));
}

static void
preedit_changed_cb (SitIMContext *context,
                    DemoWidget   *demo)
{
  char *str;
  PangoAttrList *attrs;
  int cursor_pos;

  sit_im_context_get_preedit_string (context, &str, &attrs, &cursor_pos);
  pango_layout_set_text (demo->layout, str, -1);
  pango_layout_set_attributes (demo->layout, attrs);
  g_free (str);
  pango_attr_list_unref (attrs);

  sit_widget_queue_draw (SIT_WIDGET (demo));
}

static gboolean
key_pressed_cb (SitEventControllerKey *controller,
                guint                  keyval,
                guint                  keycode,
                SitModifierType        state,
                DemoWidget            *demo)
{
  if (keyval == SIT_KEY_BackSpace)
    {
      pango_layout_set_text (demo->layout, "", -1);
      pango_layout_set_attributes (demo->layout, NULL);
      sit_widget_queue_draw (SIT_WIDGET (demo));

      return TRUE;
    }

  return FALSE;
}

static void
demo_widget_init (DemoWidget *demo)
{
  SitEventController *controller;

  sit_widget_set_focusable (SIT_WIDGET (demo), TRUE);

  demo->layout = sit_widget_create_pango_layout (SIT_WIDGET (demo), "");

  demo->im_context = sit_im_multicontext_new ();

  g_signal_connect (demo->im_context, "commit", G_CALLBACK (commit_cb), demo);
  g_signal_connect (demo->im_context, "preedit-changed", G_CALLBACK (preedit_changed_cb), demo);

  controller = sit_event_controller_key_new ();
  sit_event_controller_key_set_im_context (SIT_EVENT_CONTROLLER_KEY (controller),
                                           demo->im_context);

  g_signal_connect (controller, "key-pressed", G_CALLBACK (key_pressed_cb), demo);

  sit_widget_add_controller (SIT_WIDGET (demo), controller);
}

static void
demo_widget_dispose (GObject *object)
{
  DemoWidget *demo = DEMO_WIDGET (object);

  g_clear_object (&demo->layout);
  g_clear_object (&demo->im_context);

  G_OBJECT_CLASS (demo_widget_parent_class)->dispose (object);
}

static void
demo_widget_snapshot (SitWidget   *widget,
                      SitSnapshot *snapshot)
{
  DemoWidget *demo = DEMO_WIDGET (widget);

  sit_snapshot_render_layout (snapshot,
                              sit_widget_get_style_context (widget),
                              0, 0,
                              demo->layout);
}

static void
demo_widget_class_init (DemoWidgetClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = demo_widget_dispose;

  widget_class->snapshot = demo_widget_snapshot;
}

static SitWidget *
demo_widget_new (void)
{
  return g_object_new (demo_widget_get_type (), NULL);
}

int
main (int argc, char *argv[])
{
  SitWindow *window;
  SitWidget *demo;

  sit_init ();

  window = SIT_WINDOW (sit_window_new ());

  demo = demo_widget_new ();

  sit_window_set_child (window, demo);

  sit_window_present (window);

  sit_widget_grab_focus (demo);

  while (g_list_model_get_n_items (sit_window_get_toplevels ()) > 0)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
