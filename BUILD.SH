#!/bin/sh
set -e
nasm -f bin BOOT.ASM -o BOOT.BIN
nasm -f bin KERNEL.ASM -o KERNEL.BIN
