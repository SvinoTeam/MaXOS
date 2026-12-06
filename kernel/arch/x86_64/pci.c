// Info: check pci.h for more info
#include "pci.h"
#include "lib/io.h"
#include "../../printf.h"
#include "../../console.h"

#define MAX_PCI_DEVICES 256
static pci_device_t pci_devices[MAX_PCI_DEVICES];
static int pci_device_count = 0;

// Read from configuration space PCI
uint32_t PciConfigRead(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset) {
	uint32_t address;
	uint32_t lbus = (uint32_t)bus;
	uint32_t ldevice = (uint32_t)device;
	uint32_t lfunc = (uint32_t)func;
	// build address
	address = (uint32_t)((lbus << 16) 
	| (ldevice << 11) | (lfunc << 8) 
	| (offset & 0xFC) | ((uint32_t)0x80000000));
	outl(PCI_CONFIG_ADDRESS, address);
	// read from 0xCFC
	return inl(PCI_CONFIG_DATA);
}


// Write to configuration space PCI
void PciConfigWrite(uint8_t bus, uint8_t device, uint8_t func, uint8_t offset, uint32_t value) {
	uint32_t address;
	uint32_t lbus = (uint32_t)bus;
	uint32_t ldevice = (uint32_t)device;
	uint32_t lfunc = (uint32_t)func;
	// build address
	address = (uint32_t)((lbus << 16))
	| (ldevice << 11) | (lfunc << 8) |
	(offset & 0xFC) | ((uint32_t)0x80000000);
	outl(PCI_CONFIG_ADDRESS,address);
	outl(PCI_CONFIG_DATA,value);
}

// check found if drv?
static int pci_device_exists(uint8_t bus, uint8_t device, uint8_t func) {
	uint16_t vendor_id = PciConfigRead(bus,device,func,0x00) & 0xFFFF;
	return (vendor_id != 0xFFFF);
}

// Read info about drv
static void PciReadDevice(uint8_t bus, uint8_t device, uint8_t func, pci_device_t *dev) {
	dev->bus = bus;
	dev->device = device;
	dev->function = func;
	// Vendor id and device id
	uint32_t id = PciConfigRead(bus, device, func, 0x00);
	dev->vendor_id = id & 0xFFFF;
	dev->device_id = (id >> 16) & 0xFFFF;
	// Class Code and Revision
	uint32_t class_rev = PciConfigRead(bus, device, func, 0x08);
	dev->class_code = (class_rev >> 24) & 0xFF;
	dev->subclass = (class_rev >> 16) & 0xFF;
	dev->prog_if = (class_rev >> 8) & 0xFF;
	dev->revision = class_rev & 0xFF;
	// Header Type
	uint32_t header = PciConfigRead(bus,device,func,0x0C);
	dev->header_type = (header >> 16) & 0xFF;
	// interrupt line and pin
	uint32_t interrupt = PciConfigRead(bus,device,func,0x3C);
	dev->interrupt_line = interrupt & 0xFF;
	dev->interrupt_pin = (interrupt >> 8) & 0xFF;
	// BARs
	if ((dev->header_type & 0x7F) == PCI_HEADER_OK) {
		for (int i = 0; i < 6; i++) {
			uint32_t bar_offset = 0x10 + (i *4);
			dev->bar[i] = PciConfigRead(bus,device,func,bar_offset);
			if (dev->bar[i] == 0) {
				dev->bar_type[i]=0; //unused
				continue;
			}
			// bar type
			if (dev->bar[i] & PCI_BAR_IO) {
				dev->bar_type[i] = 1; //io				
			} else {
				// mem space
				uint8_t mem_type = (dev->bar[i] >> 1) & 0x03;
				if (mem_type == PCI_BAR_MEM_64) {
					dev->bar_type[i] = 3; // 64 bit
					i++; // skip next bar
				} else {
					dev->bar_type[i] = 2; // 32 bit
				}
			}
		}
		// subsystem vendor ID and subsystem id 
		uint32_t subsystem = PciConfigRead(bus,device,func,0x2C);
		dev->subsys_vendor_id = subsystem & 0xFFFF;
		dev->subsystem_id = (subsystem >> 16) & 0xFFFF;
	}
}

static void PciPrintDevice(pci_device_t *dev) {
    kprintf("[%02d:%02d.%d] %04X:%04X %s\n\tby: %s\n",
            dev->bus, dev->device, dev->function,
            dev->vendor_id, dev->device_id,
            PciClassName(dev->class_code), PciDbName(dev->vendor_id));
}

void pci_scan(void) {
    kprintf("PCI bus scanning initiated\n");
    pci_device_count = 0; // Max=256

    for (uint16_t bus = 0; bus < 256; bus++) {
        for (uint8_t device = 0; device < 32; device++) {
            for (uint8_t func = 0; func < 8; func++) {
                if (pci_device_exists(bus, device, func)) {
                    if (pci_device_count < MAX_PCI_DEVICES) {
                        PciReadDevice(bus, device, func, &pci_devices[pci_device_count]);
                        PciPrintDevice(&pci_devices[pci_device_count]);
                        pci_device_count++;
                    }
                } else if (func == 0) {
                    break;
                }

                if (func == 0) {
                    uint32_t header = PciConfigRead(bus, device, 0, 0x0C);
                    if ((header & 0x800000) == 0) {
                        break;
                    }
                }
            }
        }
    }
}


void pci_init(void) {
	pci_scan();
}

const char* PciDbName(uint16_t vendor_id) {
	switch (vendor_id) {
		case 0x8086: 
			return "Intel Corporation";
		case 0x10DE: 
			return "NVIDIA Corporation";
		case 0x1022: 
			return "Advanced Micro Devices, Inc.";
		case 0x1234: 
			return "QEMU [Virtual]";
		case 0x1AF4: 
			return "Red Hat";
		case 0x15AD: 
			return "VMware";
		case 0x1B36: 
			return "QEMU";
		default: 
			return "Unknown Vendor";
	}
}

const char* PciClassName(uint16_t class_code) {
	switch (class_code) {
	    case 0x00: 
	    	return "Unclassified";
	    case 0x01: 
	    	return "Mass Storage Controller";
	    case 0x02: 
	    	return "Network Controller";
	    case 0x03: 
	    	return "Display Controller";
	    case 0x04: 
	    	return "Multimedia Controller";
	    case 0x05: 
	    	return "Memory Controller";
	    case 0x06: 
	    	return "Bridge Device";
	    case 0x07: 
	    	return "Communication Controller";
	    case 0x08: 
	    	return "System Peripheral";
	    case 0x09: 
	    	return "Input Device Controller";
	    case 0x0A: 
	    	return "Docking Station";
	    case 0x0B: 
	    	return "Processor";
	    case 0x0C: 
	    	return "Serial Bus Controller";
	    case 0x0D: 
	    	return "Wireless Controller";
	    case 0x0E: 
	    	return "Intelligent I/O Controller";
	    case 0x0F: 
	    	return "Satellite Communication Controller";
	    case 0x10: 
	    	return "Encryption Controller";
	    case 0x11: 
	    	return "Signal Processing Controller";
	    default: 
	    	return "Unknown Class";
	}
}
