/* MaXOS AHCI driver 
 * Info: -
 * Job: find in PCI ahci controller & use it to find disks 
 * & write/read sectors
 */
#ifndef AHCI_H
#define AHCI_H

#include "../../../types.h"

typedef volatile struct { // Port Registers (all 0x80 byte)
	// comments: starting at 0x... [hexadecimal]
	volatile uint32_t PxCLB; // 00
	volatile uint32_t PxCLBU; // 04
	volatile uint32_t PxFB; // 08
	volatile uint32_t PxFBU; // 0C
	volatile uint32_t PxIS; // 10
	volatile uint32_t PxIE; // 14
	volatile uint32_t PxCMD; // 18
	volatile uint32_t reserved0; // 1C
	volatile uint32_t PxTFD; // 20
	volatile uint32_t PxSIG; // 24
	volatile uint32_t PxSSTS; // 28
	volatile uint32_t PxSCTL; // 2C
	volatile uint32_t PxSERR; // 30
	volatile uint32_t PxSACT; // 34
	volatile uint32_t PxCI; // 38
	volatile uint32_t PxSNTF; // 3C
	volatile uint32_t PxFBS; // 40
	volatile uint32_t reserved1[11];
	volatile uint32_t vendor[4];
} HBA_PORT;

typedef volatile struct { // AHCI HBA Memory Registers
	// comments : starting at 0x... [hexadecimal]
	volatile uint32_t CAP; // 00 ; hba capabilities
	volatile uint32_t GHC; // 04 ; global hba control
	volatile uint32_t IS; // 08 ; interrupt status
	volatile uint32_t PI; // 0C ; ports imlemented
	volatile uint32_t VS; // 10 ; ver
	volatile uint32_t CCC_CTL; // 14
	volatile uint32_t CCC_PORTS; // 18
	volatile uint32_t EM_LOC; // 1C
	volatile uint32_t EM_CTL; // 20
	volatile uint32_t CAP2; // 24
	volatile uint32_t BOHC; // 28
	volatile uint8_t reserved[0xA0 - 0x2C];
	volatile uint8_t vendor[0x100 - 0xA0]; 
	// Port Registers (at 0x100 )
	HBA_PORT ports[];
} HBA_MEM;



typedef volatile struct { // Cmd Header
	volatile uint8_t cfl:5; // Cmd fis 
	volatile uint8_t a:1; // atapi
	volatile uint8_t w:1; // write
	volatile uint8_t p:1; // prefetchable
	volatile uint8_t r:1; // reset
	volatile uint8_t b:1; // bist
	volatile uint8_t c:1; // clear busy upon r_ok
	volatile uint8_t rsv:1;
	volatile uint8_t pmp:4; // port multiplier port
	volatile uint16_t prdtl; // prdt length
	volatile uint32_t prdbc; // prdt byte count 
	volatile uint32_t ctba; // cmd table base address (in 32-bit)
	volatile uint32_t ctbau;// ^^                     (in 64-bit)
	volatile uint32_t reserved[4];
} __attribute__((packed)) HBA_CMD_HEADER;

// prdt entry
// МНЕ ЛЕНЬ РАССПИСЫВАТЬ ЧТО ЭТО САМИ ДУМАЙТЕ
typedef struct {
	uint32_t dba;
	uint32_t dbau;
	uint32_t reserved;
	uint32_t dbc:22;
	uint32_t reserved2:9;
	uint32_t i:1; // interrupt on completion
} __attribute__((packed)) HBA_PRDT_ENTRY;

// Cmd Table
typedef struct {
    uint8_t cfis[64]; // Command FIS
    uint8_t acmd[16]; // ATAPI Command
    uint8_t reserved[48];
    HBA_PRDT_ENTRY prdt[]; // PRDT Entries
} __attribute__((packed)) HBA_CMD_TBL;

// FIS Types
#define FIS_TYPE_REG_H2D 0x27 // Register FIS - Host to Device
#define FIS_TYPE_REG_D2H 0x34 // Register FIS - Device to Host
#define FIS_TYPE_DMA_ACT 0x39 // DMA Activate FIS
#define FIS_TYPE_DMA_SETUP 0x41  // DMA Setup FIS
#define FIS_TYPE_BIST 0x58 // BIST Activate FIS
#define FIS_TYPE_PIO_SETUP 0x5F // PIO Setup FIS
#define FIS_TYPE_DEV_BITS 0xA1 // Set Device Bits FIS

// AHCI Flags
#define AHCI_GHC_AE (1 << 31) // AHCI Enable
#define AHCI_GHC_IE (1 << 1) // Interrupt Enable
#define AHCI_GHC_HR (1 << 0) // HBA Reset

// Port Command Flags
#define PORT_CMD_ST  (1 << 0) // Start
#define PORT_CMD_SUD (1 << 1) // Spin-Up Device
#define PORT_CMD_POD (1 << 2) // Power On Device
#define PORT_CMD_CLO (1 << 3) // Command List Override
#define PORT_CMD_FRE (1 << 4) // FIS Receive Enable

// Port Signature
#define PORT_SIG_ATA 0x00000101
#define PORT_SIG_ATAPI 0xEB140101
#define PORT_SIG_SEMB 0xC33C0101
#define PORT_SIG_PM 0x96690101

// functions
void ahci_init(void);
int ahci_read_sector(HBA_PORT *port, uint64_t start, uint32_t count, void *buffer);
int ahci_write_sector(HBA_PORT *port, uint64_t start, uint32_t count, void *buffer);
#endif
