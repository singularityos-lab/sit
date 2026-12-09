
#include "config.h"

#include "sitdihedralprivate.h"

/*< private >
 * sit_dihedral_get_mat2:
 * transform: a dihedral
 * @xx: return location for xx component
 * @xy: return location for xy component
 * @yx: return location for yx component
 * @yy: return location for yy component
 *
 * Gets a 2x2 matrix representing the dihedral transform.
 */
void
sit_dihedral_get_mat2 (SitDihedral  transform,
                       float       *xx,
                       float       *xy,
                       float       *yx,
                       float       *yy)
{
  const float mat[8][2][2] = {
    [SIT_DIHEDRAL_NORMAL] = {
      {  1.0,  0.0 },
      {  0.0,  1.0 }
    },
    [SIT_DIHEDRAL_90] = {
      {  0.0,  1.0 },
      { -1.0,  0.0 }
    },
    [SIT_DIHEDRAL_180] = {
      { -1.0,  0.0 },
      {  0.0, -1.0 }
    },
    [SIT_DIHEDRAL_270] = {
      {  0.0, -1.0 },
      {  1.0,  0.0 }
    },
    [SIT_DIHEDRAL_FLIPPED] = {
      { -1.0,  0.0 },
      {  0.0,  1.0 }
    },
    [SIT_DIHEDRAL_FLIPPED_90] = {
      {  0.0,  1.0 },
      {  1.0,  0.0 }
    },
    [SIT_DIHEDRAL_FLIPPED_180] = {
      {  1.0,  0.0 },
      {  0.0, -1.0 }
    },
    [SIT_DIHEDRAL_FLIPPED_270] = {
      {  0.0, -1.0 },
      { -1.0,  0.0 }
    },
  };

  *xx = mat[transform][0][0];
  *xy = mat[transform][1][0];
  *yx = mat[transform][0][1];
  *yy = mat[transform][1][1];
}

/*< private >
 * sit_dihedral_combine:
 * @first: a dihedral transform
 * @second: another dihedral transform
 *
 * Combines two dihedral transforms.
 *
 * Returns: the dihedral transform that applies @first, then @second
 */
SitDihedral
sit_dihedral_combine (SitDihedral first,
                      SitDihedral second)
{
  return ((second & 4) ^ (first & 4)) |
         ((((second & 3) * (((first & 4) >> 1) + 1)) + first) & 3);
}

/*< private >
 * sit_dihedral_invert:
 * @self: a dihedral transform
 *
 * Inverts a dihedral transform.
 *
 * Returns: the inverse of @self
 */
SitDihedral
sit_dihedral_invert (SitDihedral self)
{
  return ((4 - self) * (((self & 4) >> 1) + 1) & 3) | (self & 4);
}

/*< private >
 * sit_dihedral_swaps_xy:
 * @self: a dihedral transform
 *
 * Returns whether the transform exchanges width and height.
 *
 * Returns: true if the transform exchanges width and height
 */
gboolean
sit_dihedral_swaps_xy (SitDihedral self)
{
  return (self & 1) ? TRUE : FALSE;
}

/*< private >
 * sit_dihedral_get_name:
 * @self: a dihedral transform
 *
 * Returns a name for the transform.
 *
 * This is meant for debug messages.
 *
 * Returns: the name of the transform
 */
const char *
sit_dihedral_get_name (SitDihedral self)
{
  const char *name[] = {
    "normal", "90", "180", "270", "flipped", "flipped-90", "flipped-180", "flipped-270"
  };

  return name[self];
}
