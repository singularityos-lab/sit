sit_css_public_sources = files([
  'sitcsserror.c',
  'sitcsssection.c',
])

sit_css_private_sources = files([
  'sitcssdataurl.c',
  'sitcssparser.c',
  'sitcssserializer.c',
  'sitcsstokenizer.c',
  'sitcssvariablevalue.c',
])

sit_css_public_headers = files([
  'sitcssenums.h',
  'sitcsserror.h',
  'sitcsslocation.h',
  'sitcsssection.h',
])

install_headers(sit_css_public_headers, 'sitcss.h', subdir: 'sit-1/sit/css')

sit_css_deps = [
  libm,
  glib_dep,
  gobject_dep,
  platform_gio_dep,
]

sit_css_enums = gnome.mkenums('sitcssenumtypes',
  sources: sit_css_public_headers,
  c_template: 'sitcssenumtypes.c.template',
  h_template: 'sitcssenumtypes.h.template',
  install_dir: join_paths(sit_includedir, 'sit-1/sit/css'),
  install_header: true,
)

sit_css_enum_h = sit_css_enums[1]

libgtk_css = static_library('sit_css',
  sources: [
    sit_css_public_sources,
    sit_css_private_sources,
    sit_css_enums,
    gdkversionmacros_h,
    gdk_visibility_h,
  ],
  dependencies: sit_css_deps,
  include_directories: [ confinc, ],
  c_args: [
    '-DSIT_COMPILATION',
    '-DG_LOG_DOMAIN="Sit"',
  ] + common_cflags,
)

# We don't have link_with: to internal static libs here on purpose, just
# list the dependencies and generated headers and such, for use in the
# "public" libgtk_dep used by internal executables.
libgtk_css_dep = declare_dependency(include_directories: [ confinc, ],
  sources: [ sit_css_enum_h ],
  dependencies: sit_css_deps,
)
