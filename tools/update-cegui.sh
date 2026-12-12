#!/usr/bin/env bash
# Re-vendor CEGUI into third_party/cegui/ from upstream and re-apply smc's
# patch series.
#
#   make update-cegui CEGUI_REF=<tag|branch|sha>      (the current pin: v0-8-7)
#
# Source of record: github.com/cegui/cegui, `git archive` of the ref (v0-8-7 is
# commit e6c5f755efe499051fd59ad7edf0a6f83c475c5a, the last 0.8 release). Then
# each patches/cegui/*.patch is applied in order: configuring with CMake 3.5
# or newer, the std::regex matcher (Fedora 45 has no PCRE1), and the
# .clang-format that keeps the tree unformatted. Re-vendoring the current pin
# leaves `git diff third_party/cegui` empty.
# Runs on the host from any checkout; needs git and bash.
set -euo pipefail

ref="${1:?usage: update-cegui.sh <ref>   (e.g. v0-8-7)}"

# Public source: never let git ask for credentials (a gone repository would
# otherwise open a password prompt or window).
export GIT_TERMINAL_PROMPT=0 GIT_ASKPASS=
export GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=credential.helper GIT_CONFIG_VALUE_0=

export VENDOR_ROOT=third_party
# shellcheck source=tools/update_dep_common.sh
source "$(dirname "${BASH_SOURCE[0]}")/update_dep_common.sh"

vendor_archive cegui https://github.com/cegui/cegui "$ref"

for patch in "$REPO_ROOT"/patches/cegui/*.patch; do
    echo "applying $(basename "$patch")"
    git -C "$REPO_ROOT" apply --directory="$VENDOR_ROOT/cegui" "$patch"
done

show_version cegui/CMakeLists.txt 'set\( CEGUI_VERSION_MAJOR'
show_version cegui/CMakeLists.txt 'set\( CEGUI_VERSION_MINOR'
show_version cegui/CMakeLists.txt 'set\( CEGUI_VERSION_PATCH'
echo "vendored github.com/cegui/cegui $ref into $VENDOR_ROOT/cegui;" \
    "commit it as: cegui $ref"
