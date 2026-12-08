#pragma once

#include "sitbuildable.h"

G_BEGIN_DECLS

void      sit_buildable_set_buildable_id       (SitBuildable        *buildable,
                                                const char          *id);
void      sit_buildable_add_child              (SitBuildable        *buildable,
                                                SitBuilder          *builder,
                                                GObject             *child,
                                                const char          *type);
GObject * sit_buildable_construct_child        (SitBuildable        *buildable,
                                                SitBuilder          *builder,
                                                const char          *name);
gboolean  sit_buildable_custom_tag_start       (SitBuildable        *buildable,
                                                SitBuilder          *builder,
                                                GObject             *child,
                                                const char          *tagname,
                                                SitBuildableParser  *parser,
                                                gpointer            *data);
void      sit_buildable_custom_tag_end         (SitBuildable        *buildable,
                                                SitBuilder          *builder,
                                                GObject             *child,
                                                const char          *tagname,
                                                gpointer             data);
void      sit_buildable_custom_finished        (SitBuildable        *buildable,
                                                SitBuilder          *builder,
                                                GObject             *child,
                                                const char          *tagname,
                                                gpointer             data);
void      sit_buildable_parser_finished        (SitBuildable        *buildable,
                                                SitBuilder          *builder);
GObject * sit_buildable_get_internal_child     (SitBuildable        *buildable,
                                                SitBuilder          *builder,
                                                const char          *childname);

G_END_DECLS

