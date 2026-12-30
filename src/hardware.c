#include <exec/types.h>
#include <proto/devicetree.h>
#include <resources/devicetree.h>

#include "unicam.h"
#include "hardware.h"

/* Entries in "reg" of the camera port */
#define PORT_REGISTERS  0
#define PORT_CLOCK_GATE 1

#define DMA_ADDRESS_BITS 32     /* the registers of the camera port */

/* The device which this name or, on BCM2711, the other one stands for */
static APTR find_either(CONST_STRPTR name, CONST_STRPTR name2711, APTR DeviceTreeBase)
{
    APTR key = DT_FindKeyByCompatible(NULL, name);

    return key != NULL ? key : DT_FindKeyByCompatible(NULL, name2711);
}

/*
    The camera port. The chip has two, but the clock and the power domain that unicam_run() switches on are those of
    the second one. Emu68 enables only this one in the tree. If both are enabled, there is no telling which is meant.
*/
static APTR find_port(APTR DeviceTreeBase)
{
    APTR port = DT_FindKeyByCompatible(NULL, "brcm,bcm2835-unicam");

    if (port != NULL && DT_FindKeyByCompatible(port, "brcm,bcm2835-unicam") != NULL)
        return NULL;

    return port;
}

/*
    The I2C controller for the camera connector. The bus of the connector is i2c10. It is one of the two outputs of a
    multiplexer, whose i2c-parent is the controller.
*/
static APTR find_i2c(APTR DeviceTreeBase)
{
    APTR mux = DT_GetParent(DT_FindKeyByAlias("i2c10"));
    struct DTReference i2c;

    if (DT_GetReference(mux, "i2c-parent", NULL, 0, &i2c) != DTERR_OK)
        return NULL;

    return DT_IsCompatible(i2c.key, "brcm,bcm2835-i2c") && DT_IsAvailable(i2c.key) ? i2c.key : NULL;
}

BOOL find_hardware(struct UnicamBase *UnicamBase, APTR DeviceTreeBase)
{
    APTR port = find_port(DeviceTreeBase);
    APTR hvs = find_either("brcm,bcm2835-hvs", "brcm,bcm2711-hvs", DeviceTreeBase);
    APTR gpio = find_either("brcm,bcm2835-gpio", "brcm,bcm2711-gpio", DeviceTreeBase);

    /* On an error the address is not changed, it stays NULL */
    DT_GetRegAddress(DT_FindKeyByCompatible(NULL, "brcm,bcm2835-system-timer"), 0, &UnicamBase->u_TimerBase, NULL);
    DT_GetRegAddress(gpio, 0, &UnicamBase->u_GPIOBase, NULL);
    DT_GetRegAddress(find_either("brcm,bcm2835-cprman", "brcm,bcm2711-cprman", DeviceTreeBase), 0, &UnicamBase->u_ClockBase, NULL);
    DT_GetRegAddress(find_i2c(DeviceTreeBase), 0, &UnicamBase->u_I2CBase, NULL);
    DT_GetRegAddress(hvs, 0, &UnicamBase->u_HVSBase, NULL);
    DT_GetRegAddress(port, PORT_REGISTERS, &UnicamBase->u_PortBase, NULL);
    DT_GetRegAddress(port, PORT_CLOCK_GATE, &UnicamBase->u_PortClockGate, NULL);

    /* BCM2711 has a VideoCore 6 */
    UnicamBase->u_IsVC6 = DT_IsCompatible(hvs, "brcm,bcm2711-hvs") != 0;

    return UnicamBase->u_TimerBase != NULL && UnicamBase->u_GPIOBase != NULL && UnicamBase->u_ClockBase != NULL &&
           UnicamBase->u_I2CBase != NULL && UnicamBase->u_HVSBase != NULL && UnicamBase->u_PortBase != NULL &&
           UnicamBase->u_PortClockGate != NULL && DT_IsPinFree(gpio, GPIO_I2C_SDA) && DT_IsPinFree(gpio, GPIO_I2C_SCL);
}

BOOL find_buffer(struct UnicamBase *UnicamBase, APTR DeviceTreeBase)
{
    APTR key = DT_FindKeyByCompatible(NULL, "emu68,unicam-memory");

    return DT_GetRegAddress(key, 0, &UnicamBase->u_ReceiveBuffer, &UnicamBase->u_ReceiveBufferSize) == DTERR_OK;
}

BOOL find_dma_range(struct UnicamBase *UnicamBase, APTR DeviceTreeBase)
{
    struct DTDMARange range;

    if (DT_FindDMARange(find_port(DeviceTreeBase), UnicamBase->u_ReceiveBuffer, UnicamBase->u_ReceiveBufferSize,
                        DMA_ADDRESS_BITS, &range) != DTERR_OK)
        return FALSE;

    UnicamBase->u_DMAStart = range.start;
    UnicamBase->u_DMAEnd = range.end;
    UnicamBase->u_DMAOffset = range.offsetLow;
    return TRUE;
}
