

sitversionmacros_h = custom_target(
  input: 'sitversionmacros.h.in',
  output: 'sitversionmacros.h',
  command: [gen_visibility_macros, meson.project_version(), 'versions-macros', '@INPUT@', '@OUTPUT@'],
  install: true,
  install_dir: sit_includedir / 'sit-1/sit/display/version',
  # FIXME: Not needed with Meson >= 0.64.0
  install_tag: 'devel',
)

sit_visibility_h = custom_target(
  output: 'sit-visibility.h',
  command: [gen_visibility_macros, meson.project_version(), 'visibility-macros', 'SIT', '@OUTPUT@'],
  install: true,
  install_dir: sit_includedir / 'sit-1/sit/display/version',
  # FIXME: Not needed with Meson >= 0.64.0
  install_tag: 'devel',
)

