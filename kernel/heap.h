#ifndef HEAP_H
#define HEAP_H

#include "types.h"

void heap_init(void);
//void *kmalloc(uint64_t size);
//void kfree(void *ptr);
#ifdef __clang__
void *kmalloc(uint64_t size) __attribute__((ownership_returns(malloc)));
void kfree(void *ptr) __attribute__((ownership_takes(malloc,1)));
#else
void kfree(void *ptr);
void *kmalloc(uint64_t size) __attribute__((malloc, malloc(kfree, 1)));
#endif

#endif // HEAP_H
