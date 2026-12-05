/* PCI Bar Driver
 * Job: Read PCI drivers
 * Info: -
 * By: lev445 (thanks!)
 */

#ifndef PCI_H
#define PCI_H
#include "../../types.h"

/* PCI Cinfiguration Space Access Ports*/
#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA 0xCFC

/* PCI Header Type*/
#define PCI_HEADER_OK 0x00
#define PCI_HEADER_BIRDGE 0x01
#define PCI_HEADER_CARDBUS 0x02

/* BAR types*/
#define PCI_BAR_MEM 0x00 // 0-1
#define PCI_BAR_IO 0x01
#define PCI_BAR_MEM_32 0x00
#define PCI_BAR_MEM_64 0x04

/* PCI Driver Main Structure*/
typedef struct {
	uint8_t bus;
	uint8_t device;
	uint8_t function;
	uint16_t vendor_id;
	uint16_t device_id;
	uint8_t class_code;
	uint8_t subclass;
	uint8_t prog_if;
	uint8_t revision;
	uint8_t header_type;
	uint8_t interrupt_line;
	uint8_t interrupt_pin;
	uint32_t bar[6];
	uint8_t bar_type[6]; // Has:<unused,io,mem32,mem64> 0,1,4,3;
	uint32_t subsys_vendor_id;
	uint32_t subsystem_id;
} pci_device_t;

// prototypes
void pci_init(void);
void pci_scan(void);
uint32_t PciConfigRead(uint8_t bus, uint8_t devices, uint8_t func, uint8_t offset);
void PciConfigWrite(uint8_t bus, uint8_t devices, uint8_t func, uint8_t offset, uint32_t value);

// utilities
const char* PciVendorName(uint16_t vendor_id);
const char* PciClassName(uint16_t class_code);

#endif // PCI_H 
