/* testappchooserbutton.c
 * Copyright (C) 2010 Red Hat, Inc.
 * Authors: Cosimo Cecchi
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

#include "config.h"

#include <stdlib.h>
#include <sit/sit.h>

G_GNUC_BEGIN_IGNORE_DEPRECATIONS

#define CUSTOM_ITEM "custom-item"

static SitWidget *toplevel, *button, *box;
static SitWidget *sel_image, *sel_name;

static void
combo_changed_cb (SitAppChooserButton *chooser_button,
                  gpointer             user_data)
{
  GAppInfo *app_info;

  app_info = sit_app_chooser_get_app_info (SIT_APP_CHOOSER (chooser_button));

  if (app_info == NULL)
    return;

  sit_image_set_from_gicon (SIT_IMAGE (sel_image), g_app_info_get_icon (app_info));
  sit_label_set_text (SIT_LABEL (sel_name), g_app_info_get_display_name (app_info));

  g_object_unref (app_info);
}

static void
special_item_activated_cb (SitAppChooserButton *b,
                           const char *item_name,
                           gpointer user_data)
{
  sit_image_set_from_gicon (SIT_IMAGE (sel_image), g_themed_icon_new ("face-smile"));
  sit_label_set_text (SIT_LABEL (sel_name), "Special Item");
}

static void
action_cb (SitAppChooserButton *b,
           const char *item_name,
           gpointer user_data)
{
  g_print ("Activated custom item %s\n", item_name);
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

int
main (int argc,
      char **argv)
{
  SitWidget *w;
  gboolean done = FALSE;

  sit_init ();

  toplevel = sit_window_new ();

  box = sit_box_new (SIT_ORIENTATION_VERTICAL, 6);
  sit_widget_set_margin_top (box, 12);
  sit_widget_set_margin_bottom (box, 12);
  sit_widget_set_margin_start (box, 12);
  sit_widget_set_margin_end (box, 12);
  sit_window_set_child (SIT_WINDOW (toplevel), box);

  button = sit_app_chooser_button_new ("image/jpeg");
  sit_widget_set_vexpand (button, TRUE);
  sit_box_append (SIT_BOX (box), button);

  g_signal_connect (button, "changed",
                    G_CALLBACK (combo_changed_cb), NULL);

  w = sit_label_new (NULL);
  sit_label_set_markup (SIT_LABEL (w), "<b>Selected app info</b>");
  sit_widget_set_vexpand (w, TRUE);
  sit_box_append (SIT_BOX (box), w);

  w = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 6);
  sit_widget_set_vexpand (w, TRUE);
  sit_box_append (SIT_BOX (box), w);

  sel_image = sit_image_new ();
  sit_widget_set_hexpand (sel_image, TRUE);
  sit_box_append (SIT_BOX (w), sel_image);
  sel_name = sit_label_new (NULL);
  sit_widget_set_hexpand (sel_name, TRUE);
  sit_box_append (SIT_BOX (w), sel_name);

  sit_app_chooser_button_set_heading (SIT_APP_CHOOSER_BUTTON (button), "Choose one, <i>not</i> two");
  sit_app_chooser_button_append_separator (SIT_APP_CHOOSER_BUTTON (button));
  sit_app_chooser_button_append_custom_item (SIT_APP_CHOOSER_BUTTON (button),
                                             CUSTOM_ITEM,
                                             "Hey, I'm special!",
                                             g_themed_icon_new ("face-smile"));

  /* this one will trigger a warning, and will not be added */
  sit_app_chooser_button_append_custom_item (SIT_APP_CHOOSER_BUTTON (button),
                                             CUSTOM_ITEM,
                                             "Hey, I'm fake!",
                                             g_themed_icon_new ("face-evil"));

  sit_app_chooser_button_set_show_dialog_item (SIT_APP_CHOOSER_BUTTON (button),
                                               TRUE);
  sit_app_chooser_button_set_show_default_item (SIT_APP_CHOOSER_BUTTON (button),
                                                TRUE);

  /* connect to the detailed signal */
  g_signal_connect (button, "custom-item-activated::" CUSTOM_ITEM,
                    G_CALLBACK (special_item_activated_cb), NULL);

  /* connect to the generic signal too */
  g_signal_connect (button, "custom-item-activated",
                    G_CALLBACK (action_cb), NULL);

  /* test refresh on a combo */
  sit_app_chooser_refresh (SIT_APP_CHOOSER (button));

#if 0
  sit_app_chooser_button_set_active_custom_item (SIT_APP_CHOOSER_BUTTON (button),
                                                 CUSTOM_ITEM);
#endif
  sit_window_present (SIT_WINDOW (toplevel));

  g_signal_connect (toplevel, "destroy", G_CALLBACK (quit_cb), &done);

  while (!done)
    g_main_context_iteration (NULL, TRUE);

  return EXIT_SUCCESS;
}
