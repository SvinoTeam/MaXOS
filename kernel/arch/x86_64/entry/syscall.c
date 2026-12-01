/* ебать я даун */
#include "syscall.h"
#include "../../../printf.h"
#include "../../../console.h"
#include "../../../pit.h"
#include "../../../ps2.h"
#include "../../../panic.h"
#include "../../../sched/scheduler.h"
#include "../lib/io.h"
#include "../../../vfs.h"
#include "../../../string.h"
#include "../../../heap.h"

extern uint64_t syscall_stack_fault;

#define USER_MEM_LO  0xA00000ULL
#define USER_MEM_HI  0xE00000ULL   /* exclusive */
#define WRITE_MAX    (1u << 20)

static int user_range_ok(uint64_t addr, uint64_t len) {
    if (len == 0) return 1;
    if (addr < USER_MEM_LO || addr >= USER_MEM_HI) return 0;
    return len <= (USER_MEM_HI - addr);
}

static int copy_user_path(uint64_t u_path, char *out, uint64_t out_size) {
    for (uint64_t i = 0; i < out_size; i++) {
        if (!user_range_ok(u_path + i, 1)) return -1;
        char c = *(volatile char *)(uintptr_t)(u_path + i);
        out[i] = c;
        if (c == '\0') return 0;
    }
    return -1;
}

static uint64_t syscall_dispatch_inner(syscall_regs_t *r) {
    switch (r->rax) {

    case SYS_PUTC: /* putc(char c) */
        console_putc((char)r->rdi);
        return 0;

    case SYS_WRITE: { /* write(const char *buf, uint64_t n) */
        uint64_t addr = r->rdi;
        uint64_t len  = r->rsi;
        //kprintf("KernelDebug[write](addr=0x%lx, len=%lu)\n", addr, len);
        if (!user_range_ok(addr, len)) {
            kprintf("KernelError[write](Addr: %lx, LenSize: %lu, Syscall: %lu): ptr outside user memory\n",
                    (unsigned long)addr, (unsigned long)len, (unsigned long)r->rax);
            return SYSCALL_ERR;
        }
        if (len > (1u << 20)) { /* limit */
            kprintf("KernelError[write]: (Addr: %lx, LenSize: %lu, Syscall: %lu) size is too big!\n", (unsigned long)addr, (unsigned long)len, (unsigned long)r->rax);
            return SYSCALL_ERR;
        }
        const char *buf = (const char *)(uintptr_t)addr;

        for (uint64_t i = 0; i < len; i++)
            console_putc(buf[i]);
        return len;
    }

    case SYS_AI:  /* :) */
        kprintf("Sizran'\n");
        return 0;

    case SYS_UPTIME: /* uptime_ms() */
        return uptime_ms();
	case SYS_OPEN: {
		char k_path[256];
		if (copy_user_path(r->rdi, k_path, sizeof(k_path)) < 0) return SYSCALL_ERR;
		vfs_file_t *file = vfs_lookup(k_path);
		if (!file) return SYSCALL_ERR;
		for (int fd = 3; fd < 16; fd++) {
			if (!tasks[current_task].fd_table[fd]) {
				tasks[current_task].fd_table[fd] = file;
				return (uint64_t)fd;
			}
		}
		return SYSCALL_ERR;
	}
	case SYS_FWRITE: {
		int fd = (int)r->rdi;
		uint64_t buf = r->rsi, count = r->rdx;
		if (fd < 3 || fd >= 16 || count > WRITE_MAX || !user_range_ok(buf, count))
			return SYSCALL_ERR;
		vfs_file_t *file = tasks[current_task].fd_table[fd];
		if (!file || file->is_directory) return SYSCALL_ERR;
		uint8_t *data = NULL;
		if (count) {
			data = kmalloc(count);
			if (!data) return SYSCALL_ERR;
			memcpy(data, (const void *)(uintptr_t)buf, count);
		}
		if (file->data) kfree(file->data);
		file->data = data;
		file->size = (uint32_t)count;
		return count;
	}
	case SYS_CLOSE: {
		int fd = (int)r->rdi;
		if (fd<3 || fd >= 16) {
			return -1;
		}
		tasks[current_task].fd_table[fd] = NULL;
		return 0;
	}
	case SYS_READ: {
		int fd = (int)r->rdi;
		uint64_t buf = r->rsi;
		uint64_t count = r->rdx;
		//kprintf("sys_read: fd=%d, buf=x%lx, count=%lu\n", fd,(unsigned long)buf, (unsigned long)count);
		if (fd < 3 || fd >= 16) {
			return -1;
		}
		vfs_file_t *file = tasks[current_task].fd_table[fd];
		if (!file || file->is_directory) {
			return -1;
		}
		if (!user_range_ok(buf,count)) {
			return -1; // efault
		}
		uint64_t bytes = (count < file->size) ? count : file->size;
		if (file->data) {
		    memcpy((void *)(uintptr_t)buf, file->data, bytes);
		}
		//kprintf("sys_read: -> bytes=%lu\n", (unsigned long)bytes);
		return bytes;
	}
    case SYS_GETCHAR: { /* legacy nonblocking read; Alt combos are not legacy chars */
        if (!kbd_avail()) return SYSCALL_ERR;
        int c = kbd_getkey();
        return (c & KEY_ALT) ? SYSCALL_ERR : (uint64_t)(int64_t)c;
    }
    case SYS_GETKEY: /* blocking read, preserves Alt */
        return (uint64_t)(int64_t)kbd_getkey();
    case SYS_CONSOLE_INFO:
        return ((uint64_t)(uint32_t)console_rows() << 16) | (uint32_t)console_cols();
    case SYS_CREATE: {
        char k_path[256];
        if (copy_user_path(r->rdi, k_path, sizeof(k_path)) < 0) return SYSCALL_ERR;
        return vfs_create_file(k_path, 0644, tasks[current_task].uid, 0) ? 0 : SYSCALL_ERR;
    }
    case SYS_FSTAT: {
        int fd = (int)r->rdi;
        if (fd < 3 || fd >= 16) return SYSCALL_ERR;
        vfs_file_t *file = tasks[current_task].fd_table[fd];
        if (!file || file->is_directory) return SYSCALL_ERR;
        return file->size;
    }
    case SYS_EXIT: { /* exit(int code) */
        task_exit((int)(int64_t)r->rdi);
        panic("task_exit() returned!!");
        while(1) {
        	__asm__ volatile("cli; hlt");
        }
    }

    default:
		kprintf("KernelError[Syscall]: syscall %lu not found", (unsigned long)r->rax);
        return SYSCALL_ERR;
    }
}


uint64_t syscall_dispatch(syscall_regs_t *r) {
    task_t *t = &tasks[current_task];
    if (t->is_user)
        t->user_rsp = r->user_rsp;
    uint64_t result = syscall_dispatch_inner(r);
    /* A blocking syscall may have scheduled another user task. Restore this
     * task's stack pointer before the assembly SYSRET path consumes it. */
    if (t->is_user)
        maxos_user_rsp = t->user_rsp;
    return result;
}
