#include "sitcssprovider.h"
#include <sit/sit.h>

static SitRequisition size;
static gint64 start_time;
static gboolean stop_update_size;

// Animated paintable for testing content-invalidating drag surfaces.
#define SIT_TYPE_ANIMATED_ICON (sit_animated_icon_get_type ())
G_DECLARE_FINAL_TYPE (SitAnimatedIcon, sit_animated_icon, SIT, ANIMATED_ICON, GObject)

struct _SitAnimatedIcon
{
  GObject parent_instance;
};

struct _SitAnimatedIconClass
{
  GObjectClass parent_class;
};

static void
sit_animated_icon_snapshot (SitPaintable *paintable,
                            SitSnapshotBase  *snapshot,
                            double        width,
                            double        height)
{
  gint64 now = g_get_monotonic_time ();
  float t;

  t = fmodf ((now - start_time) / (float) G_TIME_SPAN_SECOND, 1);
  if (t >= 0.5)
    t = 1 - t;

  sit_snapshot_append_color (snapshot,
                             &(SitRGBA) { 0, t + 0.5, 0, 1 },
                             &GRAPHENE_RECT_INIT (0, 0, width, height));
}

static void
sit_animated_icon_paintable_init (SitPaintableInterface *iface)
{
  iface->snapshot = sit_animated_icon_snapshot;
}

G_DEFINE_TYPE_WITH_CODE (SitAnimatedIcon, sit_animated_icon, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_PAINTABLE,
                                                sit_animated_icon_paintable_init))

static void
sit_animated_icon_class_init (SitAnimatedIconClass *klass)
{
}

static void
sit_animated_icon_init (SitAnimatedIcon *nuclear)
{
}

static gboolean
update_size (SitWidget *widget, SitFrameClock *clock, gpointer data)
{
  SitDragOperation *drag = data;
  gint64 now = g_get_monotonic_time ();
  float t;
  int width, height;

  if (stop_update_size)
    return G_SOURCE_REMOVE;

  t = fmodf ((now - start_time) / (float) G_TIME_SPAN_SECOND, 1);
  if (t >= 0.5)
    t = 1 - t;

  width = size.width + t * 300;
  height = size.height + t * 150;

  sit_widget_set_size_request (widget, width, height);
  sit_drag_operation_set_hotspot (drag, width / 2, height / 2);

  return G_SOURCE_CONTINUE;
}

static void
drag_begin (SitDragSource *source,
            SitDragOperation       *drag)
{
  SitWidget *widget;
  SitWidget *icon;

  icon = sit_drag_icon_get_for_drag (drag);

  widget = sit_label_new ("This Should Resize\n\nAnd Stay Centered");
  sit_widget_add_css_class (widget, "dnd");
  sit_widget_get_preferred_size (widget, NULL, &size);

  sit_drag_icon_set_child (SIT_DRAG_ICON (icon), widget);
  sit_widget_set_size_request (widget, size.width, size.height);
  sit_drag_operation_set_hotspot (drag, size.width / 2, size.height / 2);

  start_time = g_get_monotonic_time ();
  stop_update_size = FALSE;
  sit_widget_add_tick_callback (widget, update_size, drag, NULL);
}

static void
drag_end (SitDragSource *source,
          SitDragOperation       *drag,
          gboolean       delete_data,
          gboolean       data)
{
  stop_update_size = TRUE;
}

static gboolean
invalidate_contents (SitWidget *widget, SitFrameClock *clock, gpointer data)
{
  SitPaintable *paintable = data;
  sit_paintable_invalidate_contents (paintable);
  return G_SOURCE_CONTINUE;
}

static void
drag_begin_non_resizing (SitDragSource *source,
                         SitDragOperation       *drag)
{
  SitPaintable *paintable;
  SitWidget *widget;
  int width = 64, height = 32;

  paintable = SIT_PAINTABLE (g_object_new (SIT_TYPE_ANIMATED_ICON, NULL));
  sit_drag_icon_set_from_paintable (drag, paintable, width / 2, height / 2);

  widget = sit_drag_icon_get_child (SIT_DRAG_ICON (sit_drag_icon_get_for_drag (drag)));
  sit_widget_set_size_request (widget, width, height);
  sit_widget_add_tick_callback (widget, invalidate_contents, paintable, NULL);
}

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
  SitCssProvider *provider;
  SitWidget *window;
  SitWidget *box;
  SitWidget *label;
  SitDragSource *source;
  SitContentProvider *content;
  gboolean done = FALSE;

  sit_init ();

  provider = sit_css_provider_new ();
  sit_css_provider_load_from_string (provider,
                                     ".dnd {"
                                     "background-color: red;"
                                     "border-top: 10px solid rebeccapurple;"
                                     "}");
  sit_style_context_add_provider_for_display (sit_display_get_default (),
                                              SIT_STYLE_PROVIDER(provider),
                                              SIT_STYLE_PROVIDER_PRIORITY_APPLICATION);

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);

  // The resizing icon label.
  label = sit_label_new ("Drag Me (Resizing)");
  g_object_set (label,
                "margin-start", 64,
                "margin-end", 64,
                "margin-top", 64,
                "margin-bottom", 64,
                NULL);

  source = sit_drag_source_new ();
  content = sit_content_provider_new_typed (G_TYPE_STRING, "I'm data!");
  sit_drag_source_set_content (source, content);
  g_signal_connect (source, "drag-begin", G_CALLBACK (drag_begin), NULL);
  g_signal_connect (source, "drag-end", G_CALLBACK (drag_end), NULL);
  sit_widget_add_controller (label, SIT_EVENT_CONTROLLER (source));

  sit_box_append (SIT_BOX (box), label);

  // The non-resizing icon label.
  label = sit_label_new ("Drag Me (Non-Resizing)");
  g_object_set (label,
                "margin-start", 64,
                "margin-end", 64,
                "margin-top", 64,
                "margin-bottom", 64,
                NULL);

  source = sit_drag_source_new ();
  content = sit_content_provider_new_typed (G_TYPE_STRING, "I'm data!");
  sit_drag_source_set_content (source, content);
  g_signal_connect (source, "drag-begin", G_CALLBACK (drag_begin_non_resizing), NULL);
  sit_widget_add_controller (label, SIT_EVENT_CONTROLLER (source));

  sit_box_append (SIT_BOX (box), label);

  sit_window_set_child (SIT_WINDOW (window), box);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
