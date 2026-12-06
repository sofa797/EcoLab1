
#ifndef __C_ECOLAB1_CONNECTION_POINT_H__
#define __C_ECOLAB1_CONNECTION_POINT_H__

#include "CEcoLab1.h"
#include "IEcoConnectionPoint.h"
#include "IEcoConnectionPointContainer.h"

extern IEcoConnectionPointContainerVTbl
    g_xCEcoLab1ConnectionPointContainerVTbl;

int16_t CEcoLab1ConnectionPoint_Create(
    CEcoLab1_18D23C4CPtr_t pOwner
);

void CEcoLab1ConnectionPoint_Destroy(
    CEcoLab1_18D23C4CPtr_t pOwner
);

void CEcoLab1ConnectionPoint_NotifyIteration(
    CEcoLab1_18D23C4CPtr_t pOwner,
    uint32_t iteration,
    double maxstep
);

#endif
