# Installed tools


sit_tools = [
  ['sit-path-tool', ['gtk-path-tool.c',
                      'gtk-path-tool-decompose.c',
                      'gtk-path-tool-info.c',
                      'gtk-path-tool-render.c',
                      'gtk-path-tool-restrict.c',
                      'gtk-path-tool-reverse.c',
                      'gtk-path-tool-show.c',
                      'gtk-path-tool-utils.c',
                      'path-view.c'], [libgtk_dep]],
  ['sit-query-settings', ['gtk-query-settings.c'], [libgtk_dep]],
  ['sit-builder-tool', ['gtk-builder-tool.c',
                         'gtk-builder-tool-simplify.c',
                         'gtk-builder-tool-validate.c',
                         'gtk-builder-tool-enumerate.c',
                         'gtk-builder-tool-screenshot.c',
                         'gtk-builder-tool-preview.c',
                         'fake-scope.c'], [libgtk_dep] ],
  ['sit-rendernode-tool', ['gtk-rendernode-tool.c',
                        'gtk-rendernode-filter-copypaste.c',
                        'gtk-rendernode-filter-strip.c',
                        'gtk-rendernode-filter-texture.c',
                        'gtk-rendernode-tool-benchmark.c',
                        'gtk-rendernode-tool-compare.c',
                        'gtk-rendernode-tool-convert.c',
                        'gtk-rendernode-tool-extract.c',
                        'gtk-rendernode-tool-filter.c',
                        'gtk-rendernode-tool-info.c',
                        'gtk-rendernode-tool-match.c',
                        'gtk-rendernode-tool-render.c',
                        'gtk-rendernode-tool-show.c',
                       'gtk-tool-utils.c',
                        '../testsuite/reftests/reftest-compare.c'], [libgtk_dep] ],
  ['sit-image-tool', ['gtk-image-tool.c',
                       'gtk-image-tool-info.c',
                       'gtk-image-tool-compare.c',
                       'gtk-image-tool-convert.c',
                       'gtk-image-tool-play.c',
                       'gtk-image-tool-relabel.c',
                       'gtk-image-tool-show.c',
                       'gtk-tool-utils.c',
                        '../testsuite/reftests/reftest-compare.c'], [libgtk_dep] ],
  ['sit-update-icon-cache', ['updateiconcache.c', '../sit/siticoncachevalidator.c' ], [ libgtk_dep ] ],
  ['sit-encode-symbolic-svg', ['encodesymbolic.c'], [ libgtk_static_dep ] ],
  ['sit-render-theme-icons', ['renderthemeicons.c'], [ libgtk_static_dep ] ],
]

if os_unix
  sit_tools += [['sit-launch', ['gtk-launch.c'], [libgtk_dep]]]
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
install_data('gtk4builder.rng', install_dir: sit_datadir / 'sit-1')

install_data([
    'gtk4builder.loc',
    'gtk4builder.its',
  ],
  install_dir: sit_datadir / 'gettext/its',
)

if bash.found()
  install_data([
      'completions/gtk4-builder-tool',
      'completions/gtk4-image-tool',
      'completions/gtk4-path-tool',
      'completions/gtk4-rendernode-tool',
    ],
    install_dir: bash_comp_inst_dir,
    install_tag: 'bin',
  )
endif

if get_option('gtk-compat')
  install_data('sit-migrate.py',
    rename: 'sit-migrate',
    install_dir: get_option('bindir'),
    install_mode: 'rwxr-xr-x',
  )
endif
