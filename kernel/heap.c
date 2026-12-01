/* MaXOS kernel heap.
 * Page-run allocator: every allocation owns a contiguous run of pages.
 * Free runs are kept on a first-fit list and reused; this is intentionally
 * small and safe for the current kernel (no splitting/merging yet).
 */
#include "heap.h"
#include "pmm.h"
#include "printf.h"
#include "string.h"

#define PAGE_SIZE 4096ULL

typedef struct heap_block {
    uint64_t size;       /* usable bytes in this run */
    uint64_t pages;
    uint8_t is_free;
    struct heap_block *next;
} heap_block_t;

_Static_assert(sizeof(heap_block_t) == 32, "heap header must stay 16-byte aligned");

static heap_block_t *heap_head;

void heap_init(void) {
    void *page = pmm_alloc_pages(1);
    if (!page) {
        kprintf("!!! PANIC: Cannot allocate initial heap page!\n");
        return;
    }
    heap_head = (heap_block_t *)page;
    heap_head->size = PAGE_SIZE - sizeof(heap_block_t);
    heap_head->pages = 1;
    heap_head->is_free = 1;
    heap_head->next = NULL;
}

void *kmalloc(uint64_t size) {
    if (size == 0) return NULL;
    if (size > UINT64_MAX - 31) return NULL;
    size = (size + 15) & ~15ULL;

    heap_block_t *prev = NULL, *cur = heap_head;
    while (cur) {
        if (cur->is_free && cur->size >= size) {
            cur->is_free = 0;
            return (void *)((uint8_t *)cur + sizeof(heap_block_t));
        }
        prev = cur;
        cur = cur->next;
    }

    if (size > UINT64_MAX - sizeof(heap_block_t) - PAGE_SIZE + 1) return NULL;
    uint64_t total = size + sizeof(heap_block_t);
    uint64_t pages = (total + PAGE_SIZE - 1) / PAGE_SIZE;
    void *run = pmm_alloc_pages(pages);
    if (!run) {
        kprintf("OOM (Out-of-memory)\n");
        return NULL;
    }
    heap_block_t *b = (heap_block_t *)run;
    b->size = pages * PAGE_SIZE - sizeof(heap_block_t);
    b->pages = pages;
    b->is_free = 0;
    b->next = NULL;
    if (prev) prev->next = b;
    else heap_head = b;
    return (void *)((uint8_t *)b + sizeof(heap_block_t));
}

void kfree(void *ptr) {
    if (!ptr) return;
    heap_block_t *b = (heap_block_t *)((uint8_t *)ptr - sizeof(heap_block_t));
    b->is_free = 1;
}
