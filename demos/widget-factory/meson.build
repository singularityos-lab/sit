# demos/widget-factory

widgetfactory_resources = gnome.compile_resources('widgetfactory_resources',
  'widget-factory.gresource.xml',
  source_dir: meson.current_source_dir(),
)

executable('sit-widget-factory',
  sources: ['widget-factory.c', widgetfactory_resources],
  c_args: common_cflags,
  dependencies: [ libsit_dep, gmodule_headers_dep, profile_conf_h ],
  include_directories: confinc,
  link_args: extra_demo_ldflags,
  install: true,
)

# desktop file
install_data('org.sinty.sit.WidgetFactory4.desktop', install_dir: sit_applicationsdir)

# icons
icontheme_dir = join_paths(sit_datadir, 'icons/hicolor')

foreach size: ['scalable', 'symbolic']
  install_subdir('data/' + size, install_dir: icontheme_dir)
endforeach

# appdata
configure_file(
  input: 'org.sinty.sit.WidgetFactory4.appdata.xml.in',
  output: 'org.sinty.sit.WidgetFactory4.appdata.xml',
  configuration: appdata_config,
  install_dir: sit_appdatadir
)

if bash.found()
  install_data([ 'completion' ],
    rename: [ 'sit-widget-factory' ],
    install_dir: bash_comp_inst_dir,
    install_tag: 'bin',
  )
endif
