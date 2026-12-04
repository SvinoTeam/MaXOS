/* pcspk.c
 * info: kernel/drivers/sound/pcspk.h
 */

#include "pcspk.h"
#include "../../arch/x86_64/lib/io.h"
#include "../../pit.h"

#define PCSPK_PIT_BASE 1193182u // pit oscillator (hz)
#define PCSPK_MIN_HZ 20u
#define PCSPK_MAX_HZ 20000u

void pcspk_tone(uint32_t hz) {
	if (hz < PCSPK_MIN_HZ) {
		pcspk_off();
		return;	
	} if (hz > PCSPK_MAX_HZ) {
		hz = PCSPK_MAX_HZ;
	}
	uint32_t div = PCSPK_PIT_BASE / hz;
	if (div > 0xFFFF) {
		div = 0xFFFF;
	}
	// come here pc speaker
	outb(0x43, 0xB6);
	outb(0x42, (uint8_t)(div & 0xFF));
	outb(0x42, (uint8_t)((div >> 8) & 0xFF));
	uint8_t gate = inw(0x61);
	if ((gate & 0x03) != 0x03) {
		outb(0x61, (uint8_t)(gate | 0x03));
	}
}

// shut the fuck up stupid pc speaker fuck you
void pcspk_off(void) {
	outb(0x61, (uint8_t)(inb(0x61) & ~0x03));
}

void pcspk_beep(uint32_t hz, uint32_t ms) {
	if (!ms) {
		return;
	}
	if (hz >= PCSPK_MIN_HZ) {
		pcspk_tone(hz);
	}
	uint64_t start = pit_ticks();
	uint64_t want= ((uint64_t)ms * PIT_HZ + 999) / 1000;// rount up to ticks
	if (!want) {
		want = 1;
	}
	while (pit_ticks() - start < want) {
		hlt();
	}
	pcspk_off(); // fuck you stupid pc speaker fuckermother
}
