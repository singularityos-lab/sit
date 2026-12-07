#include <sit/sit.h>



typedef struct _SitTextureView      SitTextureView;
typedef struct _SitTextureViewClass SitTextureViewClass;

#define SIT_TYPE_TEXTURE_VIEW           (sit_texture_view_get_type ())
#define SIT_TEXTURE_VIEW(obj)           (G_TYPE_CHECK_INSTANCE_CAST(obj, SIT_TYPE_TEXTURE_VIEW, SitTextureView))
#define SIT_TEXTURE_VIEW_CLASS(cls)     (G_TYPE_CHECK_CLASS_CAST(cls, SIT_TYPE_TEXTURE_VIEW, SitTextureViewClass))
struct _SitTextureView
{
  SitWidget parent_instance;

  GdkTexture *texture;
};

struct _SitTextureViewClass
{
  SitWidgetClass parent_class;
};

GType sit_texture_view_get_type (void) G_GNUC_CONST;


G_DEFINE_TYPE(SitTextureView, sit_texture_view, SIT_TYPE_WIDGET)

static void
sit_texture_view_measure (SitWidget      *widget,
                          SitOrientation  orientation,
                          int             for_size,
                          int            *minimum,
                          int            *natural,
                          int            *minimum_baseline,
                          int            *natural_baseline)
{
  SitTextureView *self = SIT_TEXTURE_VIEW (widget);

  if (self->texture == NULL)
    return;

  if (orientation == SIT_ORIENTATION_HORIZONTAL)
    {
      *minimum = 0;
      *natural = gdk_texture_get_width (self->texture);
    }
  else /* VERTICAL */
    {
      *minimum = 0;
      *natural = gdk_texture_get_height (self->texture);
    }
}

static void
sit_texture_view_snapshot (SitWidget   *widget,
                           SitSnapshot *snapshot)
{
  SitTextureView *self = SIT_TEXTURE_VIEW (widget);
  int width = sit_widget_get_width (widget);
  int height = sit_widget_get_height (widget);

  if (self->texture != NULL)
    {
      graphene_rect_t bounds;

      bounds.origin.x = MAX (0, width / 2 - gdk_texture_get_width (self->texture));
      bounds.origin.y = MAX (0, height / 2 - gdk_texture_get_height (self->texture));

      bounds.size.width = MIN (width, gdk_texture_get_width (self->texture));
      bounds.size.height = MIN (height, gdk_texture_get_height (self->texture));

      sit_snapshot_append_texture (snapshot, self->texture, &bounds);
    }
}

static void
sit_texture_view_finalize (GObject *object)
{
  SitTextureView *self = SIT_TEXTURE_VIEW (object);

  g_clear_object (&self->texture);

  G_OBJECT_CLASS (sit_texture_view_parent_class)->finalize (object);
}

static void
sit_texture_view_init (SitTextureView *self)
{
}

static void
sit_texture_view_class_init (SitTextureViewClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (klass);

  object_class->finalize = sit_texture_view_finalize;

  widget_class->measure = sit_texture_view_measure;
  widget_class->snapshot = sit_texture_view_snapshot;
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
main (int argc, char **argv)
{
  SitWidget *window;
  SitWidget *view;
  GdkTexture *texture;
  GFile *file;
  GError *error = NULL;
  gboolean done = FALSE;

  sit_init ();

  if (argc != 2)
    {
      g_error ("No texture file path given.");
      return -1;
    }

  file = g_file_new_for_path (argv[1]);
  texture = gdk_texture_new_from_file (file, &error);

  if (error != NULL)
    {
      g_error ("Error: %s", error->message);
      return -1;
    }

  window = sit_window_new ();
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);
  view = g_object_new (SIT_TYPE_TEXTURE_VIEW, NULL);
  ((SitTextureView*)view)->texture = g_steal_pointer (&texture);

  sit_window_set_child (SIT_WINDOW (window), view);

  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  g_object_unref (file);

  return 0;
}
