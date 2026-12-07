/* Path/Fill and Stroke
 *
 * This demo shows how to use GskPath to draw shapes that are (a bit)
 * more complex than a rounded rectangle.
 *
 * It also demonstrates printing to a stream with SitPrintDialog.
 *
 * Finally, it shows how to use SitPopoverBin to add a context menu
 * to a widget that does not have one.
 */

#include <glib/gi18n.h>
#include <sit/sit.h>
#include <cairo-pdf.h>

#include "paintable.h"

#define SIT_TYPE_LOGO_PAINTABLE (sit_logo_paintable_get_type ())
G_DECLARE_FINAL_TYPE (SitLogoPaintable, sit_logo_paintable, SIT, LOGO_PAINTABLE, GObject)

struct _SitLogoPaintable
{
  GObject parent_instance;

  int width;
  int height;
  GskPath *path[3];
  GdkRGBA color[3];

  GskPath *stroke_path;
  GskStroke *stroke1;
  GskStroke *stroke2;
  GdkRGBA stroke_color;
};

struct _SitLogoPaintableClass
{
  GObjectClass parent_class;
};

static int
sit_logo_paintable_get_intrinsic_width (GdkPaintable *paintable)
{
  SitLogoPaintable *self = SIT_LOGO_PAINTABLE (paintable);

  return self->width;
}

static int
sit_logo_paintable_get_intrinsic_height (GdkPaintable *paintable)
{
  SitLogoPaintable *self = SIT_LOGO_PAINTABLE (paintable);

  return self->height;
}

static void
sit_logo_paintable_snapshot (GdkPaintable *paintable,
                             GdkSnapshot  *snapshot,
                             double        width,
                             double        height)
{
  SitLogoPaintable *self = SIT_LOGO_PAINTABLE (paintable);

  for (unsigned int i = 0; i < 3; i++)
    {
      sit_snapshot_push_fill (snapshot, self->path[i], GSK_FILL_RULE_WINDING);
      sit_snapshot_append_color (snapshot,
                                 &self->color[i],
                                 &GRAPHENE_RECT_INIT (0, 0, width, height));
      sit_snapshot_pop (snapshot);
    }
  for (unsigned int i = 0; i < 3; i++)
    {
      sit_snapshot_push_stroke (snapshot, self->stroke_path, self->stroke1);
      sit_snapshot_append_color (snapshot,
                                 &self->stroke_color,
                                 &GRAPHENE_RECT_INIT (0, 0, width, height));
      sit_snapshot_pop (snapshot);
    }

  sit_snapshot_push_stroke (snapshot, self->stroke_path, self->stroke2);
  sit_snapshot_append_color (snapshot,
                             &self->stroke_color,
                             &GRAPHENE_RECT_INIT (0, 0, width, height));
  sit_snapshot_pop (snapshot);
}

static GdkPaintableFlags
sit_logo_paintable_get_flags (GdkPaintable *paintable)
{
  return GDK_PAINTABLE_STATIC_CONTENTS | GDK_PAINTABLE_STATIC_SIZE;
}

static void
sit_logo_paintable_paintable_init (GdkPaintableInterface *iface)
{
  iface->get_intrinsic_width = sit_logo_paintable_get_intrinsic_width;
  iface->get_intrinsic_height = sit_logo_paintable_get_intrinsic_height;
  iface->snapshot = sit_logo_paintable_snapshot;
  iface->get_flags = sit_logo_paintable_get_flags;
}

/* When defining the GType, we need to implement the GdkPaintable interface */
G_DEFINE_TYPE_WITH_CODE (SitLogoPaintable, sit_logo_paintable, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (GDK_TYPE_PAINTABLE,
                                                sit_logo_paintable_paintable_init))

static void
sit_logo_paintable_dispose (GObject *object)
{
  SitLogoPaintable *self = SIT_LOGO_PAINTABLE (object);

  for (unsigned int i = 0; i < 3; i++)
    gsk_path_unref (self->path[i]);

  gsk_path_unref (self->stroke_path);

  gsk_stroke_free (self->stroke1);
  gsk_stroke_free (self->stroke2);

  G_OBJECT_CLASS (sit_logo_paintable_parent_class)->dispose (object);
}

static void
sit_logo_paintable_class_init (SitLogoPaintableClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = sit_logo_paintable_dispose;
}

static void
sit_logo_paintable_init (SitLogoPaintable *self)
{
}

static GdkPaintable *
sit_logo_paintable_new (void)
{
  SitLogoPaintable *self;
  graphene_rect_t bounds, bounds2;

  self = g_object_new (SIT_TYPE_LOGO_PAINTABLE, NULL);

  /* Paths and colors extracted from gtk-logo.svg */
  self->path[0] = gsk_path_parse ("m3.12,66.17 -2.06,-51.46 32.93,24.7 v55.58 l-30.87,-28.82 z");
  self->path[1] = gsk_path_parse ("m34,95 49.4,-20.58 4.12,-51.46 -53.52,16.47 v55.58 z");
  self->path[2] = gsk_path_parse ("m1.06,14.71 32.93,24.7 53.52,-16.47 -36.75,-21.88 -49.7,13.65 z");

  gdk_rgba_parse (&self->color[0], "#e40000");
  gdk_rgba_parse (&self->color[1], "#7fe719");
  gdk_rgba_parse (&self->color[2], "#729fcf");

  self->stroke_path = gsk_path_parse ("m50.6,51.3 -47.3,14 z l33,23 z v-50");
  self->stroke1 = gsk_stroke_new (2.12);
  self->stroke2 = gsk_stroke_new (1.25);
  gdk_rgba_parse (&self->stroke_color, "#ffffff");

  gsk_path_get_stroke_bounds (self->path[0], self->stroke1, &bounds);
  gsk_path_get_stroke_bounds (self->path[1], self->stroke1, &bounds2);
  graphene_rect_union (&bounds, &bounds2, &bounds);
  gsk_path_get_stroke_bounds (self->path[2], self->stroke1, &bounds2);
  graphene_rect_union (&bounds, &bounds2, &bounds);
  gsk_path_get_stroke_bounds (self->stroke_path, self->stroke2, &bounds2);
  graphene_rect_union (&bounds, &bounds2, &bounds);

  self->width = bounds.origin.x + bounds.size.width;
  self->height = bounds.origin.y + bounds.size.height;

  return GDK_PAINTABLE (self);
}

static cairo_status_t
write_cairo (void                *closure,
             const unsigned char *data,
             unsigned int         length)
{
  GOutputStream *stream = closure;
  gsize written;
  GError *error = NULL;

  if (!g_output_stream_write_all (stream, data, length, &written, NULL, &error))
    {
      g_print ("Error writing pdf stream: %s\n", error->message);
      g_error_free (error);
      return CAIRO_STATUS_WRITE_ERROR;
    }

  return CAIRO_STATUS_SUCCESS;
}

static void
print_ready (GObject      *source,
             GAsyncResult *result,
             gpointer      data)
{
  SitPrintDialog *dialog = SIT_PRINT_DIALOG (source);
  GError *error = NULL;
  GOutputStream *stream;
  SitSnapshot *snapshot;
  GdkPaintable *paintable;
  GskRenderNode *node;
  cairo_surface_t *surface;
  cairo_t *cr;

  stream = sit_print_dialog_print_finish (dialog, result, &error);
  if (stream == NULL)
    {
      g_print ("Failed to get output stream: %s\n", error->message);
      g_error_free (error);
      return;
    }

  snapshot = sit_snapshot_new ();
  paintable = sit_picture_get_paintable (SIT_PICTURE (data));
  gdk_paintable_snapshot (paintable, snapshot, 100, 100);
  node = sit_snapshot_free_to_node (snapshot);

  surface = cairo_pdf_surface_create_for_stream (write_cairo, stream, 100, 100);
  cr = cairo_create (surface);

  gsk_render_node_draw (node, cr);

  cairo_destroy (cr);
  cairo_surface_destroy (surface);
  gsk_render_node_unref (node);

  if (!g_output_stream_close (stream, NULL, &error))
    {
      if (!g_error_matches (error, SIT_DIALOG_ERROR, SIT_DIALOG_ERROR_DISMISSED))
        g_print ("Error from close: %s\n", error->message);
      g_error_free (error);
    }

  g_object_unref (stream);
}

static void
print (SitWidget *picture)
{
  SitPrintDialog *dialog;

  dialog = sit_print_dialog_new ();

  sit_print_dialog_print (dialog,
                          SIT_WINDOW (sit_widget_get_root (picture)),
                          NULL,
                          NULL,
                          print_ready,
                          picture);

  g_object_unref (dialog);
}

static GMenuModel *
get_menu (void)
{
  GMenu *menu;
  GMenuItem *item;

  menu = g_menu_new ();
  item = g_menu_item_new ("Print", "widget.print");
  g_menu_append_item (menu, item);
  item = g_menu_item_new ("About", "app.about");
  g_menu_append_item (menu, item);
  g_object_unref (item);

  return G_MENU_MODEL (menu);
}

static void
activate_print (GSimpleAction *action,
                GVariant      *parameter,
                gpointer       user_data)
{
  print (SIT_WIDGET (user_data));
}

static GActionGroup *
get_actions (SitWidget *widget)
{
  GSimpleActionGroup *actions;
  GActionEntry entries[] = {
    { "print", activate_print, NULL, NULL, NULL, },
  };

  actions = g_simple_action_group_new ();
  g_action_map_add_action_entries (G_ACTION_MAP (actions),
                                   entries, G_N_ELEMENTS (entries),
                                   widget);

  return G_ACTION_GROUP (actions);
}

SitWidget *
do_path_fill (SitWidget *do_widget)
{
  static SitWidget *window = NULL;

  if (!window)
    {
      SitWidget *header, *button, *label;
      SitWidget *picture;
      GdkPaintable *paintable;
      SitWidget *bin;
      GMenuModel *menu;
      GActionGroup *actions;

      window = sit_window_new ();
      sit_window_set_resizable (SIT_WINDOW (window), FALSE);
      sit_window_set_default_size (SIT_WINDOW (window), 100, 100);
      sit_window_set_title (SIT_WINDOW (window), "Fill and Stroke");

      sit_window_set_application (SIT_WINDOW (window), SIT_APPLICATION (g_application_get_default ()));

      header = sit_header_bar_new ();
      button = sit_button_new_from_icon_name ("printer-symbolic");
      sit_header_bar_pack_start (SIT_HEADER_BAR (header), button);
      label = sit_label_new ("Fill and Stroke");
      sit_widget_add_css_class (label, "title");
      sit_header_bar_set_title_widget (SIT_HEADER_BAR (header), label);
      sit_window_set_titlebar (SIT_WINDOW (window), header);
      g_object_add_weak_pointer (G_OBJECT (window), (gpointer *)&window);

      paintable = sit_logo_paintable_new ();
      picture = sit_picture_new_for_paintable (paintable);
      sit_picture_set_content_fit (SIT_PICTURE (picture), SIT_CONTENT_FIT_CONTAIN);
      sit_picture_set_can_shrink (SIT_PICTURE (picture), FALSE);
      g_object_unref (paintable);

      bin = sit_popover_bin_new ();

      actions = get_actions (picture);
      sit_widget_insert_action_group (bin, "widget", actions);
      g_object_unref (actions);

      sit_popover_bin_set_child (SIT_POPOVER_BIN (bin), picture);

      menu = get_menu ();
      sit_popover_bin_set_menu_model (SIT_POPOVER_BIN (bin), menu);
      g_object_unref (menu);

      sit_popover_bin_set_handle_input (SIT_POPOVER_BIN (bin), TRUE);

      g_signal_connect_swapped (button, "clicked", G_CALLBACK (print), picture);

      sit_window_set_child (SIT_WINDOW (window), bin);
    }

  if (!sit_widget_get_visible (window))
    sit_window_present (SIT_WINDOW (window));
  else
    sit_window_destroy (SIT_WINDOW (window));

  return window;
}
