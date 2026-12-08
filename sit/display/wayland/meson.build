sit_display_wayland_sources = files([
  'sitapplaunchcontext-wayland.c',
  'sitcairocontext-wayland.c',
  'sitclipboard-wayland.c',
  'sitcursor-wayland.c',
  'sitdevice-wayland.c',
  'sitdevicepad-wayland.c',
  'sitdisplay-wayland.c',
  'sitdmabuf-wayland.c',
  'sitdrag-wayland.c',
  'sitdragsurface-wayland.c',
  'sitdisplaydrop-wayland.c',
  'sitwaylandeventsource.c',
  'sitglcontext-wayland.c',
  'sitkeymap-wayland.c',
  'sitmonitor-wayland.c',
  'sitprimary-wayland.c',
  'sitseat-wayland.c',
  'sitdisplaysettings-wayland.c',
  'sitshm.c',
  'sitsurface-wayland.c',
  'sitsubsurface-wayland.c',
  'sittoplevel-wayland.c',
  'sitpopup-wayland.c',
  'sitvulkancontext-wayland.c',
  'sitwaylandcolor.c',
  'sitwaylandpresentationtime.c',
  'wm-button-layout-translation.c',
])

sit_display_wayland_public_headers = files([
  'sitwaylanddevice.h',
  'sitwaylanddisplay.h',
  'sitwaylandglcontext.h',
  'sitwaylandmonitor.h',
  'sitwaylandpopup.h',
  'sitwaylandseat.h',
  'sitdisplaywaylandsurface.h',
  'sitwaylandtoplevel.h',
])

sitx_wayland_sources = files('sitwaylandsurface.c')
sit_wayland_public_headers = files('sitwaylandsurface.h')

install_headers(sit_display_wayland_public_headers, sit_wayland_public_headers, 'sitwayland.h', subdir: 'sit-1/sit/display/wayland/')

sit_wayland_deps = [
  shmlib,
  xkbdep,
  wlclientdep,
  wlprotocolsdep,
  wlegldep,
]

# Fields:
#  - name: protocol name
#  - stability: protocol stability ('private', 'stable' or 'unstable')
#  - version: protocol version
#  - required: wayland_protocols version check
proto_sources = [
  {
    'name': 'singularity-blur-unstable',
    'stability': 'private',
    'version': 1,
  },
  {
    'name': 'wlr-layer-shell-unstable',
    'stability': 'private',
    'version': 1,
  },
  {
    'name': 'primary-selection',
    'stability': 'unstable',
    'version': 1,
  },
  {
    'name': 'pointer-gestures',
    'stability': 'unstable',
    'version': 1,
  },
  {
    'name': 'viewporter',
    'stability': 'stable',
  },
  {
    'name': 'xdg-shell',
    'stability': 'unstable',
    'version': 6,
  },
  {
    'name': 'xdg-shell',
    'stability': 'stable',
  },
  {
    'name': 'xdg-foreign',
    'stability': 'unstable',
    'version': 1,
  },
  {
    'name': 'xdg-foreign',
    'stability': 'unstable',
    'version': 2,
  },
  {
    'name': 'tablet',
    'stability': 'stable',
    'version': 2,
  },
  {
    'name': 'keyboard-shortcuts-inhibit',
    'stability': 'unstable',
    'version': 1,
  },
  {
    'name': 'server-decoration',
    'stability': 'private',
  },
  {
    'name': 'xdg-output',
    'stability': 'unstable',
    'version': 1,
  },
  {
    'name': 'idle-inhibit',
    'stability': 'unstable',
    'version': 1,
  },
  {
    'name': 'xdg-activation',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'fractional-scale',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'linux-dmabuf',
    'stability': 'unstable',
    'version': 1,
  },
  {
    'name': 'presentation-time',
    'stability': 'stable',
  },
  {
    'name': 'single-pixel-buffer',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'xdg-dialog',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'color-management',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'xdg-system-bell',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'cursor-shape',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'xdg-toplevel-icon',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'color-representation',
    'stability': 'staging',
    'version': 1,
  },
  {
    'name': 'xx-session-management',
    'stability': 'private',
    'version': 1,
  },
]

sit_wayland_gen_headers = []

wlmod = import('unstable-wayland')
foreach p: proto_sources
  if wlprotocolsdep.version().version_compare(p.get('required', '>=0'))
    if p.get('stability') == 'private'
      if (p.has_key('version'))
        proto_file = 'protocol/@0@-v@1@.xml'.format(p.get('name'), p.get('version'))
      else
        proto_file = 'protocol/@0@.xml'.format(p.get('name'))
      endif
    elif p.get('stability') == 'stable'
      if (p.has_key('version'))
        proto_file = wlmod.find_protocol(p.get('name'),
          state: p.get('stability'),
          version: p.get('version'),
        )
      else
        proto_file = wlmod.find_protocol(p.get('name'),
          state: p.get('stability'),
        )
      endif
    else
      proto_file = wlmod.find_protocol(p.get('name'),
        state: p.get('stability'),
        version: p.get('version'),
      )
    endif

    # Returns a list [.c, .h]
    gen = wlmod.scan_xml(proto_file)
    assert(gen.length() == 2)
    sit_display_wayland_sources += gen[0]
    sit_wayland_gen_headers += gen[1]
  endif
endforeach

libsit_wayland = static_library('sit-wayland',
  sources: [ sit_display_wayland_sources, sitx_wayland_sources, sit_wayland_gen_headers, sit_display_gen_headers ],
  include_directories: [ confinc, sitdisplayinc, ],
  c_args: [
    '-DSIT_COMPILATION',
    '-DG_LOG_DOMAIN="Sit"',
  ] + common_cflags,
  dependencies: [ sit_display_deps, sit_wayland_deps ],
)

# Used to generate pkg-config Requires
wayland_public_deps = []

if wlclientdep.type_name() != 'internal'
  wayland_public_deps += [wlclientdep]
endif
