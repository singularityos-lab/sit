# Installed tools


sit_tools = [
  ['sit-path-tool', ['sit-path-tool.c',
                      'sit-path-tool-decompose.c',
                      'sit-path-tool-info.c',
                      'sit-path-tool-render.c',
                      'sit-path-tool-restrict.c',
                      'sit-path-tool-reverse.c',
                      'sit-path-tool-show.c',
                      'sit-path-tool-utils.c',
                      'path-view.c'], [libsit_dep]],
  ['sit-query-settings', ['sit-query-settings.c'], [libsit_dep]],
  ['sit-builder-tool', ['sit-builder-tool.c',
                         'sit-builder-tool-simplify.c',
                         'sit-builder-tool-validate.c',
                         'sit-builder-tool-enumerate.c',
                         'sit-builder-tool-screenshot.c',
                         'sit-builder-tool-preview.c',
                         'fake-scope.c'], [libsit_dep] ],
  ['sit-rendernode-tool', ['sit-rendernode-tool.c',
                        'sit-rendernode-filter-copypaste.c',
                        'sit-rendernode-filter-strip.c',
                        'sit-rendernode-filter-texture.c',
                        'sit-rendernode-tool-benchmark.c',
                        'sit-rendernode-tool-compare.c',
                        'sit-rendernode-tool-convert.c',
                        'sit-rendernode-tool-extract.c',
                        'sit-rendernode-tool-filter.c',
                        'sit-rendernode-tool-info.c',
                        'sit-rendernode-tool-match.c',
                        'sit-rendernode-tool-render.c',
                        'sit-rendernode-tool-show.c',
                       'sit-tool-utils.c',
                        '../testsuite/reftests/reftest-compare.c'], [libsit_dep] ],
  ['sit-image-tool', ['sit-image-tool.c',
                       'sit-image-tool-info.c',
                       'sit-image-tool-compare.c',
                       'sit-image-tool-convert.c',
                       'sit-image-tool-play.c',
                       'sit-image-tool-relabel.c',
                       'sit-image-tool-show.c',
                       'sit-tool-utils.c',
                        '../testsuite/reftests/reftest-compare.c'], [libsit_dep] ],
  ['sit-update-icon-cache', ['updateiconcache.c', '../sit/siticoncachevalidator.c' ], [ libsit_dep ] ],
  ['sit-encode-symbolic-svg', ['encodesymbolic.c'], [ libsit_static_dep ] ],
  ['sit-render-theme-icons', ['renderthemeicons.c'], [ libsit_static_dep ] ],
]

if os_unix
  sit_tools += [['sit-launch', ['sit-launch.c'], [libsit_dep]]]
endif

foreach tool: sit_tools
  tool_name = tool.get(0)
  tool_srcs = tool.get(1)
  tool_deps = tool.get(2)

  exe = executable(tool_name,
    sources: tool_srcs,
    include_directories: [confinc],
    c_args: common_cflags + [ '-DBUILD_TOOLS' ],
    dependencies: tool_deps,
    install: true,
  )

  set_variable(tool_name.underscorify(), exe) # used in testsuites
  meson.override_find_program(tool_name, exe)
endforeach

# Data to install
install_data('sit4builder.rng', install_dir: sit_datadir / 'sit-1')

install_data([
    'sit4builder.loc',
    'sit4builder.its',
  ],
  install_dir: sit_datadir / 'gettext/its',
)

if bash.found()
  install_data([
      'completions/sit-builder-tool',
      'completions/sit-image-tool',
      'completions/sit-path-tool',
      'completions/sit-rendernode-tool',
    ],
    install_dir: bash_comp_inst_dir,
    install_tag: 'bin',
  )
endif

install_data('sit-migrate.py',
  rename: 'sit-migrate',
  install_dir: get_option('bindir'),
  install_mode: 'rwxr-xr-x',
)

install_data('migrate/names.tsv', 'migrate/headers.tsv', 'migrate/css.tsv', 'migrate/env.tsv', 'migrate/settings.txt', 'migrate/members.tsv',
  install_dir: get_option('datadir') / 'sit-1' / 'migrate',
)
