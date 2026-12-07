default_theme_build = find_program('build-theme.py')

default_theme_sources = files(
  'build-theme.py',
  'gtk3-compat.css',
  'singularity/defaults.json',
  'singularity/style.css',
  'singularity/style.dark.css',
  'singularity/style.light.css',
  'singularity/button-defaults.css',
  'singularity/singularity-button.css',
  'singularity/high-contrast.css',
  'singularity/accent.css',
  'singularity/accent-switch.css',
)

default_theme_deps = []

foreach variant: ['light', 'dark', 'hc', 'hc-dark']
  default_theme_deps += custom_target('Default theme variant ' + variant,
    output: 'Default-@0@.css'.format(variant),
    command: [default_theme_build, variant, '@OUTPUT@'],
    depend_files: default_theme_sources,
  )
endforeach

if get_option('singularity-gtk3-theme')
  subdir('gtk3')
endif
