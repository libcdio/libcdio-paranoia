# Tags every exported symbol with the library's version node
# (CDIO_CDDA_2, CDIO_PARANOIA_2).  Which symbols are exported is decided
# by the CDDA_PUBLIC / PARANOIA_PUBLIC marks in the headers (see
# <cdio/paranoia/export.h>), with the libraries compiled
# -fvisibility=hidden.
version_script_template = files('version-script.in')

# On Windows, objects for the static libraries must not carry dllexport
# (a program linked with them would re-export their functions), so
# there the DLL and the static library are compiled separately: the
# DLL's objects with CDIO_BUILDING_*, the static library's with
# CDIO_STATIC.  Elsewhere one set of objects serves both.
lib_visibility_args = []
if not is_windows
  lib_visibility_args = cc.get_supported_arguments('-fvisibility=hidden')
endif
split_static = is_windows and get_option('default_library') == 'both'
windows_static_only = is_windows and get_option('default_library') == 'static'
# With MSVC, programs linking the static libraries must not import the
# symbols from a DLL.
cdio_static_args = []
if is_msvc and get_option('default_library') == 'static'
  cdio_static_args = ['-DCDIO_STATIC']
endif

# With default_library=both each library offers two dependencies, as
# PCRE2's build does: dependency('libcdio_paranoia', static: true) gives
# the static library (with CDIO_STATIC on Windows), static: false the
# shared one.  A plain dependency() gives the shared library unless
# default_both_libraries (Meson 1.6) asks for the static one.  The
# static libraries link libcdio's static one, which libcdio's Meson
# build offers the same way (an older one gives its shared library) and
# pkg-config gives with --static.
build_both = get_option('default_library') == 'both'
both_prefer_static = false
if build_both and meson.version().version_compare('>= 1.6.0')
  both_prefer_static = get_option('default_both_libraries') == 'static'
endif
cdio_static_dep_args = is_windows ? ['-DCDIO_STATIC'] : []
libcdio_shared_dep = libcdio_dep
libcdio_static_dep = libcdio_dep
if build_both
  foreach kind : ['shared', 'static']
    set_variable('libcdio_@0@_dep'.format(kind),
      dependency('libcdio', version: '>= 2.0.0',
        static: kind == 'static',
        fallback: 'libcdio',
        default_options: ['tests=false', 'examples=false', 'cxx=false',
                          'man=disabled', 'info=disabled']))
  endforeach
endif

subdir('cdda_interface')
subdir('paranoia')
