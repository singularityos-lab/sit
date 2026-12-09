/*
 * Copyright © 2025 Red Hat, Inc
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
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Authors: Matthias Clasen <mclasen@redhat.com>
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/render.h>
#include <sit/render/sitrendersnapshot.h>
#include <sit/render/sitsymbolicpaintable.h>

G_BEGIN_DECLS

#define SIT_TYPE_SVG (sit_svg_get_type ())

SIT_AVAILABLE_IN_4_22
G_DECLARE_FINAL_TYPE (SitSvg, sit_svg, SIT, SVG, GObject)

SIT_AVAILABLE_IN_4_22
SitSvg *         sit_svg_new               (void);

SIT_AVAILABLE_IN_4_22
SitSvg *         sit_svg_new_from_bytes    (GBytes        *bytes);

SIT_AVAILABLE_IN_4_22
SitSvg *         sit_svg_new_from_resource (const char    *path);

SIT_AVAILABLE_IN_4_22
void             sit_svg_load_from_bytes   (SitSvg        *self,
                                            GBytes        *bytes);

SIT_AVAILABLE_IN_4_22
void             sit_svg_load_from_resource (SitSvg        *self,
                                             const char    *path);

SIT_AVAILABLE_IN_4_22
GBytes *         sit_svg_serialize         (SitSvg        *self);

SIT_AVAILABLE_IN_4_22
gboolean         sit_svg_write_to_file     (SitSvg        *self,
                                            const char    *filename,
                                            GError       **error);

SIT_AVAILABLE_IN_4_22
void             sit_svg_set_weight        (SitSvg        *self,
                                            double         weight);
SIT_AVAILABLE_IN_4_22
double           sit_svg_get_weight        (SitSvg        *self);

SIT_AVAILABLE_IN_4_22
void             sit_svg_set_state         (SitSvg        *self,
                                            unsigned int   state);
SIT_AVAILABLE_IN_4_22
unsigned int     sit_svg_get_state         (SitSvg        *self);

SIT_AVAILABLE_IN_4_22
const char **    sit_svg_get_state_names   (SitSvg        *self,
                                            unsigned int  *length);

SIT_AVAILABLE_IN_4_22
void             sit_svg_set_frame_clock   (SitSvg        *self,
                                            SitFrameClock *clock);

SIT_AVAILABLE_IN_4_22
void             sit_svg_play              (SitSvg        *self);

SIT_AVAILABLE_IN_4_22
void             sit_svg_pause             (SitSvg        *self);

/**
 * SitSvgFeatures:
 * @SIT_SVG_ANIMATIONS: Whether to run animations. If disabled,
 *   state changes are applied without transitions
 * @SIT_SVG_SYSTEM_RESOURCES: Whether to use system resources,
 *   such as fonts. If disabled, only embedded fonts are used
 * @SIT_SVG_EXTERNAL_RESOURCES: Whether to load external
 *   resources, such as images. If disabled, only embedded
 *   images are loaded
 * @SIT_SVG_EXTENSIONS: Whether to allow gpa extensions, such
 *   as states and transitions
 * @SIT_SVG_TRADITIONAL_SYMBOLIC: This feature is meant for
 *   compatibility with old symbolic icons. If this is enabled,
 *   fill and stroke attributes are ignored. The used colors
 *   are derived from symbolic style classes if present, and
 *   the default fill color is the symbolic foreground color.
 *
 * Features of the SVG renderer that can be enabled or disabled.
 *
 * By default, all features except `SIT_SVG_TRADITIONAL_SYMBOLIC`
 * are enabled.
 *
 * New values may be added in the future.
 *
 * Since: 4.22
 */
typedef enum
{
  SIT_SVG_ANIMATIONS           = 1 << 0,
  SIT_SVG_SYSTEM_RESOURCES     = 1 << 1,
  SIT_SVG_EXTERNAL_RESOURCES   = 1 << 2,
  SIT_SVG_EXTENSIONS           = 1 << 3,
  SIT_SVG_TRADITIONAL_SYMBOLIC = 1 << 4,
} SitSvgFeatures;

/**
 * SIT_SVG_DEFAULT_FEATURES:
 *
 * The `SitSvgFeatures` that are enabled by default.
 *
 * Since: 4.22
 */
#define SIT_SVG_DEFAULT_FEATURES \
  (SIT_SVG_ANIMATIONS | \
   SIT_SVG_SYSTEM_RESOURCES | \
   SIT_SVG_EXTERNAL_RESOURCES | \
   SIT_SVG_EXTENSIONS)

SIT_AVAILABLE_IN_4_22
void             sit_svg_set_features      (SitSvg         *self,
                                            SitSvgFeatures  features);

SIT_AVAILABLE_IN_4_22
SitSvgFeatures   sit_svg_get_features      (SitSvg         *self);

typedef enum
{
  SIT_SVG_ERROR_INVALID_SYNTAX,
  SIT_SVG_ERROR_INVALID_ELEMENT,
  SIT_SVG_ERROR_INVALID_ATTRIBUTE,
  SIT_SVG_ERROR_MISSING_ATTRIBUTE,
  SIT_SVG_ERROR_INVALID_REFERENCE,
  SIT_SVG_ERROR_FAILED_UPDATE,
  SIT_SVG_ERROR_FAILED_RENDERING,
  SIT_SVG_ERROR_IGNORED_ELEMENT,
  SIT_SVG_ERROR_LIMITS_EXCEEDED,
  SIT_SVG_ERROR_NOT_IMPLEMENTED,
} SitSvgError;

typedef struct
{
  size_t bytes;
  size_t lines;
  size_t line_chars;
} SitSvgLocation;

#define SIT_SVG_ERROR (sit_svg_error_quark ())

SIT_AVAILABLE_IN_4_22
GQuark       sit_svg_error_quark               (void);
SIT_AVAILABLE_IN_4_22
const char * sit_svg_error_get_element     (const GError *error);
SIT_AVAILABLE_IN_4_22
const char * sit_svg_error_get_attribute   (const GError *error);
SIT_AVAILABLE_IN_4_22
const SitSvgLocation *
              sit_svg_error_get_start      (const GError *error);
SIT_AVAILABLE_IN_4_22
const SitSvgLocation *
              sit_svg_error_get_end        (const GError *error);

G_END_DECLS
