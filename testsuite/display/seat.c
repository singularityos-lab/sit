#include <sit/sit.h>

static void
test_list_seats (void)
{
  SitDisplay *display;
  SitSeat *seat0, *seat;
  GList *list, *l;
  gboolean found_default;

  display = sit_display_get_default ();
  seat0 = sit_display_get_default_seat (display);
  if (seat0 != NULL)
    g_assert_true (SIT_IS_SEAT (seat0));

  found_default = FALSE;
  list = sit_display_list_seats (display);

  for (l = list; l; l = l->next)
    {
      seat = l->data;

      g_assert_true (SIT_IS_SEAT (seat));
      g_assert_true (sit_seat_get_display (seat) == display);

      if (seat == seat0)
        found_default = TRUE;
    }

  if (seat0 != NULL)
    g_assert_true (found_default);
  else
    g_assert_true (list == NULL);

  g_list_free (list);
}

static void
test_default_seat (void)
{
  SitDisplay *display, *d;
  SitSeat *seat0;
  SitSeatCapabilities caps;
  SitDevice *pointer0, *keyboard0, *device;
  GList *physical_devices, *tools, *l;
  SitDeviceTool *tool;

  display = sit_display_get_default ();
  seat0 = sit_display_get_default_seat (display);

  if (seat0 == NULL)
    {
      g_test_skip ("Display has no seats");
      return;
    }

  g_assert_true (SIT_IS_SEAT (seat0));

  g_assert_true (sit_seat_get_display (seat0) == display);
  g_object_get (seat0, "display", &d, NULL);
  g_assert_true (display == d);
  g_object_unref (d);

  caps = sit_seat_get_capabilities (seat0);

  g_assert_true (caps != SIT_SEAT_CAPABILITY_NONE);

  pointer0 = sit_seat_get_pointer (seat0);
  physical_devices = sit_seat_get_devices (seat0, SIT_SEAT_CAPABILITY_POINTER);

  if ((caps & SIT_SEAT_CAPABILITY_POINTER) != 0)
    {
      g_assert_nonnull (pointer0);
      g_assert_true (sit_device_get_display (pointer0) == display);
      g_assert_true (sit_device_get_seat (pointer0) == seat0);

      for (l = physical_devices; l; l = l->next)
        {
          device = l->data;
          g_assert_true (sit_device_get_display (device) == display);
          g_assert_true (sit_device_get_seat (device) == seat0);
        }
      g_list_free (physical_devices);
    }
  else
    {
      g_assert_null (pointer0);
      g_assert_null (physical_devices);
    }

  keyboard0 = sit_seat_get_keyboard (seat0);
  physical_devices = sit_seat_get_devices (seat0, SIT_SEAT_CAPABILITY_KEYBOARD);

  if ((caps & SIT_SEAT_CAPABILITY_KEYBOARD) != 0)
    {
      g_assert_nonnull (keyboard0);
      g_assert_true (sit_device_get_display (keyboard0) == display);
      g_assert_true (sit_device_get_seat (keyboard0) == seat0);
      g_assert_true (sit_device_get_source (keyboard0) == SIT_SOURCE_KEYBOARD);

      for (l = physical_devices; l; l = l->next)
        {
          device = l->data;
          g_assert_true (sit_device_get_display (device) == display);
          g_assert_true (sit_device_get_seat (device) == seat0);
          g_assert_true (sit_device_get_source (device) == SIT_SOURCE_KEYBOARD);
        }
      g_list_free (physical_devices);
    }
  else
    {
      g_assert_null (keyboard0);
      g_assert_null (physical_devices);
    }

  tools = sit_seat_get_tools (seat0);
  for (l = tools; l; l = l->next)
    {
      tool = l->data;
      g_assert_true (SIT_IS_DEVICE_TOOL (tool));
    }
  g_list_free (tools);
}

int
main (int argc, char *argv[])
{
  (g_test_init) (&argc, &argv, NULL);

  sit_init ();

  g_test_add_func ("/seat/list", test_list_seats);
  g_test_add_func ("/seat/default", test_default_seat);

  return g_test_run ();
}
