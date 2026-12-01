#ifndef MAXOS_USERLIB_H
#define MAXOS_USERLIB_H
#include <sys/abi.h>

long os_write(const char *buf, unsigned long len);
int  os_getkey(void);              /* blocking; KEY_ALT flag is preserved */
int  os_open(const char *path);    /* fd >= 3, or -1 */
int  os_close(int fd);
long os_read(int fd, void *buf, unsigned long len);
long os_fwrite(int fd, const void *buf, unsigned long len);
int  os_create(const char *path);  /* 0 on success, -1 on error */
long os_fstat(int fd);             /* size, or -1 */
unsigned long os_console_info(void);
unsigned long os_uptime(void);
void os_exit(int code) __attribute__((noreturn));

void *memcpy(void *dst, const void *src, unsigned long n);
void *memmove(void *dst, const void *src, unsigned long n);
void *memset(void *dst, int c, unsigned long n);
unsigned long strlen(const char *s);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, unsigned long n);
char *strcpy(char *dst, const char *src);
#endif
