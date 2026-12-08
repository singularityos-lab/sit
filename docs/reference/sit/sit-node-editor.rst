.. _sit4-node-editor(1):

=================
sit-node-editor
=================

-------------------------------
View and edit render node files
-------------------------------

:Version: SIT
:Manual section: 1
:Manual group: SIT commands

SYNOPSIS
--------

|   **sit-node-editor** [OPTIONS...] [FILE]

DESCRIPTION
-----------

``sit-node-editor`` is a utility to show and edit render node files.
Such render node files can be obtained e.g. from the SIT inspector or
as part of the testsuite in the SIT sources.

``sit-node-editor`` is used by SIT developers for debugging and testing,
and it has built-in support for saving testcases as part of the SIT testsuite.

OPTIONS
-------

``-h, --help``

  Show the application help.

``--version``

  Show the program version.

``--reset``

  Don't restore autosaved content and remove autosave files.

ENVIRONMENT
-----------

``SIT_SOURCE_DIR``

  can be set to point to the location where the SIT sources reside, so that
  testcases can be saved to the right location. If unsed, `sit-node-editor``
  checks if the current working directory looks like a SIT checkout, and failing
  that, saves testcase in the the current working directory.
