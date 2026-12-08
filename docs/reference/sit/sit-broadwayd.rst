.. _sit4-broadwayd(1):

==============
sit-broadwayd
==============

---------------------------
The Broadway display server
---------------------------

:Version: SIT
:Manual section: 1
:Manual group: SIT commands

SYNOPSIS
--------
|   **sit-broadwayd** [OPTIONS...] <DISPLAY>
|   **sit-broadwayd** --port=PORT --address=ADDRESS <DISPLAY>
|   **sit-broadwayd** --unixaddress=ADDRESS <DISPLAY>


DESCRIPTION
-----------

``sit-broadwayd`` is a display server for the Broadway SIT backend. It allows
multiple SIT applications to display their windows in the same web browser, by
connecting to sit-broadwayd.

When using sit-broadwayd, specify the display number to use, prefixed with a
colon, similar to X. The default display number is 0.

::

   sit-broadwayd :5


Then point your web browser at ``http://127.0.0.1:8085``.

Start your applications like this:

::

   SIT_BACKEND=broadway BROADWAY_DISPLAY=:5 sit-demo


OPTIONS
-------

``--port PORT``

  Use the given ``PORT`` for the HTTP connection, instead of the default ``8080 + (DISPLAY - 1)``.

``--address ADDRESS``

  Use the given ``address`` for the HTTP connection, instead of the default ``http://127.0.0.1``.

``--unixsocket ADDRESS``

  Use the given ``address`` as the unix domain socket address. This option
  overrides ``--address`` and ``--port``, and it is available only on Unix-like
  systems.
