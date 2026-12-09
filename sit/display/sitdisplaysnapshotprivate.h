#pragma once

#include "sitdisplaysnapshot.h"

G_BEGIN_DECLS

#define SIT_SNAPSHOT_BASE_CLASS(klass)            (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_SNAPSHOT_BASE, SitSnapshotBaseClass))
#define SIT_IS_SNAPSHOT_BASE_CLASS(klass)         (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_SNAPSHOT_BASE))
#define SIT_SNAPSHOT_BASE_GET_CLASS(obj)          (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_SNAPSHOT_BASE, SitSnapshotBaseClass))

struct _SitSnapshotBase
{
  GObject parent_instance;
};

struct _SitSnapshotBaseClass {
  GObjectClass parent_class;
};

G_END_DECLS

