/*
 * Copyright © 2012 Red Hat Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Alexander Larsson <alexl@gnome.org>
 */

#pragma once

#include <sit/css/sitcss.h>
#include "sit/css/sitcsstokenizerprivate.h"
#include "sit/css/sitcssparserprivate.h"
#include "sitcssvalueprivate.h"
#include "sittypes.h"

G_BEGIN_DECLS

typedef struct _SitCssKeyframes SitCssKeyframes;

SitCssKeyframes *   _sit_css_keyframes_parse                  (SitCssParser           *parser);

SitCssKeyframes *   _sit_css_keyframes_ref                    (SitCssKeyframes        *keyframes);
void                _sit_css_keyframes_unref                  (SitCssKeyframes        *keyframes);

void                _sit_css_keyframes_print                  (SitCssKeyframes        *keyframes,
                                                               GString                *string);

SitCssKeyframes *   _sit_css_keyframes_compute                (SitCssKeyframes         *keyframes,
                                                               SitStyleProvider        *provider,
                                                               SitCssStyle             *style,
                                                               SitCssStyle             *parent_style);

guint               _sit_css_keyframes_get_n_properties       (SitCssKeyframes        *keyframes) G_GNUC_PURE;
guint               _sit_css_keyframes_get_property_id        (SitCssKeyframes        *keyframes,
                                                               guint                   id);
SitCssValue *       _sit_css_keyframes_get_value              (SitCssKeyframes        *keyframes,
                                                               guint                   id,
                                                               double                  progress,
                                                               SitCssValue            *default_value);

guint               _sit_css_keyframes_get_n_variables        (SitCssKeyframes        *keyframes);
int                 _sit_css_keyframes_get_variable_id        (SitCssKeyframes        *keyframes,
                                                               guint                   id);
SitCssVariableValue *_sit_css_keyframes_get_variable          (SitCssKeyframes        *keyframes,
                                                               guint                   id,
                                                               double                  progress,
                                                               SitCssVariableValue    *default_value);

G_END_DECLS

