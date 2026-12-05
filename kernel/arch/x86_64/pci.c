// Info: check pci.h for more info
#include "pci.h"
#include "lib/io.h"
#include "../../printf.h"
#include "../../console.h"

#define MAX_PCI_DEVICES 256
static pci_device_t pci_devices[MAX_PCI_DEVICES];
static int pci_device_count = 0;

