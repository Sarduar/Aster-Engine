#!/bin/sh
# Exercise the documented generic Addon contract without touching Core sources.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
PROBE=$ROOT/addons/_contract_probe
CORE_ARCHIVE=$ROOT/build/libaster.a
if [ ! -f "$CORE_ARCHIVE" ]; then
    echo "Build Core before running the Addon contract test" >&2
    exit 1
fi
CORE_BEFORE=$(ls -ln "$CORE_ARCHIVE" | awk '{print $6, $7, $8, $5}')
cleanup() { rm -rf "$PROBE" "$ROOT/build/addons/_contract_probe"; }
trap cleanup EXIT HUP INT TERM
mkdir -p "$PROBE/include" "$PROBE/src"
cat > "$PROBE/include/probe.h" <<'HEADER'
#ifndef PROBE_H
#define PROBE_H
int probe_value(void);
#endif
HEADER
cat > "$PROBE/src/probe.c" <<'SOURCE'
#include "probe.h"
int probe_value(void) { return 42; }
SOURCE
cat > "$PROBE/Makefile" <<'MAKE'
.PHONY: all clean
all:
	@sh build.sh all
clean:
	@sh build.sh clean
MAKE
cat > "$PROBE/build.sh" <<'BUILD'
#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
exec sh "$ROOT/addons/build-addon.sh" "addons/_contract_probe" "${1:-all}"
BUILD
chmod +x "$PROBE/build.sh"
sh "$PROBE/build.sh" all
ARCHIVE=$ROOT/build/addons/_contract_probe/lib_contract_probe.a
[ -f "$ARCHIVE" ]
sh "$PROBE/build.sh" all > "$ROOT/build/addon-contract-second.log"
grep -q 'Up to date:' "$ROOT/build/addon-contract-second.log"
# A private header change must rebuild this Addon and no Core artifact.
sleep 1
printf '\n/* dependency invalidation probe */\n' >> "$PROBE/include/probe.h"
sh "$PROBE/build.sh" all > "$ROOT/build/addon-contract-header.log"
grep -q 'Built ' "$ROOT/build/addon-contract-header.log"
CORE_AFTER=$(ls -ln "$CORE_ARCHIVE" | awk '{print $6, $7, $8, $5}')
[ "$CORE_BEFORE" = "$CORE_AFTER" ]
echo 'Generic Addon build contract: PASS'
