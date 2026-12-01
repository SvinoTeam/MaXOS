/* 17/11/26 -- MaXOS: *.max executable (AMD64) loader.
 * Job: Parse and load *.max file
 * Info: if you want check doc, view: ../doc/x86_64/executable/max.md
*/
#include "types.h"
#include "printf.h"
#include "string.h"
#include "initramfs.h"
#include "arch/x86_64/entry/entryX64.h"
#include "sched/scheduler.h"
#include "vfs.h"

#define USER_CODE_ADDR  0xA00000
#define USER_CODE_SIZE  (2u * 1024 * 1024)
#define USER_STACK_TOP  0xE00000

typedef struct {
	char magic[4];
	uint32_t entry;
	uint32_t size;
} __attribute__((packed)) max_header_t;

int load_program_args(const char *filename, int argc, char **argv) {
	fs_node_t *file = vfs_lookup(filename);
	if (!file) {
		kprintf("sh: %s: No such file or directory.\n", filename);
		return -1;
	}
	if (file->is_directory) {
		kprintf("sh: %s: Is a directory.\n", filename);
		return -1;
	}
	if (file->size < sizeof(max_header_t)) {
		kprintf("sh: %s: invalid file structure.\n", filename);
		return -1;
	}
	max_header_t *hdr = (max_header_t *)file->data;
	if (hdr->magic[0] != 'M' || hdr->magic[1] != 'A' || 
	    hdr->magic[2] != 'X' || hdr->magic[3] != '1') {
		kprintf("sh: exec format error: %s\n", filename);
		return -1;
	}
	// for debug; after full debugging comment this
	//kprintf("Loading %s (size=%u, entry=0x%x)...\n",filename,hdr->size,hdr->entry);
	uint8_t *code = file->data + sizeof(max_header_t);
	uint8_t *dest = (uint8_t *)USER_CODE_ADDR;

	if (hdr->size > USER_CODE_SIZE) {
		kprintf("sh: %s: too big\n",
		        filename, hdr->size, (uint32_t)USER_CODE_SIZE);
		return -1;
	}
	if (hdr->entry >= hdr->size) {
		kprintf("sh: %s: entry %x is outside the code.\n", filename, hdr->entry);
		return -1;
	}

	memcpy(dest,code,hdr->size);

	/* Build a SysV-style initial stack: [argc][argv0..argvN][NULL][strings].
	 * The ring-3 crt0 pops argc and passes argv to the program. */
	uint64_t sp = USER_STACK_TOP;
	uint64_t argp[16];
	if (argc < 0 || argc > 16) return -1;
	uint64_t used = 0;
	for (int i = 0; i < argc; i++) {
		uint64_t len = strlen(argv[i]) + 1;
		used += len;
		if (used > 2048) return -1;
		sp -= len;
		memcpy((void *)(uintptr_t)sp, argv[i], len);
		argp[i] = sp;
	}
	uint64_t argv_area = (sp - (uint64_t)(argc + 1) * 8) & ~15ULL;
	uint64_t argc_addr = argv_area - 8;
	if (argc_addr < USER_CODE_ADDR + hdr->size) return -1;
	uint64_t *uargv = (uint64_t *)(uintptr_t)argv_area;
	for (int i = 0; i < argc; i++) uargv[i] = argp[i];
	uargv[argc] = 0;
	*(uint64_t *)(uintptr_t)argc_addr = (uint64_t)argc;

	int pid = spawn_user_task(USER_CODE_ADDR + hdr->entry, argc_addr, 10, filename, tasks[current_task].uid);
	if (pid >= 0) {
		//kprintf("[+] fork'ed new process '%s' via PID %d\n", filename, pid);
		return pid;
	} else {
		//kprintf("[-] Failed to start '%s': no free slots\n", filename);
		return -1;
	}
	return 0;
}

int load_program(const char *filename) {
	char *argv[1] = { (char *)filename };
	return load_program_args(filename, 1, argv);
}
