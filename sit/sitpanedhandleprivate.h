
#pragma once

#include "sitwidget.h"
#include "sitenums.h"

#define SIT_TYPE_PANED_HANDLE                 (sit_paned_handle_get_type ())
#define SIT_PANED_HANDLE(obj)                 (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_PANED_HANDLE, SitPanedHandle))
#define SIT_PANED_HANDLE_CLASS(klass)         (G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_PANED_HANDLE, SitPanedHandleClass))
#define SIT_IS_PANED_HANDLE(obj)              (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_PANED_HANDLE))
#define SIT_IS_PANED_HANDLE_CLASS(klass)      (G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_PANED_HANDLE))
#define SIT_PANED_HANDLE_GET_CLASS(obj)       (G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_PANED_HANDLE, SitPanedHandleClass))

typedef struct _SitPanedHandle             SitPanedHandle;
typedef struct _SitPanedHandleClass        SitPanedHandleClass;

struct _SitPanedHandle
{
  SitWidget parent_instance;
};

struct _SitPanedHandleClass
{
  SitWidgetClass parent_class;
};

GType      sit_paned_handle_get_type (void) G_GNUC_CONST;

SitWidget *sit_paned_handle_new (void);

