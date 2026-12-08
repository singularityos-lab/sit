/* sitcupsutils.h
 * Copyright (C) 2006 John (J5) Palmieri <johnp@redhat.com>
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

#include <glib.h>
#include <cups/cups.h>
#include <cups/language.h>
#include <cups/http.h>
#include <cups/ipp.h>

G_BEGIN_DECLS

typedef struct _SitCupsRequest        SitCupsRequest;
typedef struct _SitCupsResult         SitCupsResult;
typedef struct _SitCupsConnectionTest SitCupsConnectionTest;

typedef enum
{
  SIT_CUPS_ERROR_HTTP,
  SIT_CUPS_ERROR_IPP,
  SIT_CUPS_ERROR_IO,
  SIT_CUPS_ERROR_AUTH,
  SIT_CUPS_ERROR_GENERAL
} SitCupsErrorType;

typedef enum
{
  SIT_CUPS_POST,
  SIT_CUPS_GET
} SitCupsRequestType;


/*
 * Direction we should be polling the http socket on.
 * We are either reading or writing at each state.
 * This makes it easy for mainloops to connect to poll.
 */
typedef enum
{
  SIT_CUPS_HTTP_IDLE,
  SIT_CUPS_HTTP_READ,
  SIT_CUPS_HTTP_WRITE
} SitCupsPollState;

typedef enum
{
  SIT_CUPS_CONNECTION_AVAILABLE,
  SIT_CUPS_CONNECTION_NOT_AVAILABLE,
  SIT_CUPS_CONNECTION_IN_PROGRESS  
} SitCupsConnectionState;

typedef enum
{
  SIT_CUPS_PASSWORD_NONE,
  SIT_CUPS_PASSWORD_REQUESTED,
  SIT_CUPS_PASSWORD_HAS,
  SIT_CUPS_PASSWORD_APPLIED,
  SIT_CUPS_PASSWORD_NOT_VALID
} SitCupsPasswordState;

struct _SitCupsRequest 
{
  SitCupsRequestType type;

  http_t *http;
  http_status_t last_status;
  ipp_t *ipp_request;

  char *server;
  char *resource;
  GIOChannel *data_io;
  int attempts;

  SitCupsResult *result;

  int state;
  SitCupsPollState poll_state;
  guint64 bytes_received;

  char *password;
  char *username;

  unsigned int own_http : 1;
  unsigned int need_password : 1;
  unsigned int need_auth_info : 1;
  char **auth_info_required;
  char **auth_info;
  SitCupsPasswordState password_state;
};

struct _SitCupsConnectionTest
{
  SitCupsConnectionState at_init;
  http_addrlist_t       *addrlist;
  http_addrlist_t       *current_addr;
  http_addrlist_t       *last_wrong_addr;
  int                    socket;
};

#define SIT_CUPS_REQUEST_START 0
#define SIT_CUPS_REQUEST_DONE 500

/* POST states */
enum 
{
  SIT_CUPS_POST_CONNECT = SIT_CUPS_REQUEST_START,
  SIT_CUPS_POST_SEND,
  SIT_CUPS_POST_WRITE_REQUEST,
  SIT_CUPS_POST_WRITE_DATA,
  SIT_CUPS_POST_CHECK,
  SIT_CUPS_POST_AUTH,
  SIT_CUPS_POST_READ_RESPONSE,
  SIT_CUPS_POST_DONE = SIT_CUPS_REQUEST_DONE
};

/* GET states */
enum
{
  SIT_CUPS_GET_CONNECT = SIT_CUPS_REQUEST_START,
  SIT_CUPS_GET_SEND,
  SIT_CUPS_GET_CHECK,
  SIT_CUPS_GET_AUTH,
  SIT_CUPS_GET_READ_DATA,
  SIT_CUPS_GET_DONE = SIT_CUPS_REQUEST_DONE
};

SitCupsRequest        * sit_cups_request_new_with_username (http_t             *connection,
                                                            SitCupsRequestType  req_type,
                                                            int                 operation_id,
                                                            GIOChannel         *data_io,
                                                            const char         *server,
                                                            const char         *resource,
                                                            const char         *username);
SitCupsRequest        * sit_cups_request_new               (http_t             *connection,
                                                            SitCupsRequestType  req_type,
                                                            int                 operation_id,
                                                            GIOChannel         *data_io,
                                                            const char         *server,
                                                            const char         *resource);
void                    sit_cups_request_ipp_add_string    (SitCupsRequest     *request,
                                                            ipp_tag_t           group,
                                                            ipp_tag_t           tag,
                                                            const char         *name,
                                                            const char         *charset,
                                                            const char         *value);
void                    sit_cups_request_ipp_add_strings   (SitCupsRequest     *request,
                                                            ipp_tag_t           group,
                                                            ipp_tag_t           tag,
                                                            const char         *name,
                                                            int                 num_values,
                                                            const char         *charset,
                                                            const char * const *values);
const char            * sit_cups_request_ipp_get_string    (SitCupsRequest     *request,
                                                            ipp_tag_t           tag,
                                                            const char         *name);
gboolean                sit_cups_request_read_write        (SitCupsRequest     *request,
                                                            gboolean            connect_only);
SitCupsPollState        sit_cups_request_get_poll_state    (SitCupsRequest     *request);
void                    sit_cups_request_free              (SitCupsRequest     *request);
SitCupsResult         * sit_cups_request_get_result        (SitCupsRequest     *request);
gboolean                sit_cups_request_is_done           (SitCupsRequest     *request);
void                    sit_cups_request_encode_option     (SitCupsRequest     *request,
                                                            const char         *option,
                                                            const char         *value);
void                    sit_cups_request_set_ipp_version   (SitCupsRequest     *request,
                                                            int                 major,
                                                            int                 minor);
gboolean                sit_cups_result_is_error           (SitCupsResult      *result);
ipp_t                 * sit_cups_result_get_response       (SitCupsResult      *result);
SitCupsErrorType        sit_cups_result_get_error_type     (SitCupsResult      *result);
int                     sit_cups_result_get_error_status   (SitCupsResult      *result);
int                     sit_cups_result_get_error_code     (SitCupsResult      *result);
const char            * sit_cups_result_get_error_string   (SitCupsResult      *result);
SitCupsConnectionTest * sit_cups_connection_test_new       (const char         *server,
                                                            const int           port);
SitCupsConnectionState  sit_cups_connection_test_get_state (SitCupsConnectionTest *test);
void                    sit_cups_connection_test_free      (SitCupsConnectionTest *test);

G_END_DECLS

