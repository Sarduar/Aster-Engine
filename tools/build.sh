#!/bin/sh
# Shared POSIX build driver for GNU make and BSD make.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"

ACTION=${1:-all}
CC=${CC:-cc}
AR=${AR:-ar}
CFLAGS=${CFLAGS:--O2}
CPPFLAGS=${CPPFLAGS:-}
LDLIBS=${LDLIBS:--lm}
BUILD=build
OBJ_DIR=$BUILD/obj
WARNINGS='-std=c99 -Wall -Wextra -Wpedantic -Werror -Wstrict-prototypes -Wmissing-prototypes -Wformat=2'
CORE_INCLUDES='-Iinclude -Iaster_core'
OUTPUT_INCLUDES='-Iinclude -Iaster_core -Iout'
APP_INCLUDES='-Iinclude -Iout -Iaddons/shared/include -Iaddons/fireworks/include -Iaddons/scene/include'

CORE_SRCS='
aster_core/context/context.c
aster_core/math/scalar.c
aster_core/math/vector2.c
aster_core/math/color.c
aster_core/math/random.c
aster_core/math/noise.c
aster_core/camera/camera.c
aster_core/render/surface.c
aster_core/render/raster/line.c
aster_core/render/raster/shapes.c
aster_core/render/raster/circle.c
aster_core/render/raster/ellipse.c
aster_core/render/raster/polygon.c
aster_core/render/raster/glow.c
aster_core/render/render.c
aster_core/render/render_config.c
aster_core/render/render_draw.c
aster_core/render/render_particles.c
aster_core/image/image.c
aster_core/image/image_process.c'

OUT_SRCS='
out/output.c
out/output_path.c
out/ppm/ppm.c
out/gif/gif.c'

CONFIG_STAMP=$BUILD/.build-config
CONFIG_VALUE=$(printf '%s\n' "$CC" "$AR" "$CFLAGS" "$CPPFLAGS" "$WARNINGS")

prepare_build_config() {
    mkdir -p "$BUILD"
    CURRENT_CONFIG=$BUILD/.build-config.new
    printf '%s\n' "$CONFIG_VALUE" > "$CURRENT_CONFIG"
    if [ ! -f "$CONFIG_STAMP" ] || ! cmp -s "$CURRENT_CONFIG" "$CONFIG_STAMP"; then
        find "$OBJ_DIR" -type f \( -name '*.o' -o -name '*.d' \) -delete 2>/dev/null || :
        mv "$CURRENT_CONFIG" "$CONFIG_STAMP"
        CONFIG_CHANGED=1
    else
        rm -f "$CURRENT_CONFIG"
        CONFIG_CHANGED=0
    fi
}

compile_one() {
    SOURCE_PATH=$1
    OBJECT_PATH=$OBJ_DIR/${SOURCE_PATH%.c}.o
    DEP_PATH=${OBJECT_PATH%.o}.d
    mkdir -p "$(dirname -- "$OBJECT_PATH")"
    case "$SOURCE_PATH" in
        out/*) SOURCE_INCLUDES=$OUTPUT_INCLUDES ;;
        *) SOURCE_INCLUDES=$CORE_INCLUDES ;;
    esac
    NEEDS_BUILD=$CONFIG_CHANGED
    [ -f "$OBJECT_PATH" ] || NEEDS_BUILD=1
    [ -f "$DEP_PATH" ] || NEEDS_BUILD=1
    if [ "$NEEDS_BUILD" -eq 0 ]; then
        [ "$SOURCE_PATH" -nt "$OBJECT_PATH" ] && NEEDS_BUILD=1
        if [ "$NEEDS_BUILD" -eq 0 ]; then
            DEPS=$(awk '
                NR == 1 { sub(/^[^:]*:[[:space:]]*/, "") }
                { sub(/\\[[:space:]]*$/, ""); printf "%s ", $0 }
            ' "$DEP_PATH")
            for DEP in $DEPS; do
                if [ ! -f "$DEP" ] || [ "$DEP" -nt "$OBJECT_PATH" ]; then NEEDS_BUILD=1; break; fi
            done
        fi
    fi
    if [ "$NEEDS_BUILD" -eq 1 ]; then
        # shellcheck disable=SC2086
        "$CC" $CPPFLAGS $CFLAGS $WARNINGS $SOURCE_INCLUDES -MMD -MF "$DEP_PATH" -MT "$OBJECT_PATH" -c "$SOURCE_PATH" -o "$OBJECT_PATH"
        COMPILE_CHANGED=1
    fi
}

build_archive() {
    ARCHIVE_PATH=$1
    shift
    prepare_build_config
    OBJECTS=
    COMPILE_CHANGED=0
    for SOURCE_PATH in "$@"; do
        compile_one "$SOURCE_PATH"
        OBJECT_PATH=$OBJ_DIR/${SOURCE_PATH%.c}.o
        OBJECTS="$OBJECTS $OBJECT_PATH"
    done
    MANIFEST=${ARCHIVE_PATH%.a}.sources
    MANIFEST_NEW=$MANIFEST.new
    printf '%s\n' "$@" > "$MANIFEST_NEW"
    MANIFEST_CHANGED=0
    if [ ! -f "$MANIFEST" ] || ! cmp -s "$MANIFEST_NEW" "$MANIFEST"; then MANIFEST_CHANGED=1; fi
    mv "$MANIFEST_NEW" "$MANIFEST"
    if [ ! -f "$ARCHIVE_PATH" ] || [ "$COMPILE_CHANGED" -eq 1 ] || [ "$MANIFEST_CHANGED" -eq 1 ]; then
        mkdir -p "$(dirname -- "$ARCHIVE_PATH")"
        rm -f "$ARCHIVE_PATH"
        # shellcheck disable=SC2086
        "$AR" rcs "$ARCHIVE_PATH" $OBJECTS
        echo "Built $ARCHIVE_PATH"
    else
        echo "Up to date: $ARCHIVE_PATH"
    fi
}

build_core() {
    # Source paths contain no whitespace; split the maintained source list.
    # shellcheck disable=SC2086
    set -- $CORE_SRCS
    build_archive "$BUILD/libaster.a" "$@"
}

build_output() {
    # Optional image encoders build independently of the Core archive.
    # shellcheck disable=SC2086
    set -- $OUT_SRCS
    build_archive "$BUILD/libaster_out.a" "$@"
}

build_bundle() {
    # Build every public component, then combine their objects into one archive.
    build_core
    build_output
    (cd addons/scene && sh build.sh all)
    (cd addons/fireworks && sh build.sh all)

    mkdir -p "$BUILD"
    BUNDLE_OBJECTS=$BUILD/bundle.objects
    find "$OBJ_DIR" "$BUILD/addons/scene/obj" "$BUILD/addons/fireworks/obj" \
        -type f -name '*.o' -print | LC_ALL=C sort > "$BUNDLE_OBJECTS"
    if [ ! -s "$BUNDLE_OBJECTS" ]; then
        echo "No objects found for the unified Aster Engine archive" >&2
        exit 1
    fi

    BUNDLE_MANIFEST=$BUILD/libaster_engine.sources
    BUNDLE_CHANGED=0
    if [ ! -f "$BUILD/libaster_engine.a" ] ||
       [ ! -f "$BUNDLE_MANIFEST" ] ||
       ! cmp -s "$BUNDLE_OBJECTS" "$BUNDLE_MANIFEST"; then
        BUNDLE_CHANGED=1
    else
        while IFS= read -r OBJECT_PATH; do
            if [ "$OBJECT_PATH" -nt "$BUILD/libaster_engine.a" ]; then
                BUNDLE_CHANGED=1
                break
            fi
        done < "$BUNDLE_OBJECTS"
    fi
    if [ "$BUNDLE_CHANGED" -eq 1 ]; then
        rm -f "$BUILD/libaster_engine.a"
        # Object paths are generated internally and contain no whitespace.
        # shellcheck disable=SC2046
        "$AR" rcs "$BUILD/libaster_engine.a" $(cat "$BUNDLE_OBJECTS")
        cp "$BUNDLE_OBJECTS" "$BUNDLE_MANIFEST"
        echo "Built $BUILD/libaster_engine.a"
    else
        echo "Up to date: $BUILD/libaster_engine.a"
    fi
}

build_test_bundle() {
    build_bundle
    mkdir -p "$BUILD"
    # Link the composition test against the single archive, as an application would.
    # shellcheck disable=SC2086
    "$CC" $CPPFLAGS $CFLAGS $WARNINGS $APP_INCLUDES \
        tests/test_addon_instances.c "$BUILD/libaster_engine.a" $LDLIBS \
        -o "$BUILD/test_bundle"
    "$BUILD/test_bundle"
    # Also verify that the optional output API is available from the same archive.
    # shellcheck disable=SC2086
    "$CC" $CPPFLAGS $CFLAGS $WARNINGS $OUTPUT_INCLUDES \
        tests/test_output.c "$BUILD/libaster_engine.a" $LDLIBS \
        -o "$BUILD/test_bundle_output"
    mkdir -p "$BUILD/test-run"
    (cd "$BUILD/test-run" && ../test_bundle_output)
    printf 'Aster Engine unified bundle tests: PASS\n'
}

build_test_core() {
    build_core
    mkdir -p "$BUILD"
    # shellcheck disable=SC2086
    "$CC" $CPPFLAGS $CFLAGS $WARNINGS $CORE_INCLUDES tests/test_core.c \
        "$BUILD/libaster.a" $LDLIBS -o "$BUILD/test_core"
}

build_test_public() {
    build_core
    mkdir -p "$BUILD"
    # shellcheck disable=SC2086
    "$CC" $CPPFLAGS $CFLAGS $WARNINGS -Iinclude tests/test_public_api.c \
        "$BUILD/libaster.a" $LDLIBS -o "$BUILD/test_public_api"
}

build_test_output() {
    build_core
    build_output
    mkdir -p "$BUILD"
    # shellcheck disable=SC2086
    "$CC" $CPPFLAGS $CFLAGS $WARNINGS $OUTPUT_INCLUDES tests/test_output.c \
        "$BUILD/libaster_out.a" "$BUILD/libaster.a" $LDLIBS -o "$BUILD/test_output"
}

build_test_addons() {
    build_core
    (cd addons/scene && sh build.sh test)
    (cd addons/fireworks && sh build.sh test)
    sh tests/test_addon_build_contract.sh
    mkdir -p "$BUILD"
    # This integration test intentionally composes both independent Addons.
    # shellcheck disable=SC2086
    "$CC" $CPPFLAGS $CFLAGS $WARNINGS $APP_INCLUDES \
        tests/test_addon_instances.c \
        "$BUILD/addons/scene/libscene.a" "$BUILD/addons/fireworks/libfireworks.a" \
        "$BUILD/libaster.a" $LDLIBS -o "$BUILD/test_addon_instances"
    "$BUILD/test_addon_instances"
}

run_test_core() {
    build_test_core
    mkdir -p "$BUILD/test-run/out"
    (cd "$BUILD/test-run" && ../test_core)
    printf 'Aster Engine Only Core tests: PASS\n'
}

run_test_public() {
    build_test_public
    "$BUILD/test_public_api"
    printf 'Aster Engine Only public API tests: PASS\n'
}

run_test_output() {
    build_test_output
    mkdir -p "$BUILD/test-run"
    (cd "$BUILD/test-run" && ../test_output)
    printf 'Aster Engine Only optional output tests: PASS\n'
}

run_test_addons() {
    build_test_addons
    printf 'Aster Engine Only Addon tests: PASS\n'
}


build_test_oom() {
    OOM_BUILD=$BUILD/oom
    OOM_OBJ=$OOM_BUILD/obj
    mkdir -p "$OOM_OBJ"
    OOM_OBJECTS=
    for SOURCE_PATH in $CORE_SRCS $OUT_SRCS; do
        OBJECT_PATH=$OOM_OBJ/${SOURCE_PATH%.c}.o
        mkdir -p "$(dirname -- "$OBJECT_PATH")"
        # Allocation replacement is enabled only in this dedicated test build.
        # shellcheck disable=SC2086
        "$CC" -include tests/test_allocator.h $CPPFLAGS $CFLAGS $WARNINGS -Iinclude -Iaster_core -Iout \
            -c "$SOURCE_PATH" -o "$OBJECT_PATH"
        OOM_OBJECTS="$OOM_OBJECTS $OBJECT_PATH"
    done
    # shellcheck disable=SC2086
    rm -f "$OOM_BUILD/libaster_oom.a"
    "$AR" rcs "$OOM_BUILD/libaster_oom.a" $OOM_OBJECTS
    "$CC" $CPPFLAGS $CFLAGS $WARNINGS -Iinclude -Itests \
        -c tests/test_allocator.c -o "$OOM_OBJ/test_allocator.o"
    # shellcheck disable=SC2086
    "$CC" -include tests/test_allocator.h $CPPFLAGS $CFLAGS $WARNINGS $OUTPUT_INCLUDES \
        tests/test_oom.c "$OOM_OBJ/test_allocator.o" \
        "$OOM_BUILD/libaster_oom.a" $LDLIBS -o "$OOM_BUILD/test_oom"
}

run_test_oom() {
    build_test_oom
    "$BUILD/oom/test_oom"
}

case "$ACTION" in
    all)
        build_core
        ;;
    test-core)
        run_test_core
        ;;
    test-public)
        run_test_public
        ;;
    test-output)
        run_test_output
        ;;
    test-addons)
        run_test_addons
        ;;
    test-oom)
        run_test_oom
        ;;
    test)
        run_test_core
        run_test_public
        run_test_addons
        run_test_output
        run_test_oom
        ;;
    output)
        build_output
        ;;
    bundle|engine)
        build_bundle
        ;;
    test-bundle)
        build_test_bundle
        ;;
    clean)
        rm -rf "$BUILD"
        ;;
    help)
        cat <<'HELP'
Aster Engine Only build targets:
  all                    Build only the independent Core library (-O2 by default).
  optimized              Build the independent Core library with -O3.
  test                   Run Core, public API, and Addon tests.
  test-core              Run Core tests.
  test-public            Run public API tests.
  output                 Build the optional image-output library.
  bundle                 Build one archive containing Core, Output, and all Addons.
  test-bundle            Test the unified archive as a single application dependency.
  test-output            Run optional PPM / GIF output tests.
  test-addons            Run isolated Addon tests and the composition test.
  test-oom               Inject allocation failures in Core and Output tests.
  Addons                 Build separately with make -C addons/<name>.
  clean                  Remove generated build files.
HELP
        ;;
    *)
        printf 'Unknown build target: %s\n' "$ACTION" >&2
        exit 2
        ;;
esac
