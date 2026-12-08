#include <sit/sit.h>

#define SIT_COMPILATION
#include "sit/display/siteventsprivate.h"

static SitEvent *
key_event_new (SitEventType      event_type,
               SitSurface       *surface,
               SitDevice        *device,
               SitDevice        *source_device,
               guint32           time_,
               guint             keycode,
               SitModifierType   state,
               gboolean          is_modifier,
               SitTranslatedKey *translated,
               SitTranslatedKey *no_lock)
{
  SitKeyEvent *key_event = (SitKeyEvent *) g_type_create_instance (SIT_TYPE_KEY_EVENT);
  SitEvent *event = (SitEvent *) key_event;

  event->event_type = event_type;
  event->surface = g_object_ref (surface);
  event->device = g_object_ref (device);
  event->time = time_;

  key_event->keycode = keycode;
  key_event->state = state;
  key_event->key_is_modifier = is_modifier;
  key_event->translated[0] = *translated;
  key_event->translated[1] = *no_lock;

  return event;
}

static void
test_trigger_basic (void)
{
  SitShortcutTrigger *trigger;

  trigger = sit_never_trigger_get ();

  g_assert_true (SIT_IS_SHORTCUT_TRIGGER (trigger));

  trigger = sit_keyval_trigger_new (SIT_KEY_a, SIT_CONTROL_MASK);
  g_assert_cmpint (sit_keyval_trigger_get_keyval (SIT_KEYVAL_TRIGGER (trigger)), ==, SIT_KEY_a);
  g_assert_cmpint (sit_keyval_trigger_get_modifiers (SIT_KEYVAL_TRIGGER (trigger)), ==, SIT_CONTROL_MASK);
  g_object_unref (trigger);

  trigger = sit_mnemonic_trigger_new (SIT_KEY_u);
  g_assert_cmpint (sit_mnemonic_trigger_get_keyval (SIT_MNEMONIC_TRIGGER (trigger)), ==, SIT_KEY_u);
  g_object_unref (trigger);
}

static void
test_trigger_equal (void)
{
  SitShortcutTrigger *trigger1, *trigger2, *trigger3, *trigger4;
  SitShortcutTrigger *trigger5, *trigger6, *trigger1a, *trigger2a;

  trigger1 = sit_keyval_trigger_new ('u', SIT_CONTROL_MASK);
  trigger2 = g_object_ref (sit_never_trigger_get ());
  trigger3 = sit_alternative_trigger_new (g_object_ref (trigger1), g_object_ref (trigger2));
  trigger4 = sit_alternative_trigger_new (g_object_ref (trigger2), g_object_ref (trigger1));
  trigger5 = sit_keyval_trigger_new ('u', SIT_SHIFT_MASK);
  trigger6 = sit_mnemonic_trigger_new ('u');

  trigger1a = sit_keyval_trigger_new ('u', SIT_CONTROL_MASK);
  trigger2a = g_object_ref (sit_never_trigger_get ());

  g_assert_true (sit_shortcut_trigger_equal (trigger1, trigger1));
  g_assert_true (sit_shortcut_trigger_equal (trigger2, trigger2));
  g_assert_true (sit_shortcut_trigger_equal (trigger3, trigger3));
  g_assert_true (sit_shortcut_trigger_equal (trigger4, trigger4));
  g_assert_true (sit_shortcut_trigger_equal (trigger5, trigger5));
  g_assert_true (sit_shortcut_trigger_equal (trigger6, trigger6));

  g_assert_false (sit_shortcut_trigger_equal (trigger1, trigger2));
  g_assert_false (sit_shortcut_trigger_equal (trigger1, trigger3));
  g_assert_false (sit_shortcut_trigger_equal (trigger1, trigger4));
  g_assert_false (sit_shortcut_trigger_equal (trigger1, trigger5));
  g_assert_false (sit_shortcut_trigger_equal (trigger1, trigger6));

  g_assert_false (sit_shortcut_trigger_equal (trigger2, trigger3));
  g_assert_false (sit_shortcut_trigger_equal (trigger2, trigger4));
  g_assert_false (sit_shortcut_trigger_equal (trigger2, trigger5));
  g_assert_false (sit_shortcut_trigger_equal (trigger2, trigger6));

  g_assert_false (sit_shortcut_trigger_equal (trigger3, trigger4));
  g_assert_false (sit_shortcut_trigger_equal (trigger3, trigger5));
  g_assert_false (sit_shortcut_trigger_equal (trigger3, trigger6));

  g_assert_false (sit_shortcut_trigger_equal (trigger4, trigger5));
  g_assert_false (sit_shortcut_trigger_equal (trigger4, trigger6));

  g_assert_false (sit_shortcut_trigger_equal (trigger5, trigger6));

  g_assert_true (sit_shortcut_trigger_equal (trigger1, trigger1a));
  g_assert_true (sit_shortcut_trigger_equal (trigger2, trigger2a));

  g_object_unref (trigger1);
  g_object_unref (trigger2);
  g_object_unref (trigger3);
  g_object_unref (trigger4);
  g_object_unref (trigger5);
  g_object_unref (trigger6);
  g_object_unref (trigger1a);
  g_object_unref (trigger2a);
}

static void
test_trigger_parse_never (void)
{
  SitShortcutTrigger *trigger;

  trigger = sit_shortcut_trigger_parse_string ("never");
  g_assert_true (SIT_IS_NEVER_TRIGGER (trigger));

  g_object_unref (trigger);
}

static void
test_trigger_parse_keyval (void)
{
  const struct
  {
    const char *str;
    SitModifierType modifiers;
    guint keyval;
    int trigger_type;
  } tests[] = {
    { "<Primary><Alt>z", SIT_CONTROL_MASK | SIT_ALT_MASK, 'z' },
    { "<Control>U", SIT_CONTROL_MASK, 'u' },
    { "<Hyper>x", SIT_HYPER_MASK, 'x' },
    { "<Meta>y", SIT_META_MASK, 'y' },
    { "KP_7", 0, SIT_KEY_KP_7 },
    { "<Shift>exclam", SIT_SHIFT_MASK, '!' },
  };

  for (int i = 0; i < G_N_ELEMENTS (tests); i++)
    {
      g_test_message ("Checking: '%s'", tests[i].str);

      SitShortcutTrigger *trigger = sit_shortcut_trigger_parse_string (tests[i].str);

      g_assert_true (SIT_IS_KEYVAL_TRIGGER (trigger));
      g_assert_cmpint (sit_keyval_trigger_get_modifiers (SIT_KEYVAL_TRIGGER (trigger)),
                       ==,
                       tests[i].modifiers);
      g_assert_cmpuint (sit_keyval_trigger_get_keyval (SIT_KEYVAL_TRIGGER (trigger)),
                        ==,
                        tests[i].keyval);
      g_object_unref (trigger);
    }
}

static void
test_trigger_parse_mnemonic (void)
{
  struct
  {
    const char *str;
    guint keyval;
  } tests[] = {
    { "_A", SIT_KEY_a },
    { "_s", SIT_KEY_s },
  };

  for (int i = 0; i < G_N_ELEMENTS (tests); i++)
    {
      g_test_message ("Checking: '%s'", tests[i].str);

      SitShortcutTrigger *trigger = sit_shortcut_trigger_parse_string (tests[i].str);

      g_assert_true (SIT_IS_MNEMONIC_TRIGGER (trigger));
      g_assert_cmpuint (sit_mnemonic_trigger_get_keyval (SIT_MNEMONIC_TRIGGER (trigger)),
                        ==,
                        tests[i].keyval);
      g_object_unref (trigger);
    }
}

static void
test_trigger_parse_alternative (void)
{
  enum
  {
    TRIGGER_NEVER,
    TRIGGER_KEYVAL,
    TRIGGER_MNEMONIC,
    TRIGGER_ALTERNATIVE
  };

  const struct
  {
    const char *str;
    int first;
    int second;
  } tests[] = {
    { "U|<Primary>U", TRIGGER_KEYVAL, TRIGGER_KEYVAL },
    { "_U|<Shift>u", TRIGGER_MNEMONIC, TRIGGER_KEYVAL },
    { "x|_x|<Primary>x", TRIGGER_KEYVAL, TRIGGER_ALTERNATIVE },
  };

  for (int i = 0; i < G_N_ELEMENTS (tests); i++)
    {
      g_test_message ("Checking: '%s'", tests[i].str);

      SitShortcutTrigger *trigger = sit_shortcut_trigger_parse_string (tests[i].str);

      g_assert_true (SIT_IS_ALTERNATIVE_TRIGGER (trigger));

      SitShortcutTrigger *t1 = sit_alternative_trigger_get_first (SIT_ALTERNATIVE_TRIGGER (trigger));

      switch (tests[i].first)
        {
        case TRIGGER_NEVER:
          g_assert_true (SIT_IS_NEVER_TRIGGER (t1));
          break;

        case TRIGGER_KEYVAL:
          g_assert_true (SIT_IS_KEYVAL_TRIGGER (t1));
          break;

        case TRIGGER_MNEMONIC:
          g_assert_true (SIT_IS_MNEMONIC_TRIGGER (t1));
          break;

        case TRIGGER_ALTERNATIVE:
          g_assert_true (SIT_IS_ALTERNATIVE_TRIGGER (t1));
          break;

        default:
          g_assert_not_reached ();
          break;
        }

      SitShortcutTrigger *t2 = sit_alternative_trigger_get_second (SIT_ALTERNATIVE_TRIGGER (trigger));

      switch (tests[i].second)
        {
        case TRIGGER_NEVER:
          g_assert_true (SIT_IS_NEVER_TRIGGER (t2));
          break;

        case TRIGGER_KEYVAL:
          g_assert_true (SIT_IS_KEYVAL_TRIGGER (t2));
          break;

        case TRIGGER_MNEMONIC:
          g_assert_true (SIT_IS_MNEMONIC_TRIGGER (t2));
          break;

        case TRIGGER_ALTERNATIVE:
          g_assert_true (SIT_IS_ALTERNATIVE_TRIGGER (t2));
          break;

        default:
          g_assert_not_reached ();
          break;
        }

      g_object_unref (trigger);
    }
}

static void
test_trigger_parse_invalid (void)
{
  const char *tests[] = {
    "<never>",
    "Never",
    "Foo",
    "<Foo>Nyaa",
    "never|",
    "|never",
  };

  for (int i = 0; i < G_N_ELEMENTS (tests); i++)
    {
      g_test_message ("Checking: '%s'", tests[i]);

      SitShortcutTrigger *trigger = sit_shortcut_trigger_parse_string (tests[i]);

      g_assert_null (trigger);
    }
}

static void
test_trigger_trigger (void)
{
  SitShortcutTrigger *trigger[4];
  SitDisplay *display;
  SitSeat *seat;
  SitSurface *surface;
  SitDevice *device;
  SitEvent *event;
  struct {
    guint keyval;
    SitModifierType state;
    gboolean mnemonic;
    SitKeyMatch result[4];
  } tests[] = {
    { SIT_KEY_a, SIT_CONTROL_MASK, FALSE, { SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_EXACT, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_EXACT } }, 
    { SIT_KEY_a, SIT_CONTROL_MASK, TRUE,  { SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_EXACT, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_EXACT } }, 
    { SIT_KEY_a, SIT_SHIFT_MASK,   FALSE, { SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE } }, 
    { SIT_KEY_a, SIT_SHIFT_MASK,   TRUE,  { SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE } }, 
    { SIT_KEY_u, SIT_SHIFT_MASK,   FALSE, { SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE } }, 
    { SIT_KEY_u, SIT_SHIFT_MASK,   TRUE,  { SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_NONE, SIT_KEY_MATCH_EXACT, SIT_KEY_MATCH_EXACT } }, 
  };
  int i, j;

  display = sit_display_get_default ();
  seat = sit_display_get_default_seat (display);
  if (!seat)
    {
      g_test_skip ("Display has no seat");
      return;
    }

  trigger[0] = g_object_ref (sit_never_trigger_get ());
  trigger[1] = sit_keyval_trigger_new (SIT_KEY_a, SIT_CONTROL_MASK);
  trigger[2] = sit_mnemonic_trigger_new (SIT_KEY_u);
  trigger[3] = sit_alternative_trigger_new (g_object_ref (trigger[1]),
                                            g_object_ref (trigger[2]));

  device = sit_seat_get_keyboard (seat);
  surface = sit_surface_new_toplevel (display);

  for (i = 0; i < G_N_ELEMENTS (tests); i++)
    {
      SitKeymapKey *keys;
      int n_keys;
      SitTranslatedKey translated;

      if (!sit_display_map_keyval (display, tests[i].keyval, &keys, &n_keys))
        continue;

      translated.keyval = tests[i].keyval;
      translated.consumed = 0;
      translated.layout = keys[0].group;
      translated.level = keys[0].level;
      event = key_event_new (SIT_KEY_PRESS,
                             surface,
                             device,
                             device,
                             SIT_CURRENT_TIME,
                             keys[0].keycode,
                             tests[i].state,
                             FALSE,
                             &translated,
                             &translated);
      for (j = 0; j < 4; j++)
        {
          g_assert_cmpint (sit_shortcut_trigger_trigger (trigger[j], event, tests[i].mnemonic), ==, tests[i].result[j]);
        }

      sit_event_unref (event);

      g_free (keys);
    }

  sit_surface_destroy (surface);

  g_object_unref (trigger[0]);
  g_object_unref (trigger[1]);
  g_object_unref (trigger[2]);
  g_object_unref (trigger[3]);
}

static gboolean
callback (SitWidget *widget,
          GVariant  *args,
          gpointer   user_data)
{
  int *callback_count = user_data;
  *callback_count += 1;
  return TRUE;
}

static void
test_action_basic (void)
{
  SitShortcutAction *action;

  action = sit_signal_action_new ("activate");
  g_assert_cmpstr (sit_signal_action_get_signal_name (SIT_SIGNAL_ACTION (action)), ==, "activate");
  g_object_unref (action);

  action = sit_named_action_new ("text.undo");
  g_assert_cmpstr (sit_named_action_get_action_name (SIT_NAMED_ACTION (action)), ==, "text.undo");
  g_object_unref (action);
}

static void
test_action_activate (void)
{
  SitShortcutAction *action;
  SitWidget *widget;
  int callback_count;

  widget = sit_label_new ("");
  g_object_ref_sink (widget);

  action = sit_nothing_action_get ();
  g_assert_false (sit_shortcut_action_activate (action, 0, widget, NULL));

  callback_count = 0;
  action = sit_callback_action_new (callback, &callback_count, NULL);
  g_assert_true (sit_shortcut_action_activate (action, 0, widget, NULL));
  g_assert_cmpint (callback_count, ==, 1);
  g_object_unref (action);

  g_object_unref (widget);
}

static void
test_action_parse (void)
{
  SitShortcutAction *action;

  action = sit_shortcut_action_parse_string ("nothing");
  g_assert_true (SIT_IS_NOTHING_ACTION (action));
  g_object_unref (action);

  action = sit_shortcut_action_parse_string ("activate");
  g_assert_true (SIT_IS_ACTIVATE_ACTION (action));
  g_object_unref (action);

  action = sit_shortcut_action_parse_string ("mnemonic-activate");
  g_assert_true (SIT_IS_MNEMONIC_ACTION (action));
  g_object_unref (action);

  action = sit_shortcut_action_parse_string ("action(win.dark)");
  g_assert_true (SIT_IS_NAMED_ACTION (action));
  g_object_unref (action);

  action = sit_shortcut_action_parse_string ("signal(frob)");
  g_assert_true (SIT_IS_SIGNAL_ACTION (action));
  g_object_unref (action);
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv);

  g_test_add_func ("/shortcuts/trigger/basic", test_trigger_basic);
  g_test_add_func ("/shortcuts/trigger/equal", test_trigger_equal);
  g_test_add_func ("/shortcuts/trigger/parse/never", test_trigger_parse_never);
  g_test_add_func ("/shortcuts/trigger/parse/keyval", test_trigger_parse_keyval);
  g_test_add_func ("/shortcuts/trigger/parse/mnemonic", test_trigger_parse_mnemonic);
  g_test_add_func ("/shortcuts/trigger/parse/alternative", test_trigger_parse_alternative);
  g_test_add_func ("/shortcuts/trigger/parse/invalid", test_trigger_parse_invalid);
  g_test_add_func ("/shortcuts/trigger/trigger", test_trigger_trigger);
  g_test_add_func ("/shortcuts/action/basic", test_action_basic);
  g_test_add_func ("/shortcuts/action/activate", test_action_activate);
  g_test_add_func ("/shortcuts/action/parse", test_action_parse);

  return g_test_run ();
}
