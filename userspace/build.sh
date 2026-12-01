#!/bin/bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
ASM="${ASM:-nasm}"
CC="${CC:-gcc}"
LD="${LD:-ld}"
OBJCOPY="${OBJCOPY:-objcopy}"
INC="$PROJECT_ROOT/include"
CFLAGS="-std=gnu11 -m64 -ffreestanding -nostdinc -fno-pic -fno-pie -fno-stack-protector -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mno-3dnow -fno-asynchronous-unwind-tables -fno-builtin -Wall -Wextra -O2 -I$INC -I$SCRIPT_DIR"

echo "MaXOS Userspace Builder"
build_max() {
    local name="$1"; shift
    local objs=()
    echo "INF building $name.max"
    for src in "$@"; do
        local obj="$SCRIPT_DIR/$(basename "$src").o"
        case "$src" in
            *.asm) "$ASM" -f elf64 -I "$INC/" "$src" -o "$obj" ;;
            *.c)   "$CC" $CFLAGS -c "$src" -o "$obj" ;;
        esac
        objs+=("$obj")
    done
    "$LD" -T "$SCRIPT_DIR/max.ld" -nostdlib -o "$SCRIPT_DIR/$name.elf" "${objs[@]}"
    "$OBJCOPY" -O binary "$SCRIPT_DIR/$name.elf" "$SCRIPT_DIR/$name.raw"
    local size
    size=$(stat -c%s "$SCRIPT_DIR/$name.raw")
    local out="$SCRIPT_DIR/$name.max"
    printf 'MAX1' > "$out"
    printf '\x00\x00\x00\x00' >> "$out"
    printf "\\x$(printf '%02x' $((size & 255)))\\x$(printf '%02x' $(((size >> 8) & 255)))\\x$(printf '%02x' $(((size >> 16) & 255)))\\x$(printf '%02x' $(((size >> 24) & 255)))" >> "$out"
    cat "$SCRIPT_DIR/$name.raw" >> "$out"
    rm -f "${objs[@]}" "$SCRIPT_DIR/$name.elf" "$SCRIPT_DIR/$name.raw"
    echo "Created $name.max ($size bytes of code/data)"
}

build_max edit "$SCRIPT_DIR/lib/start.asm" "$SCRIPT_DIR/edit.c" "$SCRIPT_DIR/lib/stdio.c"

# Keep compatibility with standalone assembly programs in userspace/.
for src in "$SCRIPT_DIR"/*.asm; do
    [ -f "$src" ] || continue
    name=$(basename "$src" .asm)
    build_max "$name" "$src"
done

for f in "$SCRIPT_DIR"/*.max; do
    [ -f "$f" ] || continue
    cp "$f" "$PROJECT_ROOT/initramfs/"
done
if command -v cpio >/dev/null 2>&1; then
    ( cd "$PROJECT_ROOT/initramfs" && find . | LC_ALL=C sort | cpio -o -H newc --quiet ) > "$PROJECT_ROOT/initramfs.cpio"
fi
echo "Build complete"
