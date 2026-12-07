/* GDK - The GIMP Drawing Kit
 * Copyright (C) 1995-1997 Peter Mattis, Spencer Kimball and Josh MacDonald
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
 * GTK+ at ftp://ftp.gtk.org/pub/gtk/.
 */

static const struct {
  const char *xname, *gdkname;
} gdk_settings_map[] = {
  {"Net/DoubleClickTime",     "gtk-double-click-time"},
  {"Net/DoubleClickDistance", "gtk-double-click-distance"},
  {"Net/DndDragThreshold",    "gtk-dnd-drag-threshold"},
  {"Net/CursorBlink",         "gtk-cursor-blink"},
  {"Net/CursorBlinkTime",     "gtk-cursor-blink-time"},
  {"Net/ThemeName",           "gtk-theme-name"},
  {"Net/IconThemeName",       "gtk-icon-theme-name"},
  {"Sit/ColorPalette",        "gtk-color-palette"},
  {"Sit/FontName",            "gtk-font-name"},
  {"Sit/KeyThemeName",        "gtk-key-theme-name"},
  {"Sit/CursorThemeName",     "gtk-cursor-theme-name"},
  {"Sit/CursorThemeSize",     "gtk-cursor-theme-size"},
  {"Sit/ColorScheme",         "gtk-color-scheme"},
  {"Sit/EnableAnimations",    "gtk-enable-animations"},
  {"Sit/ShowStatusStates",    "gtk-show-status-shapes"},
  {"Xft/Antialias",           "gtk-xft-antialias"},
  {"Xft/Hinting",             "gtk-xft-hinting"},
  {"Xft/HintStyle",           "gtk-xft-hintstyle"},
  {"Xft/RGBA",                "gtk-xft-rgba"},
  {"Xft/DPI",                 "gtk-xft-dpi"},
  {"Sit/EnableAccels",        "gtk-enable-accels"},
  {"Sit/ScrolledWindowPlacement", "gtk-scrolled-window-placement"},
  {"Sit/IMModule",            "gtk-im-module"},
  {"Fontconfig/Timestamp",    "gtk-fontconfig-timestamp"},
  {"Net/SoundThemeName",      "gtk-sound-theme-name"},
  {"Net/EnableInputFeedbackSounds", "gtk-enable-input-feedback-sounds"},
  {"Net/EnableEventSounds",   "gtk-enable-event-sounds"},
  {"Sit/CursorBlinkTimeout",  "gtk-cursor-blink-timeout"},
  {"Sit/ShellShowsAppMenu",   "gtk-shell-shows-app-menu"},
  {"Sit/ShellShowsMenubar",   "gtk-shell-shows-menubar"},
  {"Sit/ShellShowsDesktop",   "gtk-shell-shows-desktop"},
  {"Sit/SessionBusId",        "gtk-session-bus-id"},
  {"Sit/DecorationLayout",    "gtk-decoration-layout"},
  {"Sit/TitlebarDoubleClick", "gtk-titlebar-double-click"},
  {"Sit/TitlebarMiddleClick", "gtk-titlebar-middle-click"},
  {"Sit/TitlebarRightClick", "gtk-titlebar-right-click"},
  {"Sit/DialogsUseHeader",    "gtk-dialogs-use-header"},
  {"Sit/EnablePrimaryPaste",  "gtk-enable-primary-paste"},
  {"Sit/PrimaryButtonWarpsSlider", "gtk-primary-button-warps-slider"},
  {"Sit/RecentFilesMaxAge",   "gtk-recent-files-max-age"},
  {"Sit/RecentFilesEnabled",  "gtk-recent-files-enabled"},
  {"Sit/KeynavUseCaret",      "gtk-keynav-use-caret"},
  {"Sit/OverlayScrolling",    "gtk-overlay-scrolling"},

  /* These are here in order to be recognized, but are not sent to
     gtk as they are handled internally by gdk: */
  {"Gdk/WindowScalingFactor", "gdk-window-scaling-factor"},
  {"Gdk/UnscaledDPI",         "gdk-unscaled-dpi"}
};

static const char *
gdk_from_xsettings_name (const char *xname)
{
  static GHashTable *hash = NULL;
  guint i;

  if (G_UNLIKELY (hash == NULL))
  {
    hash = g_hash_table_new (g_str_hash, g_str_equal);

    for (i = 0; i < G_N_ELEMENTS (gdk_settings_map); i++)
      g_hash_table_insert (hash, (gpointer)gdk_settings_map[i].xname,
                                 (gpointer)gdk_settings_map[i].gdkname);
  }

  return g_hash_table_lookup (hash, xname);
}

