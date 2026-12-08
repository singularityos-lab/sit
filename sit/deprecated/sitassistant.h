/* 
 * GTK - The GIMP Toolkit
 * Copyright (C) 1999  Red Hat, Inc.
 * Copyright (C) 2002  Anders Carlsson <andersca@gnu.org>
 * Copyright (C) 2003  Matthias Clasen <mclasen@redhat.com>
 * Copyright (C) 2005  Carlos Garnacho Parro <carlosg@gnome.org>
 *
 * All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#if !defined (__SIT_H_INSIDE__) && !defined (SIT_COMPILATION)
#error "Only <sit/sit.h> can be included directly."
#endif

#include <sit/sitwindow.h>

G_BEGIN_DECLS

#define SIT_TYPE_ASSISTANT         (sit_assistant_get_type ())
#define SIT_ASSISTANT(o)           (G_TYPE_CHECK_INSTANCE_CAST ((o), SIT_TYPE_ASSISTANT, SitAssistant))
#define SIT_IS_ASSISTANT(o)        (G_TYPE_CHECK_INSTANCE_TYPE ((o), SIT_TYPE_ASSISTANT))

/**
 * SitAssistantPageType:
 * @SIT_ASSISTANT_PAGE_CONTENT: The page has regular contents. Both the
 *  Back and forward buttons will be shown.
 * @SIT_ASSISTANT_PAGE_INTRO: The page contains an introduction to the
 *  assistant task. Only the Forward button will be shown if there is a
 *   next page.
 * @SIT_ASSISTANT_PAGE_CONFIRM: The page lets the user confirm or deny the
 *  changes. The Back and Apply buttons will be shown.
 * @SIT_ASSISTANT_PAGE_SUMMARY: The page informs the user of the changes
 *  done. Only the Close button will be shown.
 * @SIT_ASSISTANT_PAGE_PROGRESS: Used for tasks that take a long time to
 *  complete, blocks the assistant until the page is marked as complete.
 *   Only the back button will be shown.
 * @SIT_ASSISTANT_PAGE_CUSTOM: Used for when other page types are not
 *  appropriate. No buttons will be shown, and the application must
 *  add its own buttons through sit_assistant_add_action_widget().
 *
 * Determines the role of a page inside a `SitAssistant`.
 *
 * The role is used to handle buttons sensitivity and visibility.
 *
 * Note that an assistant needs to end its page flow with a page of type
 * %SIT_ASSISTANT_PAGE_CONFIRM, %SIT_ASSISTANT_PAGE_SUMMARY or
 * %SIT_ASSISTANT_PAGE_PROGRESS to be correct.
 *
 * The Cancel button will only be shown if the page isn’t “committed”.
 * See sit_assistant_commit() for details.
 *
 * Deprecated: 4.10: `SitAssistant` will be removed in SIT 5
 */
typedef enum
{
  SIT_ASSISTANT_PAGE_CONTENT,
  SIT_ASSISTANT_PAGE_INTRO,
  SIT_ASSISTANT_PAGE_CONFIRM,
  SIT_ASSISTANT_PAGE_SUMMARY,
  SIT_ASSISTANT_PAGE_PROGRESS,
  SIT_ASSISTANT_PAGE_CUSTOM
} SitAssistantPageType;

typedef struct _SitAssistant        SitAssistant;

#define SIT_TYPE_ASSISTANT_PAGE (sit_assistant_page_get_type ())
#define SIT_ASSISTANT_PAGE(obj) (G_TYPE_CHECK_INSTANCE_CAST ((obj), SIT_TYPE_ASSISTANT_PAGE, SitAssistantPage))
#define SIT_IS_ASSISTANT_PAGE(obj) (G_TYPE_CHECK_INSTANCE_TYPE ((obj), SIT_TYPE_ASSISTANT_PAGE))

typedef struct _SitAssistantPage SitAssistantPage;

/**
 * SitAssistantPageFunc:
 * @current_page: The page number used to calculate the next page.
 * @data: (closure): user data.
 *
 * Type of callback used to calculate the next page in a `SitAssistant`.
 *
 * It’s called both for computing the next page when the user presses the
 * “forward” button and for handling the behavior of the “last” button.
 *
 * See [method@Sit.Assistant.set_forward_page_func].
 *
 * Returns: The next page number
 */
typedef int (*SitAssistantPageFunc) (int current_page, gpointer data);

SIT_AVAILABLE_IN_ALL
GType                 sit_assistant_page_get_type         (void) G_GNUC_CONST;
SIT_AVAILABLE_IN_ALL
GType                 sit_assistant_get_type              (void) G_GNUC_CONST;
SIT_DEPRECATED_IN_4_10
SitWidget            *sit_assistant_new                   (void);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_next_page             (SitAssistant         *assistant);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_previous_page         (SitAssistant         *assistant);
SIT_DEPRECATED_IN_4_10
int                   sit_assistant_get_current_page      (SitAssistant         *assistant);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_set_current_page      (SitAssistant         *assistant,
                                                           int                   page_num);
SIT_DEPRECATED_IN_4_10
int                   sit_assistant_get_n_pages           (SitAssistant         *assistant);
SIT_DEPRECATED_IN_4_10
SitWidget            *sit_assistant_get_nth_page          (SitAssistant         *assistant,
                                                           int                   page_num);
SIT_DEPRECATED_IN_4_10
int                   sit_assistant_prepend_page          (SitAssistant         *assistant,
                                                           SitWidget            *page);
SIT_DEPRECATED_IN_4_10
int                   sit_assistant_append_page           (SitAssistant         *assistant,
                                                           SitWidget            *page);
SIT_DEPRECATED_IN_4_10
int                   sit_assistant_insert_page           (SitAssistant         *assistant,
                                                           SitWidget            *page,
                                                           int                   position);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_remove_page           (SitAssistant         *assistant,
                                                           int                   page_num);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_set_forward_page_func (SitAssistant         *assistant,
                                                           SitAssistantPageFunc  page_func,
                                                           gpointer              data,
                                                           GDestroyNotify        destroy);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_set_page_type         (SitAssistant         *assistant,
                                                           SitWidget            *page,
                                                           SitAssistantPageType  type);
SIT_DEPRECATED_IN_4_10
SitAssistantPageType  sit_assistant_get_page_type         (SitAssistant         *assistant,
                                                           SitWidget            *page);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_set_page_title        (SitAssistant         *assistant,
                                                           SitWidget            *page,
                                                           const char           *title);
SIT_DEPRECATED_IN_4_10
const char *         sit_assistant_get_page_title        (SitAssistant         *assistant,
                                                           SitWidget            *page);

SIT_DEPRECATED_IN_4_10
void                  sit_assistant_set_page_complete     (SitAssistant         *assistant,
                                                           SitWidget            *page,
                                                           gboolean              complete);
SIT_DEPRECATED_IN_4_10
gboolean              sit_assistant_get_page_complete     (SitAssistant         *assistant,
                                                           SitWidget            *page);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_add_action_widget     (SitAssistant         *assistant,
                                                           SitWidget            *child);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_remove_action_widget  (SitAssistant         *assistant,
                                                           SitWidget            *child);

SIT_DEPRECATED_IN_4_10
void                  sit_assistant_update_buttons_state  (SitAssistant *assistant);
SIT_DEPRECATED_IN_4_10
void                  sit_assistant_commit                (SitAssistant *assistant);

SIT_DEPRECATED_IN_4_10
SitAssistantPage *    sit_assistant_get_page       (SitAssistant     *assistant,
                                                    SitWidget        *child);
SIT_DEPRECATED_IN_4_10
SitWidget *           sit_assistant_page_get_child (SitAssistantPage *page);

SIT_DEPRECATED_IN_4_10
GListModel *          sit_assistant_get_pages (SitAssistant *assistant);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(SitAssistant, g_object_unref)

G_END_DECLS

