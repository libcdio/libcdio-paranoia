/*
  Copyright (C) 2026 Nicos Panayides

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/*
   Checks the Meson build's dependencies with default_library=both:
   the program is linked through dependency(..., static: true) or
   static: false, and is told which, followed by the file names of the
   shared libraries.  It fails if any of them is loaded when it should
   be static, or missing when it should be shared.

   It uses a variable as well as functions: with MSVC, a program
   importing paranoia_cb_mode2str from a static library (CDIO_STATIC
   missing) does not link.
*/

/* For dl_iterate_phdr in glibc. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif

#include <stdio.h>
#include <string.h>

#include <cdio/paranoia/cdda.h>
#include <cdio/paranoia/paranoia.h>

#if defined(_WIN32) || defined(__CYGWIN__)
#include <windows.h>
/* After <windows.h>, which it needs. */
#include <tlhelp32.h>
#define MODULES_WINDOWS 1
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#define MODULES_DYLD 1
#elif defined(__linux__) || defined(__FreeBSD__) || defined(__NetBSD__) ||     \
    defined(__OpenBSD__) || defined(__DragonFly__)
#include <link.h>
#define MODULES_PHDR 1
#endif

#define SKIP 77

/* How much of a library's file name names it: up to the first '.' or
   '-', so libcdio.so.21.0.0, libcdio.21.dylib, libcdio-21.dll and
   cdio-21.dll (MSVC) give libcdio, libcdio, libcdio and cdio. */
static size_t stem_len(const char *name) { return strcspn(name, ".-"); }

static const char *base_name(const char *path) {
  const char *b = path;
  const char *p;
  for (p = path; *p; p++)
    if (*p == '/' || *p == '\\')
      b = p + 1;
  return b;
}

static int same_library(const char *loaded, const char *wanted) {
  const char *b = base_name(loaded);
  const char *w = base_name(wanted);
  size_t n = stem_len(w);
  return stem_len(b) == n && strncmp(b, w, n) == 0;
}

#if defined(MODULES_PHDR)
struct search {
  const char *name;
  int found;
};

static int phdr_cb(struct dl_phdr_info *info, size_t size, void *data) {
  struct search *s = data;
  (void)size;
  if (info->dlpi_name && same_library(info->dlpi_name, s->name))
    s->found = 1;
  return 0;
}
#endif

/* 1 if loaded, 0 if not, -1 if this system cannot tell. */
static int is_loaded(const char *name) {
#if defined(MODULES_WINDOWS)
  MODULEENTRY32 me;
  int found = 0;
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, 0);
  if (snap == INVALID_HANDLE_VALUE)
    return -1;
  me.dwSize = sizeof me;
  if (Module32First(snap, &me)) {
    do {
      if (same_library(me.szModule, name))
        found = 1;
    } while (Module32Next(snap, &me));
  }
  CloseHandle(snap);
  return found;
#elif defined(MODULES_DYLD)
  uint32_t i, n = _dyld_image_count();
  for (i = 0; i < n; i++) {
    const char *img = _dyld_get_image_name(i);
    if (img && same_library(img, name))
      return 1;
  }
  return 0;
#elif defined(MODULES_PHDR)
  struct search s;
  s.name = name;
  s.found = 0;
  dl_iterate_phdr(phdr_cb, &s);
  return s.found;
#else
  (void)name;
  return -1;
#endif
}

/* Referenced so that the linker keeps every library. */
static void *volatile used[3];

int main(int argc, char *argv[]) {
  int want_loaded, i, rc = 0;

  used[0] = (void *)&cdio_cddap_identify;
  used[1] = (void *)&cdio_paranoia_init;
  used[2] = (void *)&cdio_open;
  if (paranoia_cb_mode2str[0] == NULL ||
      strcmp(paranoia_cb_mode2str[0], "read") != 0) {
    printf("paranoia_cb_mode2str[0] is not \"read\"\n");
    return 1;
  }

  if (argc < 3 ||
      (strcmp(argv[1], "static") != 0 && strcmp(argv[1], "shared") != 0)) {
    fprintf(stderr, "usage: %s static|shared library...\n", argv[0]);
    return 2;
  }
  want_loaded = strcmp(argv[1], "shared") == 0;

  for (i = 2; i < argc; i++) {
    int loaded = is_loaded(argv[i]);
    if (loaded < 0) {
      printf("cannot list the loaded libraries here\n");
      return SKIP;
    }
    printf("%s: %s\n", base_name(argv[i]), loaded ? "loaded" : "not loaded");
    if (loaded != want_loaded)
      rc = 1;
  }
  return rc;
}
