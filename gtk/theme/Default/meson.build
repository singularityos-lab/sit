default_theme_build = files('build-theme.py')
default_theme_python = find_program('python3', native: true)
default_theme_accent = '#3584e4'

default_scss_files = files(
  'build-theme.py',
  '_sass/_variables.scss',
  '_sass/_colors.scss',
  '_sass/_color-palette.scss',
  '_sass/_color-palette-default.scss',
  '_sass/_tweaks-temp.scss',
  '_sass/_singularity.scss',
  '_sass/gtk/_drawing-4.0.scss',
  '_sass/gtk/_common-4.0.scss',
  '_sass/gtk/_apps-4.0.scss',
  '_sass/gtk/_colors-public.scss',
  '_sass/gtk/apps/_gnome-4.0.scss',
  '_sass/gtk/apps/_libadwaita.scss',
  'singularity/tokens-dark.css',
  'singularity/tokens-light.css',
  'singularity/widgets.css',
  'singularity/app-widgets.css',
  'singularity/integration.css',
  'singularity/high-contrast.css',
)

default_theme_variants = [
  'light',
  'dark',
  'hc',
  'hc-dark',
]

default_theme_deps = []

foreach variant: default_theme_variants
  default_theme_deps += custom_target('Default theme variant ' + variant,
    input: 'Default-@0@.scss'.format(variant),
    output: 'Default-@0@.css'.format(variant),
    command: [
      default_theme_python, default_theme_build, sassc, default_theme_accent,
      variant, '@INPUT@', '@OUTPUT@',
    ],
    depend_files: default_scss_files,
  )
endforeach

if get_option('singularity-gtk3-theme')
  subdir('gtk3')
endif
