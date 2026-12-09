/* sitaccessiblehypertext.h: Interface for accessible objects containing links
 *
 * SPDX-FileCopyrightText: 2025  Red Hat, Inc.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitaccessible.h>
#include <sit/sitaccessibletext.h>
#include <graphene.h>

G_BEGIN_DECLS

#define SIT_ACCESSIBLE_HYPERLINK_TYPE (sit_accessible_hyperlink_get_type ())

SIT_AVAILABLE_IN_4_22
G_DECLARE_FINAL_TYPE (SitAccessibleHyperlink, sit_accessible_hyperlink, SIT, ACCESSIBLE_HYPERLINK, GObject);

#define SIT_TYPE_ACCESSIBLE_HYPERTEXT (sit_accessible_hypertext_get_type ())

/**
 * SitAccessibleHypertext:
 *
 * An interface for accessible objects containing links.
 *
 * The `SitAccessibleHypertext` interfaces is meant to be implemented by accessible
 * objects that contain links. Those links don't necessarily have to be part
 * of text, they can be associated with images and other things.
 *
 * Since: 4.22
 */
SIT_AVAILABLE_IN_4_22
G_DECLARE_INTERFACE (SitAccessibleHypertext, sit_accessible_hypertext, SIT, ACCESSIBLE_HYPERTEXT, SitAccessible)

/**
 * SitAccessibleHypertextInterface:
 *
 * The interface vtable for accessible objects containing links.
 *
 * Since: 4.22
 */
struct _SitAccessibleHypertextInterface
{
  /*< private >*/
  GTypeInterface g_iface;

  /*< public >*/

  /**
   * SitAccessibleHypertextInterface::get_n_links:
   * @self: the accessible object
   *
   * Retrieve the number of links in the accessible object.
   *
   * Returns: the number of links
   *
   * Since: 4.22
   */
  unsigned int (* get_n_links) (SitAccessibleHypertext *self);

  /**
   * SitAccessibleHypertextInterface::get_link:
   * @self: the accessible object
   * @index: the index of the link
   *
   * Retrieve the n-th link in the accessible object.
   *
   * @index must be smaller than the number of links.
   *
   * Returns: (transfer none): the link
   *
   * Since: 4.22
   */
  SitAccessibleHyperlink *
               (* get_link) (SitAccessibleHypertext *self,
                             unsigned int            index);

  /**
   * SitAccessibleTextInterface::get_link_at:
   * @self: the accessible object
   * @offset: the character offset
   *
   * Retrieves the index of the link at the given character offset.
   *
   * Note that this method will return `G_MAXUINT` if the object
   * does not contain text.
   *
   * Returns: index of the link at the given character offset, or
   *   `G_MAXUINT` if there is no link
   *
   * Since: 4.22
   */
  unsigned int (* get_link_at) (SitAccessibleHypertext *self,
                                unsigned int            offset);
};

SIT_AVAILABLE_IN_4_22
SitAccessibleHyperlink * sit_accessible_hyperlink_new (SitAccessibleHypertext *parent,
                                                       unsigned int            index,
                                                       const char             *uri,
                                                       SitAccessibleTextRange *bounds);

SIT_AVAILABLE_IN_4_22
void sit_accessible_hyperlink_set_platform_state (SitAccessibleHyperlink     *self,
                                                  SitAccessiblePlatformState  state,
                                                  gboolean                    enabled);

G_END_DECLS
