
#include "CEcoLab1EnumConnections.h"

struct CEcoLab1EnumConnections {
    IEcoEnumConnectionsVTbl* m_pVTbl;
    uint32_t m_cRef;
    IEcoUnknown* m_pSink;
    uint32_t m_cCookie;
    uint32_t m_cIndex;
    IEcoMemoryAllocator1* m_pIMem;
};

static int16_t ECOCALLMETHOD EnumConnections_QueryInterface(IEcoEnumConnectionsPtr_t me, const UGUID* riid, voidptr_t* ppv);
static uint32_t ECOCALLMETHOD EnumConnections_AddRef(IEcoEnumConnectionsPtr_t me);
static uint32_t ECOCALLMETHOD EnumConnections_Release(IEcoEnumConnectionsPtr_t me);
static int16_t ECOCALLMETHOD EnumConnections_Next(IEcoEnumConnectionsPtr_t me, uint32_t count, EcoConnectionData* data, uint32_t* fetched);
static int16_t ECOCALLMETHOD EnumConnections_Skip(IEcoEnumConnectionsPtr_t me, uint32_t count);
static int16_t ECOCALLMETHOD EnumConnections_Reset(IEcoEnumConnectionsPtr_t me);
static int16_t ECOCALLMETHOD EnumConnections_Clone(IEcoEnumConnectionsPtr_t me, IEcoEnumConnectionsPtr_t* ppEnum);

static IEcoEnumConnectionsVTbl g_xEnumConnectionsVTbl = {
    EnumConnections_QueryInterface,
    EnumConnections_AddRef,
    EnumConnections_Release,
    EnumConnections_Next,
    EnumConnections_Skip,
    EnumConnections_Reset,
    EnumConnections_Clone
};

int16_t CEcoLab1EnumConnections_Create(IEcoMemoryAllocator1* pIMem, IEcoUnknown* pSink, uint32_t cookie, IEcoEnumConnectionsPtr_t* ppEnum) {
    struct CEcoLab1EnumConnections* pEnum;

    if (pIMem == 0 || ppEnum == 0) return ERR_ECO_POINTER;
    *ppEnum = 0;

    pEnum = (struct CEcoLab1EnumConnections*)pIMem->pVTbl->Alloc(pIMem, sizeof(struct CEcoLab1EnumConnections));
    if (pEnum == 0) return ERR_ECO_OUTOFMEMORY;

    pEnum->m_pVTbl = &g_xEnumConnectionsVTbl;
    pEnum->m_cRef = 1;
    pEnum->m_pSink = pSink;
    pEnum->m_cCookie = pSink != 0 ? cookie : 0;
    pEnum->m_cIndex = 0;
    pEnum->m_pIMem = pIMem;

    pIMem->pVTbl->AddRef(pIMem);
    if (pSink != 0) pSink->pVTbl->AddRef(pSink);

    *ppEnum = (IEcoEnumConnectionsPtr_t)pEnum;
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD EnumConnections_QueryInterface(IEcoEnumConnectionsPtr_t me, const UGUID* riid, voidptr_t* ppv) {
    if (me == 0 || riid == 0 || ppv == 0) return ERR_ECO_POINTER;
    *ppv = 0;

    if (IsEqualUGUID(riid, &IID_IEcoEnumConnections) || IsEqualUGUID(riid, &IID_IEcoUnknown)) {
        *ppv = me;
        EnumConnections_AddRef(me);
        return ERR_ECO_SUCCESS;
    }

    return ERR_ECO_NOINTERFACE;
}

static uint32_t ECOCALLMETHOD EnumConnections_AddRef(IEcoEnumConnectionsPtr_t me) {
    struct CEcoLab1EnumConnections* pEnum = (struct CEcoLab1EnumConnections*)me;
    if (pEnum == 0) return 0;
    return ++pEnum->m_cRef;
}

static uint32_t ECOCALLMETHOD EnumConnections_Release(IEcoEnumConnectionsPtr_t me) {
    struct CEcoLab1EnumConnections* pEnum = (struct CEcoLab1EnumConnections*)me;
    IEcoMemoryAllocator1* pIMem;
    uint32_t count;

    if (pEnum == 0) return 0;
    count = --pEnum->m_cRef;

    if (count == 0) {
        pIMem = pEnum->m_pIMem;
        if (pEnum->m_pSink != 0) pEnum->m_pSink->pVTbl->Release(pEnum->m_pSink);
        pIMem->pVTbl->Free(pIMem, pEnum);
        pIMem->pVTbl->Release(pIMem);
    }

    return count;
}

static int16_t ECOCALLMETHOD EnumConnections_Next(IEcoEnumConnectionsPtr_t me, uint32_t count, EcoConnectionData* data, uint32_t* fetched) {
    struct CEcoLab1EnumConnections* pEnum = (struct CEcoLab1EnumConnections*)me;
    uint32_t copied = 0;
    if (pEnum == 0) return ERR_ECO_POINTER;
    if (count == 0) {
        if (fetched != 0) *fetched = 0;
        return ERR_ECO_SUCCESS;
    }
    if (data == 0) return ERR_ECO_POINTER;
    if (count != 1 && fetched == 0) return ERR_ECO_POINTER;
    if (pEnum->m_cIndex == 0 && pEnum->m_pSink != 0) {
        data[0].pUnk = pEnum->m_pSink;
        data[0].cCookie = pEnum->m_cCookie;
        pEnum->m_pSink->pVTbl->AddRef(pEnum->m_pSink);
        pEnum->m_cIndex = 1;
        copied = 1;
    }
    if (fetched != 0) *fetched = copied;
    return copied == count ? ERR_ECO_SUCCESS : ERR_ECO_FAIL;
}

static int16_t ECOCALLMETHOD EnumConnections_Skip(IEcoEnumConnectionsPtr_t me, uint32_t count) {
    struct CEcoLab1EnumConnections* pEnum = (struct CEcoLab1EnumConnections*)me;
    if (pEnum == 0) return ERR_ECO_POINTER;

    if (count == 0) return ERR_ECO_SUCCESS;
    if (pEnum->m_cIndex == 0 && pEnum->m_pSink != 0 && count == 1) {
        pEnum->m_cIndex = 1;
        return ERR_ECO_SUCCESS;
    }

    pEnum->m_cIndex = 1;
    return ERR_ECO_FAIL;
}

static int16_t ECOCALLMETHOD EnumConnections_Reset(IEcoEnumConnectionsPtr_t me) {
    struct CEcoLab1EnumConnections* pEnum = (struct CEcoLab1EnumConnections*)me;
    if (pEnum == 0) return ERR_ECO_POINTER;
    pEnum->m_cIndex = 0;
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD EnumConnections_Clone(IEcoEnumConnectionsPtr_t me, IEcoEnumConnectionsPtr_t* ppEnum) {
    struct CEcoLab1EnumConnections* pEnum = (struct CEcoLab1EnumConnections*)me;
    struct CEcoLab1EnumConnections* pClone = 0;
    int16_t result;

    if (pEnum == 0 || ppEnum == 0) return ERR_ECO_POINTER;
    *ppEnum = 0;

    result = CEcoLab1EnumConnections_Create(pEnum->m_pIMem, pEnum->m_pSink, pEnum->m_cCookie, ppEnum);
    if (result != ERR_ECO_SUCCESS) return result;

    pClone = (struct CEcoLab1EnumConnections*)*ppEnum;
    pClone->m_cIndex = pEnum->m_cIndex;
    return ERR_ECO_SUCCESS;
}
