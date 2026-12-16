test_srcdir = abs_srcdir / 'test'

foreach name, deps : {
    'testparanoia': [libcdio_paranoia_dep],
    'testutils': [libcdio_paranoia_dep],
    'get_libcdio_version': [libcdio_dep],
  }
  exe = executable(name, name + '.c',
    include_directories: top_inc,
    dependencies: deps,
  )
  if name == 'get_libcdio_version'
    get_libcdio_version = exe
  endif
  test(name, exe, suite: 'lib', workdir: meson.current_build_dir())
endforeach

# With default_library=both, dependency(..., static: true) must give
# programs the static libraries, and static: false the shared ones (see
# build_both in lib/meson.build).  libcdio is checked too when it is a
# subproject whose Meson build offers both.
if build_both
  shared_names = []
  foreach l : [libcdio_cdda, libcdio_paranoia]
    shared_names += fs.name(l.full_path())
  endforeach
  # Empty unless libcdio is a subproject offering both (libcdio_shared).
  libcdio_so = []
  if libcdio_dep.type_name() == 'internal' and not meson.is_subproject()
    libcdio_so += subproject('libcdio').get_variable('libcdio_shared', [])
  endif
  foreach l : libcdio_so
    shared_names += fs.name(l.full_path())
  endforeach
  # With MSVC the static libraries, compiled with CDIO_STATIC, cannot
  # use libcdio's variables from its DLL, so the static program needs
  # a static libcdio.
  kinds = ['shared']
  if not is_msvc or libcdio_so.length() > 0
    kinds += 'static'
  endif
  foreach kind : kinds
    exe = executable('teststaticdep_' + kind, 'teststaticdep.c',
      dependencies: dependency('libcdio_paranoia', static: kind == 'static'),
    )
    test('teststaticdep_' + kind, exe, args: [kind] + shared_names,
      suite: 'lib')
  endforeach
endif

subdir('cdda_interface')

# endian.sh copies data/cdda.cue into the build directory, and the cue
# sheet names its data file BOING.BIN relative to itself, as in the
# source tree's test directory.
configure_file(input: 'BOING.BIN', output: 'BOING.BIN', copy: true)

# Regression scripts.  They find cd-paranoia through abs_top_builddir.
sh = find_program('sh', required: false)
script_env = environment({
  'abs_top_srcdir': abs_srcdir,
  'abs_top_builddir': abs_builddir,
  'abs_srcdir': test_srcdir,
  'abs_builddir': abs_builddir / 'test',
})
# autotools sets abs_srcdir and abs_builddir per directory.
test_subst = configuration_data()
test_subst.merge_from(subst)
test_subst.set('abs_srcdir', test_srcdir)
test_subst.set('abs_builddir', abs_builddir / 'test')
if sh.found()
  foreach s : ['check_paranoia.sh', 'endian.sh', 'check_start_track_not_one.sh']
    script = configure_file(input: s + '.in', output: s, configuration: test_subst)
    test(s.split('.')[0], sh,
      args: script,
      suite: 'regression',
      env: script_env,
      workdir: meson.current_build_dir(),
      depends: [cd_paranoia, get_libcdio_version],
      timeout: 300,
    )
  endforeach
endif
