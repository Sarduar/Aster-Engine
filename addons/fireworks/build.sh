#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
exec sh "$ROOT/addons/build-addon.sh" "addons/fireworks" "${1:-all}"
