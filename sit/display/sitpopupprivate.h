#pragma once

#include "sitpopup.h"

G_BEGIN_DECLS

struct _SitPopupInterface
{
  GTypeInterface g_iface;

  gboolean      (* present)             (SitPopup       *popup,
                                         int             width,
                                         int             height,
                                         SitPopupLayout *layout);

  SitGravity    (* get_surface_anchor)  (SitPopup       *popup);
  SitGravity    (* get_rect_anchor)     (SitPopup       *popup);
  int           (* get_position_x)      (SitPopup       *popup);
  int           (* get_position_y)      (SitPopup       *popup);
};

typedef enum
{
  SIT_POPUP_PROP_PARENT,
  SIT_POPUP_PROP_AUTOHIDE,
  SIT_POPUP_NUM_PROPERTIES
} SitPopupProperties;

guint sit_popup_install_properties (GObjectClass *object_class,
                                    guint         first_prop);

G_END_DECLS

