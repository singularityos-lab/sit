#include <sit/sit.h>

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

static SitTexture *
render_paintable_to_texture (SitPaintable *paintable)
{
  SitSnapshot *snapshot;
  SitRenderNode *node;
  int width, height;
  cairo_surface_t *surface;
  cairo_t *cr;
  SitTexture *texture;
  GBytes *bytes;

  width = sit_paintable_get_intrinsic_width (paintable);
  if (width == 0)
    width = 32;

  height = sit_paintable_get_intrinsic_height (paintable);
  if (height == 0)
    height = 32;

  surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);

  snapshot = sit_snapshot_new ();
  sit_paintable_snapshot (paintable, snapshot, width, height);
  node = sit_snapshot_free_to_node (snapshot);

  cr = cairo_create (surface);
  sit_render_node_draw (node, cr);
  cairo_destroy (cr);

  sit_render_node_unref (node);

  bytes = g_bytes_new_with_free_func (cairo_image_surface_get_data (surface),
                                      cairo_image_surface_get_height (surface)
                                      * cairo_image_surface_get_stride (surface),
                                      (GDestroyNotify) cairo_surface_destroy,
                                      cairo_surface_reference (surface));
  texture = sit_memory_texture_new (cairo_image_surface_get_width (surface),
                                    cairo_image_surface_get_height (surface),
                                    SIT_MEMORY_DEFAULT,
                                    bytes,
                                    cairo_image_surface_get_stride (surface));
  g_bytes_unref (bytes);
  cairo_surface_destroy (surface);

  return texture;
}

static SitTexture *
get_image_texture (SitImage *image)
{
  SitIconTheme *icon_theme;
  const char *icon_name;
  int width = 48;
  SitPaintable *paintable = NULL;
  SitTexture *texture = NULL;
  SitIconPaintable *icon;

  switch (sit_image_get_storage_type (image))
    {
    case SIT_IMAGE_PAINTABLE:
      paintable = sit_image_get_paintable (image);
      break;
    case SIT_IMAGE_ICON_NAME:
      icon_name = sit_image_get_icon_name (image);
      icon_theme = sit_icon_theme_get_for_display (sit_widget_get_display (SIT_WIDGET (image)));
      icon = sit_icon_theme_lookup_icon (icon_theme,
                                         icon_name,
                                         NULL,
                                         width, 1,
                                         sit_widget_get_direction (SIT_WIDGET (image)),
                                         0);
      paintable = SIT_PAINTABLE (icon);
      break;
    case SIT_IMAGE_GICON:
    case SIT_IMAGE_EMPTY:
    default:
      g_warning ("Image storage type %d not handled",
                 sit_image_get_storage_type (image));
    }

  if (paintable)
    texture = render_paintable_to_texture (paintable);

  g_object_unref (paintable);

  return texture;
}

enum {
  TOP_LEFT,
  CENTER,
  BOTTOM_RIGHT
};

static void
got_texture (GObject *source,
             GAsyncResult *result,
             gpointer data)
{
  SitDropOperation *drop = SIT_DROP_OPERATION (source);
  SitWidget *image = data;
  const GValue *value;
  GError *error = NULL;

  value = sit_drop_operation_read_value_finish (drop, result, &error);
  if (value)
    {
      SitTexture *texture = g_value_get_object (value);
      sit_image_set_from_paintable (SIT_IMAGE (image), SIT_PAINTABLE (texture));
      sit_drop_operation_finish (drop, SIT_ACTION_COPY);
    }
  else
    {
      g_error_free (error);
      sit_drop_operation_finish (drop, SIT_ACTION_NONE);
    }

  g_object_set_data (G_OBJECT (image), "drop", NULL);
}

static void
perform_drop (SitDropOperation   *drop,
              SitWidget *image)
{
  if (sit_content_formats_contain_gtype (sit_drop_operation_get_formats (drop), SIT_TYPE_TEXTURE))
    sit_drop_operation_read_value_async (drop, SIT_TYPE_TEXTURE, G_PRIORITY_DEFAULT, NULL, got_texture, image);
  else
    {
      sit_drop_operation_finish (drop, SIT_ACTION_NONE);
      g_object_set_data (G_OBJECT (image), "drop", NULL);
    }
}

static void
do_copy (SitWidget *button)
{
  SitWidget *popover = sit_widget_get_ancestor (button, SIT_TYPE_POPOVER);
  SitWidget *image = sit_widget_get_parent (popover);
  SitDropOperation *drop = SIT_DROP_OPERATION (g_object_get_data (G_OBJECT (image), "drop"));

  sit_popover_popdown (SIT_POPOVER (popover));
  perform_drop (drop, image);
}

static void
do_cancel (SitWidget *button)
{
  SitWidget *popover = sit_widget_get_ancestor (button, SIT_TYPE_POPOVER);
  SitWidget *image = sit_widget_get_parent (popover);
  SitDropOperation *drop = SIT_DROP_OPERATION (g_object_get_data (G_OBJECT (image), "drop"));

  sit_popover_popdown (SIT_POPOVER (popover));
  sit_drop_operation_finish (drop, SIT_ACTION_NONE);

  g_object_set_data (G_OBJECT (image), "drop", NULL);
}

static void
ask_actions (SitDropOperation *drop,
             SitWidget *image)
{
  SitWidget *popover, *box, *button;

  popover = g_object_get_data (G_OBJECT (image), "popover");
  if (!popover)
    {
      popover = sit_popover_new ();
      sit_widget_set_parent (popover, image);
      g_object_set_data (G_OBJECT (image), "popover", popover);

      box = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
      sit_popover_set_child (SIT_POPOVER (popover), box);
      button = sit_button_new_with_label ("Copy");
      g_signal_connect (button, "clicked", G_CALLBACK (do_copy), NULL);
      sit_box_append (SIT_BOX (box), button);
      button = sit_button_new_with_label ("Move");
      g_signal_connect (button, "clicked", G_CALLBACK (do_copy), NULL);
      sit_box_append (SIT_BOX (box), button);
      button = sit_button_new_with_label ("Cancel");
      g_signal_connect (button, "clicked", G_CALLBACK (do_cancel), NULL);
      sit_box_append (SIT_BOX (box), button);
    }
  sit_popover_popup (SIT_POPOVER (popover));
}

static gboolean
delayed_deny (gpointer data)
{
  SitDropTargetAsync *dest = data;
  SitWidget *image = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (dest));
  SitDropOperation *drop = SIT_DROP_OPERATION (g_object_get_data (G_OBJECT (image), "drop"));

  if (drop)
    {
      g_print ("denying drop, late\n");
      sit_drop_target_async_reject_drop (dest, drop);
    }

  return G_SOURCE_REMOVE;
}

static gboolean
image_drag_accept (SitDropTargetAsync *dest,
                   SitDropOperation            *drop,
                   gpointer            data)
{
  SitWidget *image = data;
  g_object_set_data_full (G_OBJECT (image), "drop", g_object_ref (drop), g_object_unref);

  g_print ("accept\n");

  g_timeout_add (1000, delayed_deny, dest);

  return TRUE;
}

static gboolean
image_drag_drop (SitDropTarget    *dest,
                 SitDropOperation          *drop,
                 double            x,
                 double            y,
                 gpointer          data)
{
  SitWidget *image = data;
  SitDragAction action = sit_drop_operation_get_actions (drop);
  const char *name[] = { "copy", "move", "link", "ask" };

  g_object_set_data_full (G_OBJECT (image), "drop", g_object_ref (drop), g_object_unref);

  g_print ("drop, actions: ");
  for (guint i = 0; i < 4; i++)
    {
      if (action & (1 << i))
        {
          if (i > 0)
            g_print (", ");
          g_print ("%s", name[i]);
        }
    }
  g_print ("\n");

  if (!sit_drag_action_is_unique (action))
    ask_actions (drop, image);
  else
    perform_drop (drop, image);

  return TRUE;
}

static void
update_source_icon (SitDragSource *source,
                    const char *icon_name,
                    int hotspot)
{
  SitWidget *widget = sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source));
  SitIconPaintable *icon;
  int hot_x, hot_y;
  int size = 48;

  if (widget == NULL)
    return;

  icon = sit_icon_theme_lookup_icon (sit_icon_theme_get_for_display (sit_widget_get_display (widget)),
                                     icon_name,
                                     NULL,
                                     size, 1,
                                     sit_widget_get_direction (widget),
                                     0);
  switch (hotspot)
    {
    default:
    case TOP_LEFT:
      hot_x = 0;
      hot_y = 0;
      break;
    case CENTER:
      hot_x = size / 2;
      hot_y = size / 2;
      break;
    case BOTTOM_RIGHT:
      hot_x = size;
      hot_y = size;
      break;
    }
  sit_drag_source_set_icon (source, SIT_PAINTABLE (icon), hot_x, hot_y);
  g_object_unref (icon);
}

static SitContentProvider *
drag_prepare (SitDragSource *source,
              double         x,
              double         y)
{
  SitImage *image = SIT_IMAGE (sit_event_controller_get_widget (SIT_EVENT_CONTROLLER (source)));
  SitTexture *texture;
  SitContentProvider *content;

  content = sit_content_provider_new_typed (G_TYPE_STRING, sit_image_get_icon_name (SIT_IMAGE (image)));

  texture = get_image_texture (image);
  if (texture)
    {
      content = sit_content_provider_new_union ((SitContentProvider *[2]) {
                                                  sit_content_provider_new_typed (SIT_TYPE_TEXTURE, texture),
                                                  content,
                                                }, 2);
      g_object_unref (texture);
    }

  return content;
}

static void
drag_begin (SitDragSource *source)
{
  g_print ("drag begin\n");
}

static void
drag_end (SitDragSource *source)
{
  g_print ("drag end\n");
}

static gboolean
drag_cancel (SitDragSource       *source,
             SitDragOperation             *drag,
             SitDragCancelReason  reason)
{
  const char *msg[] = { "no target", "user cancelled", "error" };
  g_print ("drag failed: %s\n", msg[reason]);
  return FALSE;
}

static SitWidget *
make_image (const char *icon_name, int hotspot)
{
  SitWidget *image;
  SitDragSource *source;
  SitDropTargetAsync *dest;
  SitContentFormats *formats;
  SitContentFormatsBuilder *builder;

  image = sit_image_new_from_icon_name (icon_name);
  sit_image_set_icon_size (SIT_IMAGE (image), SIT_ICON_SIZE_LARGE);

  builder = sit_content_formats_builder_new ();
  sit_content_formats_builder_add_gtype (builder, SIT_TYPE_TEXTURE);
  sit_content_formats_builder_add_gtype (builder, G_TYPE_STRING);
  formats = sit_content_formats_builder_free_to_formats (builder);

  source = sit_drag_source_new ();
  sit_drag_source_set_actions (source, SIT_ACTION_COPY|SIT_ACTION_MOVE|SIT_ACTION_ASK);
  update_source_icon (source, icon_name, hotspot);

  g_signal_connect (source, "prepare", G_CALLBACK (drag_prepare), NULL);
  g_signal_connect (source, "drag-begin", G_CALLBACK (drag_begin), NULL);
  g_signal_connect (source, "drag-end", G_CALLBACK (drag_end), NULL);
  g_signal_connect (source, "drag-cancel", G_CALLBACK (drag_cancel), NULL);
  sit_widget_add_controller (image, SIT_EVENT_CONTROLLER (source));

  dest = sit_drop_target_async_new (formats, SIT_ACTION_COPY|SIT_ACTION_MOVE|SIT_ACTION_ASK);
  g_signal_connect (dest, "accept", G_CALLBACK (image_drag_accept), image);
  g_signal_connect (dest, "drop", G_CALLBACK (image_drag_drop), image);
  sit_widget_add_controller (image, SIT_EVENT_CONTROLLER (dest));

  return image;
}

static void
spinner_drag_begin (SitDragSource *source,
                    SitDragOperation       *drag,
                    SitWidget     *widget)
{
  SitPaintable *paintable;

  paintable = sit_widget_paintable_new (widget);
  sit_drag_source_set_icon (source, paintable, 0, 0);
  g_object_unref (paintable);
}

static SitWidget *
make_spinner (void)
{
  SitWidget *spinner;
  SitDragSource *source;
  SitContentProvider *content;

  spinner = sit_spinner_new ();
  sit_spinner_start (SIT_SPINNER (spinner));

  content = sit_content_provider_new_typed (G_TYPE_STRING, "ACTIVE");
  source = sit_drag_source_new ();
  sit_drag_source_set_content (source, content);
  g_signal_connect (source, "drag-begin", G_CALLBACK (spinner_drag_begin), spinner);
  sit_widget_add_controller (spinner, SIT_EVENT_CONTROLLER (source));

  g_object_unref (content);

  return spinner;
}

int
main (int argc, char *Argv[])
{
  SitWidget *window;
  SitWidget *grid;
  SitWidget *entry;

  sit_init ();

  window = sit_window_new ();
  sit_window_set_title (SIT_WINDOW (window), "Drag And Drop");
  sit_window_set_resizable (SIT_WINDOW (window), FALSE);

  grid = sit_grid_new ();
  g_object_set (grid,
                "margin-start", 20,
                "margin-end", 20,
                "margin-top", 20,
                "margin-bottom", 20,
                "row-spacing", 20,
                "column-spacing", 20,
                NULL);
  sit_window_set_child (SIT_WINDOW (window), grid);
  sit_grid_attach (SIT_GRID (grid), make_image ("dialog-warning", TOP_LEFT), 0, 0, 1, 1);
  sit_grid_attach (SIT_GRID (grid), make_image ("process-stop", BOTTOM_RIGHT), 1, 0, 1, 1);

  entry = sit_entry_new ();
  sit_grid_attach (SIT_GRID (grid), entry, 0, 1, 2, 1);

  sit_grid_attach (SIT_GRID (grid), make_spinner (), 0, 2, 1, 1);
  sit_grid_attach (SIT_GRID (grid), make_image ("weather-clear", CENTER), 1, 2, 1, 1);

  sit_grid_attach (SIT_GRID (grid), make_image ("dialog-question", TOP_LEFT), 0, 3, 1, 1);

  sit_grid_attach (SIT_GRID (grid), make_image ("dialog-information", CENTER), 1, 3, 1, 1);

  sit_window_present (SIT_WINDOW (window));
  while (TRUE)
    g_main_context_iteration (NULL, TRUE);

  return 0;
}
