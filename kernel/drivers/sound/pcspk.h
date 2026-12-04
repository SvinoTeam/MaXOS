/* 2/12/26 (MaXOS): pcspk.h
 * Job: beep beep beep beep beep beep
 * Author: lev445
*/
#ifndef PCSPK_H
#define PCSPK_H

#include <stdint.h>

/* set a square wave on the speaker (if hz < 20 (or 0) we skip (or silence))*/
void pcspk_tone(uint32_t hz);
/* stop speaker */
void pcspk_off(void);
/* Block beep for `ms` ms, set hz as 0, we has silent rest */
void pcspk_beep(uint32_t hz, uint32_t ms);

#endif // PCSPK_H
