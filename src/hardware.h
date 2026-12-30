#ifndef __HARDWARE_H
#define __HARDWARE_H

#include "unicam.h"

/* The I2C bus of the camera connector */
#define GPIO_I2C_SDA    44
#define GPIO_I2C_SCL    45

/*
    Finds the hardware in the device tree and stores its registers in UnicamBase. Returns FALSE if something is missing:
    this board has no such camera port, the pins of its I2C bus belong to somebody else, or Emu68 does not translate the
    addresses in the tree.

    Needs version 2 of devicetree.resource.
*/
BOOL find_hardware(struct UnicamBase *UnicamBase, APTR DeviceTreeBase);

/* Finds the memory which Emu68 has set aside for the picture. Returns FALSE if there is none */
BOOL find_buffer(struct UnicamBase *UnicamBase, APTR DeviceTreeBase);

/* Finds the memory with the receive buffer that the camera port reaches by DMA. Returns FALSE if it does not reach it */
BOOL find_dma_range(struct UnicamBase *UnicamBase, APTR DeviceTreeBase);

/* Whether the camera port reaches all of the buffer by DMA */
static inline BOOL unicam_dma_reaches(const void *buffer, ULONG length, const struct UnicamBase *UnicamBase)
{
    ULONG address = (ULONG)buffer;

    return address >= UnicamBase->u_DMAStart && address < UnicamBase->u_DMAEnd &&
           length <= UnicamBase->u_DMAEnd - address;
}

#endif /* __HARDWARE_H */
