; =============================================================================
;  SpheraOS/32 - init/kernel.asm
;  Master kernel assembly unit (Linux-kernel-style modular layout).
;
;  Assemble from project root:
;      nasm -f bin -I . -I include/sphera init/kernel.asm -o build/kernel.bin
;
;  Load address: 0x08000000 (see arch/x86/boot/stage2.asm)
;  NOTE: Include order is load-bearing — keep extfs_preload.inc inside the
;        first 64 KiB of kernel.bin so 16-bit Real Mode CS=0x1000 works.
; =============================================================================

[BITS 32]
[ORG 0x08000000]

; --- Architecture & Early Entry ---
%include "LAYOUT.INC"
%include "HEAD.ASM"
%include "EXTPRE.INC"

; --- Core Console & Input Drivers ---
%include "CONSOLE.INC"
%include "PS2.INC"
%include "VGA.INC"
%include "TTY.INC"

; --- Core Libraries & Shell ---
%include "STRING.INC"
%include "SHELL.INC"
%include "BUILTINS.INC"

; --- Interrupts, Syscalls & Program Loader ---
%include "TRAPS.INC"
%include "PREEMPT.INC"
%include "SYSCALL.INC"
%include "EXEC.INC"

; --- Bus & Storage Drivers ---
%include "PCI.INC"
%include "STORAGE.INC"
%include "UHCI_MSD.INC"
%include "EHCI_MSD.INC"
%include "AHCI.INC"
%include "ATA_PIO.INC"
%include "BLOCK.INC"

; --- Filesystems ---
%include "READ.INC"
%include "WRITE.INC"
%include "BASEFS.INC"
%include "EXTFS.INC"

; --- Disk & RTC Shell Commands ---
%include "DISKCMDS.INC"
%include "KUPDATE.INC"
%include "TIMECMDS.INC"

; --- Static Data & Variables ---
%include "DATA.INC"
%include "BSS.INC"

; --- USB Mouse ---
%include "USBMOUSE.INC"

; --- Extended Kernel Subsystems (formerly kernel_ext.inc) ---
%include "PRINTK.INC"
%include "STREXT.INC"
%include "GLOB.INC"
%include "PERMS.INC"
%include "AUTH.INC"
%include "AUTORUN.INC"
%include "FILEUTIL.INC"
%include "EXT_CMDS.INC"
%include "EDITOR.INC"
%include "EXT_DATA.INC"
%include "COPY.INC"

; --- SP Script Interpreter ---
%include "CORE.INC"
%include "HELPERS.INC"
%include "VARS.INC"
%include "FS_TEST.INC"
%include "COND.INC"
%include "SCAN.INC"
%include "FUNCS.INC"
%include "INTERP.INC"

align 512, db 0

kernel_end:
