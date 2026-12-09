display_content_md_files = [
]

if get_option('documentation')
  if wayland_enabled
    sit4wayland_toml = configure_file(
      input: 'sit-display-wayland.toml.in',
      output: 'sit-display-wayland.toml',
      configuration: toml_conf,
      install: true,
      install_dir: docs_dir / 'sit-display-wayland',
    )

    custom_target('sit-display-wayland-doc',
      input: [ sit4wayland_toml, sit_wayland_gir[0] ],
      output: 'sit-display-wayland',
      command: [
        gidocgen,
        'generate',
        gidocgen_common_args,
        '--add-include-path=@0@'.format(meson.current_build_dir() / '../../../sit'),
        '--config=@INPUT0@',
        '--output-dir=@OUTPUT@',
        '--content-dir=@0@'.format(meson.current_source_dir()),
        '@INPUT1@',
      ],
      depends: [ sit_gir[0] ],
      depend_files: [ ],
      build_by_default: true,
      install: true,
      install_dir: docs_dir,
    )

    test('doc-check-sit-wayland',
      gidocgen,
      args: [
        'check',
        '--config', sit4wayland_toml,
        '--add-include-path=@0@'.format(meson.current_build_dir() / '../../../sit'),
        sit_wayland_gir[0],
      ],
      depends: sit_wayland_gir[0],
      suite: ['docs'],
    )
  endif
endif
