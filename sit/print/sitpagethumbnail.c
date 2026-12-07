#include "config.h"

#include "sitpagethumbnailprivate.h"

enum
{
  PROP_PAGE_NUM = 1,
  NUM_PROPERTIES,
};

static GParamSpec *properties[NUM_PROPERTIES] = { NULL, };

struct _SitPageThumbnail
{
  SitWidget parent_instance;

  SitWidget *label;
  int page_num;
};

struct _SitPageThumbnailClass
{
  SitWidgetClass parent_class;
};

G_DEFINE_TYPE (SitPageThumbnail, sit_page_thumbnail, SIT_TYPE_WIDGET)

static void
sit_page_thumbnail_init (SitPageThumbnail *self)
{
  self->label = sit_inscription_new ("0");
  sit_widget_set_parent (self->label, SIT_WIDGET (self));
  sit_inscription_set_min_chars (SIT_INSCRIPTION (self->label), 1);
  sit_inscription_set_nat_chars (SIT_INSCRIPTION (self->label), 1);
}

static void
sit_page_thumbnail_dispose (GObject *object)
{
  SitPageThumbnail *self = SIT_PAGE_THUMBNAIL (object);

  g_clear_pointer (&self->label, sit_widget_unparent);

  G_OBJECT_CLASS (sit_page_thumbnail_parent_class)->dispose (object);
}

static void
sit_page_thumbnail_set_property (GObject      *object,
                                 guint         prop_id,
                                 const GValue *value,
                                 GParamSpec   *pspec)
{
  SitPageThumbnail *self = SIT_PAGE_THUMBNAIL (object);

  switch (prop_id)
    {
    case PROP_PAGE_NUM:
      sit_page_thumbnail_set_page_num (self, g_value_get_int (value));
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_page_thumbnail_get_property (GObject     *object,
                                 guint        prop_id,
                                 GValue      *value,
                                 GParamSpec  *pspec)
{
  SitPageThumbnail *self = SIT_PAGE_THUMBNAIL (object);

  switch (prop_id)
    {
    case PROP_PAGE_NUM:
      g_value_set_int (value, self->page_num);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_page_thumbnail_size_allocate (SitWidget *widget,
                                  int        width,
                                  int        height,
                                  int        baseline)
{
  SitPageThumbnail *self = SIT_PAGE_THUMBNAIL (widget);
  SitRequisition nat;
  SitAllocation alloc;

  sit_widget_get_preferred_size (self->label, NULL, &nat);
  alloc.x = width - nat.width;
  alloc.y = height - nat.height;
  alloc.width = nat.width;
  alloc.height = nat.height;
  sit_widget_size_allocate (self->label, &alloc, -1);
}

static void
sit_page_thumbnail_class_init (SitPageThumbnailClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);
  SitWidgetClass *widget_class = SIT_WIDGET_CLASS (class);

  object_class->dispose = sit_page_thumbnail_dispose;
  object_class->set_property = sit_page_thumbnail_set_property;
  object_class->get_property = sit_page_thumbnail_get_property;

  widget_class->size_allocate = sit_page_thumbnail_size_allocate;

  properties[PROP_PAGE_NUM] =
      g_param_spec_int ("page-num", NULL, NULL,
                        0, G_MAXINT, 0, G_PARAM_READWRITE);

  g_object_class_install_properties (object_class, NUM_PROPERTIES, properties);

  sit_widget_class_set_css_name (widget_class, "page-thumbnail");
}

SitPageThumbnail *
sit_page_thumbnail_new (void)
{
  return g_object_new (SIT_TYPE_PAGE_THUMBNAIL, NULL);
}

void
sit_page_thumbnail_set_page_num (SitPageThumbnail *self,
                                 int               page_num)
{
  g_return_if_fail (SIT_IS_PAGE_THUMBNAIL (self));
  g_return_if_fail (page_num >= 0);
  char text[64];

  if (self->page_num == page_num)
    return;

  self->page_num = page_num;

  g_snprintf (text, sizeof (text), "%d", self->page_num);

  sit_inscription_set_text (SIT_INSCRIPTION (self->label), text);
  sit_widget_queue_draw (SIT_WIDGET (self));
  g_object_notify_by_pspec (G_OBJECT (self), properties[PROP_PAGE_NUM]);
}

int
sit_page_thumbnail_get_page_num (SitPageThumbnail *self)
{
  g_return_val_if_fail (SIT_IS_PAGE_THUMBNAIL (self), 0);

  return self->page_num;
}
