
#ifndef __C_ECOLAB1_ENUM_CONNECTIONS_H__
#define __C_ECOLAB1_ENUM_CONNECTIONS_H__

#include "IEcoEnumConnections.h"
#include "IEcoMemoryAllocator1.h"

typedef struct CEcoLab1EnumConnections
    CEcoLab1EnumConnections;

int16_t CEcoLab1EnumConnections_Create(
    IEcoMemoryAllocator1* pIMem,
    IEcoUnknown* pSink,
    uint32_t cookie,
    IEcoEnumConnectionsPtr_t* ppEnum
);

#endif
