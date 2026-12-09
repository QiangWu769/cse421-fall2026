#!/usr/bin/env bash
set -euo pipefail
src="${PINTOS_SRC:-/home/pintos/src}"
extra="${PA2_EXTRA_DIR:-/extra}"
build="$src/userprog/build"

test -f "$build/libc.a"
gcc -m32 -g -O -march=i686 -msoft-float -fno-stack-protector -fno-pie \
  -nostdinc -I"$src" -I"$src/lib" -I"$src/lib/user" \
  -Wall -W -Wstrict-prototypes -Wmissing-prototypes \
  -c "$extra/pa2-extra.c" -o "$extra/pa2-extra.o"
gcc -m32 -nostdlib -static -no-pie -Wl,--build-id=none \
  -Wl,-T,"$src/lib/user/user.lds" "$extra/pa2-extra.o" \
  "$build/lib/user/entry.o" "$build/libc.a" -o "$extra/pa2-extra"

cd "$build"
pintos -v -k -T 120 --bochs --filesys-size=2 \
  -p "$extra/pa2-extra" -a pa2-extra -- -q -f run pa2-extra \
  < /dev/null > "$extra/run.log" 2>&1
cat "$extra/run.log"
grep -qx 'EXTRA ALL 6 GROUPS PASSED' "$extra/run.log"
grep -qx 'pa2-extra: exit(0)' "$extra/run.log"
test "$(grep -c '^EXTRA PASS ' "$extra/run.log")" -eq 6
if grep -Eq 'PANIC|EXTRA FAIL|Kernel bug' "$extra/run.log"; then
  exit 1
fi
printf '%s\n' 'Verified all six supplemental groups passed.'
