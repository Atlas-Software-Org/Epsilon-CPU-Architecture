project('Epsilon', 'c',
  version: '0.3',
  default_options: ['buildtype=debugoptimized']
)

x11_dep = dependency('X11') # <-- This is the dependency object

cc = meson.get_compiler('c')
cflags = ['-Wall', '-Wextra', '-O2', '-g']

src = files('src/main.c', 'src/memres.c', 'src/regres.c', 'src/code.c', 'src/stack.c', 'src/gfx.c', 'src/dtb.c')

inc = include_directories('include')

executable('epsilonemu', src,
  c_args: cflags,
  include_directories: inc,
  install: true,
  dependencies: [x11_dep]
)
