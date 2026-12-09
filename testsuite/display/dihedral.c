#include <sit.h>

#include "sit/display/sitdihedralprivate.h"

static void
test_invariants (void)
{
  g_test_summary ("Verifies inverse dihedrals");

  for (SitDihedral d = SIT_DIHEDRAL_NORMAL; d <= SIT_DIHEDRAL_FLIPPED_270; d++)
    {
      g_assert_cmpint (sit_dihedral_combine (d, SIT_DIHEDRAL_NORMAL), ==, d);
      g_assert_cmpint (sit_dihedral_combine (d, sit_dihedral_invert (d)), ==, SIT_DIHEDRAL_NORMAL);
      g_assert_cmpint (sit_dihedral_combine (sit_dihedral_invert (d), d), ==, SIT_DIHEDRAL_NORMAL);
      g_assert_cmpint (sit_dihedral_invert (sit_dihedral_invert (d)), ==, d);
    }
}

static void
test_combinations (void)
{
#define N0 SIT_DIHEDRAL_NORMAL
#define N90 SIT_DIHEDRAL_90
#define N180 SIT_DIHEDRAL_180
#define N270 SIT_DIHEDRAL_270
#define F0 SIT_DIHEDRAL_FLIPPED
#define F90 SIT_DIHEDRAL_FLIPPED_90
#define F180 SIT_DIHEDRAL_FLIPPED_180
#define F270 SIT_DIHEDRAL_FLIPPED_270

  static SitDihedral expected[8][8] = {
             /* N0,   N90,  N180, N270, F0,   F90,  F180, F270 */
    [N0]    = { N0,   N90,  N180, N270, F0,   F90,  F180, F270 },
    [N90]   = { N90,  N180, N270, N0,   F90,  F180, F270, F0   },
    [N180]  = { N180, N270, N0,   N90,  F180, F270, F0,   F90  },
    [N270]  = { N270, N0,   N90,  N180, F270, F0,   F90,  F180 },
    [F0]    = { F0,   F270, F180, F90,  N0,   N270, N180, N90  },
    [F90]   = { F90,  F0,   F270, F180, N90,  N0,   N270, N180 },
    [F180]  = { F180, F90,  F0,   F270, N180, N90,  N0,   N270 },
    [F270]  = { F270, F180, F90,  F0,   N270, N180, N90,  N0   },
  };

  SitDihedral d1, d2;

  g_test_summary ("Tests that sit_dihedral_combine multiplies dihedrals correctly");

  for (d1 = SIT_DIHEDRAL_NORMAL; d1 <= SIT_DIHEDRAL_FLIPPED_270; d1++)
    {
      for (d2 = SIT_DIHEDRAL_NORMAL; d2 <= SIT_DIHEDRAL_FLIPPED_270; d2++)
        {
          if (sit_dihedral_combine (d1, d2) != expected[d1][d2])
            {
              g_test_message ("d1 = %s, d2 = %s, expected %s, got %s\n",
                              sit_dihedral_get_name (d1),
                              sit_dihedral_get_name (d2),
                              sit_dihedral_get_name (expected[d1][d2]),
                              sit_dihedral_get_name (sit_dihedral_combine (d1, d2)));
            }
          g_assert_cmpint (sit_dihedral_combine (d1, d2), ==, expected[d1][d2]);
        }
    }
}

static void
test_inversions (void)
{
  g_test_summary ("Tests that sit_dihedral_invert yields the expected results");

  g_assert_cmpint (sit_dihedral_invert (SIT_DIHEDRAL_NORMAL),      ==, SIT_DIHEDRAL_NORMAL);
  g_assert_cmpint (sit_dihedral_invert (SIT_DIHEDRAL_90),          ==, SIT_DIHEDRAL_270);
  g_assert_cmpint (sit_dihedral_invert (SIT_DIHEDRAL_180),         ==, SIT_DIHEDRAL_180);
  g_assert_cmpint (sit_dihedral_invert (SIT_DIHEDRAL_270),         ==, SIT_DIHEDRAL_90);
  g_assert_cmpint (sit_dihedral_invert (SIT_DIHEDRAL_FLIPPED),     ==, SIT_DIHEDRAL_FLIPPED);
  g_assert_cmpint (sit_dihedral_invert (SIT_DIHEDRAL_FLIPPED_90),  ==, SIT_DIHEDRAL_FLIPPED_90);
  g_assert_cmpint (sit_dihedral_invert (SIT_DIHEDRAL_FLIPPED_180), ==, SIT_DIHEDRAL_FLIPPED_180);
  g_assert_cmpint (sit_dihedral_invert (SIT_DIHEDRAL_FLIPPED_270), ==, SIT_DIHEDRAL_FLIPPED_270);
}

static void
test_swaps (void)
{
  g_test_summary ("Tests that sit_dihedral_swap yields the expected results");

  g_assert_false (sit_dihedral_swaps_xy (SIT_DIHEDRAL_NORMAL));
  g_assert_true (sit_dihedral_swaps_xy (SIT_DIHEDRAL_90));
  g_assert_false (sit_dihedral_swaps_xy (SIT_DIHEDRAL_180));
  g_assert_true (sit_dihedral_swaps_xy (SIT_DIHEDRAL_270));
  g_assert_false (sit_dihedral_swaps_xy (SIT_DIHEDRAL_FLIPPED));
  g_assert_true (sit_dihedral_swaps_xy (SIT_DIHEDRAL_FLIPPED_90));
  g_assert_false (sit_dihedral_swaps_xy (SIT_DIHEDRAL_FLIPPED_180));
  g_assert_true (sit_dihedral_swaps_xy (SIT_DIHEDRAL_FLIPPED_270));
}

static void
test_associative (void)
{
  g_test_summary ("Verifies that sit_dihedral_combine is associative");

  for (SitDihedral d1 = SIT_DIHEDRAL_NORMAL; d1 <= SIT_DIHEDRAL_FLIPPED_270; d1++)
    for (SitDihedral d2 = SIT_DIHEDRAL_NORMAL; d2 <= SIT_DIHEDRAL_FLIPPED_270; d2++)
      for (SitDihedral d3 = SIT_DIHEDRAL_NORMAL; d3 <= SIT_DIHEDRAL_FLIPPED_270; d3++)
        g_assert_cmpint (sit_dihedral_combine (sit_dihedral_combine (d1, d2), d3), ==,
                         sit_dihedral_combine (d1, sit_dihedral_combine (d2, d3)));
}

int
main (int argc, char *argv[])
{
  sit_test_init (&argc, &argv, NULL);

  g_test_add_func ("/dihedral/inversions", test_inversions);
  g_test_add_func ("/dihedral/swaps", test_swaps);
  g_test_add_func ("/dihedral/combinations", test_combinations);
  g_test_add_func ("/dihedral/invariants", test_invariants);
  g_test_add_func ("/dihedral/associative", test_associative);

  return g_test_run ();
}
