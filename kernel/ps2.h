#ifndef MAXOS_PS2_H
#define MAXOS_PS2_H

#include <stdint.h>
#include <sys/abi.h>

/* Shared keyboard codes live in <maxos/abi.h>. */

void ps2_init(void);

int  kbd_getchar(void);     /* blocking legacy read; ignores Alt combinations */
int  kbd_getkey(void);      /* blocking read, preserves KEY_ALT */
int  kbd_avail(void);       /* есть ли что-то в буфере */

void mouse_enable(int on);
int  mouse_enabled(void);
void mouse_get(int *x, int *y, int *buttons);

#endif
