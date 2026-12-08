#!/usr/bin/env bash
# Source this in an MSYS2 shell from the repo's root: `source scripts/msys2_env.sh`.
# It sets RACK_DIR, the Rack SDK path the Makefile reads, from .env, or else from the RACK_SDK that
# docs/dev-setup.md has Windows developers set with setx. When neither gives a folder holding the
# SDK's plugin.mk, it says what to set and returns 1, without closing the shell it's sourced into.

# .env's values come first, as they do in the Makefile.
if [ -f ./.env ]; then set -a; . ./.env; set +a; fi
if [ -z "$RACK_DIR" ] && [ -n "$RACK_SDK" ]; then export RACK_DIR="$RACK_SDK"; fi

if [ -z "$RACK_DIR" ]; then
  echo "msys2_env.sh: no Rack SDK is set. Set RACK_SDK to the SDK's folder with setx and open a new shell, or set RACK_DIR in .env, as docs/dev-setup.md says." >&2
  return 1
fi
if [ ! -f "$RACK_DIR/plugin.mk" ]; then
  echo "msys2_env.sh: $RACK_DIR has no plugin.mk, so it isn't a Rack SDK. Point RACK_SDK, or RACK_DIR in .env, at the unzipped SDK's folder." >&2
  return 1
fi
