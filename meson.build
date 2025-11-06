project('Epsilon', 'c',
  version: '0.1',
  default_options: ['buildtype=debugoptimized']
)

cc = meson.get_compiler('c')
cflags = ['-Wall', '-Wextra', '-O2', '-g']

# res in any file means resources
src = files('src/main.c', 'src/memres.c', 'src/regres.c', 'src/code.c')

inc = include_directories('include')

executable('epsilonemu', src,
  c_args: cflags,
  include_directories: inc,
  install: true
)
