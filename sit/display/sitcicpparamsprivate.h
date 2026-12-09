#pragma once

#include "sitcicpparams.h"

G_BEGIN_DECLS

typedef struct _SitCicp SitCicp;

struct _SitCicp
{
  guint color_primaries;
  guint transfer_function;
  guint matrix_coefficients;
  SitCicpRange range;
};

/*< private >
 * sit_cicp_equal:
 * @p1: a `SitCicp`
 * @p2: another `SitCicp`
 *
 * Compare two cicp tuples for equality.
 *
 * Note that several cicp values are 'functionally equivalent'.
 * If you are interested in that notion, use sit_cicp_equivalent().
 *
 * Returns: whether @p1 and @p2 are equal
 */
static inline gboolean
sit_cicp_equal (const SitCicp *p1,
                const SitCicp *p2)
{
  return p1->color_primaries == p2->color_primaries &&
         p1->transfer_function == p2->transfer_function &&
         p1->matrix_coefficients == p2->matrix_coefficients &&
         p1->range == p2->range;
}

static inline void
sit_cicp_normalize (const SitCicp *orig,
                    SitCicp       *out)
{
  memcpy (out, orig, sizeof (SitCicp));

  /* ntsc */
  if (out->color_primaries == 6)
    out->color_primaries = 5;

  /* bt709 */
  if (out->transfer_function == 6 ||
      out->transfer_function == 14 ||
      out->transfer_function == 15)
    out->transfer_function = 1;

  /* bt601 */
  if (out->matrix_coefficients == 6)
    out->matrix_coefficients = 5;
}

/*< private >
 * sit_cicp_equivalent:
 * @p1: a `SitCicp`
 * @p2: another `SitCicp`
 *
 * Determine whether two cicp tuples are functionally equivalent.
 *
 * Returns: whether @p1 and @p2 are functionally equivalent
 */
static inline gboolean
sit_cicp_equivalent (const SitCicp *p1,
                     const SitCicp *p2)
{
  SitCicp n1, n2;

  if (sit_cicp_equal (p1, p2))
    return TRUE;

  sit_cicp_normalize (p1, &n1);
  sit_cicp_normalize (p2, &n2);

  return sit_cicp_equal (&n1, &n2);
}

const SitCicp * sit_cicp_params_get_cicp (SitCicpParams *self);

SitCicpParams * sit_cicp_params_new_for_cicp (const SitCicp  *cicp);

G_END_DECLS
