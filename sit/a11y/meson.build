sit_a11y_src = []
sit_a11y_backends = []
sit_a11y_backend_info = {}

if os_unix
  sit_a11y_backends += 'atspi'
endif

if sit_a11y_backends.contains('atspi')
  sit_a11y_backend_info += { 'atspi': { 'description': 'SIT AT-SPI accessibility support' } }

  subdir('atspi')

  sit_a11y_src += files([
    'sitatspiaction.c',
    'sitatspicache.c',
    'sitatspicomponent.c',
    'sitatspicontext.c',
    'sitatspieditabletext.c',
    'sitatspipango.c',
    'sitatspiroot.c',
    'sitatspiselection.c',
    'sitatspisocket.c',
    'sitatspitextbuffer.c',
    'sitatspitext.c',
    'sitatspiutils.c',
    'sitatspivalue.c',
    'sitatspihypertext.c',
    'sitatspihyperlink.c',
  ])

  sit_atspi_public_headers = files([
    'sitatspisocket.h',
  ])

  install_headers(sit_atspi_public_headers, 'sitatspi.h', subdir: 'sit-1/sit/a11y/')
endif

if accesskit_dep.found()
  sit_a11y_backends += 'accesskit'
endif

if sit_a11y_backends.contains('accesskit')
  sit_a11y_backend_info += { 'accesskit': { 'description': 'SIT AccessKit accessibility support' } }

  sit_a11y_src += files([
    'sitaccesskitcontext.c',
    'sitaccesskitroot.c',
  ])
endif
