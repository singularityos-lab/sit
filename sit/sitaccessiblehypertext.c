/* sitaccessiblehypertext.c: Interface for accessible objects with links
 *
 * SPDX-FileCopyrightText: 2025 Red Hat, Inc.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "config.h"

#include "sitaccessiblehypertextprivate.h"

#include "sitatcontextprivate.h"

G_DEFINE_INTERFACE (SitAccessibleHypertext, sit_accessible_hypertext, SIT_TYPE_ACCESSIBLE)

static unsigned int
sit_accessible_hypertext_default_get_n_links (SitAccessibleHypertext *self)
{
  g_warning ("SitAccessibleHypertext::get_n_links not implemented for %s",
             G_OBJECT_TYPE_NAME (self));

  return 0;
}

static SitAccessibleHyperlink *
sit_accessible_hypertext_default_get_link (SitAccessibleHypertext *self,
                                           unsigned int            index)
{
  g_warning ("SitAccessibleHypertext::get_link not implemented for %s",
             G_OBJECT_TYPE_NAME (self));

  return NULL;
}

static unsigned int
sit_accessible_hypertext_default_get_link_at (SitAccessibleHypertext *self,
                                              unsigned int            offset)
{
  return G_MAXUINT;
}

static void
sit_accessible_hypertext_default_init (SitAccessibleHypertextInterface *iface)
{
  iface->get_n_links = sit_accessible_hypertext_default_get_n_links;
  iface->get_link = sit_accessible_hypertext_default_get_link;
  iface->get_link_at = sit_accessible_hypertext_default_get_link_at;
}

/*< private >
 * sit_accessible_hypertext_get_n_links:
 * @self: the accessible object
 *
 * Retrieve the number of links in the object.
 *
 * Returns: the number of links
 *
 * Since: 4.22
 */
unsigned int
sit_accessible_hypertext_get_n_links (SitAccessibleHypertext *self)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE_HYPERTEXT (self), 0);

  return SIT_ACCESSIBLE_HYPERTEXT_GET_IFACE (self)->get_n_links (self);
}

/*< private >
 * sit_accessible_hypertext_get_link:
 * @self: the accessible object
 * @index: the index of the link to retrieve
 *
 * Retrieve the n-th link of the object.
 *
 * Returns: the link
 *
 * Since: 4.22
 */
SitAccessibleHyperlink *
sit_accessible_hypertext_get_link (SitAccessibleHypertext *self,
                                   unsigned int            index)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE_HYPERTEXT (self), NULL);

  return SIT_ACCESSIBLE_HYPERTEXT_GET_IFACE (self)->get_link (self, index);
}

/*< private >
 * sit_accessible_hypertext_get_link_at:
 * @self: the accessible object
 * @offset: the character offset
 *
 * Retrieve the index of the ink at the given character offset.
 *
 * Returns: the index, or `G_MAXUINT`
 *
 * Since: 4.22
 */
unsigned int
sit_accessible_hypertext_get_link_at (SitAccessibleHypertext *self,
                                      unsigned int            offset)
{
  g_return_val_if_fail (SIT_IS_ACCESSIBLE_HYPERTEXT (self), G_MAXUINT);

  return SIT_ACCESSIBLE_HYPERTEXT_GET_IFACE (self)->get_link_at (self, offset);
}

/* {{{ SitAccessibleHyperlink */

enum {
  PROP_ACCESSIBLE_ROLE = 1,
};

/**
 * SitAccessibleHyperlink:
 *
 * Represents a link (i.e. a uri).
 *
 * A widget that contains one or more links should implement
 * the [iface@Sit.AccessibleHypertext] interface and return
 * `SitAccessibleHyperlink` objects for each of the links.
 *
 * Since: 4.22
 */
struct _SitAccessibleHyperlink
{
  GObject parent_instance;

  SitATContext *at_context;

  SitAccessibleHypertext *parent;
  unsigned int index;

  char *uri;
  gsize start;
  gsize length;

  unsigned int platform_state;
};

static SitATContext *
sit_accessible_hyperlink_get_at_context (SitAccessible *accessible)
{
  SitAccessibleHyperlink *self = SIT_ACCESSIBLE_HYPERLINK (accessible);

  if (self->at_context == NULL)
    {
      SitAccessibleRole role = SIT_ACCESSIBLE_ROLE_LINK;
      SitDisplay *display;

      display = sit_display_get_default ();

      self->at_context = sit_at_context_create (role, accessible, display);
      if (self->at_context == NULL)
        return NULL;
    }

  return g_object_ref (self->at_context);
}

static gboolean
sit_accessible_hyperlink_get_platform_state (SitAccessible              *accessible,
                                             SitAccessiblePlatformState  state)
{
  SitAccessibleHyperlink *self = SIT_ACCESSIBLE_HYPERLINK (accessible);

  return (self->platform_state & (1 << state)) != 0;
}

static SitAccessible *
sit_accessible_hyperlink_get_accessible_parent (SitAccessible *accessible)
{
  SitAccessibleHyperlink *self = SIT_ACCESSIBLE_HYPERLINK (accessible);

  if (self->parent == NULL)
    return NULL;

  return g_object_ref (SIT_ACCESSIBLE (self->parent));
}

static SitAccessible *
sit_accessible_hyperlink_get_first_accessible_child (SitAccessible *accessible)
{
  return NULL;
}

static SitAccessible *
sit_accessible_hyperlink_get_next_accessible_sibling (SitAccessible *accessible)
{
  SitAccessibleHyperlink *self = SIT_ACCESSIBLE_HYPERLINK (accessible);

  if (self->index + 1 < sit_accessible_hypertext_get_n_links (self->parent))
    return g_object_ref (SIT_ACCESSIBLE (sit_accessible_hypertext_get_link (self->parent, self->index + 1)));

  return NULL;
}

static gboolean
sit_accessible_hyperlink_get_bounds (SitAccessible *accessible,
                                     int           *x,
                                     int           *y,
                                     int           *width,
                                     int           *height)
{
  return FALSE;
}

static void
sit_accessible_hyperlink_accessible_init (SitAccessibleInterface *iface)
{
  iface->get_at_context = sit_accessible_hyperlink_get_at_context;
  iface->get_platform_state = sit_accessible_hyperlink_get_platform_state;
  iface->get_accessible_parent = sit_accessible_hyperlink_get_accessible_parent;
  iface->get_first_accessible_child = sit_accessible_hyperlink_get_first_accessible_child;
  iface->get_next_accessible_sibling = sit_accessible_hyperlink_get_next_accessible_sibling;
  iface->get_bounds = sit_accessible_hyperlink_get_bounds;
}

G_DEFINE_TYPE_WITH_CODE (SitAccessibleHyperlink, sit_accessible_hyperlink, G_TYPE_OBJECT,
                         G_IMPLEMENT_INTERFACE (SIT_TYPE_ACCESSIBLE,
                                                sit_accessible_hyperlink_accessible_init))

static void
sit_accessible_hyperlink_init (SitAccessibleHyperlink *self)
{
}

static void
sit_accessible_hyperlink_dispose (GObject *object)
{
  SitAccessibleHyperlink *self = SIT_ACCESSIBLE_HYPERLINK (object);

  g_clear_object (&self->at_context);

  G_OBJECT_CLASS (sit_accessible_hyperlink_parent_class)->dispose (object);
}

static void
sit_accessible_hyperlink_finalize (GObject *object)
{
  SitAccessibleHyperlink *self = SIT_ACCESSIBLE_HYPERLINK (object);

  g_free (self->uri);

  G_OBJECT_CLASS (sit_accessible_hyperlink_parent_class)->finalize (object);
}

static void
sit_accessible_hyperlink_get_property (GObject      *object,
                                       unsigned int  prop_id,
                                       GValue       *value,
                                       GParamSpec   *pspec)
{
  switch (prop_id)
    {
    case PROP_ACCESSIBLE_ROLE:
      g_value_set_enum (value, SIT_ACCESSIBLE_ROLE_LINK);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
sit_accessible_hyperlink_set_property (GObject      *object,
                                       unsigned int  prop_id,
                                       const GValue *value,
                                       GParamSpec   *pspec)
{
}

static void
sit_accessible_hyperlink_class_init (SitAccessibleHyperlinkClass *class)
{
  GObjectClass *object_class = G_OBJECT_CLASS (class);

  object_class->dispose = sit_accessible_hyperlink_dispose;
  object_class->finalize = sit_accessible_hyperlink_finalize;
  object_class->get_property = sit_accessible_hyperlink_get_property;
  object_class->set_property = sit_accessible_hyperlink_set_property;

  g_object_class_override_property (object_class, PROP_ACCESSIBLE_ROLE, "accessible-role");
}

/**
 * sit_accessible_hyperlink_new:
 * @parent: the parent
 * @index: the index of this link in the parent
 * @uri: the uri
 * @bounds: the text range that the link occupies (or 0, 0)
 *
 * Creates an accessible object that represents a hyperlink.
 *
 * This is meant to be used with an implementation of the
 * [iface@Sit.AccessibleHypertext] interface.
 *
 * Since: 4.22
 */
SitAccessibleHyperlink *
sit_accessible_hyperlink_new (SitAccessibleHypertext *parent,
                              unsigned int            index,
                              const char             *uri,
                              SitAccessibleTextRange *bounds)
{
  SitAccessibleHyperlink *self;

  self = g_object_new (SIT_ACCESSIBLE_HYPERLINK_TYPE, NULL);

  self->parent = parent;
  self->index = index;

  self->uri = g_strdup (uri);
  self->start = bounds->start;
  self->length = bounds->length;

  return self;
}

/**
 * sit_accessible_hyperlink_set_platform_state:
 * @self: the accessible
 * @state: the platform state to change
 * @enabled: the new value for the platform state
 *
 * Sets a platform state on the accessible.
 *
 * Since: 4.22
 */
void
sit_accessible_hyperlink_set_platform_state (SitAccessibleHyperlink     *self,
                                             SitAccessiblePlatformState  state,
                                             gboolean                    enabled)
{
  if (enabled)
    self->platform_state |= 1 << state;
  else
    self->platform_state ^= 1 << state;

  sit_accessible_update_platform_state (SIT_ACCESSIBLE (self), state);
}

unsigned int
sit_accessible_hyperlink_get_index (SitAccessibleHyperlink *self)
{
  return self->index;
}

const char *
sit_accessible_hyperlink_get_uri (SitAccessibleHyperlink *self)
{
  return self->uri;
}

void
sit_accessible_hyperlink_get_extents (SitAccessibleHyperlink *self,
                                      SitAccessibleTextRange *bounds)
{
  bounds->start = self->start;
  bounds->length = self->length;
}

/* }}} */

/* vim:set foldmethod=marker: */
