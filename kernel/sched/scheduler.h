// Scheduler -- MaXOS, 16/11/26.
// Simple O(N) scheduler
// Author: github.com/lev445

#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "../types.h"
#include "../vfs.h"

#define MAX_TASKS 64
#define TASK_STACK_SIZE 4096

// Task state
#define TASK_RUNNING  0
#define TASK_SLEEPING 1
#define TASK_ZOMBIE   2

// task structure
typedef struct task {
	struct task *next;
	uint64_t rsp; // stack ptr to task
	uint8_t stack[TASK_STACK_SIZE];
	int state; // task status
	int counter; // counter
	int priority; // Nice+
	int pid; // Process Id
	int active; // is active
	uint8_t *kstack;
	uint64_t kstack_top; // -> TSS.RSP0
	uint64_t user_rsp; // ring3 RSP
	uint64_t user_entry; // ring3 RIP
	int is_user;
	int exit_code;
	char name[16];
	int  wait_pid; // -1 - nothing wait, other return child pid
	uint32_t uid; // who is started process
	int input_wait; // sleeping in SYS_GETKEY
	vfs_file_t *fd_table[16]; // file descriptor (stdout, stderr, stdin)
} task_t;

void scheduler_init(void);
void scheduler_tick(void);
void schedule(void);
int spawn_task(void (*func)(void), int priority, uint32_t uid);
void switch_context(uint64_t *old_rsp_ptr, uint64_t new_rsp);

extern task_t tasks[MAX_TASKS];
extern int current_task;
extern int task_count;
extern void task_trampoline(void);
extern void user_trampoline(void);
int spawn_user_task(uint64_t entry, uint64_t user_stack_top, int priority, const char *name, uint32_t uid);
void task_exit(int code);
int task_wait(int pid, int *exit_code);
int task_alive(int pid);
void keyboard_wake_one(void);

#endif
