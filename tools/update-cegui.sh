#!/usr/bin/env bash
# Re-vendor CEGUI into third_party/cegui-0.7.9/ from upstream and re-apply
# smc's patch series.
#
#   make update-cegui CEGUI_REF=<tag|branch|sha>      (the current pin: v0-7-9)
#
# Source of record: github.com/cegui/cegui, `git archive` of the ref, which for
# v0-7-9 (commit 44307daff39e5966bb799b303a1a1adec32b3bbf) is byte-identical to
# the vendored tree before the patches. Then each patches/cegui/*.patch is
# applied in order: the std::regex matcher (Fedora 45 has no PCRE1), the PCRE
# configure check, and the .clang-format that keeps the tree unformatted.
# Re-vendoring the current pin leaves `git diff third_party/cegui-0.7.9` empty.
#
# The directory keeps its 0.7.9 name whatever the ref: the game's API is 0.7,
# and a move to 0.8 is a port (tasks/smc-cegui-0.8-port.md), not a re-vendor.
# Runs on the host from any checkout; needs git and bash.
set -euo pipefail

ref="${1:?usage: update-cegui.sh <ref>   (e.g. v0-7-9)}"

# Public source: never let git ask for credentials (a gone repository would
# otherwise open a password prompt or window).
export GIT_TERMINAL_PROMPT=0 GIT_ASKPASS=
export GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=credential.helper GIT_CONFIG_VALUE_0=

export VENDOR_ROOT=third_party
# shellcheck source=tools/update_dep_common.sh
source "$(dirname "${BASH_SOURCE[0]}")/update_dep_common.sh"

vendor_archive cegui-0.7.9 https://github.com/cegui/cegui "$ref"

for patch in "$REPO_ROOT"/patches/cegui/*.patch; do
    echo "applying $(basename "$patch")"
    git -C "$REPO_ROOT" apply --directory="$VENDOR_ROOT/cegui-0.7.9" "$patch"
done

show_version cegui-0.7.9/cegui/include/CEGUIVersion.h 'define CEGUI_VERSION_MAJOR '
show_version cegui-0.7.9/cegui/include/CEGUIVersion.h 'define CEGUI_VERSION_MINOR '
show_version cegui-0.7.9/cegui/include/CEGUIVersion.h 'define CEGUI_VERSION_PATCH '
echo "vendored github.com/cegui/cegui $ref into $VENDOR_ROOT/cegui-0.7.9;" \
    "commit it as: cegui $ref"
