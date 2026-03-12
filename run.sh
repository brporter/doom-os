#!/bin/bash
# Build in WSL and launch in QEMU
set -e

echo "Building in WSL..."
wsl -d Ubuntu -- bash -c "cd /mnt/c/projects/doom-os && make"

echo "Launching QEMU..."
"c:/program files/qemu/qemu-system-i386.exe" \
    -cdrom doom-os.iso \
    -m 32 \
    -display sdl \
    -serial stdio
