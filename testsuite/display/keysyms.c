#include <locale.h>
#include <sit/sit.h>

static void
test_keysyms_basic (void)
{
  struct {
    guint keyval;
    const char *name;
    const char *other_name;
  } tests[] = {
    { SIT_KEY_space, "space", NULL },
    { SIT_KEY_a, "a", NULL },
    { SIT_KEY_Thorn, "Thorn", "THORN" },
    { SIT_KEY_Hangul_J_RieulTieut, "Hangul_J_RieulTieut", NULL },
    { SIT_KEY_Page_Up, "Page_Up", NULL },
    { SIT_KEY_KP_Multiply, "KP_Multiply", NULL },
    { SIT_KEY_MonBrightnessUp, "MonBrightnessUp", NULL },
    { 0, NULL }
  };
  int i;

 for (i = 0; tests[i].keyval != 0; i++)
   {
     g_assert_cmpstr (sit_keyval_name (tests[i].keyval), ==, tests[i].name);
     g_assert_cmpuint (sit_keyval_from_name (tests[i].name), ==, tests[i].keyval);
     if (tests[i].other_name)
       g_assert_cmpuint (sit_keyval_from_name (tests[i].other_name), ==, tests[i].keyval);
   }
}

static void
test_keysyms_void (void)
{
  g_assert_cmpuint (sit_keyval_from_name ("NoSuchKeysym"), ==, SIT_KEY_VoidSymbol);
  g_assert_cmpstr (sit_keyval_name (SIT_KEY_VoidSymbol), ==, "0xffffff");
}

static void
test_keysyms_xf86 (void)
{
  g_assert_cmpuint (sit_keyval_from_name ("XF86MonBrightnessUp"), ==, SIT_KEY_MonBrightnessUp);
  g_assert_cmpuint (sit_keyval_from_name ("XF86MonBrightnessDown"), ==, SIT_KEY_MonBrightnessDown);
  g_assert_cmpuint (sit_keyval_from_name ("XF86KbdBrightnessUp"), ==, SIT_KEY_KbdBrightnessUp);
  g_assert_cmpuint (sit_keyval_from_name ("XF86KbdBrightnessDown"), ==, SIT_KEY_KbdBrightnessDown);
  g_assert_cmpuint (sit_keyval_from_name ("XF86Battery"), ==, SIT_KEY_Battery);
  g_assert_cmpuint (sit_keyval_from_name ("XF86Display"), ==, SIT_KEY_Display);

  g_assert_cmpuint (sit_keyval_from_name ("MonBrightnessUp"), ==, SIT_KEY_MonBrightnessUp);
  g_assert_cmpuint (sit_keyval_from_name ("MonBrightnessDown"), ==, SIT_KEY_MonBrightnessDown);
  g_assert_cmpuint (sit_keyval_from_name ("KbdBrightnessUp"), ==, SIT_KEY_KbdBrightnessUp);
  g_assert_cmpuint (sit_keyval_from_name ("KbdBrightnessDown"), ==, SIT_KEY_KbdBrightnessDown);
  g_assert_cmpuint (sit_keyval_from_name ("Battery"), ==, SIT_KEY_Battery);
  g_assert_cmpuint (sit_keyval_from_name ("Display"), ==, SIT_KEY_Display);
}

#define UNICODE_KEYVAL(wc) ((wc) | 0x01000000)

static void
test_key_case (void)
{
  struct {
    guint lower;
    guint upper;
  } tests[] = {
    { SIT_KEY_a, SIT_KEY_A },
    { SIT_KEY_agrave, SIT_KEY_Agrave },
    { SIT_KEY_thorn, SIT_KEY_Thorn },
    { SIT_KEY_oslash, SIT_KEY_Oslash },
    { SIT_KEY_aogonek, SIT_KEY_Aogonek },
    { SIT_KEY_lstroke, SIT_KEY_Lstroke },
    { SIT_KEY_scaron, SIT_KEY_Scaron },
    { SIT_KEY_zcaron, SIT_KEY_Zcaron },
    { SIT_KEY_racute, SIT_KEY_Racute },
    { SIT_KEY_hstroke, SIT_KEY_Hstroke },
    { SIT_KEY_jcircumflex, SIT_KEY_Jcircumflex },
    { SIT_KEY_cabovedot, SIT_KEY_Cabovedot },
    { SIT_KEY_rcedilla, SIT_KEY_Rcedilla },
    { SIT_KEY_eng, SIT_KEY_ENG },
    { SIT_KEY_amacron, SIT_KEY_Amacron },
    { SIT_KEY_Serbian_dje, SIT_KEY_Serbian_DJE },
    { SIT_KEY_Cyrillic_yu, SIT_KEY_Cyrillic_YU },
    { SIT_KEY_Greek_alphaaccent, SIT_KEY_Greek_ALPHAaccent },
    { SIT_KEY_Greek_omega, SIT_KEY_Greek_OMEGA },
    { SIT_KEY_Greek_sigma, SIT_KEY_Greek_SIGMA },

    { SIT_KEY_space, SIT_KEY_space },
    { SIT_KEY_0, SIT_KEY_0 },
    { SIT_KEY_KP_0, SIT_KEY_KP_0 },

    /* Face Savouring Delicious Food */
    { UNICODE_KEYVAL (0x1f60b), UNICODE_KEYVAL (0x1f60b) },
  };
  guint i;

  for (i = 0; i < G_N_ELEMENTS (tests); i++)
    {
      g_assert_true (sit_keyval_is_lower (tests[i].lower));
      g_assert_true (sit_keyval_is_upper (tests[i].upper));
      g_assert_cmpuint (sit_keyval_to_upper (tests[i].lower), ==, tests[i].upper);
      g_assert_cmpuint (sit_keyval_to_lower (tests[i].upper), ==, tests[i].lower);
    }
}

static void
test_key_unicode (void)
{
  struct {
    guint key;
    gunichar ch;
  } tests[] = {
    { SIT_KEY_a, 'a' },
    { SIT_KEY_A, 'A' },
    { SIT_KEY_EuroSign, 0x20ac },
    { UNICODE_KEYVAL (0x1f60b), 0x1f60b },
  },
  oneway_tests[] = {
    { SIT_KEY_KP_0, '0' },
    { SIT_KEY_KP_Divide, '/' },
  };
  guint i;

  for (i = 0; i < G_N_ELEMENTS (tests); i++)
    {
      g_assert_cmpuint (sit_keyval_to_unicode (tests[i].key), ==, tests[i].ch);
      g_assert_cmpuint (sit_unicode_to_keyval (tests[i].ch), ==, tests[i].key);
    }

  for (i = 0; i < G_N_ELEMENTS (oneway_tests); i++)
    {
      g_assert_cmpuint (sit_keyval_to_unicode (tests[i].key), ==, tests[i].ch);
    }
}

int
main (int argc, char *argv[])
{
  setlocale (LC_ALL, "");

  (g_test_init) (&argc, &argv, NULL);
  sit_init ();

  g_test_add_func ("/keysyms/basic", test_keysyms_basic);
  g_test_add_func ("/keysyms/void", test_keysyms_void);
  g_test_add_func ("/keysyms/xf86", test_keysyms_xf86);
  g_test_add_func ("/keys/case", test_key_case);
  g_test_add_func ("/keys/unicode", test_key_unicode);

  return g_test_run ();
}
