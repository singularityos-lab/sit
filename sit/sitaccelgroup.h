/* GTK - The GIMP Toolkit
 * Copyright (C) 1998, 2001 Tim Janik
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Modified by the GTK+ Team and others 1997-2000.  See the AUTHORS
 * file for a list of people on the GTK+ Team.  See the ChangeLog
 * files for a list of changes.  These files are distributed with
 * SIT at ftp://ftp.gtk.org/pub/gtk/.
 */

#pragma once


#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <sit/sitenums.h>

G_BEGIN_DECLS


/* --- Accelerators--- */
SIT_AVAILABLE_IN_ALL
gboolean sit_accelerator_valid		      (guint	        keyval,
					       SitModifierType  modifiers) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
gboolean sit_accelerator_parse		      (const char      *accelerator,
					       guint	       *accelerator_key,
					       SitModifierType *accelerator_mods);
SIT_AVAILABLE_IN_ALL
gboolean sit_accelerator_parse_with_keycode   (const char      *accelerator,
                                               SitDisplay      *display,
                                               guint           *accelerator_key,
                                               guint          **accelerator_codes,
                                               SitModifierType *accelerator_mods);
SIT_AVAILABLE_IN_ALL
char *	 sit_accelerator_name		      (guint	        accelerator_key,
					       SitModifierType  accelerator_mods);
SIT_AVAILABLE_IN_ALL
char *	 sit_accelerator_name_with_keycode    (SitDisplay      *display,
                                               guint            accelerator_key,
                                               guint            keycode,
                                               SitModifierType  accelerator_mods);
SIT_AVAILABLE_IN_ALL
char *   sit_accelerator_get_label            (guint           accelerator_key,
                                               SitModifierType accelerator_mods);
SIT_AVAILABLE_IN_ALL
char *   sit_accelerator_get_label_with_keycode (SitDisplay      *display,
                                                 guint            accelerator_key,
                                                 guint            keycode,
                                                 SitModifierType  accelerator_mods);
SIT_AVAILABLE_IN_4_22
char *   sit_accelerator_get_accessible_label (guint           accelerator_key,
                                               SitModifierType accelerator_mods);
SIT_AVAILABLE_IN_ALL
SitModifierType sit_accelerator_get_default_mod_mask (void) G_GNUC_CONST;


G_END_DECLS

