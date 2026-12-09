executable('sit-print-editor',
  sources: ['print-editor.c'],
  c_args: common_cflags,
  dependencies: [ libsit_dep, gmodule_headers_dep, profile_conf_h ],
  include_directories: confinc,
  link_args: extra_demo_ldflags,
  install: true,
)

# desktop file
install_data('org.sinty.sit.PrintEditor4.desktop', install_dir: sit_applicationsdir)

# appdata
install_data('org.sinty.sit.PrintEditor4.appdata.xml', install_dir: sit_appdatadir)

# icons
icontheme_dir = join_paths(sit_datadir, 'icons/hicolor')

foreach size: ['scalable', 'symbolic']
  install_subdir('data/' + size, install_dir: icontheme_dir)
endforeach

if bash.found()
  install_data([ 'completion' ],
    rename: [ 'sit-print-editor' ],
    install_dir: bash_comp_inst_dir,
    install_tag: 'bin',
  )
endif
