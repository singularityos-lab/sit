
sit_display_public_sources = files([
  'sit.c',
  'sitapplaunchcontext.c',
  'sitcairo.c',
  'sitcairocontext.c',
  'sitcicpparams.c',
  'sitclipboard.c',
  'sitcolor.c',
  'sitcolorstate.c',
  'sitcontentdeserializer.c',
  'sitcontentformats.c',
  'sitcontentprovider.c',
  'sitcontentproviderimpl.c',
  'sitcontentserializer.c',
  'sitcursor.c',
  'sitdevice.c',
  'sitdevicepad.c',
  'sitdevicetool.c',
  'sitdihedral.c',
  'sitdisplay.c',
  'sitdisplaymanager.c',
  'sitdmabuf.c',
  'sitdmabufdownloader.c',
  'sitdmabufegl.c',
  'sitdmabufformats.c',
  'sitdmabufformatsbuilder.c',
  'sitdmabuftexture.c',
  'sitdmabuftexturebuilder.c',
  'sitdrag.c',
  'sitdragsurface.c',
  'sitdragsurfacesize.c',
  'sitdrawcontext.c',
  'sitdisplaydrop.c',
  'sitevents.c',
  'filetransferportal.c',
  'sitframeclock.c',
  'sitframeclockidle.c',
  'sitframestats.c',
  'sitframetimings.c',
  'sitgl.c',
  'sitglcontext.c',
  'sitglobals.c',
  'sitgltexture.c',
  'sitgltexturebuilder.c',
  'sithsla.c',
  'sitkeys.c',
  'sitkeyuni.c',
  'sitmemoryformat.c',
  'sitmemorylayout.c',
  'sitmemorytexture.c',
  'sitmemorytexturebuilder.c',
  'sitmonitor.c',
  'sitpaintable.c',
  'sitdisplaypango.c',
  'sitparalleltask.c',
  'sitpipeiostream.c',
  'sitpopup.c',
  'sitpopuplayout.c',
  'sitprofiler.c',
  'sitrectangle.c',
  'sitrgba.c',
  'sitseat.c',
  'sitseatdefault.c',
  'sitdisplaysnapshot.c',
  'sitsubsurface.c',
  'sitsurface.c',
  'sittexture.c',
  'sitdeferredtexture.c',
  'sitscheduler.c',
  'sittexturedownloader.c',
  'sittoplevellayout.c',
  'sittoplevelsize.c',
  'sittoplevel.c',
  'sitvulkancontext.c',
  'loaders/sitpng.c',
  'loaders/sittiff.c',
  'loaders/sitjpeg.c',
  'loaders/sitloader.c',
  'loaders/sitwebp.c',
  'loaders/sitgif.c',
  'loaders/sitbmp.c',
  'loaders/sitico.c',
  'loaders/sitxpm.c',
])

sit_display_public_headers = files([
  'sitapplaunchcontext.h',
  'sitcairo.h',
  'sitcairocontext.h',
  'sitcicpparams.h',
  'sitclipboard.h',
  'sitcolorstate.h',
  'sitcontentdeserializer.h',
  'sitcontentformats.h',
  'sitcontentprovider.h',
  'sitcontentproviderimpl.h',
  'sitcontentserializer.h',
  'sitcursor.h',
  'sitdevice.h',
  'sitdevicepad.h',
  'sitdevicetool.h',
  'sitdisplay.h',
  'sitdisplaymanager.h',
  'sitdrag.h',
  'sitdmabufformats.h',
  'sitdmabuftexture.h',
  'sitdmabuftexturebuilder.h',
  'sitdragsurfacesize.h',
  'sitdrawcontext.h',
  'sitdisplaydrop.h',
  'sitdisplayenums.h',
  'sitevents.h',
  'sitframeclock.h',
  'sitframetimings.h',
  'sitglcontext.h',
  'sitgltexture.h',
  'sitgltexturebuilder.h',
  'sitkeys.h',
  'sitkeysyms.h',
  'sitmemorytexture.h',
  'sitmemorytexturebuilder.h',
  'sitmonitor.h',
  'sitpaintable.h',
  'sitdisplaypango.h',
  'sitrectangle.h',
  'sitrgba.h',
  'sitseat.h',
  'sitdisplaysnapshot.h',
  'sittexture.h',
  'sittexturedownloader.h',
  'sitdisplaytypes.h',
  'sitvulkancontext.h',
  'sitsurface.h',
  'sitpopuplayout.h',
  'sitpopup.h',
  'sittoplevellayout.h',
  'sittoplevelsize.h',
  'sittoplevel.h',
  'sitdragsurface.h',
])
install_headers(sit_display_public_headers, subdir: 'sit-1/sit/display/')
install_headers('../display.h', subdir: 'sit-1/sit')

sit_display_sources = sit_display_public_sources

sit_private_h_sources = files([
  'sitdevicetoolprivate.h',
  'siteventsprivate.h',
  'sithslaprivate.h',
  'sitmonitorprivate.h',
  'sitseatdefaultprivate.h',
  'sittoplevelsizeprivate.h',
])

sit_gresource_xml = configure_file(output: 'sit.gresource.xml',
  input: 'gen-sit-gresources-xml.py',
  command: [
    find_program('gen-sit-gresources-xml.py'),
    meson.current_source_dir(),
    '@OUTPUT@',
  ],
)

sitdisplayresources = gnome.compile_resources('sitdisplayresources',
  sit_gresource_xml,
  source_dir: meson.current_source_dir(),
  c_name: '_sit_display',
  extra_args: '--manual-register',
)

sit_headers = sit_display_public_headers

sit_display_enums = gnome.mkenums_simple('sitdisplayenumtypes',
  sources: sit_display_public_headers,
  decorator: 'SIT_AVAILABLE_IN_ALL',
  body_prefix: '#include "config.h"',
  header_prefix: '#include "version/sitversionmacros.h"\n',
  install_dir: sit_includedir / 'sit-1/sit/display',
  install_header: true,
)

sitdisplayenum_h = sit_display_enums[1]

sit_marshalers = gnome.genmarshal('sitdisplaymarshalers',
  sources: 'sitdisplaymarshalers.list',
  prefix: '_sit_display_marshal',
  valist_marshallers: true,
)

sitdisplaymarshal_h = sit_marshalers[1]

sitdisplayconfig_cdata = configuration_data()
sitdisplayconfig_cdata.set('SIT_WINDOWING_WAYLAND', wayland_enabled)
sitdisplayconfig_cdata.set('SIT_WINDOWING_BROADWAY', broadway_enabled)
sitdisplayconfig_cdata.set('SIT_RENDERING_CAIRO', true)
sitdisplayconfig_cdata.set('SIT_RENDERING_GL', true)
sitdisplayconfig_cdata.set('SIT_RENDERING_VULKAN', have_vulkan)

sitdisplayconfig = configure_file(
  input: 'sitdisplayconfig.h.meson',
  output: 'sitdisplayconfig.h',
  configuration: sitdisplayconfig_cdata,
  install_dir: sit_includedir / 'sit-1/sit/display',
)

sitdisplayversion_cdata = configuration_data()
sitdisplayversion_cdata.set('SIT_MAJOR_VERSION', sit_major_version)
sitdisplayversion_cdata.set('SIT_MINOR_VERSION', sit_minor_version)
sitdisplayversion_cdata.set('SIT_MICRO_VERSION', sit_micro_version)

sitdisplayinc = include_directories('.')
sitwayland_inc = include_directories('wayland')

wlinc = include_directories('.')

sit_display_gen_headers = [
  sitdisplayenum_h,
  sitdisplaymarshal_h,
  sitdisplayconfig,
  sitversionmacros_h,
  sit_visibility_h,
]

sit_display_deps = [
  libm,
  cairo_dep,
  pango_dep,
  fribidi_dep,
  cairogobj_dep,
  glib_dep,
  gobject_dep,
  graphene_dep,
  epoxy_dep,
  platform_gio_dep,
  pangocairo_dep,
  vulkan_dep,
  libdrm_dep,
  png_dep,
  tiff_dep,
  jpeg_dep,
  webp_dep,
  webpdemux_dep,
  gif_dep,
]

if profiler_enabled
  if libsysprof_capture_dep.found()
    sit_display_deps += [libsysprof_capture_dep]
  endif
endif

# add generated sit sources
sit_display_sources += [
  sitdisplayconfig,
  sit_display_enums,
  sit_marshalers,
  sitdisplayresources,
  sitversionmacros_h,
  sit_visibility_h,
  sit_private_h_sources,
  sit_display_public_headers
]

if wayland_enabled or broadway_enabled
  if cc.has_function('shm_open')
    shmlib = []
  elif cc.has_function('shm_open', args : '-lrt')
    shmlib = cc.find_library('rt')
  else
    shmlib = []
  endif
endif

libsit_c_args = [
  '-DSIT_COMPILATION',
  '-DG_LOG_DOMAIN="Sit"',
]

sit_backends = []
sit_backends_gen_headers = []  # non-public generated headers
foreach backend : ['broadway', 'wayland']
  if get_variable('@0@_enabled'.format(backend))
    subdir(backend)
    sit_display_deps += get_variable('sit_@0@_deps'.format(backend))
    sit_backends += get_variable('libsit_@0@'.format(backend))
    # Special-case this for now to work around Meson bug with get_variable()
    # fallback being an empty array, or any array (#1481)
    if backend == 'wayland'
      sit_backends_gen_headers += get_variable('sit_@0@_gen_headers'.format(backend))
    endif
  endif
endforeach

if sit_backends.length() == 0
  error('No backends enabled')
endif

libsit_display = static_library('sit',
  sources: [sit_display_sources, sit_backends_gen_headers, sit_display_gen_headers],
  dependencies: sit_display_deps + [libsit_css_dep],
  link_with: [libsit_css],
  include_directories: [confinc, wlinc],
  c_args: libsit_c_args + common_cflags,
  link_whole: sit_backends,
)

# We don't have link_with: to internal static libs here on purpose, just
# list the dependencies and generated headers and such, for use in the
# "public" libsit_dep used by internal executables.
libsit_display_dep = declare_dependency(
  sources: ['../display.h', sit_display_gen_headers],
  include_directories: [confinc, wlinc],
  dependencies: sit_display_deps + [libsit_css_dep],
)
