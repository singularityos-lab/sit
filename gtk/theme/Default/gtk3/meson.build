gtk3_theme_dir = get_option('datadir') / 'themes' / 'Singularity'

foreach variant: ['light', 'dark']
  custom_target('Singularity GTK3 theme ' + variant,
    input: 'gtk3-@0@.scss'.format(variant),
    output: variant == 'light' ? 'gtk.css' : 'gtk-dark.css',
    command: [
      default_theme_python, default_theme_build, sassc, default_theme_accent,
      'gtk3-' + variant, '@INPUT@', '@OUTPUT@',
    ],
    depend_files: default_scss_files + files(
      '../_sass/gtk/_drawing-3.20.scss',
      '../_sass/gtk/_common-3.20.scss',
      '../_sass/gtk/_apps-3.22.scss',
    ),
    build_by_default: true,
    install: true,
    install_dir: gtk3_theme_dir / 'gtk-3.0',
  )
endforeach

install_subdir('../assets', install_dir: gtk3_theme_dir / 'gtk-3.0')
install_data('../index.theme', install_dir: gtk3_theme_dir)
