/*
 * Copyright © 2020 Benjamin Otte
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 *
 * Authors: Benjamin Otte <otte@gnome.org>
 */

#include <sit/sit.h>

#define SIT_ARRAY_NO_UNDEF

#include "../../sit/display/sitarrayimpl.c"

static void
sit_array(test_simple) (void)
{
  SitArray v;
  gsize i;

  sit_array(init) (&v);

  for (i = 0; i < 1000; i++)
    {
      g_assert_cmpint (sit_array(get_size) (&v), ==, i);
      g_assert_cmpint (sit_array(get_size) (&v), <=, sit_array(get_capacity) (&v));
      sit_array(append) (&v, i);
#ifdef SIT_ARRAY_NULL_TERMINATED
      g_assert_cmpint (*sit_array(index) (&v, sit_array(get_size) (&v)), ==, 0);
#endif
    }
  g_assert_cmpint (sit_array(get_size) (&v), ==, i);
  g_assert_cmpint (sit_array(get_size) (&v), <=, sit_array(get_capacity) (&v));

  for (i = 0; i < 1000; i++)
    {
      g_assert_cmpint (sit_array(get) (&v, i), ==, i);
    }

  sit_array(clear) (&v);
}

static void
sit_array(test_splice) (void)
{
  SitArray v;
  gsize i, j, sum;
  gsize pos, add, remove;
  int additions[4] = { 0, 1, 2, 3 };

  sit_array(init) (&v);
  sum = 0;

  for (i = 0; i < 1000; i++)
    {
      gsize old_size = sit_array(get_size) (&v);

      pos = g_test_rand_int_range (0, old_size + 1);
      g_assert_true (pos <= old_size);
      remove = g_test_rand_int_range (0, 4);
      remove = MIN (remove, old_size - pos);
      add = g_test_rand_int_range (0, 4);

      for (j = 0; j < remove; j++)
        sum -= sit_array(get) (&v, pos + j);
      for (j = 0; j < add; j++)
        sum += ++additions[j];

      sit_array(splice) (&v, pos, remove, FALSE, additions, add);
      {
        gsize total = 0;
        for (j = 0; j < sit_array(get_size) (&v); j++)
          total += sit_array(get) (&v, j);
        g_assert_cmpint (total, ==, sum);
      }

      g_assert_cmpint (sit_array(get_size) (&v), ==, old_size + add - remove);
      g_assert_cmpint (sit_array(get_size) (&v), <=, sit_array(get_capacity) (&v));
#ifdef SIT_ARRAY_NULL_TERMINATED
      if (sit_array(get_size) (&v))
        g_assert_cmpint (*sit_array(index) (&v, sit_array(get_size) (&v)), ==, 0);
#endif
      for (j = 0; j < add; j++)
        g_assert_cmpint (sit_array(get) (&v, pos + j), ==, additions[j]);
    }

  for (i = 0; i < sit_array(get_size) (&v); i++)
    {
      sum -= sit_array(get) (&v, i);
    }
  g_assert_cmpint (sum, ==, 0);

  sit_array(clear) (&v);
}

#undef _T_
#undef SitArray
#undef sit_array_paste_more
#undef sit_array_paste
#undef sit_array
#undef SIT_ARRAY_REAL_SIZE
#undef SIT_ARRAY_MAX_SIZE

#undef SIT_ARRAY_ELEMENT_TYPE
#undef SIT_ARRAY_NAME
#undef SIT_ARRAY_TYPE_NAME
#undef SIT_ARRAY_PREALLOC
#undef SIT_ARRAY_NULL_TERMINATED

