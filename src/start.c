/*
    Copyright © 2021 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include <exec/types.h>
#include <common/compiler.h>

#include "unicam.h"
#include "mbox.h"
#include "hardware.h"

void L_UnicamStart(REGARG(ULONG *address, "a0"), REGARG(UBYTE lanes, "d0"), REGARG(UBYTE datatype, "d1"),
                 REGARG(ULONG width, "d2"), REGARG(ULONG height, "d3"), REGARG(UBYTE bpp, "d4"),
                 REGARG(struct UnicamBase * UnicamBase, "a6"))
{
    /*
        A capture that is already running with exactly these parameters is left alone. unicam_run()
        resets and reprograms the receiver; doing that while a frame is streaming in writes the rest
        of that frame at the old write position, below the visible picture (seen when VideoCore.card
        starts the capture that unicam.resource already started on boot). To force a restart, call
        UnicamStop() first.
    */
    if (UnicamBase->u_Running &&
        UnicamBase->u_RunAddress == address &&
        UnicamBase->u_RunLanes == lanes &&
        UnicamBase->u_RunDatatype == datatype &&
        UnicamBase->u_RunWidth == width &&
        UnicamBase->u_RunHeight == height &&
        UnicamBase->u_RunBPP == bpp)
    {
        return;
    }

    /* The camera port would write the picture somewhere else */
    if (!unicam_dma_reaches(address, width * height * (bpp / 8), UnicamBase))
    {
        bug("[unicam] The camera port does not reach a buffer at %08lx\n", (ULONG)address);
        return;
    }

    unicam_run(address, lanes, datatype, width, height, bpp, UnicamBase);
}
