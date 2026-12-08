#include "config.h"

#include "sitlayoutchild.h"

#include "sitlayoutmanager.h"
#include "sitprivate.h"

/**
 * SitLayoutChild:
 *
 * The base class for objects that are meant to hold layout properties.
 *
 * If a `SitLayoutManager` has per-child properties, like their packing type,
 * or the horizontal and vertical span, or the icon name, then the layout
 * manager should use a `SitLayoutChild` implementation to store those properties.
 *
 * A `SitLayoutChild` instance is only ever valid while a widget is part
 * of a layout.
 */

typedef struct {
  SitLayoutManager *manager;
  SitWidget *widget;
} SitLayoutChildPrivate;

G_DEFINE_ABSTRACT_TYPE_WITH_PRIVATE (SitLayoutChild, sit_layout_child, G_TYPE_OBJECT)

enum {
  PROP_LAYOUT_MANAGER = 1,
  PROP_CHILD_WIDGET,

  N_PROPS
};

static GParamSpec *layout_child_properties[N_PROPS];

static void
sit_layout_child_set_property (GObject      *gobject,
                               guint         prop_id,
                               const GValue *value,
                               GParamSpec   *pspec)
{
  SitLayoutChild *layout_child = SIT_LAYOUT_CHILD (gobject);
  SitLayoutChildPrivate *priv = sit_layout_child_get_instance_private (layout_child);

  switch (prop_id)
    {
    case PROP_LAYOUT_MANAGER:
      priv->manager = g_value_get_object (value);
      break;

    case PROP_CHILD_WIDGET:
      priv->widget = g_value_get_object (value);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_layout_child_get_property (GObject      *gobject,
                               guint         prop_id,
                               GValue       *value,
                               GParamSpec   *pspec)
{
  SitLayoutChild *layout_child = SIT_LAYOUT_CHILD (gobject);
  SitLayoutChildPrivate *priv = sit_layout_child_get_instance_private (layout_child);

  switch (prop_id)
    {
    case PROP_LAYOUT_MANAGER:
      g_value_set_object (value, priv->manager);
      break;

    case PROP_CHILD_WIDGET:
      g_value_set_object (value, priv->widget);
      break;

    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (gobject, prop_id, pspec);
    }
}

static void
sit_layout_child_constructed (GObject *gobject)
{
  SitLayoutChild *layout_child = SIT_LAYOUT_CHILD (gobject);
  SitLayoutChildPrivate *priv = sit_layout_child_get_instance_private (layout_child);

  G_OBJECT_CLASS (sit_layout_child_parent_class)->constructed (gobject);

  if (priv->manager == NULL)
    {
      g_critical ("The layout child of type %s does not have "
                  "the SitLayoutChild:layout-manager property set",
                  G_OBJECT_TYPE_NAME (gobject));
      return;
    }

  if (priv->widget == NULL)
    {
      g_critical ("The layout child of type %s does not have "
                  "the SitLayoutChild:child-widget property set",
                  G_OBJECT_TYPE_NAME (gobject));
      return;
    }
}

static void
sit_layout_child_class_init (SitLayoutChildClass *klass)
{
  GObjectClass *gobject_class = G_OBJECT_CLASS (klass);

  gobject_class->set_property = sit_layout_child_set_property;
  gobject_class->get_property = sit_layout_child_get_property;
  gobject_class->constructed = sit_layout_child_constructed;

  /**
   * SitLayoutChild:layout-manager:
   *
   * The layout manager that created the `SitLayoutChild` instance.
   */
  layout_child_properties[PROP_LAYOUT_MANAGER] =
    g_param_spec_object ("layout-manager", NULL, NULL,
                         SIT_TYPE_LAYOUT_MANAGER,
                         SIT_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY);

  /**
   * SitLayoutChild:child-widget:
   *
   * The widget that is associated to the `SitLayoutChild` instance.
   */
  layout_child_properties[PROP_CHILD_WIDGET] =
    g_param_spec_object ("child-widget", NULL, NULL,
                         SIT_TYPE_WIDGET,
                         SIT_PARAM_READWRITE |
                         G_PARAM_CONSTRUCT_ONLY);

  g_object_class_install_properties (gobject_class, N_PROPS, layout_child_properties);
}

static void
sit_layout_child_init (SitLayoutChild *self)
{
}

/**
 * sit_layout_child_get_layout_manager:
 * @layout_child: a `SitLayoutChild`
 *
 * Retrieves the `SitLayoutManager` instance that created the
 * given @layout_child.
 *
 * Returns: (transfer none): a `SitLayoutManager`
 */
SitLayoutManager *
sit_layout_child_get_layout_manager (SitLayoutChild *layout_child)
{
  SitLayoutChildPrivate *priv = sit_layout_child_get_instance_private (layout_child);

  g_return_val_if_fail (SIT_IS_LAYOUT_CHILD (layout_child), NULL);

  return priv->manager;
}

/**
 * sit_layout_child_get_child_widget:
 * @layout_child: a `SitLayoutChild`
 *
 * Retrieves the `SitWidget` associated to the given @layout_child.
 *
 * Returns: (transfer none): a `SitWidget`
 */
SitWidget *
sit_layout_child_get_child_widget (SitLayoutChild *layout_child)
{
  SitLayoutChildPrivate *priv = sit_layout_child_get_instance_private (layout_child);

  g_return_val_if_fail (SIT_IS_LAYOUT_CHILD (layout_child), NULL);

  return priv->widget;
}
