project('xfce4-hidemouse-plugin', 'c',
  version: '0.1.0',
  license: 'GPL-2.0-or-later',
  default_options: ['prefix=/usr', 'warning_level=2'],
)

deps = [
  dependency('libxfce4panel-2.0', version: '>= 4.16'),
  dependency('gtk+-3.0'),
  dependency('x11'),
  dependency('xfixes', version: '>= 4.0'),
]

shared_module('hidemouse',
  'src/hidemouse.c',
  dependencies: deps,
  c_args: [
    '-Wno-unused-parameter',
    '-DGETTEXT_PACKAGE="@0@"'.format(meson.project_name()),
    '-DLOCALEDIR="@0@"'.format(get_option('prefix') / get_option('localedir')),
  ],
  install: true,
  install_dir: get_option('libdir') / 'xfce4' / 'panel' / 'plugins',
)

install_data('data/hidemouse.desktop',
  install_dir: get_option('datadir') / 'xfce4' / 'panel' / 'plugins',
)

install_data(
  'data/icons/hidemouse-visible-symbolic.svg',
  'data/icons/hidemouse-hidden-symbolic.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'status',
)

install_data('tools/hidemouse-toggle',
  install_dir: get_option('bindir'),
  install_mode: 'rwxr-xr-x',
)

subdir('po')

gnome = import('gnome')
gnome.post_install(gtk_update_icon_cache: true)
