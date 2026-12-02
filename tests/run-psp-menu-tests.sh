#!/bin/sh
# Run with a host C99 compiler. The installer and graphics calls use test stubs.
set -eu

repo=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build=$(mktemp -d)
trap 'rm -f -- "$build/"*; rmdir -- "$build"' EXIT

for header in pspsdk.h pspctrl.h pspiofilemgr.h pspmacros.h psptypes.h \
    systemctrl.h systemctrl_ark.h rebootexconfig.h libpspexploit.h; do
    printf '#include "psp_menu_stubs.h"\n' > "$build/$header"
done

${CC:-cc} -std=c99 -Wall -Wextra -Werror -Wno-unused-parameter \
    -I"$build" -I"$repo/tests" -Dmain=fasterark_main -c "$repo/PSP/main.c" -o "$build/main.o"
${CC:-cc} -std=c99 -Wall -Wextra -Werror -Wno-unused-parameter \
    -I"$build" -I"$repo/tests" "$repo/PSP/install_check.c" "$repo/tests/psp_menu_test.c" \
    "$build/main.o" -o "$build/psp-menu-test"
"$build/psp-menu-test"
