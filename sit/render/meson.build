sit_render_public_sources = files([
  'sitarithmeticnode.c',
  'sitblendnode.c',
  'sitblurnode.c',
  'sitbordernode.c',
  'sitcaironode.c',
  'sitcairorenderer.c',
  'sitclipnode.c',
  'sitcolormatrixnode.c',
  'sitcolornode.c',
  'sitcomponenttransfer.c',
  'sitcomponenttransfernode.c',
  'sitcompositenode.c',
  'sitconicgradientnode.c',
  'sitcontainernode.c',
  'sitcopynode.c',
  'sitcopypasteutils.c',
  'sitcrossfadenode.c',
  'sitdebugnode.c',
  'sitdiff.c',
  'sitdisplacementnode.c',
  'sitfillnode.c',
  'sitglshader.c',
  'sitglshadernode.c',
  'sitgradient.c',
  'sitinsetshadownode.c',
  'sitisolationnode.c',
  'sitlineargradientnode.c',
  'sitmasknode.c',
  'sitoffload.c',
  'sitopacitynode.c',
  'sitoutsetshadownode.c',
  'sitpastenode.c',
  'sitpath.c',
  'sitpathbuilder.c',
  'sitpathintersect.c',
  'sitpathmeasure.c',
  'sitpathparser.c',
  'sitpathpoint.c',
  'sitradialgradientnode.c',
  'sitrenderer.c',
  'sitrendernode.c',
  'sitrendernodeimpl.c',
  'sitrendernodeparser.c',
  'sitrenderreplay.c',
  'sitrepeatnode.c',
  'sitroundedclipnode.c',
  'sitroundedrect.c',
  'sitshadownode.c',
  'sitstroke.c',
  'sitstrokenode.c',
  'sitsubsurfacenode.c',
  'sittextnode.c',
  'sittexturenode.c',
  'sittexturescalenode.c',
  'sittransform.c',
  'sittransformnode.c',
  'gpu/sitglrenderer.c',
  'gpu/sitvulkanrenderer.c',
])

sit_render_private_sources = files([
  'sitallocatedbitmask.c',
  'loaders/svg/sitsvgsymbolic.c',
  'loaders/sitimagecontent.c',
  'sitrendernodepaintable.c',
  'sitcairoblur.c',
  'sitcairogradient.c',
  'sitcairoshadow.c',
  'sitcontour.c',
  'sitcurve.c',
  'sitcurveintersect.c',
  'sitrenderdebug.c',
  'sitrenderprivate.c',
  'gl/fp16.c',
  'gpu/sitglbuffer.c',
  'gpu/sitgldevice.c',
  'gpu/sitglframe.c',
  'gpu/sitglimage.c',
  'gpu/sitgpublendop.c',
  'gpu/sitgpublitop.c',
  'gpu/sitgpubuffer.c',
  'gpu/sitgpucache.c',
  'gpu/sitgpucachedfill.c',
  'gpu/sitgpucachedglyph.c',
  'gpu/sitgpucachedstroke.c',
  'gpu/sitgpuclearop.c',
  'gpu/sitgpuclip.c',
  'gpu/sitgpudownloadop.c',
  'gpu/sitgpudevice.c',
  'gpu/sitgpuframe.c',
  'gpu/sitgpuglobalsop.c',
  'gpu/sitgpuimage.c',
  'gpu/sitgpumipmapop.c',
  'gpu/sitgpunodeprocessor.c',
  'gpu/sitgpuop.c',
  'gpu/sitgpuprint.c',
  'gpu/sitgpurenderer.c',
  'gpu/sitgpurenderpassop.c',
  'gpu/sitgpushaderop.c',
  'gpu/sitgpuscissorop.c',
  'gpu/sitgpuutils.c',
  'gpu/sitgpuuploadop.c',
])

sit_f16c_sources = files([
  'gl/fp16i.c',
])

sit_render_public_headers = files([
  'sitblendnode.h',
  'sitblurnode.h',
  'sitbordernode.h',
  'sitcaironode.h',
  'sitcairorenderer.h',
  'sitclipnode.h',
  'sitcolormatrixnode.h',
  'sitcolornode.h',
  'sitcomponenttransfer.h',
  'sitcomponenttransfernode.h',
  'sitcompositenode.h',
  'sitconicgradientnode.h',
  'sitcontainernode.h',
  'sitcopynode.h',
  'sitcrossfadenode.h',
  'sitdebugnode.h',
  'sitrenderenums.h',
  'sitfillnode.h',
  'sitglshader.h',
  'sitglshadernode.h',
  'sitinsetshadownode.h',
  'sitisolationnode.h',
  'sitlineargradientnode.h',
  'sitmasknode.h',
  'sitopacitynode.h',
  'sitoutsetshadownode.h',
  'sitpastenode.h',
  'sitpath.h',
  'sitpathbuilder.h',
  'sitpathmeasure.h',
  'sitpathpoint.h',
  'sitradialgradientnode.h',
  'sitrenderer.h',
  'sitrendernode.h',
  'sitrenderreplay.h',
  'sitrepeatnode.h',
  'sitroundedclipnode.h',
  'sitroundedrect.h',
  'sitshadownode.h',
  'sitstroke.h',
  'sitstrokenode.h',
  'sitsubsurfacenode.h',
  'sittextnode.h',
  'sittexturenode.h',
  'sittexturescalenode.h',
  'sittransform.h',
  'sittransformnode.h',
  'sitrendertypes.h',
])
install_headers(sit_render_public_headers, subdir: 'sit-1/sit/render')
install_headers('../render.h', subdir: 'sit-1/sit')

sit_render_sit_public_sources = files([
  'sitrenderpango.c',
  'sitrendersnapshot.c',
  'sitsymbolicpaintable.c',
  'loaders/svg/sitsvg.c',
])

sit_render_sit_display_public_sources = files([
  'loaders/sitimageloader.c',
])

sit_render_sit_public_headers = files([
  'sitrendersnapshot.h',
  'sitsymbolicpaintable.h',
])
install_headers(sit_render_sit_public_headers, subdir: 'sit-1/sit/render')

sit_render_sit_svg_public_headers = files([
  'loaders/svg/sitsvg.h',
])
install_headers(sit_render_sit_svg_public_headers, subdir: 'sit-1/sit/render/loaders/svg')
sit_render_sit_public_headers += sit_render_sit_svg_public_headers

sit_public_gpu_headers = files([
  'gpu/sitvulkanrenderer.h',
  'gpu/sitglrenderer.h'
])
install_headers(sit_public_gpu_headers, subdir: 'sit-1/sit/render/gpu')
sit_render_public_headers += sit_public_gpu_headers

if get_variable('broadway_enabled')
  sit_public_broadway_headers = files([
    'broadway/sitbroadwayrenderer.h'
  ])
  install_headers(sit_public_broadway_headers, subdir: 'sit-1/sit/render/broadway')
  sit_render_public_headers += sit_public_broadway_headers
endif

sit_private_vulkan_shader_headers = []

if have_vulkan
  sit_render_private_sources += files([
    'gpu/sitvulkanbuffer.c',
    'gpu/sitvulkandebugframe.c',
    'gpu/sitvulkandevice.c',
    'gpu/sitvulkanframe.c',
    'gpu/sitvulkanimage.c',
    'gpu/sitvulkanmemory.c',
    'gpu/sitvulkanycbcr.c',
  ])
endif # have_vulkan

subdir('gpu/shaders')

if get_variable('broadway_enabled')
  sit_render_public_sources += files([
    'broadway/sitbroadwayrenderer.c',
  ])
endif

sit_resources_xml = custom_target(output: 'sit.resources.xml',
  input: 'gen-sit-gresources-xml.py',
  command: [
    find_program('gen-sit-gresources-xml.py'),
    '@OUTPUT@',
    sit_private_gpu_gl_shaders,
    sit_private_gpu_vulkan_shaders,
  ],
)

sit_render_enums = gnome.mkenums('sitrenderenumtypes',
  sources: sit_render_public_headers,
  c_template: 'sitrenderenumtypes.c.template',
  h_template: 'sitrenderenumtypes.h.template',
  install_dir: sit_includedir / 'sit-1/sit/render',
  install_header: true,
)

sitrenderenum_h = sit_render_enums[1]

sit_render_sit_enums = gnome.mkenums('sitrendersittypebuiltins',
  sources: sit_render_sit_public_headers,
  c_template: 'sitrendersittypebuiltins.c.template',
  h_template: 'sitrendersittypebuiltins.h.template',
  install_dir: sit_includedir / 'sit-1/sit/render',
  install_header: true,
)

sit_render_sit_enum_h = sit_render_sit_enums[1]

sitrenderresources = gnome.compile_resources('sitrenderresources',
  sit_resources_xml,
  dependencies: [
                  sit_private_gpu_gl_shaders,
                  sit_private_gpu_vulkan_shaders,
                ],
  source_dir: [meson.current_build_dir(), meson.current_source_dir()],
  c_name: '_sit_render',
  extra_args: [ '--manual-register', ],
)

sit_render_gen_headers = [ sitrenderenum_h, sit_render_sit_enum_h, ]

sit_render_deps = [
  graphene_dep,
  pango_dep,
  cairo_dep,
  cairo_csi_dep,
  libsit_display_dep,
]

libsit_f16c = static_library('sit_f16c',
  sources: sit_f16c_sources,
  dependencies: sit_render_deps,
  include_directories: [ confinc, ],
  c_args: [
    '-DSIT_COMPILATION',
    '-DG_LOG_DOMAIN="Sit"',
    '-DG_LOG_STRUCTURED=1',
  ] + common_cflags + f16c_cflags,
)

libsit_render = static_library('sit',
  sources: [
    sit_render_public_sources,
    sit_render_private_sources,
    sit_render_sit_public_sources,
    sit_render_sit_display_public_sources,
    sit_render_enums,
    sit_render_sit_enums,
    sitrenderresources,
    sit_private_vulkan_shader_headers,
    sit_private_gpu_shader_headers,
    sit_generated_gpu_shader_sources,
  ],
  dependencies: sit_render_deps,
  include_directories: [ confinc, include_directories ('gpu') ],
  c_args: [
    '-DSIT_COMPILATION',
    '-DG_LOG_DOMAIN="Sit"',
    '-DG_LOG_STRUCTURED=1',
  ] + common_cflags,
  link_with: [ libsit_display, libsit_f16c]
)

# We don't have link_with: to internal static libs here on purpose, just
# list the dependencies and generated headers and such, for use in the
# "public" libsit_dep used by internal executables.
libsit_render_dep = declare_dependency(include_directories: [ confinc, ],
  sources: [ sitrenderenum_h, sit_render_sit_enum_h, ],
  dependencies: [libsit_display_dep, cairo_csi_dep],
)
