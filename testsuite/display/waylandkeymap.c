#include "config.h"
#include <sit/display.h>
#include "sit/display/wayland/sitkeymap-wayland.h"

typedef struct
{
  const char *name;
  guint keyval;
  SitModifierType state;
  guint translated;
  SitModifierType remaining;
} KeyFixture;

static const KeyFixture fixtures[] = {
  { "super", SIT_KEY_d, SIT_SUPER_MASK, SIT_KEY_d, SIT_SUPER_MASK },
  { "hyper", SIT_KEY_d, SIT_HYPER_MASK, SIT_KEY_d, SIT_HYPER_MASK },
  { "meta", SIT_KEY_d, SIT_META_MASK, SIT_KEY_d, SIT_META_MASK },
  { "control", SIT_KEY_d, SIT_CONTROL_MASK, SIT_KEY_d, SIT_CONTROL_MASK },
  { "alt", SIT_KEY_d, SIT_ALT_MASK, SIT_KEY_d, SIT_ALT_MASK },
  { "shift", SIT_KEY_d, SIT_SHIFT_MASK, SIT_KEY_D, 0 },
  { "super-shift", SIT_KEY_d, SIT_SUPER_MASK | SIT_SHIFT_MASK, SIT_KEY_D, SIT_SUPER_MASK },
  { "hyper-shift", SIT_KEY_d, SIT_HYPER_MASK | SIT_SHIFT_MASK, SIT_KEY_D, SIT_HYPER_MASK },
  { "meta-shift", SIT_KEY_d, SIT_META_MASK | SIT_SHIFT_MASK, SIT_KEY_D, SIT_META_MASK },
  { "super-shift-f1", SIT_KEY_F1, SIT_SUPER_MASK | SIT_SHIFT_MASK, SIT_KEY_F1, SIT_SUPER_MASK | SIT_SHIFT_MASK },
  { "control-super", SIT_KEY_d, SIT_CONTROL_MASK | SIT_SUPER_MASK, SIT_KEY_d, SIT_CONTROL_MASK | SIT_SUPER_MASK },
};

static void
test_consumed (gconstpointer data)
{
  const KeyFixture *fixture = data;
  SitKeymap *keymap = _sit_wayland_keymap_new (NULL);
  SitKeymapKey *keys;
  SitModifierType consumed;
  guint keyval;
  int n_keys;
  int i;

  g_assert_true (sit_keymap_get_entries_for_keyval (keymap, fixture->keyval, &keys, &n_keys));
  for (i = 0; i < n_keys; i++)
    if (keys[i].group == 0 && keys[i].level == 0)
      break;
  g_assert_cmpint (i, <, n_keys);
  g_assert_true (sit_keymap_translate_keyboard_state (keymap, keys[i].keycode,
                                                     fixture->state, 0,
                                                     &keyval, NULL, NULL, &consumed));
  g_test_message ("state 0x%x, consumed 0x%x, remaining 0x%x",
                  fixture->state, consumed, fixture->state & ~consumed);
  g_assert_cmphex (keyval, ==, fixture->translated);
  g_assert_cmphex (fixture->state & ~consumed, ==, fixture->remaining);

  g_free (keys);
  g_object_unref (keymap);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  for (guint i = 0; i < G_N_ELEMENTS (fixtures); i++)
    {
      char *path = g_strdup_printf ("/wayland/keymap/consumed/%s", fixtures[i].name);

      g_test_add_data_func (path, &fixtures[i], test_consumed);
      g_free (path);
    }
  return g_test_run ();
}
