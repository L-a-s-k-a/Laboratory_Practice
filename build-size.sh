#!/usr/bin/env bash
set -euo pipefail

if (( $# != 1 )); then
    printf 'Использование: %s <имя цели Cargo>\n' "$0" >&2
    exit 2
fi

if ! command -v llvm-objcopy >/dev/null; then
    printf 'Для получения образа прошивки нужен llvm-objcopy.\n' >&2
    exit 1
fi

cd -- "$(dirname -- "${BASH_SOURCE[0]}")"

name=$1
target=thumbv7em-none-eabihf
elf="target/$target/release/$name"
image="$elf.bin"

cargo build --offline --release --target "$target" --target-dir target --bin "$name"
llvm-objcopy -O binary "$elf" "$image"

bytes=$(stat -c '%s' "$image")
kib=$(awk -v bytes="$bytes" 'BEGIN { printf "%.2f", bytes / 1024 }')
printf 'Размер прошивки %s: %s байт (%s КиБ)\n' "$name" "$bytes" "$kib"
