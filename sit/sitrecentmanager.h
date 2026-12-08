/* GTK - The GIMP Toolkit
 * sitrecentmanager.h: a manager for the recently used resources
 *
 * Copyright (C) 2006 Emmanuele Bassi
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/display.h>
#include <time.h>

G_BEGIN_DECLS

#define SIT_TYPE_RECENT_INFO			(sit_recent_info_get_type ())

#define SIT_TYPE_RECENT_MANAGER			(sit_recent_manager_get_type ())
#define SIT_RECENT_MANAGER(obj)			(G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_RECENT_MANAGER, SitRecentManager))
#define SIT_IS_RECENT_MANAGER(obj)		(G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_RECENT_MANAGER))
#define SIT_RECENT_MANAGER_CLASS(klass) 	(G_TYPE_CHECK_CLASS_CAST ((klass), SIT_TYPE_RECENT_MANAGER, SitRecentManagerClass))
#define SIT_IS_RECENT_MANAGER_CLASS(klass)	(G_TYPE_CHECK_CLASS_TYPE ((klass), SIT_TYPE_RECENT_MANAGER))
#define SIT_RECENT_MANAGER_GET_CLASS(obj)	(G_TYPE_INSTANCE_GET_CLASS ((obj), SIT_TYPE_RECENT_MANAGER, SitRecentManagerClass))

typedef struct _SitRecentInfo		SitRecentInfo;
typedef struct _SitRecentData		SitRecentData;
typedef struct _SitRecentManager	SitRecentManager;
typedef struct _SitRecentManagerClass	SitRecentManagerClass;
typedef struct _SitRecentManagerPrivate SitRecentManagerPrivate;

/**
 * SitRecentData:
 * @display_name: a UTF-8 encoded string, containing the name of the recently
 *   used resource to be displayed, or %NULL;
 * @description: a UTF-8 encoded string, containing a short description of
 *   the resource, or %NULL;
 * @mime_type: the MIME type of the resource;
 * @app_name: the name of the application that is registering this recently
 *   used resource;
 * @app_exec: command line used to launch this resource; may contain the
 *   “\%f” and “\%u” escape characters which will be expanded
 *   to the resource file path and URI respectively when the command line
 *   is retrieved;
 * @groups: (array zero-terminated=1): a vector of strings containing
 *   groups names;
 * @is_private: whether this resource should be displayed only by the
 *   applications that have registered it or not.
 *
 * Meta-data to be passed to sit_recent_manager_add_full() when
 * registering a recently used resource.
 **/
struct _SitRecentData
{
  char *display_name;
  char *description;

  char *mime_type;

  char *app_name;
  char *app_exec;

  char **groups;

  gboolean is_private;
};

struct _SitRecentManager
{
  /*< private >*/
  GObject parent_instance;

  SitRecentManagerPrivate *priv;
};

/**
 * SitRecentManagerClass:
 *
 * `SitRecentManagerClass` contains only private data.
 */
struct _SitRecentManagerClass
{
  /*< private >*/
  GObjectClass parent_class;

  void (*changed) (SitRecentManager *manager);

  /* padding for future expansion */
  void (*_sit_recent1) (void);
  void (*_sit_recent2) (void);
  void (*_sit_recent3) (void);
  void (*_sit_recent4) (void);
};

/**
 * SitRecentManagerError:
 * @SIT_RECENT_MANAGER_ERROR_NOT_FOUND: the URI specified does not exists in
 *   the recently used resources list.
 * @SIT_RECENT_MANAGER_ERROR_INVALID_URI: the URI specified is not valid.
 * @SIT_RECENT_MANAGER_ERROR_INVALID_ENCODING: the supplied string is not
 *   UTF-8 encoded.
 * @SIT_RECENT_MANAGER_ERROR_NOT_REGISTERED: no application has registered
 *   the specified item.
 * @SIT_RECENT_MANAGER_ERROR_READ: failure while reading the recently used
 *   resources file.
 * @SIT_RECENT_MANAGER_ERROR_WRITE: failure while writing the recently used
 *   resources file.
 * @SIT_RECENT_MANAGER_ERROR_UNKNOWN: unspecified error.
 *
 * Error codes for `SitRecentManager` operations
 */
typedef enum
{
  SIT_RECENT_MANAGER_ERROR_NOT_FOUND,
  SIT_RECENT_MANAGER_ERROR_INVALID_URI,
  SIT_RECENT_MANAGER_ERROR_INVALID_ENCODING,
  SIT_RECENT_MANAGER_ERROR_NOT_REGISTERED,
  SIT_RECENT_MANAGER_ERROR_READ,
  SIT_RECENT_MANAGER_ERROR_WRITE,
  SIT_RECENT_MANAGER_ERROR_UNKNOWN
} SitRecentManagerError;

/**
 * SIT_RECENT_MANAGER_ERROR:
 *
 * The `GError` domain for `SitRecentManager` errors.
 */
#define SIT_RECENT_MANAGER_ERROR	(sit_recent_manager_error_quark ())
SIT_AVAILABLE_IN_ALL
GQuark 	sit_recent_manager_error_quark (void);


SIT_AVAILABLE_IN_ALL
GType 		  sit_recent_manager_get_type       (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitRecentManager *sit_recent_manager_new            (void);
SIT_AVAILABLE_IN_ALL
SitRecentManager *sit_recent_manager_get_default    (void);

SIT_AVAILABLE_IN_ALL
gboolean          sit_recent_manager_add_item       (SitRecentManager     *manager,
						     const char           *uri);
SIT_AVAILABLE_IN_ALL
gboolean          sit_recent_manager_add_full       (SitRecentManager     *manager,
						     const char           *uri,
						     const SitRecentData  *recent_data);
SIT_AVAILABLE_IN_ALL
gboolean          sit_recent_manager_remove_item    (SitRecentManager     *manager,
						     const char           *uri,
						     GError              **error);
SIT_AVAILABLE_IN_ALL
SitRecentInfo *   sit_recent_manager_lookup_item    (SitRecentManager     *manager,
						     const char           *uri,
						     GError              **error);
SIT_AVAILABLE_IN_ALL
gboolean          sit_recent_manager_has_item       (SitRecentManager     *manager,
						     const char           *uri);
SIT_AVAILABLE_IN_ALL
gboolean          sit_recent_manager_move_item      (SitRecentManager     *manager,
						     const char           *uri,
						     const char           *new_uri,
						     GError              **error);
SIT_AVAILABLE_IN_ALL
GList *           sit_recent_manager_get_items      (SitRecentManager     *manager);
SIT_AVAILABLE_IN_ALL
int               sit_recent_manager_purge_items    (SitRecentManager     *manager,
						     GError              **error);


SIT_AVAILABLE_IN_ALL
GType	              sit_recent_info_get_type             (void) G_GNUC_CONST;

SIT_AVAILABLE_IN_ALL
SitRecentInfo *       sit_recent_info_ref                  (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
void                  sit_recent_info_unref                (SitRecentInfo  *info);

SIT_AVAILABLE_IN_ALL
const char *         sit_recent_info_get_uri              (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
const char *         sit_recent_info_get_display_name     (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
const char *         sit_recent_info_get_description      (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
const char *         sit_recent_info_get_mime_type        (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
GDateTime *          sit_recent_info_get_added            (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
GDateTime *          sit_recent_info_get_modified         (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
GDateTime *          sit_recent_info_get_visited          (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
gboolean             sit_recent_info_get_private_hint     (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
gboolean             sit_recent_info_get_application_info (SitRecentInfo  *info,
                                                           const char     *app_name,
                                                           const char    **app_exec,
                                                           guint          *count,
                                                           GDateTime     **stamp);
SIT_AVAILABLE_IN_ALL
GAppInfo *            sit_recent_info_create_app_info      (SitRecentInfo  *info,
                                                            const char     *app_name,
                                                            GError        **error);
SIT_AVAILABLE_IN_ALL
char **              sit_recent_info_get_applications     (SitRecentInfo  *info,
							    gsize          *length) G_GNUC_MALLOC;
SIT_AVAILABLE_IN_ALL
char *               sit_recent_info_last_application     (SitRecentInfo  *info) G_GNUC_MALLOC;
SIT_AVAILABLE_IN_ALL
gboolean              sit_recent_info_has_application      (SitRecentInfo  *info,
							    const char     *app_name);
SIT_AVAILABLE_IN_ALL
char **              sit_recent_info_get_groups           (SitRecentInfo  *info,
							    gsize          *length) G_GNUC_MALLOC;
SIT_AVAILABLE_IN_ALL
gboolean              sit_recent_info_has_group            (SitRecentInfo  *info,
							    const char     *group_name);
SIT_AVAILABLE_IN_ALL
GIcon *               sit_recent_info_get_gicon            (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
char *               sit_recent_info_get_short_name       (SitRecentInfo  *info) G_GNUC_MALLOC;
SIT_AVAILABLE_IN_ALL
char *               sit_recent_info_get_uri_display      (SitRecentInfo  *info) G_GNUC_MALLOC;
SIT_AVAILABLE_IN_ALL
int                   sit_recent_info_get_age              (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
gboolean              sit_recent_info_is_local             (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
gboolean              sit_recent_info_exists               (SitRecentInfo  *info);
SIT_AVAILABLE_IN_ALL
gboolean              sit_recent_info_match                (SitRecentInfo  *info_a,
							    SitRecentInfo  *info_b);

/* private */
void _sit_recent_manager_sync (void);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRecentManager, g_object_unref)
G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitRecentInfo, sit_recent_info_unref)

G_END_DECLS

