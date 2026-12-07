/* example-start calendar calendar.c */
/*
 * Copyright (C) 1998 Cesar Miquel, Shawn T. Amundson, Mattias Grönlund
 * Copyright (C) 2000 Tony Gale
 *
 * This library is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "config.h"
#include <stdio.h>
#include <string.h>
#include <sit/sit.h>

#define DEF_PAD_SMALL 6

#define TM_YEAR_BASE 1900

typedef struct _CalendarData
{
  SitWidget *calendar_widget;
  SitWidget *prev2_sig;
  SitWidget *prev_sig;
  SitWidget *last_sig;
  SitWidget *month;
} CalendarData;

enum
{
  calendar_show_header,
  calendar_show_days,
  calendar_month_change, 
  calendar_show_week,
  calendar_monday_first
};

/*
 * SitCalendar
 */

static char *
calendar_date_to_string (CalendarData *data,
                         const char   *format)
{
  GDateTime *date;
  char *str;

  date = sit_calendar_get_date (SIT_CALENDAR (data->calendar_widget));
  str = g_date_time_format (date, format);

  g_date_time_unref (date);

  return str;
}

static void
calendar_set_signal_strings (char         *sig_str,
				  CalendarData *data)
{
  const char *prev_sig;

  prev_sig = sit_label_get_text (SIT_LABEL (data->prev_sig));
  sit_label_set_text (SIT_LABEL (data->prev2_sig), prev_sig);

  prev_sig = sit_label_get_text (SIT_LABEL (data->last_sig));
  sit_label_set_text (SIT_LABEL (data->prev_sig), prev_sig);
  sit_label_set_text (SIT_LABEL (data->last_sig), sig_str);
}

static void
calendar_day_selected (SitWidget    *widget,
                            CalendarData *data)
{
  char *str = calendar_date_to_string (data, "day-selected: %c");
  calendar_set_signal_strings (str, data);
  g_free (str);
}

static void
calendar_prev_month (SitWidget    *widget,
                          CalendarData *data)
{
  char *str = calendar_date_to_string (data, "prev-month: %c");
  calendar_set_signal_strings (str, data);
  g_free (str);
}

static void
calendar_next_month (SitWidget    *widget,
                     CalendarData *data)
{
  char *str = calendar_date_to_string (data, "next-month: %c");
  calendar_set_signal_strings (str, data);
  g_free (str);

}

static void
calendar_prev_year (SitWidget    *widget,
                    CalendarData *data)
{
  char *str = calendar_date_to_string (data, "prev-year: %c");
  calendar_set_signal_strings (str, data);
  g_free (str);
}

static void
calendar_next_year (SitWidget    *widget,
                    CalendarData *data)
{
  char *str = calendar_date_to_string (data, "next-year: %c");
  calendar_set_signal_strings (str, data);
  g_free (str);
}

static void
flag_toggled_cb (SitCheckButton *button,
                 gpointer        user_data)
{
  struct {
    const char *prop_name;
    const char *label;
    SitWidget *calendar;
  } *data = user_data;

  g_object_set (G_OBJECT (data->calendar), data->prop_name,
                sit_check_button_get_active (SIT_CHECK_BUTTON (button)),
                NULL);
}

static SitWidget*
create_frame (const char *caption,
              SitWidget  *child,
              SitAlign    halign,
              SitAlign    valign)
{
  SitWidget *frame = sit_frame_new ("");
  SitWidget *label = sit_frame_get_label_widget (SIT_FRAME (frame));

  g_object_set (child,
                "margin-top", 6,
                "margin-bottom", 0,
                "margin-start", 18,
                "margin-end", 0,
                "halign", halign,
                "valign", valign,
                NULL);
  sit_label_set_markup (SIT_LABEL (label), caption);

  sit_frame_set_child (SIT_FRAME (frame), child);

  return frame;
}

static void
quit_cb (SitWidget *widget,
         gpointer   data)
{
  gboolean *done = data;

  *done = TRUE;

  g_main_context_wakeup (NULL);
}

static void
create_calendar(void)
{
  static CalendarData calendar_data;

  SitWidget *window, *hpaned, *vbox, *rpane, *hbox;
  SitWidget *calendar = sit_calendar_new ();
  SitWidget *button;
  SitWidget *frame, *label, *bbox;
  int i;
  struct {
    const char *prop_name;
    const char *label;
    SitWidget *calendar;
  } flags[] = {
    { "show-heading", "Show Heading", calendar },
    { "show-day-names", "Show Day Names", calendar },
    { "show-week-numbers", "Show Week Numbers", calendar },
  };
  gboolean done = FALSE;

  window = sit_window_new ();
  sit_window_set_hide_on_close (SIT_WINDOW (window), TRUE);
  sit_window_set_title (SIT_WINDOW (window), "SitCalendar Example");
  g_signal_connect (window, "destroy", G_CALLBACK (quit_cb), &done);

  hpaned = sit_paned_new (SIT_ORIENTATION_HORIZONTAL);
  sit_widget_set_vexpand (hpaned, TRUE);

  /* Calendar widget */

  calendar_data.calendar_widget = calendar;
  frame = create_frame ("<b>Calendar</b>", calendar, SIT_ALIGN_CENTER, SIT_ALIGN_CENTER);
  sit_paned_set_start_child (SIT_PANED (hpaned), frame);
  sit_paned_set_resize_start_child (SIT_PANED (hpaned), TRUE);
  sit_paned_set_shrink_start_child (SIT_PANED (hpaned), FALSE);

  sit_calendar_mark_day (SIT_CALENDAR (calendar), 19);	

  g_signal_connect (calendar, "day-selected", 
		    G_CALLBACK (calendar_day_selected),
		    &calendar_data);
  g_signal_connect (calendar, "prev-month", 
		    G_CALLBACK (calendar_prev_month),
		    &calendar_data);
  g_signal_connect (calendar, "next-month", 
		    G_CALLBACK (calendar_next_month),
		    &calendar_data);
  g_signal_connect (calendar, "prev-year", 
		    G_CALLBACK (calendar_prev_year),
		    &calendar_data);
  g_signal_connect (calendar, "next-year", 
		    G_CALLBACK (calendar_next_year),
		    &calendar_data);

  rpane = sit_box_new (SIT_ORIENTATION_VERTICAL, DEF_PAD_SMALL);
  sit_paned_set_end_child (SIT_PANED (hpaned), rpane);
  sit_paned_set_resize_end_child (SIT_PANED (hpaned), FALSE);
  sit_paned_set_shrink_end_child (SIT_PANED (hpaned), FALSE);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, DEF_PAD_SMALL);
  frame = create_frame ("<b>Options</b>", vbox, SIT_ALIGN_FILL, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (rpane), frame);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, DEF_PAD_SMALL);
  sit_widget_set_halign (hbox, SIT_ALIGN_START);
  sit_widget_set_valign (hbox, SIT_ALIGN_CENTER);
  sit_box_append (SIT_BOX (vbox), hbox);

  /* Build the Right frame with the flags in */

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, 0);
  sit_box_append (SIT_BOX (rpane), vbox);

  for (i = 0; i < G_N_ELEMENTS (flags); i++)
    {
      SitWidget *toggle = sit_check_button_new_with_mnemonic (flags[i].label);
      gboolean value;

      sit_box_append (SIT_BOX (vbox), toggle);

      g_object_get (G_OBJECT (calendar), flags[i].prop_name, &value, NULL);
      sit_check_button_set_active (SIT_CHECK_BUTTON (toggle), value);

      g_signal_connect (toggle, "toggled", G_CALLBACK (flag_toggled_cb), &flags[i]);
    }

  /*
   *  Build the Signal-event part.
   */

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, DEF_PAD_SMALL);
  sit_box_set_homogeneous (SIT_BOX (vbox), TRUE);
  frame = create_frame ("<b>Signal Events</b>", vbox, SIT_ALIGN_FILL, SIT_ALIGN_CENTER);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 3);
  sit_box_append (SIT_BOX (vbox), hbox);
  label = sit_label_new ("Signal:");
  sit_box_append (SIT_BOX (hbox), label);
  calendar_data.last_sig = sit_label_new ("");
  sit_box_append (SIT_BOX (hbox), calendar_data.last_sig);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 3);
  sit_box_append (SIT_BOX (vbox), hbox);
  label = sit_label_new ("Previous signal:");
  sit_box_append (SIT_BOX (hbox), label);
  calendar_data.prev_sig = sit_label_new ("");
  sit_box_append (SIT_BOX (hbox), calendar_data.prev_sig);

  hbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 3);
  sit_box_append (SIT_BOX (vbox), hbox);
  label = sit_label_new ("Second previous signal:");
  sit_box_append (SIT_BOX (hbox), label);
  calendar_data.prev2_sig = sit_label_new ("");
  sit_box_append (SIT_BOX (hbox), calendar_data.prev2_sig);

  /*
   *  Glue everything together
   */

  bbox = sit_box_new (SIT_ORIENTATION_HORIZONTAL, 0);
  sit_widget_set_halign (bbox, SIT_ALIGN_END);

  button = sit_button_new_with_label ("Close");
  g_signal_connect (button, "clicked", G_CALLBACK (quit_cb), &done);
  sit_box_append (SIT_BOX (bbox), button);

  vbox = sit_box_new (SIT_ORIENTATION_VERTICAL, DEF_PAD_SMALL);

  sit_box_append (SIT_BOX (vbox), hpaned);
  sit_box_append (SIT_BOX (vbox), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
  sit_box_append (SIT_BOX (vbox), frame);
  sit_box_append (SIT_BOX (vbox), sit_separator_new (SIT_ORIENTATION_HORIZONTAL));
  sit_box_append (SIT_BOX (vbox), bbox);

  sit_window_set_child (SIT_WINDOW (window), vbox);

  sit_window_set_default_widget (SIT_WINDOW (window), button);

  sit_window_set_default_size (SIT_WINDOW (window), 600, 0);
  g_signal_connect (window, "close-request", G_CALLBACK (quit_cb), &done);
  sit_window_present (SIT_WINDOW (window));

  while (!done)
    g_main_context_iteration (NULL, TRUE);
}


int main(int   argc,
         char *argv[] )
{
  sit_init ();

  if (g_getenv ("SIT_RTL"))
    sit_widget_set_default_direction (SIT_TEXT_DIR_RTL);

  create_calendar();

  return(0);
}
/* example-end */
