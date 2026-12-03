#!/usr/bin/env bash
# Interactive dev shell (`make shell`) and the batch twin (`make shell-exec SCRIPT=…|CMD=…`).
# The image built CEGUI and the game once at image-build time, into /usr/local (bin/smc on
# PATH); `make shell` bind-mounts the host repo over /smc, so rebuild after editing with:
#
#     build.sh            # CEGUI (skipped when already installed) + the game: configure, make, install
#     build.sh game       # just the game (incremental; reinstalls over /usr/local in this container)
#
# set -e guards only the setup; the exec'd bash is a fresh process. "$@" carries the shell-exec
# payload (-c '…'); with no args this is the interactive shell.
set -e
cd /smc

# clangd reads /opt/smc-build/compile_commands.json (named by the repo's .clangd).
# CMake records absolute paths, so a build dir configured outside this
# container (another mount path) gives clangd paths that do not exist here.
# Configure one for this mount when it is missing, was set up elsewhere, or
# has no database; configuring writes compile_commands.json without compiling.
build_source=$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' \
    /opt/smc-build/CMakeCache.txt 2>/dev/null || true)
if [ "$build_source" != "/smc/smc" ] ||
    [ ! -f /opt/smc-build/compile_commands.json ]; then
    if [ -n "$build_source" ] && [ "$build_source" != "/smc/smc" ]; then
        echo "shell.sh: /opt/smc-build was configured for $build_source;" \
            "reconfiguring it for /smc/smc" >&2
        rm -rf /opt/smc-build
    fi
    cmake -S smc -B /opt/smc-build -G Ninja -DCMAKE_INSTALL_PREFIX=/usr/local -DCMAKE_EXPORT_COMPILE_COMMANDS=ON >/dev/null ||
        echo "shell.sh: configuring /opt/smc-build failed; clangd has no compile database" >&2
fi
[ "$#" -eq 0 ] && echo "smc dev shell -- build.sh rebuilds the game; run.sh runs it (needs a display)."
exec bash "$@"
