
#include "CEcoLab1EnumConnectionPoints.h"

typedef struct CEcoLab1EnumConnectionPoints {
    IEcoEnumConnectionPointsVTbl* m_pVTbl;
    uint32_t m_cRef;
    IEcoConnectionPoint* m_pConnectionPoint;
    uint32_t m_cIndex;
    IEcoMemoryAllocator1* m_pIMem;
} CEcoLab1EnumConnectionPoints;

static int16_t ECOCALLMETHOD EnumConnectionPoints_QueryInterface(IEcoEnumConnectionPointsPtr_t me, const UGUID* riid, voidptr_t* ppv);
static uint32_t ECOCALLMETHOD EnumConnectionPoints_AddRef(IEcoEnumConnectionPointsPtr_t me);
static uint32_t ECOCALLMETHOD EnumConnectionPoints_Release(IEcoEnumConnectionPointsPtr_t me);
static int16_t ECOCALLMETHOD EnumConnectionPoints_Next(IEcoEnumConnectionPointsPtr_t me, uint32_t count, IEcoConnectionPointPtr_t* ppCP, uint32_t* fetched);
static int16_t ECOCALLMETHOD EnumConnectionPoints_Skip(IEcoEnumConnectionPointsPtr_t me, uint32_t count);
static int16_t ECOCALLMETHOD EnumConnectionPoints_Reset(IEcoEnumConnectionPointsPtr_t me);
static int16_t ECOCALLMETHOD EnumConnectionPoints_Clone(IEcoEnumConnectionPointsPtr_t me, IEcoEnumConnectionPointsPtr_t* ppEnum);

static IEcoEnumConnectionPointsVTbl g_xEnumConnectionPointsVTbl = {
    EnumConnectionPoints_QueryInterface,
    EnumConnectionPoints_AddRef,
    EnumConnectionPoints_Release,
    EnumConnectionPoints_Next,
    EnumConnectionPoints_Skip,
    EnumConnectionPoints_Reset,
    EnumConnectionPoints_Clone
};

int16_t CEcoLab1EnumConnectionPoints_Create(IEcoMemoryAllocator1* pIMem, IEcoConnectionPoint* pConnectionPoint, IEcoEnumConnectionPointsPtr_t* ppEnum) {
    CEcoLab1EnumConnectionPoints* pEnum;

    if (pIMem == 0 || ppEnum == 0) return ERR_ECO_POINTER;
    *ppEnum = 0;

    pEnum = (CEcoLab1EnumConnectionPoints*)pIMem->pVTbl->Alloc(pIMem, sizeof(CEcoLab1EnumConnectionPoints));
    if (pEnum == 0) return ERR_ECO_OUTOFMEMORY;

    pEnum->m_pVTbl = &g_xEnumConnectionPointsVTbl;
    pEnum->m_cRef = 1;
    pEnum->m_pConnectionPoint = pConnectionPoint;
    pEnum->m_cIndex = 0;
    pEnum->m_pIMem = pIMem;

    pIMem->pVTbl->AddRef(pIMem);
    if (pConnectionPoint != 0) pConnectionPoint->pVTbl->AddRef(pConnectionPoint);

    *ppEnum = (IEcoEnumConnectionPointsPtr_t)pEnum;
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD EnumConnectionPoints_QueryInterface(IEcoEnumConnectionPointsPtr_t me, const UGUID* riid, voidptr_t* ppv) {
    if (me == 0 || riid == 0 || ppv == 0) return ERR_ECO_POINTER;
    *ppv = 0;

    if (IsEqualUGUID(riid, &IID_IEcoEnumConnectionPoints) || IsEqualUGUID(riid, &IID_IEcoUnknown)) {
        *ppv = me;
        EnumConnectionPoints_AddRef(me);
        return ERR_ECO_SUCCESS;
    }

    return ERR_ECO_NOINTERFACE;
}

static uint32_t ECOCALLMETHOD EnumConnectionPoints_AddRef(IEcoEnumConnectionPointsPtr_t me) {
    CEcoLab1EnumConnectionPoints* pEnum = (CEcoLab1EnumConnectionPoints*)me;
    if (pEnum == 0) return 0;
    return ++pEnum->m_cRef;
}

static uint32_t ECOCALLMETHOD EnumConnectionPoints_Release(IEcoEnumConnectionPointsPtr_t me) {
    CEcoLab1EnumConnectionPoints* pEnum = (CEcoLab1EnumConnectionPoints*)me;
    IEcoMemoryAllocator1* pIMem;
    uint32_t count;

    if (pEnum == 0) return 0;
    count = --pEnum->m_cRef;

    if (count == 0) {
        pIMem = pEnum->m_pIMem;
        if (pEnum->m_pConnectionPoint != 0) pEnum->m_pConnectionPoint->pVTbl->Release(pEnum->m_pConnectionPoint);
        pIMem->pVTbl->Free(pIMem, pEnum);
        pIMem->pVTbl->Release(pIMem);
    }

    return count;
}

static int16_t ECOCALLMETHOD EnumConnectionPoints_Next(IEcoEnumConnectionPointsPtr_t me, uint32_t count, IEcoConnectionPointPtr_t* ppCP, uint32_t* fetched) {
    CEcoLab1EnumConnectionPoints* pEnum = (CEcoLab1EnumConnectionPoints*)me;
    uint32_t copied = 0;
    if (pEnum == 0) return ERR_ECO_POINTER;
    if (count == 0) {
        if (fetched != 0) *fetched = 0;
        return ERR_ECO_SUCCESS;
    }
    if (ppCP == 0) return ERR_ECO_POINTER;
    if (count != 1 && fetched == 0) return ERR_ECO_POINTER;
    if (pEnum->m_cIndex == 0 && pEnum->m_pConnectionPoint != 0) {
        ppCP[0] = pEnum->m_pConnectionPoint;
        pEnum->m_pConnectionPoint->pVTbl->AddRef(pEnum->m_pConnectionPoint);
        pEnum->m_cIndex = 1;
        copied = 1;
    }
    if (fetched != 0) *fetched = copied;
    return copied == count ? ERR_ECO_SUCCESS : ERR_ECO_FAIL;
}

static int16_t ECOCALLMETHOD EnumConnectionPoints_Skip(IEcoEnumConnectionPointsPtr_t me, uint32_t count) {
    CEcoLab1EnumConnectionPoints* pEnum = (CEcoLab1EnumConnectionPoints*)me;
    if (pEnum == 0) return ERR_ECO_POINTER;

    if (count == 0) return ERR_ECO_SUCCESS;
    if (pEnum->m_cIndex == 0 && pEnum->m_pConnectionPoint != 0 && count == 1) {
        pEnum->m_cIndex = 1;
        return ERR_ECO_SUCCESS;
    }

    pEnum->m_cIndex = 1;
    return ERR_ECO_FAIL;
}

static int16_t ECOCALLMETHOD EnumConnectionPoints_Reset(IEcoEnumConnectionPointsPtr_t me) {
    CEcoLab1EnumConnectionPoints* pEnum = (CEcoLab1EnumConnectionPoints*)me;
    if (pEnum == 0) return ERR_ECO_POINTER;
    pEnum->m_cIndex = 0;
    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD EnumConnectionPoints_Clone(IEcoEnumConnectionPointsPtr_t me, IEcoEnumConnectionPointsPtr_t* ppEnum) {
    CEcoLab1EnumConnectionPoints* pEnum = (CEcoLab1EnumConnectionPoints*)me;
    CEcoLab1EnumConnectionPoints* pClone;
    int16_t result;

    if (pEnum == 0 || ppEnum == 0) return ERR_ECO_POINTER;
    *ppEnum = 0;

    result = CEcoLab1EnumConnectionPoints_Create(pEnum->m_pIMem, pEnum->m_pConnectionPoint, ppEnum);
    if (result != ERR_ECO_SUCCESS) return result;

    pClone = (CEcoLab1EnumConnectionPoints*)*ppEnum;
    pClone->m_cIndex = pEnum->m_cIndex;
    return ERR_ECO_SUCCESS;
}

