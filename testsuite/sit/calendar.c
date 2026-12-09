#include <glib-object.h>
#include <glib.h>
#include <sit/sit.h>

static void
test_calendar_set_get_properties (void)
{
  SitWidget *calendar;
  GDateTime *date_in;
  GDateTime *date_out;

  calendar = sit_calendar_new ();
  date_in = g_date_time_new_from_iso8601 ("1970-01-01T00:00:00Z", NULL);
  g_object_set (calendar, "date", date_in, NULL);
  g_object_get (calendar, "date", &date_out, NULL);
  g_assert_true (g_date_time_equal (date_in, date_out));
  g_date_time_unref (date_out);
  g_date_time_unref (date_in);
}

static void
test_calendar_set_date (void)
{
  SitWidget *calendar;
  GDateTime *date_in;
  GDateTime *date_out;
  calendar = sit_calendar_new ();
  date_in = g_date_time_new_from_iso8601 ("2110-11-03T20:20:05Z", NULL);
  sit_calendar_set_date (SIT_CALENDAR (calendar), date_in);
  g_object_get (calendar, "date", &date_out, NULL);
  g_assert_true (g_date_time_equal (date_in, date_out));
  g_date_time_unref (date_out);
  g_date_time_unref (date_in);
}

static void
test_calendar_get_date (void)
{
  SitWidget *calendar;
  GDateTime *date_in;
  GDateTime *date_out;
  calendar = sit_calendar_new ();
  date_in = g_date_time_new_from_iso8601 ("0010-11-25T10:20:30Z", NULL);
  g_object_set (calendar, "date", date_in, NULL);
  date_out = sit_calendar_get_date (SIT_CALENDAR (calendar));
  g_assert_true (g_date_time_equal (date_in, date_out));
  g_date_time_unref (date_out);
  g_date_time_unref (date_in);
}

static void
test_calendar_set_get_year (void)
{
  SitWidget *calendar;
  int year;

  calendar = sit_calendar_new ();
  sit_calendar_set_day (SIT_CALENDAR (calendar), 10); /* avoid days that don't exist in all years */

  sit_calendar_set_year (SIT_CALENDAR (calendar), 2024);
  year = sit_calendar_get_year (SIT_CALENDAR (calendar));
  g_assert_cmpint (year, ==, 2024);
}

static void
test_calendar_set_get_month (void)
{
  SitWidget *calendar;
  int month;

  calendar = sit_calendar_new ();
  sit_calendar_set_day (SIT_CALENDAR (calendar), 10); /* avoid days that don't exist in all months */

  sit_calendar_set_month (SIT_CALENDAR (calendar), 1); /* February */
  month = sit_calendar_get_month (SIT_CALENDAR (calendar));
  g_assert_cmpint (month, ==, 1);
}

static void
test_calendar_set_get_day (void)
{
  SitWidget *calendar;
  int day;

  calendar = sit_calendar_new ();
  sit_calendar_set_day (SIT_CALENDAR (calendar), 10);

  sit_calendar_set_day (SIT_CALENDAR (calendar), 11);
  day = sit_calendar_get_day (SIT_CALENDAR (calendar));
  g_assert_cmpint (day, ==, 11);
}

int
main (int argc, char *argv[])
{
  sit_init ();
  (g_test_init) (&argc, &argv, NULL);

  g_test_add_func ("/calendar/set_get_properties", test_calendar_set_get_properties);
  g_test_add_func ("/calendar/set_date", test_calendar_set_date);
  g_test_add_func ("/calendar/get_date", test_calendar_get_date);
  g_test_add_func ("/calendar/set_get_day", test_calendar_set_get_day);
  g_test_add_func ("/calendar/set_get_month", test_calendar_set_get_month);
  g_test_add_func ("/calendar/set_get_year", test_calendar_set_get_year);

  return g_test_run ();
}
