/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   IEcoEnumConnections
 * </summary>
 *
 * <description>
 *   Перечислитель подключений (приёмников), установленных к точке подключения (лекция 5).
 *   Структура EcoConnectionData описывает одно подключение: указатель на приёмник и номер подключения (cookie).
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 *
 */

#ifndef __I_ECOENUMCONNECTIONS_H__
#define __I_ECOENUMCONNECTIONS_H__

#include "IEcoBase1.h"

/* IEcoEnumConnections IID = 00000002-0000-0000-C000-000000000046 */
#ifndef __IID_IEcoEnumConnections
#define __IID_IEcoEnumConnections
static const UGUID IID_IEcoEnumConnections = {0x01, 0x10,
    {0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
#endif /* __IID_IEcoEnumConnections */

/* Одно подключение: приёмник (pUnk) и его номер (cCookie), который вернул Advise */
#ifndef __ECO_CONNECTION_DATA
#define __ECO_CONNECTION_DATA
typedef struct EcoConnectionData {
    struct IEcoUnknown* pUnk;
    uint32_t            cCookie;
} EcoConnectionData;
#endif /* __ECO_CONNECTION_DATA */

struct IEcoEnumConnections;

typedef struct IEcoEnumConnectionsVTbl {

    /* IEcoUnknown */
    int16_t (ECOCALLMETHOD *QueryInterface)(/* in */ struct IEcoEnumConnections* me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv);
    uint32_t (ECOCALLMETHOD *AddRef)(/* in */ struct IEcoEnumConnections* me);
    uint32_t (ECOCALLMETHOD *Release)(/* in */ struct IEcoEnumConnections* me);

    /* IEcoEnumConnections */
    int16_t (ECOCALLMETHOD *Next)(/* in */ struct IEcoEnumConnections* me, /* in */ uint32_t cConnections,
                                  /* out */ struct EcoConnectionData* rgcd, /* out */ uint32_t* pcFetched);
    int16_t (ECOCALLMETHOD *Skip)(/* in */ struct IEcoEnumConnections* me, /* in */ uint32_t cConnections);
    int16_t (ECOCALLMETHOD *Reset)(/* in */ struct IEcoEnumConnections* me);
    int16_t (ECOCALLMETHOD *Clone)(/* in */ struct IEcoEnumConnections* me, /* out */ struct IEcoEnumConnections** ppEnum);

} IEcoEnumConnectionsVTbl, *IEcoEnumConnectionsVTblPtr;

interface IEcoEnumConnections {
    struct IEcoEnumConnectionsVTbl *pVTbl;
} IEcoEnumConnections;

#endif /* __I_ECOENUMCONNECTIONS_H__ */
