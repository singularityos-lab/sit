#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sittypes.h>

G_BEGIN_DECLS

#define SIT_TYPE_LAYOUT_CHILD (sit_layout_child_get_type())

GDK_AVAILABLE_IN_ALL
G_DECLARE_DERIVABLE_TYPE (SitLayoutChild, sit_layout_child, SIT, LAYOUT_CHILD, GObject)

struct _SitLayoutChildClass
{
  /*< private >*/
  GObjectClass parent_class;
};

GDK_AVAILABLE_IN_ALL
SitLayoutManager *      sit_layout_child_get_layout_manager     (SitLayoutChild *layout_child);
GDK_AVAILABLE_IN_ALL
SitWidget *             sit_layout_child_get_child_widget       (SitLayoutChild *layout_child);

G_END_DECLS
