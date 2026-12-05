#!/usr/bin/env bash
# Sets the plugin's version, such as v2.1.0 or v2.1.0-dev.1, in the two files that hold it:
#   .version     the version as given, which the release pass's scripts read;
#   plugin.json  the version without the "v", which Rack and the SDK's plugin.mk read.
# Only plugin.json's version line changes, so the rest of its formatting stays.
# Runs on Linux and in MSYS2 on Windows.
set -euo pipefail

usage() {
    echo "Usage: $0 v2.<minor>.<patch>[-dev.<N>]   (for example v2.1.0-dev.1 or v2.1.0)" >&2
}

if [ "$#" -ne 1 ]; then
    usage
    exit 2
fi

version=$1
# Rack refuses to load a plugin whose major version isn't its own, so the major version is always 2.
if ! [[ $version =~ ^v2\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-dev\.[1-9][0-9]*)?$ ]]; then
    echo "Invalid version '$version': expected v2.<minor>.<patch> with an optional -dev.<N>, such as v2.1.0 or v2.1.0-dev.1." >&2
    exit 1
fi
bare=${version#v}

repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
version_file="$repo_root/.version"
manifest="$repo_root/plugin.json"

# The manifest's one top-level "version" line; the modules' entries have no version of their own.
version_line='^[[:space:]]*"version"[[:space:]]*:[[:space:]]*"[^"]*"'
matches=$(grep -c -E "$version_line" "$manifest" || true)
if [ "$matches" -ne 1 ]; then
    echo "Expected one \"version\" line in $manifest, found $matches; nothing changed." >&2
    exit 1
fi

old_bare=$(jq -r .version "$manifest")
old_version=$(cat "$version_file" 2>/dev/null || echo "(none)")

# Edit a copy and check it before overwriting, so a failed edit leaves plugin.json as it was.
tmp=$(mktemp)
trap 'rm -f "$tmp"' EXIT
sed -E "s/^([[:space:]]*\"version\"[[:space:]]*:[[:space:]]*)\"[^\"]*\"/\1\"$bare\"/" "$manifest" > "$tmp"
if [ "$(jq -r .version "$tmp")" != "$bare" ]; then
    echo "Writing $bare to $manifest's version line didn't take; nothing changed." >&2
    exit 1
fi
cat "$tmp" > "$manifest"
printf '%s\n' "$version" > "$version_file"

echo "plugin.json: $old_bare -> $bare"
echo ".version:    $old_version -> $version"
