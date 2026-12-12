#!/usr/bin/env bash
#
# build.sh -- build the vendored CEGUI 0.8.7 into a prefix, then the game (CMake) against it,
# installing the game into a prefix beside the source. Runs at image-build time (Dockerfile) and
# interactively (`make shell`, then `build.sh` after an edit). All paths are under the repo root
# ($SMC, default /smc -- the bind-mount path), so a host run works too.
#
#   build.sh            everything (CEGUI is skipped when its prefix already has the library)
#   build.sh cegui      only CEGUI
#   build.sh game       only the game (incremental CMake/Ninja rebuild)
#
# Why CEGUI is built here at all: Fedora no longer packages CEGUI, so the image
# compiles the vendored copy into /usr/local (a committed image layer -- the exported image needs
# no network years from now); the game's CMake finds it through PKG_CONFIG_PATH.
set -euo pipefail

SMC="${SMC:-/smc}"
# Both CEGUI and the game install into the system prefix (maintainer, 2026-09-23: "the same thing
# as gltron, but in /usr/local/bin"): /usr/local/bin/smc on PATH, data in /usr/local/share/smc,
# CEGUI's libraries in /usr/local/lib. Nothing lands under $SMC, so a `make shell` bind-mount of
# the checkout over /smc hides no build product, and a pulled image runs standalone.
PREFIX="${SMC_PREFIX:-/usr/local}"
JOBS="${JOBS:-$(nproc)}"
# The game's CMake build tree: fixed, and outside the bind-mounted repo.
GAME_BUILD_DIR="${GAME_BUILD_DIR:-/opt/smc-build}"
# CEGUI's CMake build tree, likewise outside the repo.
CEGUI_BUILD_DIR="${CEGUI_BUILD_DIR:-/opt/cegui-build}"
what="${1:-all}"

build_cegui() {
    if [ "$what" != cegui ] && [ -f "$PREFIX/lib64/pkgconfig/CEGUI-0-OPENGL.pc" ]; then
        echo "== CEGUI already built in $PREFIX (build.sh cegui to redo)"; return
    fi
    echo "== CEGUI 0.8.7 -> $PREFIX"
    # Only what the game uses: the old (fixed-function) OpenGL renderer, the expat XML
    # parser, the FreeImage codec, the core window renderers and the std::regex matcher
    # (patches/cegui). Everything else (samples, Lua/Python, the other renderers, parsers
    # and codecs, minizip, fribidi) off, and named so that a dependency the image happens
    # to have cannot switch a module on.
    cmake -S "$SMC/third_party/cegui" -B "$CEGUI_BUILD_DIR" -G Ninja -Wno-dev \
        -DCMAKE_INSTALL_PREFIX="$PREFIX" -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DCEGUI_SAMPLES_ENABLED=OFF -DCEGUI_BUILD_APPLICATION_TEMPLATES=OFF -DCEGUI_BUILD_TESTS=OFF \
        -DCEGUI_BUILD_PYTHON_MODULES=OFF -DCEGUI_BUILD_LUA_MODULE=OFF -DCEGUI_BUILD_LUA_GENERATOR=OFF \
        -DCEGUI_BUILD_RENDERER_OPENGL=ON -DCEGUI_BUILD_RENDERER_OPENGL3=OFF \
        -DCEGUI_BUILD_RENDERER_OGRE=OFF -DCEGUI_BUILD_RENDERER_IRRLICHT=OFF \
        -DCEGUI_BUILD_RENDERER_OPENGLES=OFF -DCEGUI_BUILD_RENDERER_NULL=OFF \
        -DCEGUI_BUILD_XMLPARSER_EXPAT=ON -DCEGUI_BUILD_XMLPARSER_XERCES=OFF \
        -DCEGUI_BUILD_XMLPARSER_LIBXML2=OFF -DCEGUI_BUILD_XMLPARSER_RAPIDXML=OFF \
        -DCEGUI_BUILD_XMLPARSER_TINYXML=OFF \
        -DCEGUI_BUILD_IMAGECODEC_FREEIMAGE=ON -DCEGUI_BUILD_IMAGECODEC_SILLY=OFF \
        -DCEGUI_BUILD_IMAGECODEC_DEVIL=OFF -DCEGUI_BUILD_IMAGECODEC_CORONA=OFF \
        -DCEGUI_BUILD_IMAGECODEC_SDL2=OFF -DCEGUI_BUILD_IMAGECODEC_PVR=OFF \
        -DCEGUI_BUILD_IMAGECODEC_STB=OFF -DCEGUI_BUILD_IMAGECODEC_TGA=OFF \
        -DCEGUI_HAS_PCRE_REGEX=ON -DCEGUI_HAS_MINIZIP_RESOURCE_PROVIDER=OFF -DCEGUI_USE_FRIBIDI=OFF
    cmake --build "$CEGUI_BUILD_DIR" -j"$JOBS"
    cmake --install "$CEGUI_BUILD_DIR"
    # CEGUI's CMake installs into $PREFIX/lib64 when that directory exists (it does on Fedora).
    # Fedora's ld.so searches neither /usr/local/lib nor /usr/local/lib64 by default; register
    # them so the game finds libCEGUI*.so without LD_LIBRARY_PATH (skipped where we cannot write
    # system config).
    if [ -w /etc/ld.so.conf.d ]; then
        printf '%s\n' "$PREFIX/lib" "$PREFIX/lib64" > /etc/ld.so.conf.d/usr-local.conf
    fi
    command -v ldconfig >/dev/null && ldconfig || true
}

build_game() {
    echo "== the game -> $PREFIX"
    export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig:$PREFIX/lib64/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
    # CMake (smc/CMakeLists.txt), building in GAME_BUILD_DIR: a fixed path OUTSIDE
    # the bind-mounted repo, so the host's own build files never meet the
    # container's CMake cache. The cache records the source path ($SMC/smc), which
    # is the same baked or mounted, so `build.sh game` in `make shell` is an
    # incremental rebuild of the mounted sources.
    cmake -S "$SMC/smc" -B "$GAME_BUILD_DIR" -G Ninja -DCMAKE_INSTALL_PREFIX="$PREFIX" \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
    cmake --build "$GAME_BUILD_DIR" -j"$JOBS"
    cmake --install "$GAME_BUILD_DIR"
    echo "== built: $PREFIX/bin/smc (data: $PREFIX/share/smc)"
}

case "$what" in
    all)   build_cegui; build_game ;;
    cegui) build_cegui ;;
    game)  build_game ;;
    *) echo "usage: build.sh [all|cegui|game]" >&2; exit 2 ;;
esac
