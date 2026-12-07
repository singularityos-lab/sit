gtk3_theme_dir = get_option('datadir') / 'themes' / 'Singularity'

foreach variant: ['light', 'dark']
  custom_target('Singularity GTK 3 theme ' + variant,
    output: variant == 'light' ? 'gtk.css' : 'gtk-dark.css',
    command: [default_theme_build, 'gtk3-' + variant, '@OUTPUT@'],
    depend_files: default_theme_sources,
    build_by_default: true,
    install: true,
    install_dir: gtk3_theme_dir / 'gtk-3.0',
  )
endforeach

install_data('../index.theme', install_dir: gtk3_theme_dir)
