/* Shared MaXOS user/kernel ABI. Keep this header freestanding. */
#ifndef MAXOS_ABI_H
#define MAXOS_ABI_H

/* System call numbers (x86_64 SYSCALL: rax=number, rdi/rsi/rdx=args). */
#define SYS_PUTC          1
#define SYS_WRITE         2
#define SYS_AI            3
#define SYS_UPTIME        4
#define SYS_GETCHAR       5  /* nonblocking; legacy key code, -1 when empty */
#define SYS_GETKEY        6  /* blocking; key code, KEY_ALT flag for Alt */
#define SYS_CONSOLE_INFO  7  /* (rows << 16) | cols */
#define SYS_CREATE        8  /* create empty file, do not truncate */
#define SYS_FSTAT         9  /* fd -> regular-file size, or -1 */
#define SYS_OPEN         10
#define SYS_CLOSE        11
#define SYS_READ         12  /* whole-file read from offset zero */
#define SYS_FWRITE       13  /* replace whole file contents */
#define SYS_EXIT         60

#define SYSCALL_ERR      ((unsigned long long)-1)

/* Keyboard codes. Values >= 0x80 are not ASCII. Ctrl+letter is ASCII 1..26. */
#define KEY_UP        0x80
#define KEY_DOWN      0x81
#define KEY_LEFT      0x82
#define KEY_RIGHT     0x83
#define KEY_HOME      0x84
#define KEY_END       0x85
#define KEY_DEL       0x86
#define KEY_PGUP      0x87
#define KEY_PGDN      0x88
#define KEY_INS       0x89
#define KEY_F1        0x8A
#define KEY_F2        0x8B
#define KEY_F3        0x8C
#define KEY_ALT       0x100

#define MAXOS_CONSOLE_COLS(info) ((int)((info) & 0xFFFFu))
#define MAXOS_CONSOLE_ROWS(info) ((int)(((info) >> 16) & 0xFFFFu))

#endif
