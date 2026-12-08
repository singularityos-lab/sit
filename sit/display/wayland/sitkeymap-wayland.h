/*
 * Copyright © 2025 Red Hat, Inc
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <glib.h>
#include <sit/display/sitkeysprivate.h>

SitKeymap *_sit_wayland_keymap_new (SitDisplay *display);
void       _sit_wayland_keymap_update_from_fd (SitKeymap *keymap,
                                               uint32_t   format,
                                               uint32_t   fd,
                                               uint32_t   size);
struct xkb_state *_sit_wayland_keymap_get_xkb_state (SitKeymap *keymap);
struct xkb_keymap *_sit_wayland_keymap_get_xkb_keymap (SitKeymap *keymap);
gboolean           _sit_wayland_keymap_key_is_modifier (SitKeymap *keymap,
                                                        uint32_t   keycode);
int        _sit_wayland_keymap_get_active_layout_index (SitKeymap *keymap);
char **    _sit_wayland_keymap_get_layout_names (SitKeymap *keymap);

SitModifierType sit_wayland_keymap_get_sit_modifiers (SitKeymap *keymap,
                                                      uint32_t   mods);

