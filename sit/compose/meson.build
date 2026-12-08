compose_parse = executable('compose-parse',
  sources: 'compose-parse.c',
  c_args: sit_cargs + common_cflags,
  include_directories: [confinc, sitinc],
  dependencies: libsit_static_dep,
  install: false,
)
