
#include "CEcoLab1ConnectionPoint.h"
#include "CEcoLab1EnumConnections.h"
#include "CEcoLab1EnumConnectionPoints.h"
#include "IEcoLab1Events.h"
#include "IEcoEnumConnections.h"
#include <stddef.h>

typedef struct CEcoLab1ConnectionPoint {
    IEcoConnectionPointVTbl* pVTbl;
    CEcoLab1_18D23C4CPtr_t pOwner;
    IEcoUnknownPtr_t pSink;
    uint32_t cookie;
    uint32_t nextCookie;
} CEcoLab1ConnectionPoint;

#define ECO_LAB1_CP_TO_OBJECT(p) ((CEcoLab1ConnectionPoint*)((char*)(p) - offsetof(CEcoLab1ConnectionPoint, pVTbl)))

#define ECO_LAB1_CONTAINER_TO_OBJECT(p) ((CEcoLab1_18D23C4C*)((char*)(p) - offsetof(CEcoLab1_18D23C4C, m_pVTblIEcoConnectionPointContainer)))

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_QueryInterface(IEcoConnectionPointPtr_t me, const UGUID* riid, voidptr_t* ppv);
static uint32_t ECOCALLMETHOD CEcoLab1ConnectionPoint_AddRef(IEcoConnectionPointPtr_t me);
static uint32_t ECOCALLMETHOD CEcoLab1ConnectionPoint_Release(IEcoConnectionPointPtr_t me);
static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_GetConnectionInterface(IEcoConnectionPointPtr_t me, UGUID* pIID);
static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_GetConnectionPointContainer(IEcoConnectionPointPtr_t me, IEcoConnectionPointContainerPtr_t* ppCPC);
static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_Advise(IEcoConnectionPointPtr_t me, IEcoUnknownPtr_t pUnkSink, uint32_t* pcCookie);
static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_Unadvise(IEcoConnectionPointPtr_t me, uint32_t cCookie);
static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_EnumConnections(IEcoConnectionPointPtr_t me, IEcoEnumConnectionsPtr_t* ppEnum);

static IEcoConnectionPointVTbl g_xCEcoLab1ConnectionPointVTbl = {
    CEcoLab1ConnectionPoint_QueryInterface,
    CEcoLab1ConnectionPoint_AddRef,
    CEcoLab1ConnectionPoint_Release,
    CEcoLab1ConnectionPoint_GetConnectionInterface,
    CEcoLab1ConnectionPoint_GetConnectionPointContainer,
    CEcoLab1ConnectionPoint_Advise,
    CEcoLab1ConnectionPoint_Unadvise,
    CEcoLab1ConnectionPoint_EnumConnections
};

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPointContainer_QueryInterface(IEcoConnectionPointContainerPtr_t me, const UGUID* riid, voidptr_t* ppv) {
    CEcoLab1_18D23C4CPtr_t pOwner;
    if (me == 0) return ERR_ECO_POINTER;
    pOwner = (CEcoLab1_18D23C4CPtr_t)ECO_LAB1_CONTAINER_TO_OBJECT(me);
    return pOwner->m_pVTblIEcoPolynomialMath->QueryInterface((IEcoPolynomialMath*)pOwner, riid, (void**)ppv);
}

static uint32_t ECOCALLMETHOD CEcoLab1ConnectionPointContainer_AddRef(IEcoConnectionPointContainerPtr_t me) {
    CEcoLab1_18D23C4CPtr_t pOwner;
    if (me == 0) return 0;
    pOwner = (CEcoLab1_18D23C4CPtr_t)ECO_LAB1_CONTAINER_TO_OBJECT(me);
    return pOwner->m_pVTblIEcoPolynomialMath->AddRef((IEcoPolynomialMath*)pOwner);
}

static uint32_t ECOCALLMETHOD CEcoLab1ConnectionPointContainer_Release(IEcoConnectionPointContainerPtr_t me) {
    CEcoLab1_18D23C4CPtr_t pOwner;
    if (me == 0) return 0;
    pOwner = (CEcoLab1_18D23C4CPtr_t)ECO_LAB1_CONTAINER_TO_OBJECT(me);
    return pOwner->m_pVTblIEcoPolynomialMath->Release((IEcoPolynomialMath*)pOwner);
}

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPointContainer_EnumConnectionPoints(IEcoConnectionPointContainerPtr_t me, IEcoEnumConnectionPointsPtr_t* ppEnum) {
    CEcoLab1_18D23C4CPtr_t pOwner;
    if (me == 0 || ppEnum == 0) return ERR_ECO_POINTER;
    *ppEnum = 0;
    pOwner = (CEcoLab1_18D23C4CPtr_t)ECO_LAB1_CONTAINER_TO_OBJECT(me);
    if (pOwner->m_pConnectionPoint == 0 || pOwner->m_pIMem == 0) return ERR_ECO_FAIL;
    return CEcoLab1EnumConnectionPoints_Create(pOwner->m_pIMem, pOwner->m_pConnectionPoint, ppEnum);
}

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPointContainer_FindConnectionPoint(IEcoConnectionPointContainerPtr_t me, const UGUID* riid, IEcoConnectionPointPtr_t* ppCP) {
    CEcoLab1_18D23C4CPtr_t pOwner;
    if (me == 0 || riid == 0 || ppCP == 0) return ERR_ECO_POINTER;
    *ppCP = 0;
    if (!IsEqualUGUID(riid, &IID_IEcoLab1Events)) return ERR_ECO_NOINTERFACE;
    pOwner = (CEcoLab1_18D23C4CPtr_t)ECO_LAB1_CONTAINER_TO_OBJECT(me);
    if (pOwner->m_pConnectionPoint == 0) return ERR_ECO_FAIL;
    *ppCP = pOwner->m_pConnectionPoint;
    (*ppCP)->pVTbl->AddRef(*ppCP);
    return ERR_ECO_SUCCESS;
}

IEcoConnectionPointContainerVTbl g_xCEcoLab1ConnectionPointContainerVTbl = {
    CEcoLab1ConnectionPointContainer_QueryInterface,
    CEcoLab1ConnectionPointContainer_AddRef,
    CEcoLab1ConnectionPointContainer_Release,
    CEcoLab1ConnectionPointContainer_EnumConnectionPoints,
    CEcoLab1ConnectionPointContainer_FindConnectionPoint
};

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_QueryInterface(IEcoConnectionPointPtr_t me, const UGUID* riid, voidptr_t* ppv) {
    CEcoLab1ConnectionPoint* pCP;
    if (me == 0 || riid == 0 || ppv == 0) return ERR_ECO_POINTER;
    *ppv = 0;
    if (!IsEqualUGUID(riid, &IID_IEcoConnectionPoint) && !IsEqualUGUID(riid, &IID_IEcoUnknown)) return ERR_ECO_NOINTERFACE;
    pCP = ECO_LAB1_CP_TO_OBJECT(me);
    *ppv = me;
    pCP->pOwner->m_pVTblIEcoPolynomialMath->AddRef((IEcoPolynomialMath*)pCP->pOwner);
    return ERR_ECO_SUCCESS;
}

static uint32_t ECOCALLMETHOD CEcoLab1ConnectionPoint_AddRef(IEcoConnectionPointPtr_t me) {
    CEcoLab1ConnectionPoint* pCP;
    if (me == 0) return 0;
    pCP = ECO_LAB1_CP_TO_OBJECT(me);
    return pCP->pOwner->m_pVTblIEcoPolynomialMath->AddRef((IEcoPolynomialMath*)pCP->pOwner);
}

static uint32_t ECOCALLMETHOD CEcoLab1ConnectionPoint_Release(IEcoConnectionPointPtr_t me) {
    CEcoLab1ConnectionPoint* pCP;
    if (me == 0) return 0;
    pCP = ECO_LAB1_CP_TO_OBJECT(me);
    return pCP->pOwner->m_pVTblIEcoPolynomialMath->Release((IEcoPolynomialMath*)pCP->pOwner);
}

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_GetConnectionInterface(IEcoConnectionPointPtr_t me, UGUID* pIID) {
    if (me == 0 || pIID == 0) return ERR_ECO_POINTER;
    *pIID = IID_IEcoLab1Events;
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_GetConnectionPointContainer(IEcoConnectionPointPtr_t me, IEcoConnectionPointContainerPtr_t* ppCPC) {
    CEcoLab1ConnectionPoint* pCP;
    if (me == 0 || ppCPC == 0) return ERR_ECO_POINTER;
    *ppCPC = 0;
    pCP = ECO_LAB1_CP_TO_OBJECT(me);
    *ppCPC = (IEcoConnectionPointContainerPtr_t)&pCP->pOwner->m_pVTblIEcoConnectionPointContainer;
    (*ppCPC)->pVTbl->AddRef(*ppCPC);
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_Advise(IEcoConnectionPointPtr_t me, IEcoUnknownPtr_t pUnkSink, uint32_t* pcCookie) {
    CEcoLab1ConnectionPoint* pCP;
    IEcoLab1EventsPtr_t pEvents = 0;
    int16_t result;
    if (me == 0 || pUnkSink == 0 || pcCookie == 0) return ERR_ECO_POINTER;
    *pcCookie = 0;
    pCP = ECO_LAB1_CP_TO_OBJECT(me);
    if (pCP->pSink != 0) return ERR_ECO_FAIL;
    result = pUnkSink->pVTbl->QueryInterface(pUnkSink, &IID_IEcoLab1Events, (void**)&pEvents);
    if (result != ERR_ECO_SUCCESS || pEvents == 0) return ERR_ECO_NOINTERFACE;
    pEvents->pVTbl->Release(pEvents);
    pUnkSink->pVTbl->AddRef(pUnkSink);
    pCP->pSink = pUnkSink;
    pCP->cookie = pCP->nextCookie++;
    if (pCP->nextCookie == 0) pCP->nextCookie = 1;
    *pcCookie = pCP->cookie;
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_Unadvise(IEcoConnectionPointPtr_t me, uint32_t cCookie) {
    CEcoLab1ConnectionPoint* pCP;
    if (me == 0) return ERR_ECO_POINTER;
    pCP = ECO_LAB1_CP_TO_OBJECT(me);
    if (pCP->pSink == 0 || pCP->cookie != cCookie) return ERR_ECO_FAIL;
    pCP->pSink->pVTbl->Release(pCP->pSink);
    pCP->pSink = 0;
    pCP->cookie = 0;
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD CEcoLab1ConnectionPoint_EnumConnections(IEcoConnectionPointPtr_t me, IEcoEnumConnectionsPtr_t* ppEnum) {
    CEcoLab1ConnectionPoint* pCP;
    if (me == 0 || ppEnum == 0) return ERR_ECO_POINTER;
    *ppEnum = 0;
    pCP = ECO_LAB1_CP_TO_OBJECT(me);
    if (pCP->pOwner->m_pIMem == 0) return ERR_ECO_FAIL;
    return CEcoLab1EnumConnections_Create(pCP->pOwner->m_pIMem, pCP->pSink, pCP->cookie, ppEnum);
}

int16_t CEcoLab1ConnectionPoint_Create(CEcoLab1_18D23C4CPtr_t pOwner) {
    CEcoLab1ConnectionPoint* pCP;
    if (pOwner == 0 || pOwner->m_pIMem == 0) return ERR_ECO_POINTER;
    pCP = (CEcoLab1ConnectionPoint*)pOwner->m_pIMem->pVTbl->Alloc(pOwner->m_pIMem, sizeof(CEcoLab1ConnectionPoint));
    if (pCP == 0) return ERR_ECO_OUTOFMEMORY;
    pCP->pVTbl = &g_xCEcoLab1ConnectionPointVTbl;
    pCP->pOwner = pOwner;
    pCP->pSink = 0;
    pCP->cookie = 0;
    pCP->nextCookie = 1;
    pOwner->m_pConnectionPoint = (IEcoConnectionPoint*)pCP;
    return ERR_ECO_SUCCESS;
}

void CEcoLab1ConnectionPoint_Destroy(CEcoLab1_18D23C4CPtr_t pOwner) {
    CEcoLab1ConnectionPoint* pCP;
    if (pOwner == 0 || pOwner->m_pConnectionPoint == 0) return;
    pCP = ECO_LAB1_CP_TO_OBJECT(pOwner->m_pConnectionPoint);
    if (pCP->pSink != 0) {
        pCP->pSink->pVTbl->Release(pCP->pSink);
        pCP->pSink = 0;
    }
    pOwner->m_pConnectionPoint = 0;
    pOwner->m_pIMem->pVTbl->Free(pOwner->m_pIMem, pCP);
}

void CEcoLab1ConnectionPoint_NotifyIteration(CEcoLab1_18D23C4CPtr_t pOwner, uint32_t iteration, double maxstep) {
    CEcoLab1ConnectionPoint* pCP;
    IEcoLab1EventsPtr_t pEvents = 0;
    if (pOwner == 0 || pOwner->m_pConnectionPoint == 0) return;
    pCP = ECO_LAB1_CP_TO_OBJECT(pOwner->m_pConnectionPoint);
    if (pCP->pSink == 0) return;
    if (pCP->pSink->pVTbl->QueryInterface(pCP->pSink, &IID_IEcoLab1Events, (void**)&pEvents) == ERR_ECO_SUCCESS && pEvents != 0) {
        pEvents->pVTbl->OnIteration(pEvents, iteration, maxstep);
        pEvents->pVTbl->Release(pEvents);
    }
}
