/* SIT - The GIMP Drawing Kit
 * Copyright (C) 2023 Red Hat, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/* Uninstalled header defining types and functions internal to SIT */

#pragma once

#include "sitdisplayenumtypes.h"
#include "sitdihedralprivate.h"
#include "sitsurface.h"
#include <graphene.h>

G_BEGIN_DECLS

typedef struct _SitSubsurface SitSubsurface;
typedef struct _SitSubsurfaceClass SitSubsurfaceClass;

#define SIT_TYPE_SUBSURFACE              (sit_subsurface_get_type ())
#define SIT_SUBSURFACE(object)           (G_TYPE_CHECK_INSTANCE_CAST ((object), SIT_TYPE_SUBSURFACE, SitSubsurface))
#define SIT_SUBSURFACE_CLASS(klass)      (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_SUBSURFACE, SitSubsurfaceClass))
#define SIT_IS_SUBSURFACE(object)        (G_TYPE_CHECK_INSTANCE_TYPE ((object), SIT_TYPE_SUBSURFACE))
#define SIT_SUBSURFACE_GET_CLASS(obj)    (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_SUBSURFACE, SitSubsurfaceClass))

struct _SitSubsurface
{
  GObject parent_instance;

  SitSurface *parent;

  int ref_count;

  gboolean above_parent;
  SitSubsurface *sibling_above;
  SitSubsurface *sibling_below;
};

struct _SitSubsurfaceClass
{
  GObjectClass parent_class;

  gboolean     (* attach)              (SitSubsurface         *subsurface,
                                        SitTexture            *texture,
                                        const graphene_rect_t *source,
                                        const graphene_rect_t *dest,
                                        SitDihedral            transform,
                                        const graphene_rect_t *bg,
                                        gboolean               above,
                                        SitSubsurface         *sibling);
  void         (* detach)              (SitSubsurface         *subsurface);
  SitTexture * (* get_texture)         (SitSubsurface         *subsurface);
  void         (* get_source_rect)     (SitSubsurface         *subsurface,
                                        graphene_rect_t       *rect);
  void         (* get_texture_rect)    (SitSubsurface         *subsurface,
                                        graphene_rect_t       *rect);
  SitDihedral
               (* get_transform)       (SitSubsurface         *subsurface);
  gboolean     (* get_background_rect) (SitSubsurface         *subsurface,
                                        graphene_rect_t       *rect);
};

GType           sit_subsurface_get_type            (void) G_GNUC_CONST;

SitSurface *    sit_subsurface_get_parent          (SitSubsurface         *subsurface);

gboolean        sit_subsurface_attach              (SitSubsurface         *subsurface,
                                                    SitTexture            *texture,
                                                    const graphene_rect_t *source,
                                                    const graphene_rect_t *dest,
                                                    SitDihedral             transform,
                                                    const graphene_rect_t *background,
                                                    gboolean               above,
                                                    SitSubsurface         *sibling);
void            sit_subsurface_detach              (SitSubsurface         *subsurface);
SitTexture *    sit_subsurface_get_texture         (SitSubsurface         *subsurface);
void            sit_subsurface_get_source_rect     (SitSubsurface         *subsurface,
                                                    graphene_rect_t       *rect);
void            sit_subsurface_get_texture_rect    (SitSubsurface         *subsurface,
                                                    graphene_rect_t       *rect);
gboolean        sit_subsurface_is_above_parent     (SitSubsurface         *subsurface);
SitSubsurface * sit_subsurface_get_sibling         (SitSubsurface         *subsurface,
                                                    gboolean               above);
SitDihedral
                sit_subsurface_get_transform       (SitSubsurface         *subsurface);
gboolean        sit_subsurface_get_background_rect (SitSubsurface         *subsurface,
                                                    graphene_rect_t       *rect);
void            sit_subsurface_get_bounds          (SitSubsurface         *subsurface,
                                                    graphene_rect_t       *bounds);

G_END_DECLS

