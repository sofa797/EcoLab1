/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   IEcoConnectionPointContainer
 * </summary>
 *
 * <description>
 *   Интерфейс контейнера точек подключения (лекция 5 «Обратный вызов. События и точки подключения»).
 *   Его реализует подключаемый (connectable) объект: клиент через него находит нужную точку подключения.
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 *
 */

#ifndef __I_ECOCONNECTIONPOINTCONTAINER_H__
#define __I_ECOCONNECTIONPOINTCONTAINER_H__

#include "IEcoBase1.h"

struct IEcoConnectionPoint;
struct IEcoEnumConnectionPoints;

/* IEcoConnectionPointContainer IID = 00000005-0000-0000-C000-000000000046 */
#ifndef __IID_IEcoConnectionPointContainer
#define __IID_IEcoConnectionPointContainer
static const UGUID IID_IEcoConnectionPointContainer = {0x01, 0x10,
    {0x00, 0x00, 0x00, 0x05, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
#endif /* __IID_IEcoConnectionPointContainer */

struct IEcoConnectionPointContainer;

typedef struct IEcoConnectionPointContainerVTbl {

    /* IEcoUnknown */
    int16_t (ECOCALLMETHOD *QueryInterface)(/* in */ struct IEcoConnectionPointContainer* me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv);
    uint32_t (ECOCALLMETHOD *AddRef)(/* in */ struct IEcoConnectionPointContainer* me);
    uint32_t (ECOCALLMETHOD *Release)(/* in */ struct IEcoConnectionPointContainer* me);

    /* IEcoConnectionPointContainer */
    int16_t (ECOCALLMETHOD *EnumConnectionPoints)(/* in */ struct IEcoConnectionPointContainer* me,
                                                  /* out */ struct IEcoEnumConnectionPoints** ppEnum);
    int16_t (ECOCALLMETHOD *FindConnectionPoint)(/* in */ struct IEcoConnectionPointContainer* me,
                                                 /* in */ const UGUID* riid, /* out */ struct IEcoConnectionPoint** ppCP);

} IEcoConnectionPointContainerVTbl, *IEcoConnectionPointContainerVTblPtr;

interface IEcoConnectionPointContainer {
    struct IEcoConnectionPointContainerVTbl *pVTbl;
} IEcoConnectionPointContainer;

#endif /* __I_ECOCONNECTIONPOINTCONTAINER_H__ */
