/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   IEcoConnectionPoint
 * </summary>
 *
 * <description>
 *   Интерфейс точки подключения (лекция 5). Через него клиент подключает (Advise) и отключает (Unadvise)
 *   свой приёмник (sink), а также перечисляет текущие подключения.
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 *
 */

#ifndef __I_ECOCONNECTIONPOINT_H__
#define __I_ECOCONNECTIONPOINT_H__

#include "IEcoBase1.h"

struct IEcoConnectionPointContainer;
struct IEcoEnumConnections;

/* IEcoConnectionPoint IID = 00000003-0000-0000-C000-000000000046 */
#ifndef __IID_IEcoConnectionPoint
#define __IID_IEcoConnectionPoint
static const UGUID IID_IEcoConnectionPoint = {0x01, 0x10,
    {0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
#endif /* __IID_IEcoConnectionPoint */

struct IEcoConnectionPoint;

typedef struct IEcoConnectionPointVTbl {

    /* IEcoUnknown */
    int16_t (ECOCALLMETHOD *QueryInterface)(/* in */ struct IEcoConnectionPoint* me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv);
    uint32_t (ECOCALLMETHOD *AddRef)(/* in */ struct IEcoConnectionPoint* me);
    uint32_t (ECOCALLMETHOD *Release)(/* in */ struct IEcoConnectionPoint* me);

    /* IEcoConnectionPoint */
    int16_t (ECOCALLMETHOD *GetConnectionInterface)(/* in */ struct IEcoConnectionPoint* me, /* out */ UGUID* pIID);
    int16_t (ECOCALLMETHOD *GetConnectionPointContainer)(/* in */ struct IEcoConnectionPoint* me,
                                                         /* out */ struct IEcoConnectionPointContainer** ppCPC);
    int16_t (ECOCALLMETHOD *Advise)(/* in */ struct IEcoConnectionPoint* me, /* in */ struct IEcoUnknown* pUnkSink,
                                    /* out */ uint32_t* pcCookie);
    int16_t (ECOCALLMETHOD *Unadvise)(/* in */ struct IEcoConnectionPoint* me, /* in */ uint32_t cCookie);
    int16_t (ECOCALLMETHOD *EnumConnections)(/* in */ struct IEcoConnectionPoint* me,
                                             /* out */ struct IEcoEnumConnections** ppEnum);

} IEcoConnectionPointVTbl, *IEcoConnectionPointVTblPtr;

interface IEcoConnectionPoint {
    struct IEcoConnectionPointVTbl *pVTbl;
} IEcoConnectionPoint;

#endif /* __I_ECOCONNECTIONPOINT_H__ */
