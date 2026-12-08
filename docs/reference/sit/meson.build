# XXX: gi-docgen needs a deps file
expand_content_md_files = [
  'overview.md',
  'broadway.md',
  'wayland.md',
  'getting_started.md',
  'initialization.md',
  'resources.md',
  'building.md',
  'compiling.md',
  'running.md',
  'migrating-2to4.md',
  'migrating-3to4.md',
  'migrating-4to5.md',
  'actions.md',
  'input-handling.md',
  'drawing-model.md',
  'coordinates.md',
  'css-overview.md',
  'css-properties.md',
  'icon-format.md',
  'section-accessibility.md',
  'section-dialogs.md',
  'section-text-widget.md',
  'section-tree-widget.md',
  'section-list-widget.md',
  'section-threading.md',
  'question_index.md',
  'visual_index.md',
  'tools.md',
]

sit_images = []

subdir('images')

if get_option('documentation')
  sit4_toml = configure_file(
    input: 'sit.toml.in',
    output: 'sit.toml',
    configuration: toml_conf,
    install: true,
    install_dir: docs_dir / 'sit',
  )

  custom_target('sit-doc',
    input: [ sit4_toml, sit_gir[0] ],
    output: 'sit',
    command: [
      gidocgen,
      'generate',
      gidocgen_common_args,
      '--add-include-path=@0@'.format(meson.current_build_dir() / '../../../sit'),
      '--config=@INPUT0@',
      '--output-dir=@OUTPUT@',
      '--content-dir=@0@'.format(meson.current_build_dir()),
      '--content-dir=@0@'.format(meson.current_source_dir()),
      '--content-dir=@0@'.format(meson.current_source_dir() / '../display'),
      '--content-dir=@0@'.format(meson.current_source_dir() / '../render'),
      '@INPUT1@',
    ],
    depends: sit_images,
    depend_files: [ expand_content_md_files, display_content_md_files, render_content_md_files ],
    build_by_default: true,
    install: true,
    install_dir: docs_dir,
    install_tag: 'doc',
  )

  test('doc-check-sit',
    gidocgen,
    args: [
      'check',
      '--config', sit4_toml,
      '--add-include-path=@0@'.format(meson.current_build_dir() / '../../../sit'),
      sit_gir[0],
    ],
    depends: sit_gir[0],
    suite: ['docs', 'failing'],
  )
endif

rst2man = find_program('rst2man', 'rst2man.py', required: get_option('man-pages'))
rst2html5 = find_program('rst2html5', 'rst2html5.py', required: get_option('documentation'))

rst_files = [
  [ 'sit-broadwayd', '1' ],
  [ 'sit-builder-tool', '1' ],
  [ 'sit-encode-symbolic-svg', '1', ],
  [ 'sit-image-tool', '1' ],
  [ 'sit-launch', '1', ],
  [ 'sit-query-settings', '1', ],
  [ 'sit-rendernode-tool', '1' ],
  [ 'sit-update-icon-cache', '1', ],
  [ 'sit-path-tool', '1', ],
]

if get_option('build-demos')
  rst_files += [
    [ 'sit-demo', '1', ],
    [ 'sit-demo-application', '1', ],
    [ 'sit-widget-factory', '1', ],
    [ 'sit-node-editor', '1', ],
  ]
endif

rst2x_flags = [
  '--syntax-highlight=none',
  '--halt=warning',
]

if get_option('man-pages')

  foreach rst: rst_files
    man_name = rst[0]
    man_section = rst.get(1, '1')

    custom_target('man-@0@'.format(man_name),
      input: '@0@.rst'.format(man_name),
      output: '@0@.@1@'.format(man_name, man_section),
      command: [
        rst2man,
        rst2x_flags,
        '@INPUT@',
        '@OUTPUT@',
      ],
      install: true,
      install_dir: get_option('mandir') / 'man@0@'.format(man_section),
      install_tag: 'doc',
    )
  endforeach
endif

if get_option('documentation')

  foreach rst: rst_files
    man_name = rst[0]

    custom_target(
      input: '@0@.rst'.format(man_name),
      output: '@0@.html'.format(man_name),
      command: [
        rst2html5,
        rst2x_flags,
        '@INPUT@',
        '@OUTPUT@',
      ],
      install: true,
      install_dir: docs_dir / 'sit',
      install_tag: 'doc',
    )
  endforeach
endif
