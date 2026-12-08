env = environment()
env.prepend('GI_TYPELIB_PATH',
  project_build_root / 'sit',
)

test('api',
  find_program('api.py', dirs: meson.current_source_dir()),
  suite: ['introspection'],
  depends: [ sit_gir, libgtk ],
  env: env,
)
