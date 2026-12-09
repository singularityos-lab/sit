/* GTK - The GIMP Toolkit
 * Copyright (C) 2017 Benjamin Otte <otte@gnome.org>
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

#pragma once

#include <sit/sit.h>

G_BEGIN_DECLS

#define SIT_TYPE_FISHBOWL                  (sit_fishbowl_get_type ())
#define SIT_FISHBOWL(obj)                  (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_FISHBOWL, SitFishbowl))
#define SIT_FISHBOWL_CLASS(klass)          (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_FISHBOWL, SitFishbowlClass))
#define SIT_IS_FISHBOWL(obj)               (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_FISHBOWL))
#define SIT_IS_FISHBOWL_CLASS(klass)       (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_FISHBOWL))
#define SIT_FISHBOWL_GET_CLASS(obj)        (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_FISHBOWL, SitFishbowlClass))

typedef struct _SitFishbowl              SitFishbowl;
typedef struct _SitFishbowlClass         SitFishbowlClass;

typedef SitWidget * (* SitFishCreationFunc) (void);

struct _SitFishbowl
{
  SitWidget parent;
};

struct _SitFishbowlClass
{
  SitWidgetClass parent_class;
};

GType      sit_fishbowl_get_type          (void) G_GNUC_CONST;

SitWidget* sit_fishbowl_new               (void);

guint      sit_fishbowl_get_count         (SitFishbowl       *fishbowl);
void       sit_fishbowl_set_count         (SitFishbowl       *fishbowl,
                                           guint              count);
gboolean   sit_fishbowl_get_animating     (SitFishbowl       *fishbowl);
void       sit_fishbowl_set_animating     (SitFishbowl       *fishbowl,
                                           gboolean           animating);
gboolean   sit_fishbowl_get_benchmark     (SitFishbowl       *fishbowl);
void       sit_fishbowl_set_benchmark     (SitFishbowl       *fishbowl,
                                           gboolean           benchmark);
double     sit_fishbowl_get_framerate     (SitFishbowl       *fishbowl);
gint64     sit_fishbowl_get_update_delay  (SitFishbowl       *fishbowl);
void       sit_fishbowl_set_update_delay  (SitFishbowl       *fishbowl,
                                           gint64             update_delay);
void       sit_fishbowl_set_creation_func (SitFishbowl       *fishbowl,
                                           SitFishCreationFunc creation_func);

G_END_DECLS
