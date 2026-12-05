# MaXOS

**MaXOS** -- an open-source operating system

Created by github.com/lev445.

Also thanks for: github.com/Master-Kaban.

# Navigation

```
➜  MaXOS git:(main) ✗ tree
.
├── boot # boot-loader files
│   ├── boot.asm # load stage2.asm via dap
│   └── stage2.asm # load vesa, initialize e820, allocate page, initialize gdt, give control to kernel
├── ci # testing files
│   └── lint.sh # linter (run clang-tidy)
├── doc # documentation
│   └── x86_64
│       ├── apps
│       └── executable
│           └── max.md
├── include # libc libs
│   └── sys 
│       └── abi.h
├── initramfs # initramfs files (integrated directly into the kernel)
│   ├── bin
│   │   └── edit.max
│   └── etc
│       ├── changelog
│       │   └── news.txt
│       ├── motd
│       ├── os-release
│       └── passwd
├── installdep.sh # install some dependencies
├── kernel # kernel source
│   ├── arch # architectural files
│   │   └── x86_64
│   │       ├── crt0.asm # kernel main
│   │       ├── entry
│   │       │   ├── entryX64_.asm # [ASM] ring3 entry
│   │       │   ├── entryX64.c # ring3 entry
│   │       │   ├── entryX64.h # ring3 entry header
│   │       │   ├── syscall.c # syscall dispatcher
│   │       │   └── syscall.h # syscall header
│   │       ├── idt.c # Interrupt Table
│   │       ├── idt.h # Header of Interrupt Table
│   │       ├── isr.asm # stubs
│   │       ├── lib 
│   │       │   ├── io.h # I/O (out,outl and etc.)
│   │       │   ├── msr.c # specific registers
│   │       │   ├── msr.h # Header of specific registers
│   │       │   ├── pic.c # Programmable Interrupt Controller
│   │       │   └── pic.h # Header of PIC
│   │       ├── pci.c # PCI driver
│   │       ├── pci.h # PCI driver
│   │       ├── tss.c # Task State Segment
│   │       └── tss.h # Header of TSS
│   ├── console.c # Console functions (for example: ansi sequences)
│   ├── console.h # Header of Console functions
│   ├── cpuid.c # CPUID
│   ├── cpuid.h # Header of CPUID
│   ├── drivers # Driver's source
│   │   ├── blk
│   │   │   └── ata
│   │   │       ├── atapio.c
│   │   │       └── atapio.h
│   │   └── sound
│   │       ├── pcspk.c
│   │       └── pcspk.h
│   ├── font.c
│   ├── font.h
│   ├── fs
│   │   └── ext
│   │       ├── ext2.c
│   │       └── ext2.h
│   ├── heap.c # Memory Heap
│   ├── heap.h # Header of Heap
│   ├── initramfs.c # initramfs parser
│   ├── initramfs.h # Header of initramfs parser
│   ├── initramfs_.s # stub
│   ├── kernel.c # Kmain
│   ├── loader.c # Loader of *.max
│   ├── loader.h # Header of Loader of *.max
│   ├── panic.c # Panic function
│   ├── panic.h # Header of Panic function
│   ├── pit.c # PIT
│   ├── pit.h # Header of PIT
│   ├── pmm.c # Physical Memory Manager 
│   ├── pmm.h # Header of PMM
│   ├── printf.c # kprintf();
│   ├── printf.h # Header of kprintf();
│   ├── ps2.c # PS/2 driver
│   ├── ps2.h # Header of PS/2 driver
│   ├── rtc.c # RTC (Real-Time-Clock) driver
│   ├── rtc.h # Header of RTC
│   ├── sched # Scheduler (O(N)) files
│   │   ├── scheduler_.asm
│   │   ├── scheduler.c
│   │   └── scheduler.h
│   ├── sha512.c # SHA512 hash
│   ├── sha512.h # Header of SHA512 Hash
│   ├── shell.c # Shell
│   ├── shell.h # Header of Shell
│   ├── string.c # 'string' functions
│   ├── string.h # header of 'string' functions
│   ├── types.h # types
│   ├── users.c # user manager functions
│   ├── users.h # header of user manager
│   ├── vfs.c # VFS
│   └── vfs.h # header of VFS
├── linker.ld # linker-script
├── Makefile # MakeFile
├── README.md
└── userspace # UserSpace Project Root
    ├── build.sh # Build userspace program
    ├── edit.c # MaXEdit
    ├── edit.max # MaXEdit
    ├── lib # libc & modules in #include <...>
    │   ├── start.asm
    │   ├── stdio.c
    │   └── stdio.h
    ├── max.ld # Linker for userspace programs (!!without PHDRS!!)
    └── syscall.inc # syscall stubs
```


Branches:

`main` -- main branch


# Contributing 

Contributing rules can be found in: `CONTRIBUTING.md`

**Please follow these rules.**

Thanks for support MaXOS.


# How build

WORK NORMALLY ONLY ON `LINUX/UNIX-LIKE` OS.

If you in Windows, please, use `WSL`.

`make` -- build project

`make run` -- run project in QEMU

`make log` -- save QEMU log to qemu.log

`make debug` -- run gdb for debugging

After build, you can find `os.img` in root-project folder.


# Requirements

**Assembler**

`NASM` -- for bootloder and another kernel code (Using how main assembly)

`GNU assembly` -- less than half is used in the kernel

**Compilation main code**

`GCC` -- for compiling C code

`GNU Make` -- for `makefile`

**run in make run**

`qemu-system-x86_64` -- if you want run MaXOS in qemu (Or download `qemu-full`)

# License

You may use the MaXOS code for both educational purposes and for creating a fork. 

License: CC0.
