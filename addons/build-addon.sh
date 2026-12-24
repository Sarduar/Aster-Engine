#!/bin/sh
# Generic, per-Addon static-library builder. It never rebuilds Core.
set -eu

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    echo "Usage: $0 <addon-directory> [all|test|clean]" >&2
    exit 2
fi
ADDON_DIR=$1
ACTION=${2:-all}
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)
ADDON_PATH=$(CDPATH= cd -- "$ROOT/$ADDON_DIR" && pwd)
case "$ADDON_PATH/" in
    "$ROOT/addons/"*) ;;
    *) echo "Addon directory must be inside $ROOT/addons" >&2; exit 2 ;;
esac
ADDON_NAME=$(basename -- "$ADDON_PATH")
BUILD_ROOT=$ROOT/build/addons/$ADDON_NAME
OBJ_DIR=$BUILD_ROOT/obj
ARCHIVE=$BUILD_ROOT/lib$ADDON_NAME.a
CC=${CC:-cc}
AR=${AR:-ar}
CFLAGS=${CFLAGS:--O2}
CPPFLAGS=${CPPFLAGS:-}
LDLIBS=${LDLIBS:--lm}
WARNINGS='-std=c99 -Wall -Wextra -Wpedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wformat=2'

case "$ACTION" in
clean)
    rm -rf "$BUILD_ROOT"
    exit 0
    ;;
all|test) ;;
*) echo "Usage: $0 <addon-directory> [all|test|clean]" >&2; exit 2 ;;
esac

# Core is a separately built library. Addon compilation must not trigger it.
if [ ! -f "$ROOT/include/aster.h" ]; then
    echo "Core public header not found: $ROOT/include/aster.h" >&2
    exit 1
fi

INCLUDES="-I$ROOT/include -I$ROOT/aster_core -I$SCRIPT_DIR/shared/include -I$ADDON_PATH/include -I$ADDON_PATH/src"
SOURCES=$(find "$ADDON_PATH/src" -type f -name '*.c' -print | LC_ALL=C sort)
if [ -z "$SOURCES" ]; then
    echo "No C sources found in $ADDON_PATH/src" >&2
    exit 1
fi

mkdir -p "$OBJ_DIR"
CONFIG_STAMP=$BUILD_ROOT/build-config
CONFIG_VALUE=$(printf '%s\n' "$CC" "$AR" "$CFLAGS" "$CPPFLAGS" "$WARNINGS")
CONFIG_NEW=$BUILD_ROOT/build-config.new
printf '%s\n' "$CONFIG_VALUE" > "$CONFIG_NEW"
if [ ! -f "$CONFIG_STAMP" ] || ! cmp -s "$CONFIG_NEW" "$CONFIG_STAMP"; then
    find "$OBJ_DIR" -type f \( -name '*.o' -o -name '*.d' \) -delete
    mv "$CONFIG_NEW" "$CONFIG_STAMP"
    CONFIG_CHANGED=1
else
    rm -f "$CONFIG_NEW"
    CONFIG_CHANGED=0
fi

SOURCE_MANIFEST=$BUILD_ROOT/sources.list
NEW_MANIFEST=$BUILD_ROOT/sources.list.new
printf '%s\n' "$SOURCES" > "$NEW_MANIFEST"
MANIFEST_CHANGED=0
if [ ! -f "$SOURCE_MANIFEST" ] || ! cmp -s "$NEW_MANIFEST" "$SOURCE_MANIFEST"; then MANIFEST_CHANGED=1; fi
mv "$NEW_MANIFEST" "$SOURCE_MANIFEST"
OBJECTS=
COMPILE_CHANGED=0
for SOURCE in $SOURCES; do
    REL=${SOURCE#"$ADDON_PATH/src/"}
    OBJECT=$OBJ_DIR/${REL%.c}.o
    DEPFILE=${OBJECT%.o}.d
    NEEDS_BUILD=$CONFIG_CHANGED
    [ -f "$OBJECT" ] || NEEDS_BUILD=1
    [ -f "$DEPFILE" ] || NEEDS_BUILD=1
    if [ "$NEEDS_BUILD" -eq 0 ]; then
        [ "$SOURCE" -nt "$OBJECT" ] && NEEDS_BUILD=1
        if [ "$NEEDS_BUILD" -eq 0 ]; then
            DEPS=$(awk '
                NR == 1 { sub(/^[^:]*:[[:space:]]*/, "") }
                { sub(/\\[[:space:]]*$/, ""); printf "%s ", $0 }
            ' "$DEPFILE")
            for HEADER in $DEPS; do
                if [ ! -f "$HEADER" ] || [ "$HEADER" -nt "$OBJECT" ]; then NEEDS_BUILD=1; break; fi
            done
        fi
    fi
    if [ "$NEEDS_BUILD" -eq 1 ]; then
        mkdir -p "$(dirname -- "$OBJECT")"
        # shellcheck disable=SC2086
        "$CC" $CPPFLAGS $CFLAGS $WARNINGS $INCLUDES -MMD -MF "$DEPFILE" -MT "$OBJECT" -c "$SOURCE" -o "$OBJECT"
        COMPILE_CHANGED=1
    fi
    OBJECTS="$OBJECTS $OBJECT"
done

if [ ! -f "$ARCHIVE" ] || [ "$COMPILE_CHANGED" -eq 1 ] || [ "$MANIFEST_CHANGED" -eq 1 ]; then
    rm -f "$ARCHIVE"
    # shellcheck disable=SC2086
    "$AR" rcs "$ARCHIVE" $OBJECTS
    echo "Built $ARCHIVE"
else
    echo "Up to date: $ARCHIVE"
fi

if [ "$ACTION" = test ]; then
    CORE_ARCHIVE=$ROOT/build/libaster.a
    if [ ! -f "$CORE_ARCHIVE" ]; then
        echo "Core library is missing: $CORE_ARCHIVE" >&2
        echo "Build Core first with: make" >&2
        exit 1
    fi
    TEST_SOURCES=$(find "$ADDON_PATH/tests" -maxdepth 1 -type f -name '*.c' -print 2>/dev/null | LC_ALL=C sort)
    if [ -z "$TEST_SOURCES" ]; then
        echo "No Addon tests found in $ADDON_PATH/tests" >&2
        exit 1
    fi
    for TEST_SOURCE in $TEST_SOURCES; do
        TEST_NAME=$(basename "${TEST_SOURCE%.c}")
        TEST_BIN=$BUILD_ROOT/test_$TEST_NAME
        # shellcheck disable=SC2086
        "$CC" $CPPFLAGS $CFLAGS $WARNINGS -I"$ROOT/include" -I"$SCRIPT_DIR/shared/include" -I"$ADDON_PATH/include" \
            -I"$ROOT/tests" "$TEST_SOURCE" "$ARCHIVE" "$CORE_ARCHIVE" $LDLIBS -o "$TEST_BIN"
        "$TEST_BIN"
    done
fi
