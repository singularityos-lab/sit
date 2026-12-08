sit_broadway_sources = files([
  'broadway-output.c',
  'broadway-server.c',
  'broadwayd.c',
  'sitbroadway-server.c',
  'sitcairocontext-broadway.c',
  'sitdrawcontext-broadway.c',
  'sitcursor-broadway.c',
  'sitdevice-broadway.c',
  'sitdisplay-broadway.c',
  'sitdnd-broadway.c',
  'sitbroadwayeventsource.c',
  'sitglobals-broadway.c',
  'sitkeys-broadway.c',
  'sitmonitor-broadway.c',
  'sitsurface-broadway.c',
])

sit_broadway_public_headers = [
  'sitbroadwaydisplay.h',
  'sitbroadwaysurface.h',
  'sitbroadwaycursor.h',
  'sitbroadwaymonitor.h',
]

install_headers(sit_broadway_public_headers, 'sitbroadway.h', subdir: 'sit-1/sit/display/broadway/')

sit_broadway_deps = [shmlib]

gen_c_array = find_program('gen-c-array.py')

clienthtml_h = custom_target('clienthtml.h',
  input : 'client.html',
  output : 'clienthtml.h',
  command : [
    gen_c_array,
    '--array-name=client_html',
    '--output=@OUTPUT@',
    '@INPUT@',
  ],
)

broadwayjs_h = custom_target('broadwayjs.h',
  input : ['broadway.js'],
  output : 'broadwayjs.h',
  command : [
    gen_c_array,
    '--array-name=broadway_js',
    '--output=@OUTPUT@',
    '@INPUT0@',
  ],
)

libsit_broadway = static_library('sit-broadway',
  sources: [ clienthtml_h, broadwayjs_h, sit_broadway_sources, sit_display_gen_headers ],
  include_directories: [confinc, sitdisplayinc],
  c_args: [
    '-DSIT_COMPILATION',
    '-DG_LOG_DOMAIN="Sit"',
  ] + common_cflags,
  dependencies: [sit_display_deps, sit_broadway_deps],
)

# sit-broadwayd

broadwayd_syslib = shmlib

executable('sit-broadwayd',
  sources: [
    clienthtml_h,
    broadwayjs_h,
    sitdisplayconfig,
    sitdisplayenum_h,
    'broadwayd.c',
    'broadway-server.c',
    'broadway-output.c',
  ],
  include_directories: [confinc, sitdisplayinc, include_directories('.')],
  c_args: ['-DSIT_COMPILATION', '-DG_LOG_DOMAIN="Sit"', ],
  dependencies: [ broadwayd_syslib, sit_display_deps ],
  install: true,
)
