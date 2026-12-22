#!/bin/sh
# Builds cataclysm2 into out/ with upstream's Makefile. The compiler, flags
# and curses library come from the environment, so one script serves every
# target (see .github/workflows/release.yml):
#
#   asciiverse/build.sh                                         # Debian, Ubuntu
#   LIBS=-lncursesw LDFLAGS="-static -s" asciiverse/build.sh    # Alpine, static
#   CXXFLAGS="-O2 -arch arm64" LDFLAGS="-arch arm64" asciiverse/build.sh  # macOS
#
# Only the game is built; upstream's interface editor (cussed) and its test
# program are not part of the catalog title.
set -eu
cd "$(dirname "$0")/.."
CXX="${CXX:-c++}"
CXXFLAGS="${CXXFLAGS:--O2}"
LDFLAGS="${LDFLAGS:-}"
LIBS="${LIBS:--lncurses}"
rm -rf obj cataclysm2
mkdir -p out
if [ -n "${MSYSTEM:-}" ]; then
  # Windows (MSYS2): the game against PDCurses in the console, linked
  # statically. Upstream's Makefile builds catacurse.cpp, its own Windows
  # window, which is left out here (the sources ask for it only under
  # CATA_WINCURSE, never defined), so the files are compiled here; the
  # same sources as the Makefile's game, without the screen editor.
  sh asciiverse/win-pdcurses.sh
  pdc=$(cygpath -m "$PWD/build/pdcurses")
  mkdir -p build/obj
  for f in *.cpp; do
    case $f in catacurse.cpp|cuss_editor.cpp|cusstest.cpp) continue ;; esac
    echo "$f"
  done | xargs -P"${JOBS:-4}" -I{} sh -c \
    "$CXX $CXXFLAGS -DPDC_WIDE -DPDC_FORCE_UTF8 -I'$pdc' -c {} -o build/obj/\$(basename {} .cpp).o"
  $CXX -static -o out/cataclysm2.exe build/obj/*.o "$pdc/pdcurses.a" -lpthread
  strip out/cataclysm2.exe
  echo "built cataclysm2.exe"
  exit 0
fi
make -j2 cataclysm2 \
  CXX="$CXX" WARNINGS= DEBUG= OTHERS="$CXXFLAGS" LDFLAGS="$LDFLAGS $LIBS"
mv cataclysm2 out/cataclysm2
echo "built cataclysm2"
