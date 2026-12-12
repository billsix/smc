#!/usr/bin/env bash
# Re-vendor pugixml into third_party/pugixml/ from upstream.
#
#   make update-pugixml PUGIXML_REF=<tag|branch|sha>  (the current pin: v1.16)
#
# Source of record: github.com/zeux/pugixml. Only src/ (pugiconfig.hpp,
# pugixml.cpp, pugixml.hpp), LICENSE.md and readme.txt are vendored; for v1.16
# (commit c8033ce9d039e7f9d134877c363397b3cfe20816) they are byte-identical to
# the release tarball pugixml-1.16.tar.gz. smc's .clang-format, which keeps
# the tree unformatted, is kept. Re-vendoring the current pin leaves
# `git diff third_party/pugixml` empty.
# Runs on the host from any checkout; needs git and bash.
set -euo pipefail

ref="${1:?usage: update-pugixml.sh <ref>   (e.g. v1.16)}"

# Public source: never let git ask for credentials (a gone repository would
# otherwise open a password prompt or window).
export GIT_TERMINAL_PROMPT=0 GIT_ASKPASS=
export GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=credential.helper GIT_CONFIG_VALUE_0=

export VENDOR_ROOT=third_party
# shellcheck source=tools/update_dep_common.sh
source "$(dirname "${BASH_SOURCE[0]}")/update_dep_common.sh"

clone="$(mktemp -d)"
trap 'rm -rf "$clone"' EXIT
clone_ref https://github.com/zeux/pugixml "$ref" "$clone/pugixml"

dest="$DEPS/pugixml"
find "$dest" -mindepth 1 -not -name .clang-format -delete
mkdir -p "$dest/src"
cp "$clone"/pugixml/src/pugiconfig.hpp "$clone"/pugixml/src/pugixml.cpp \
    "$clone"/pugixml/src/pugixml.hpp "$dest/src/"
cp "$clone"/pugixml/LICENSE.md "$clone"/pugixml/readme.txt "$dest/"

show_version pugixml/src/pugixml.hpp 'define PUGIXML_VERSION'
echo "vendored github.com/zeux/pugixml $ref into $VENDOR_ROOT/pugixml;" \
    "commit it as: pugixml $ref"
