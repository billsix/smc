#!/bin/bash
# Build and run xml_parity.cpp over every XML file the game ships (levels,
# worlds, campaigns, editor lists). Run in the smc container from the repo
# root: make shell-exec SCRIPT=tasks/adhoc/smc-cegui-0.8-port/run_xml_parity.sh
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
here=tasks/adhoc/smc-cegui-0.8-port
out=$(mktemp -d)
export PKG_CONFIG_PATH=/usr/local/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}
g++ -std=c++23 -O1 -Wno-deprecated-declarations -o "$out/xml_parity" \
    "$here/xml_parity.cpp" smc/src/core/xml.cpp third_party/pugixml-1.16/src/pugixml.cpp \
    -Ismc/src -Ithird_party/pugixml-1.16/src \
    $(pkg-config --cflags --libs CEGUI-OPENGL) -lCEGUINullRenderer
mapfile -d '' files < <(find smc/data/levels smc/data/world smc/data/campaign smc/data/editor \
    -type f \( -name '*.smclvl' -o -name '*.xml' \) -print0 | sort -z)
LD_LIBRARY_PATH=/usr/local/lib "$out/xml_parity" "${files[@]}"
