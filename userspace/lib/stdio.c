#include "stdio.h"

/* wrapper arount the `syscall` instruction*/
static inline long sys3(long n, long a, long b, long c) {
    long ret;
    __asm__ volatile("syscall"
        : "=a"(ret)
        : "a"(n), "D"(a), "S"(b), "d"(c)
        : "rcx", "r11", "memory");
    return ret;
}
long os_write(const char *b, unsigned long n) { 
	return sys3(SYS_WRITE, (long)b, (long)n, 0); 
}
int os_getkey(void) { 
	return (int)sys3(SYS_GETKEY, 0, 0, 0); 
}
int os_open(const char *p) { 
	return (int)sys3(SYS_OPEN, (long)p, 0, 0); 
}
int os_close(int fd) { 
	return (int)sys3(SYS_CLOSE, fd, 0, 0); 
}
long os_read(int fd, void *b, unsigned long n) { 
	return sys3(SYS_READ, fd, (long)b, (long)n); 
}
long os_fwrite(int fd, const void *b, unsigned long n) { 
	return sys3(SYS_FWRITE, fd, (long)b, (long)n); 
}
int os_create(const char *p) { 
	return (int)sys3(SYS_CREATE, (long)p, 0, 0); 
}
long os_fstat(int fd) { 
	return sys3(SYS_FSTAT, fd, 0, 0); 
}
unsigned long os_console_info(void) { 
	return (unsigned long)sys3(SYS_CONSOLE_INFO, 0, 0, 0); 
}
unsigned long os_uptime(void) { 
	return (unsigned long)sys3(SYS_UPTIME, 0, 0, 0); 
}
void os_exit(int code) { 
	sys3(SYS_EXIT, code, 0, 0); for (;;) {} 
}

void *memcpy(void *d, const void *s, unsigned long n) {
    unsigned char *a = d; const unsigned char *b = s;
    while (n--) *a++ = *b++;
    return d;
}
void *memmove(void *d, const void *s, unsigned long n) {
    unsigned char *a = d; const unsigned char *b = s;
    if (a < b) { while (n--) *a++ = *b++; }
    else { a += n; b += n; while (n--) *--a = *--b; }
    return d;
}
void *memset(void *d, int c, unsigned long n) {
    unsigned char *a = d; while (n--) *a++ = (unsigned char)c; return d;
}
unsigned long strlen(const char *s) { 
	unsigned long n = 0; while (s[n]) n++; return n; 
}
int strcmp(const char *a, const char *b) { 
	while (*a && *a == *b) { 
		a++; b++; 
	} 
	return (unsigned char)*a - (unsigned char)*b; 
}
int strncmp(const char *a, const char *b, unsigned long n) { 
	while (n && *a && *a == *b) { 
		a++; b++; n--; 
	} return n ? (unsigned char)*a - (unsigned char)*b : 0; 
}
char *strcpy(char *d, const char *s) { 
	char *r = d; while ((*d++ = *s++)) {} 
	return r; 
}
static char num_buf[24];
/* simple num return*/
void os_print_num(long n) {
    int i = 23;
    int is_neg = 0;
    num_buf[i] = '\0';
    
    if (n < 0) { is_neg = 1; n = -n; }
    if (n == 0) { num_buf[--i] = '0'; }
    
    while (n > 0) {
        num_buf[--i] = '0' + (n % 10);
        n /= 10;
    }
    
    if (is_neg) num_buf[--i] = '-';
    os_write(&num_buf[i], 24 - i);
}
