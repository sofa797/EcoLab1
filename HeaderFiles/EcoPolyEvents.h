/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   EcoPolyEvents
 * </summary>
 *
 * <description>
 *   Подключаемый объект (connectable object) для компонентов «корни многочлена» (задание 3).
 *   Модуль общий для трёх компонентов, поэтому каждый компонент получает точку подключения
 *   одним полем m_Conn и несколькими строками кода:
 *     - IEcoConnectionPointContainer: перечисление и поиск точек подключения компонента;
 *     - IEcoConnectionPoint: точка подключения интерфейса событий IEcoLab1Events
 *       (Advise / Unadvise / EnumConnections), до ECO_LAB1_MAX_CONNECTIONS приёмников одновременно;
 *     - IEcoEnumConnectionPoints и IEcoEnumConnections: перечислители (работают по «снимку»).
 *   Модуль чисто заголовочный, поэтому в проект Xcode/Visual Studio добавлять файлы не нужно.
 *   Функции libc не используются, память берётся у распределителя компонента.
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 *
 */

#ifndef __ECO_POLY_EVENTS_H__
#define __ECO_POLY_EVENTS_H__

#include "IEcoBase1.h"
#include "IdEcoMemoryManager1.h"
#include "IEcoConnectionPointContainer.h"
#include "IEcoConnectionPoint.h"
#include "IEcoEnumConnectionPoints.h"
#include "IEcoEnumConnections.h"
#include "IEcoLab1Events.h"
#include "EcoPolyCommon.h"

typedef struct EcoPolyConn EcoPolyConn;

/* Точка подключения (встроена в EcoPolyConn). Время жизни равно времени жизни компонента-владельца. */
typedef struct EcoPolyCP {
    IEcoConnectionPointVTbl* pVTbl;
    EcoPolyConn*             pConn;
} EcoPolyCP;

/*
 * Состояние подключаемого объекта. ПЕРВЫМ полем должен быть указатель на таблицу
 * IEcoConnectionPointContainer: указатель на структуру и есть указатель на интерфейс.
 */
struct EcoPolyConn {
    IEcoConnectionPointContainerVTbl* pVTblCPC;
    EcoPolyCP            cp;
    IEcoUnknown*         pOwner;        /* компонент-владелец: ему передаются AddRef/Release/QueryInterface */
    IEcoMemoryAllocator1* pIMem;        /* распределитель памяти компонента */
    const char_t*        name;          /* название алгоритма, передаётся в события */
    EcoPolyObserver      obs;           /* наблюдатель, который превращает шаги алгоритма в события */
    uint32_t             nextCookie;    /* следующий выдаваемый cookie (с 1) */
    uint32_t             count;         /* число подключённых приёмников */
    EcoConnectionData    conn[ECO_LAB1_MAX_CONNECTIONS];
};

/* ===================================================================== */
/*  Перечислитель подключений IEcoEnumConnections                        */
/* ===================================================================== */

typedef struct EcoPolyEnumCD {
    IEcoEnumConnectionsVTbl* pVTbl;
    uint32_t                 cRef;
    IEcoMemoryAllocator1*    pIMem;
    uint32_t                 count;
    uint32_t                 pos;
    EcoConnectionData        items[ECO_LAB1_MAX_CONNECTIONS];
} EcoPolyEnumCD;

static IEcoEnumConnectionsVTbl g_EcoPolyEnumCDVTbl;

static inline int16_t ECOCALLMETHOD EcoPolyEnumCD_QI(IEcoEnumConnections* me, const UGUID* riid, voidptr_t* ppv) {
    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    if (IsEqualUGUID(riid, &IID_IEcoEnumConnections) || IsEqualUGUID(riid, &IID_IEcoUnknown)) {
        *ppv = me;
        me->pVTbl->AddRef(me);
        return ERR_ECO_SUCCESS;
    }
    *ppv = 0;
    return ERR_ECO_NOINTERFACE;
}

static inline uint32_t ECOCALLMETHOD EcoPolyEnumCD_AddRef(IEcoEnumConnections* me) {
    return (me == 0) ? (uint32_t)-1 : ++((EcoPolyEnumCD*)me)->cRef;
}

static inline uint32_t ECOCALLMETHOD EcoPolyEnumCD_Release(IEcoEnumConnections* me) {
    EcoPolyEnumCD* e = (EcoPolyEnumCD*)me;
    IEcoMemoryAllocator1* pIMem;
    uint32_t i;
    if (me == 0) {
        return (uint32_t)-1;
    }
    if (--e->cRef != 0) {
        return e->cRef;
    }
    /* снимок держит сильные ссылки на приёмники - отпускаем их */
    for (i = 0; i < e->count; i++) {
        e->items[i].pUnk->pVTbl->Release(e->items[i].pUnk);
    }
    pIMem = e->pIMem;
    pIMem->pVTbl->Free(pIMem, e);
    pIMem->pVTbl->Release(pIMem);
    return 0;
}

/* Создание перечислителя: копия first..count подключений, на каждый приёмник берётся ссылка */
static inline int16_t EcoPolyEnumCD_Create(IEcoMemoryAllocator1* pIMem, const EcoConnectionData* src,
                                           uint32_t count, uint32_t pos, IEcoEnumConnections** ppEnum) {
    EcoPolyEnumCD* e;
    uint32_t i;
    e = (EcoPolyEnumCD*)pIMem->pVTbl->Alloc(pIMem, sizeof(EcoPolyEnumCD));
    if (e == 0) {
        return ERR_ECO_OUTOFMEMORY;
    }
    g_EcoPolyEnumCDVTbl.QueryInterface = EcoPolyEnumCD_QI;
    g_EcoPolyEnumCDVTbl.AddRef = EcoPolyEnumCD_AddRef;
    g_EcoPolyEnumCDVTbl.Release = EcoPolyEnumCD_Release;
    e->pVTbl = &g_EcoPolyEnumCDVTbl;
    e->cRef = 1;
    e->pIMem = pIMem;
    pIMem->pVTbl->AddRef(pIMem);
    e->count = count;
    e->pos = pos;
    for (i = 0; i < count; i++) {
        e->items[i] = src[i];
        e->items[i].pUnk->pVTbl->AddRef(e->items[i].pUnk);
    }
    *ppEnum = (IEcoEnumConnections*)e;
    return ERR_ECO_SUCCESS;
}

static inline int16_t ECOCALLMETHOD EcoPolyEnumCD_Next(IEcoEnumConnections* me, uint32_t c,
                                                       EcoConnectionData* rgcd, uint32_t* pcFetched) {
    EcoPolyEnumCD* e = (EcoPolyEnumCD*)me;
    uint32_t n = 0;
    if (me == 0 || rgcd == 0) {
        return ERR_ECO_POINTER;
    }
    /* клиент получает по ссылке на каждый приёмник и должен вызвать для них Release */
    while (n < c && e->pos < e->count) {
        rgcd[n] = e->items[e->pos++];
        rgcd[n].pUnk->pVTbl->AddRef(rgcd[n].pUnk);
        n++;
    }
    if (pcFetched != 0) {
        *pcFetched = n;
    }
    return (n == c) ? ERR_ECO_SUCCESS : 1;   /* 1 - получено меньше, чем запрошено (аналог S_FALSE) */
}

static inline int16_t ECOCALLMETHOD EcoPolyEnumCD_Skip(IEcoEnumConnections* me, uint32_t c) {
    EcoPolyEnumCD* e = (EcoPolyEnumCD*)me;
    if (me == 0) {
        return ERR_ECO_POINTER;
    }
    if (e->pos + c > e->count) {
        e->pos = e->count;
        return 1;
    }
    e->pos += c;
    return ERR_ECO_SUCCESS;
}

static inline int16_t ECOCALLMETHOD EcoPolyEnumCD_Reset(IEcoEnumConnections* me) {
    if (me == 0) {
        return ERR_ECO_POINTER;
    }
    ((EcoPolyEnumCD*)me)->pos = 0;
    return ERR_ECO_SUCCESS;
}

static inline int16_t ECOCALLMETHOD EcoPolyEnumCD_Clone(IEcoEnumConnections* me, IEcoEnumConnections** ppEnum) {
    EcoPolyEnumCD* e = (EcoPolyEnumCD*)me;
    if (me == 0 || ppEnum == 0) {
        return ERR_ECO_POINTER;
    }
    return EcoPolyEnumCD_Create(e->pIMem, e->items, e->count, e->pos, ppEnum);
}

/* ===================================================================== */
/*  Перечислитель точек подключения IEcoEnumConnectionPoints             */
/* ===================================================================== */

typedef struct EcoPolyEnumCP {
    IEcoEnumConnectionPointsVTbl* pVTbl;
    uint32_t                      cRef;
    IEcoMemoryAllocator1*         pIMem;
    EcoPolyCP*                    pCP;     /* у компонента одна точка подключения */
    uint32_t                      pos;
} EcoPolyEnumCP;

static IEcoEnumConnectionPointsVTbl g_EcoPolyEnumCPVTbl;

static inline int16_t ECOCALLMETHOD EcoPolyEnumCP_QI(IEcoEnumConnectionPoints* me, const UGUID* riid, voidptr_t* ppv) {
    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    if (IsEqualUGUID(riid, &IID_IEcoEnumConnectionPoints) || IsEqualUGUID(riid, &IID_IEcoUnknown)) {
        *ppv = me;
        me->pVTbl->AddRef(me);
        return ERR_ECO_SUCCESS;
    }
    *ppv = 0;
    return ERR_ECO_NOINTERFACE;
}

static inline uint32_t ECOCALLMETHOD EcoPolyEnumCP_AddRef(IEcoEnumConnectionPoints* me) {
    return (me == 0) ? (uint32_t)-1 : ++((EcoPolyEnumCP*)me)->cRef;
}

static inline uint32_t ECOCALLMETHOD EcoPolyEnumCP_Release(IEcoEnumConnectionPoints* me) {
    EcoPolyEnumCP* e = (EcoPolyEnumCP*)me;
    IEcoMemoryAllocator1* pIMem;
    IEcoUnknown* pOwner;
    if (me == 0) {
        return (uint32_t)-1;
    }
    if (--e->cRef != 0) {
        return e->cRef;
    }
    pIMem = e->pIMem;
    pOwner = e->pCP->pConn->pOwner;
    pIMem->pVTbl->Free(pIMem, e);
    /* перечислитель держал ссылку на компонент - отпускаем её последней */
    pOwner->pVTbl->Release(pOwner);
    pIMem->pVTbl->Release(pIMem);
    return 0;
}

static inline int16_t EcoPolyEnumCP_Create(IEcoMemoryAllocator1* pIMem, EcoPolyCP* pCP, uint32_t pos,
                                           IEcoEnumConnectionPoints** ppEnum) {
    EcoPolyEnumCP* e;
    e = (EcoPolyEnumCP*)pIMem->pVTbl->Alloc(pIMem, sizeof(EcoPolyEnumCP));
    if (e == 0) {
        return ERR_ECO_OUTOFMEMORY;
    }
    g_EcoPolyEnumCPVTbl.QueryInterface = EcoPolyEnumCP_QI;
    g_EcoPolyEnumCPVTbl.AddRef = EcoPolyEnumCP_AddRef;
    g_EcoPolyEnumCPVTbl.Release = EcoPolyEnumCP_Release;
    /* Next/Skip/Reset/Clone ниже */
    e->pVTbl = &g_EcoPolyEnumCPVTbl;
    e->cRef = 1;
    e->pIMem = pIMem;
    pIMem->pVTbl->AddRef(pIMem);
    e->pCP = pCP;
    e->pos = pos;
    pCP->pConn->pOwner->pVTbl->AddRef(pCP->pConn->pOwner);
    *ppEnum = (IEcoEnumConnectionPoints*)e;
    return ERR_ECO_SUCCESS;
}

static inline int16_t ECOCALLMETHOD EcoPolyEnumCP_Next(IEcoEnumConnectionPoints* me, uint32_t c,
                                                       IEcoConnectionPoint** ppCP, uint32_t* pcFetched) {
    EcoPolyEnumCP* e = (EcoPolyEnumCP*)me;
    uint32_t n = 0;
    if (me == 0 || ppCP == 0) {
        return ERR_ECO_POINTER;
    }
    if (c > 0 && e->pos == 0) {
        ppCP[0] = (IEcoConnectionPoint*)&e->pCP->pVTbl;
        ppCP[0]->pVTbl->AddRef(ppCP[0]);
        e->pos = 1;
        n = 1;
    }
    if (pcFetched != 0) {
        *pcFetched = n;
    }
    return (n == c) ? ERR_ECO_SUCCESS : 1;
}

static inline int16_t ECOCALLMETHOD EcoPolyEnumCP_Skip(IEcoEnumConnectionPoints* me, uint32_t c) {
    EcoPolyEnumCP* e = (EcoPolyEnumCP*)me;
    if (me == 0) {
        return ERR_ECO_POINTER;
    }
    if (e->pos + c > 1) {
        e->pos = 1;
        return 1;
    }
    e->pos += c;
    return ERR_ECO_SUCCESS;
}

static inline int16_t ECOCALLMETHOD EcoPolyEnumCP_Reset(IEcoEnumConnectionPoints* me) {
    if (me == 0) {
        return ERR_ECO_POINTER;
    }
    ((EcoPolyEnumCP*)me)->pos = 0;
    return ERR_ECO_SUCCESS;
}

static inline int16_t ECOCALLMETHOD EcoPolyEnumCP_Clone(IEcoEnumConnectionPoints* me, IEcoEnumConnectionPoints** ppEnum) {
    EcoPolyEnumCP* e = (EcoPolyEnumCP*)me;
    if (me == 0 || ppEnum == 0) {
        return ERR_ECO_POINTER;
    }
    return EcoPolyEnumCP_Create(e->pIMem, e->pCP, e->pos, ppEnum);
}

/* ===================================================================== */
/*  Точка подключения IEcoConnectionPoint                                */
/* ===================================================================== */

static IEcoConnectionPointVTbl g_EcoPolyCPVTbl;
static IEcoConnectionPointContainerVTbl g_EcoPolyCPCVTbl;

static inline int16_t ECOCALLMETHOD EcoPolyCP_QI(IEcoConnectionPoint* me, const UGUID* riid, voidptr_t* ppv) {
    EcoPolyCP* cp = (EcoPolyCP*)me;
    IEcoUnknown* pOwner;
    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    if (IsEqualUGUID(riid, &IID_IEcoConnectionPoint)) {
        *ppv = me;
        me->pVTbl->AddRef(me);
        return ERR_ECO_SUCCESS;
    }
    /* остальные интерфейсы (в том числе IEcoUnknown) принадлежат компоненту */
    pOwner = cp->pConn->pOwner;
    return pOwner->pVTbl->QueryInterface(pOwner, riid, ppv);
}

static inline uint32_t ECOCALLMETHOD EcoPolyCP_AddRef(IEcoConnectionPoint* me) {
    IEcoUnknown* pOwner;
    if (me == 0) {
        return (uint32_t)-1;
    }
    pOwner = ((EcoPolyCP*)me)->pConn->pOwner;
    return pOwner->pVTbl->AddRef(pOwner);
}

static inline uint32_t ECOCALLMETHOD EcoPolyCP_Release(IEcoConnectionPoint* me) {
    IEcoUnknown* pOwner;
    if (me == 0) {
        return (uint32_t)-1;
    }
    pOwner = ((EcoPolyCP*)me)->pConn->pOwner;
    return pOwner->pVTbl->Release(pOwner);
}

static inline int16_t ECOCALLMETHOD EcoPolyCP_GetConnectionInterface(IEcoConnectionPoint* me, UGUID* pIID) {
    if (me == 0 || pIID == 0) {
        return ERR_ECO_POINTER;
    }
    *pIID = IID_IEcoLab1Events;
    return ERR_ECO_SUCCESS;
}

static inline int16_t ECOCALLMETHOD EcoPolyCP_GetConnectionPointContainer(IEcoConnectionPoint* me,
                                                                          IEcoConnectionPointContainer** ppCPC) {
    EcoPolyConn* conn;
    if (me == 0 || ppCPC == 0) {
        return ERR_ECO_POINTER;
    }
    conn = ((EcoPolyCP*)me)->pConn;
    *ppCPC = (IEcoConnectionPointContainer*)conn;
    (*ppCPC)->pVTbl->AddRef(*ppCPC);
    return ERR_ECO_SUCCESS;
}

/*
 * Advise: подключить приёмник. Точка запрашивает у приёмника интерфейс IEcoLab1Events (при этом
 * берётся сильная ссылка) и выдаёт клиенту cookie. Приёмник, не реализующий интерфейс, не подключается.
 */
static inline int16_t ECOCALLMETHOD EcoPolyCP_Advise(IEcoConnectionPoint* me, IEcoUnknown* pUnkSink, uint32_t* pcCookie) {
    EcoPolyConn* conn;
    IEcoLab1Events* pSink = 0;
    int16_t r;
    if (me == 0 || pUnkSink == 0 || pcCookie == 0) {
        return ERR_ECO_POINTER;
    }
    conn = ((EcoPolyCP*)me)->pConn;
    if (conn->count >= ECO_LAB1_MAX_CONNECTIONS) {
        return ECO_LAB1_ERR_LIMIT;
    }
    r = pUnkSink->pVTbl->QueryInterface(pUnkSink, &IID_IEcoLab1Events, (voidptr_t*)&pSink);
    if (r != ERR_ECO_SUCCESS || pSink == 0) {
        return ECO_LAB1_ERR_NOT_CONNECTABLE;
    }
    conn->conn[conn->count].pUnk = (IEcoUnknown*)pSink;
    conn->conn[conn->count].cCookie = conn->nextCookie++;
    *pcCookie = conn->conn[conn->count].cCookie;
    conn->count++;
    return ERR_ECO_SUCCESS;
}

static inline int16_t ECOCALLMETHOD EcoPolyCP_Unadvise(IEcoConnectionPoint* me, uint32_t cCookie) {
    EcoPolyConn* conn;
    IEcoUnknown* pSink;
    uint32_t i;
    if (me == 0) {
        return ERR_ECO_POINTER;
    }
    conn = ((EcoPolyCP*)me)->pConn;
    for (i = 0; i < conn->count; i++) {
        if (conn->conn[i].cCookie == cCookie) {
            pSink = conn->conn[i].pUnk;
            /* сначала убираем запись, потом отпускаем приёмник: Release может вызвать код клиента */
            for (; i + 1 < conn->count; i++) {
                conn->conn[i] = conn->conn[i + 1];
            }
            conn->count--;
            pSink->pVTbl->Release(pSink);
            return ERR_ECO_SUCCESS;
        }
    }
    return ECO_LAB1_ERR_NO_CONNECTION;
}

static inline int16_t ECOCALLMETHOD EcoPolyCP_EnumConnections(IEcoConnectionPoint* me, IEcoEnumConnections** ppEnum) {
    EcoPolyConn* conn;
    if (me == 0 || ppEnum == 0) {
        return ERR_ECO_POINTER;
    }
    conn = ((EcoPolyCP*)me)->pConn;
    return EcoPolyEnumCD_Create(conn->pIMem, conn->conn, conn->count, 0, ppEnum);
}

/* ===================================================================== */
/*  Контейнер точек подключения IEcoConnectionPointContainer             */
/* ===================================================================== */

static inline int16_t ECOCALLMETHOD EcoPolyCPC_QI(IEcoConnectionPointContainer* me, const UGUID* riid, voidptr_t* ppv) {
    IEcoUnknown* pOwner;
    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    pOwner = ((EcoPolyConn*)me)->pOwner;
    return pOwner->pVTbl->QueryInterface(pOwner, riid, ppv);
}

static inline uint32_t ECOCALLMETHOD EcoPolyCPC_AddRef(IEcoConnectionPointContainer* me) {
    IEcoUnknown* pOwner;
    if (me == 0) {
        return (uint32_t)-1;
    }
    pOwner = ((EcoPolyConn*)me)->pOwner;
    return pOwner->pVTbl->AddRef(pOwner);
}

static inline uint32_t ECOCALLMETHOD EcoPolyCPC_Release(IEcoConnectionPointContainer* me) {
    IEcoUnknown* pOwner;
    if (me == 0) {
        return (uint32_t)-1;
    }
    pOwner = ((EcoPolyConn*)me)->pOwner;
    return pOwner->pVTbl->Release(pOwner);
}

static inline int16_t ECOCALLMETHOD EcoPolyCPC_EnumConnectionPoints(IEcoConnectionPointContainer* me,
                                                                    IEcoEnumConnectionPoints** ppEnum) {
    EcoPolyConn* conn;
    if (me == 0 || ppEnum == 0) {
        return ERR_ECO_POINTER;
    }
    conn = (EcoPolyConn*)me;
    return EcoPolyEnumCP_Create(conn->pIMem, &conn->cp, 0, ppEnum);
}

static inline int16_t ECOCALLMETHOD EcoPolyCPC_FindConnectionPoint(IEcoConnectionPointContainer* me, const UGUID* riid,
                                                                   IEcoConnectionPoint** ppCP) {
    EcoPolyConn* conn;
    if (me == 0 || riid == 0 || ppCP == 0) {
        return ERR_ECO_POINTER;
    }
    conn = (EcoPolyConn*)me;
    if (!IsEqualUGUID(riid, &IID_IEcoLab1Events)) {
        *ppCP = 0;
        return ERR_ECO_NOINTERFACE;
    }
    *ppCP = (IEcoConnectionPoint*)&conn->cp;
    (*ppCP)->pVTbl->AddRef(*ppCP);
    return ERR_ECO_SUCCESS;
}

/* ===================================================================== */
/*  Рассылка событий всем подключённым приёмникам                        */
/* ===================================================================== */

/*
 * Копия списка приёмников с ссылками: так приёмник может отключиться (Unadvise) прямо
 * в обработчике события и это не испортит рассылку.
 */
static inline uint32_t EcoPolyEv_Snapshot(EcoPolyConn* conn, IEcoLab1Events** sinks) {
    uint32_t i;
    for (i = 0; i < conn->count; i++) {
        sinks[i] = (IEcoLab1Events*)conn->conn[i].pUnk;
        sinks[i]->pVTbl->AddRef(sinks[i]);
    }
    return conn->count;
}

static inline void EcoPolyEv_Unsnapshot(IEcoLab1Events** sinks, uint32_t n) {
    uint32_t i;
    for (i = 0; i < n; i++) {
        sinks[i]->pVTbl->Release(sinks[i]);
    }
}

static inline void EcoPolyEv_ToD(const EcoComplexL* src, EcoComplexD* dst, uint32_t n) {
    uint32_t i;
    for (i = 0; i < n; i++) {
        dst[i].re = (double)src[i].re;
        dst[i].im = (double)src[i].im;
    }
}

static inline void EcoPolyEv_OnStart(void* ctx, uint32_t degree, const long double* c) {
    EcoPolyConn* conn = (EcoPolyConn*)ctx;
    IEcoLab1Events* sinks[ECO_LAB1_MAX_CONNECTIONS];
    double cd[ECO_POLY_MAX_DEGREE + 1];
    uint32_t i, n;
    for (i = 0; i <= degree; i++) {
        cd[i] = (double)c[i];
    }
    n = EcoPolyEv_Snapshot(conn, sinks);
    for (i = 0; i < n; i++) {
        sinks[i]->pVTbl->OnStart(sinks[i], conn->name, degree, cd, degree + 1);
    }
    EcoPolyEv_Unsnapshot(sinks, n);
}

static inline void EcoPolyEv_OnIter(void* ctx, uint32_t iter, const EcoComplexL* z, uint32_t count, long double step) {
    EcoPolyConn* conn = (EcoPolyConn*)ctx;
    IEcoLab1Events* sinks[ECO_LAB1_MAX_CONNECTIONS];
    EcoComplexD zd[ECO_POLY_MAX_DEGREE];
    uint32_t i, n;
    EcoPolyEv_ToD(z, zd, count);
    n = EcoPolyEv_Snapshot(conn, sinks);
    for (i = 0; i < n; i++) {
        sinks[i]->pVTbl->OnIteration(sinks[i], conn->name, iter, zd, count, (double)step);
    }
    EcoPolyEv_Unsnapshot(sinks, n);
}

static inline void EcoPolyEv_OnRoot(void* ctx, uint32_t iter, uint32_t index, const EcoComplexL* root) {
    EcoPolyConn* conn = (EcoPolyConn*)ctx;
    IEcoLab1Events* sinks[ECO_LAB1_MAX_CONNECTIONS];
    EcoComplexD rd;
    uint32_t i, n;
    EcoPolyEv_ToD(root, &rd, 1);
    n = EcoPolyEv_Snapshot(conn, sinks);
    for (i = 0; i < n; i++) {
        sinks[i]->pVTbl->OnRootFound(sinks[i], conn->name, iter, index, &rd);
    }
    EcoPolyEv_Unsnapshot(sinks, n);
}

static inline void EcoPolyEv_OnCollision(void* ctx, uint32_t iter, uint32_t index) {
    EcoPolyConn* conn = (EcoPolyConn*)ctx;
    IEcoLab1Events* sinks[ECO_LAB1_MAX_CONNECTIONS];
    uint32_t i, n;
    n = EcoPolyEv_Snapshot(conn, sinks);
    for (i = 0; i < n; i++) {
        sinks[i]->pVTbl->OnCollision(sinks[i], conn->name, iter, index);
    }
    EcoPolyEv_Unsnapshot(sinks, n);
}

static inline void EcoPolyEv_OnFinish(void* ctx, int16_t code, uint32_t iters, const EcoComplexL* roots, uint32_t count) {
    EcoPolyConn* conn = (EcoPolyConn*)ctx;
    IEcoLab1Events* sinks[ECO_LAB1_MAX_CONNECTIONS];
    EcoComplexD rd[ECO_POLY_MAX_DEGREE];
    uint32_t i, n;
    EcoPolyEv_ToD(roots, rd, count);
    n = EcoPolyEv_Snapshot(conn, sinks);
    for (i = 0; i < n; i++) {
        sinks[i]->pVTbl->OnFinish(sinks[i], conn->name, code, iters, rd, count);
    }
    EcoPolyEv_Unsnapshot(sinks, n);
}

/* ===================================================================== */
/*  Подключение к компоненту                                             */
/* ===================================================================== */

/*
 * Инициализация (вызывается из Init компонента). pOwner - IEcoUnknown компонента; ссылка на него
 * НЕ берётся, иначе возник бы цикл «компонент владеет точкой, точка держит компонент».
 */
static inline void EcoPolyEv_Init(EcoPolyConn* conn, IEcoUnknown* pOwner, IEcoMemoryAllocator1* pIMem,
                                  const char_t* name) {
    g_EcoPolyCPCVTbl.QueryInterface = EcoPolyCPC_QI;
    g_EcoPolyCPCVTbl.AddRef = EcoPolyCPC_AddRef;
    g_EcoPolyCPCVTbl.Release = EcoPolyCPC_Release;
    g_EcoPolyCPCVTbl.EnumConnectionPoints = EcoPolyCPC_EnumConnectionPoints;
    g_EcoPolyCPCVTbl.FindConnectionPoint = EcoPolyCPC_FindConnectionPoint;

    g_EcoPolyCPVTbl.QueryInterface = EcoPolyCP_QI;
    g_EcoPolyCPVTbl.AddRef = EcoPolyCP_AddRef;
    g_EcoPolyCPVTbl.Release = EcoPolyCP_Release;
    g_EcoPolyCPVTbl.GetConnectionInterface = EcoPolyCP_GetConnectionInterface;
    g_EcoPolyCPVTbl.GetConnectionPointContainer = EcoPolyCP_GetConnectionPointContainer;
    g_EcoPolyCPVTbl.Advise = EcoPolyCP_Advise;
    g_EcoPolyCPVTbl.Unadvise = EcoPolyCP_Unadvise;
    g_EcoPolyCPVTbl.EnumConnections = EcoPolyCP_EnumConnections;

    g_EcoPolyEnumCDVTbl.Next = EcoPolyEnumCD_Next;
    g_EcoPolyEnumCDVTbl.Skip = EcoPolyEnumCD_Skip;
    g_EcoPolyEnumCDVTbl.Reset = EcoPolyEnumCD_Reset;
    g_EcoPolyEnumCDVTbl.Clone = EcoPolyEnumCD_Clone;
    g_EcoPolyEnumCPVTbl.Next = EcoPolyEnumCP_Next;
    g_EcoPolyEnumCPVTbl.Skip = EcoPolyEnumCP_Skip;
    g_EcoPolyEnumCPVTbl.Reset = EcoPolyEnumCP_Reset;
    g_EcoPolyEnumCPVTbl.Clone = EcoPolyEnumCP_Clone;

    conn->pVTblCPC = &g_EcoPolyCPCVTbl;
    conn->cp.pVTbl = &g_EcoPolyCPVTbl;
    conn->cp.pConn = conn;
    conn->pOwner = pOwner;
    conn->pIMem = pIMem;
    conn->name = name;
    conn->nextCookie = 1;
    conn->count = 0;
    conn->obs.ctx = conn;
    conn->obs.iters = 0;
    conn->obs.onStart = EcoPolyEv_OnStart;
    conn->obs.onIter = EcoPolyEv_OnIter;
    conn->obs.onRoot = EcoPolyEv_OnRoot;
    conn->obs.onCollision = EcoPolyEv_OnCollision;
    conn->obs.onFinish = EcoPolyEv_OnFinish;
}

/* Освобождение (вызывается из Delete компонента): отпускаем приёмники, которые клиент не отключил */
static inline void EcoPolyEv_Done(EcoPolyConn* conn) {
    IEcoUnknown* pSink;
    while (conn->count > 0) {
        conn->count--;
        pSink = conn->conn[conn->count].pUnk;
        pSink->pVTbl->Release(pSink);
    }
}

/* Наблюдатель для алгоритма: 0, если подключённых приёмников нет (тогда события не создаются совсем) */
static inline EcoPolyObserver* EcoPolyEv_Observer(EcoPolyConn* conn) {
    return (conn != 0 && conn->count > 0) ? &conn->obs : 0;
}

#endif /* __ECO_POLY_EVENTS_H__ */
