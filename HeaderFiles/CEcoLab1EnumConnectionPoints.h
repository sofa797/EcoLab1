
#ifndef __C_ECOLAB1_ENUM_CONNECTION_POINTS_H__
#define __C_ECOLAB1_ENUM_CONNECTION_POINTS_H__

#include "IEcoEnumConnectionPoints.h"
#include "IEcoMemoryAllocator1.h"
#include "IEcoConnectionPoint.h"

int16_t CEcoLab1EnumConnectionPoints_Create(
    IEcoMemoryAllocator1* pIMem,
    IEcoConnectionPoint* pConnectionPoint,
    IEcoEnumConnectionPointsPtr_t* ppEnum
);

#endif

