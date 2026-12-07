sit_print_headers = files([
  'sitpagesetup.h',
  'sitpapersize.h',
  'sitprintcontext.h',
  'sitprintoperation.h',
  'sitprintoperationpreview.h',
  'sitprintsettings.h',
])

sit_print_sources = files([
  'sitpagesetup.c',
  'sitpapersize.c',
  'sitprintcontext.c',
  'sitprintoperation.c',
  'sitprintoperationpreview.c',
  'sitprintsettings.c',
  'sitprintutils.c',
])

print_backends = []
print_backend_sources = []
print_backend_deps = []
print_backend_cflags = []

sit_unix_print_headers = []
sit_unix_print_sources = []

if os_unix
  subdir('backends')

  sit_unix_print_headers += files([
    'sitpagesetupunixdialog.h',
    'sitprintunixdialog.h',
    'sitprinter.h',
    'sitprintjob.h',
  ])

  sit_unix_print_sources += files([
    'sitcustompaperunixdialog.c',
    'sitpagesetupunixdialog.c',
    'sitpagethumbnail.c',
    'sitprintbackend.c',
    'sitprinter.c',
    'sitprinteroption.c',
    'sitprinteroptionset.c',
    'sitprinteroptionwidget.c',
    'sitprintjob.c',
    'sitprintoperation-unix.c',
    'sitprintoperation-portal.c',
    'sitprintunixdialog.c',
  ])
endif

sit_win32_print_headers = []
sit_win32_print_sources = []

if os_win32
  sit_win32_print_sources += files([
    'sitprint-win32.c',
    'sitprintoperation-win32.c',
  ])

  if cc.has_header_symbol('windows.h', 'IPrintDialogCallback')
    cdata.set('HAVE_IPRINTDIALOGCALLBACK', 1)
  endif
endif
