
#include "IEcoSystem1.h"
#include "IEcoInterfaceBus1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "CEcoLab1.h"
#include "CEcoLab1ConnectionPoint.h"
#include "EcoPolyCommon.h"

static int16_t EcoPolyDK_Core(const long double* c, uint32_t n, EcoComplexL* z, void* context) {
    EcoComplexL p, d, delta, diff;
    long double maxstep, step, best;
    uint32_t j, k, iter, stall;
    CEcoLab1_18D23C4CPtr_t pComponent = (CEcoLab1_18D23C4CPtr_t)context;

    EcoPoly_InitialGuess(c, n, z);
    maxstep = 1.0L;
    best = 1.0e30L;
    stall = 0;

    for (iter = 0; iter < ECO_POLY_MAX_ITER; iter++) {
        maxstep = 0.0L;

        for (k = 0; k < n; k++) {
            p = EcoPoly_Horner(c, n, z[k]);
            d = EcoPoly_Make(1.0L, 0.0L);

            for (j = 0; j < n; j++) {
                if (j != k) {
                    diff = EcoPoly_Sub(z[k], z[j]);
                    d = EcoPoly_Mul(d, diff);
                }
            }

            if (EcoPoly_Norm2(d) == 0.0L) {
                EcoPoly_Perturb(&z[k]);
                maxstep = 1.0L;
                continue;
            }

            delta = EcoPoly_Div(p, d);
            z[k] = EcoPoly_Sub(z[k], delta);
            step = EcoPoly_Norm2(delta) / (1.0L + EcoPoly_Norm2(z[k]));

            if (step > maxstep) maxstep = step;
        }

        if (pComponent != 0) CEcoLab1ConnectionPoint_NotifyIteration(pComponent, iter + 1, (double)maxstep);

        if (maxstep <= ECO_POLY_TOL2) return ECO_POLY_OK;

        if (maxstep < 0.5L * best) {
            best = maxstep;
            stall = 0;
        }
        else if (++stall >= 30 && maxstep <= ECO_POLY_TOL2_LOW) {
            return ECO_POLY_WARN_LOWACC;
        }
    }

    return (maxstep <= ECO_POLY_TOL2_LOW) ? ECO_POLY_WARN_LOWACC : ECO_POLY_ERR_NOCONV;
}

static int16_t ECOCALLMETHOD CEcoLab1_18D23C4C_QueryInterface(IEcoPolynomialMathPtr_t me, const UGUID* riid, void** ppv) {
    CEcoLab1_18D23C4CPtr_t pCMe = (CEcoLab1_18D23C4CPtr_t)me;

    if (me == 0 || riid == 0 || ppv == 0) return ERR_ECO_POINTER;
    *ppv = 0;

    if (IsEqualUGUID(riid, &IID_IEcoPolynomialMath)) {
        *ppv = &pCMe->m_pVTblIEcoPolynomialMath;
    }
    else if (IsEqualUGUID(riid, &IID_IEcoConnectionPointContainer)) {
        *ppv = &pCMe->m_pVTblIEcoConnectionPointContainer;
    }
    else if (IsEqualUGUID(riid, &IID_IEcoUnknown)) {
        *ppv = &pCMe->m_pVTblIEcoPolynomialMath;
    }
    else {
        return ERR_ECO_NOINTERFACE;
    }

    pCMe->m_pVTblIEcoPolynomialMath->AddRef((IEcoPolynomialMath*)pCMe);
    return ERR_ECO_SUCCESS;
}

static uint32_t ECOCALLMETHOD CEcoLab1_18D23C4C_AddRef(IEcoPolynomialMathPtr_t me) {
    CEcoLab1_18D23C4CPtr_t pCMe = (CEcoLab1_18D23C4CPtr_t)me;
    if (me == 0) return 0;
    return ++pCMe->m_cRef;
}

static uint32_t ECOCALLMETHOD CEcoLab1_18D23C4C_Release(IEcoPolynomialMathPtr_t me) {
    CEcoLab1_18D23C4CPtr_t pCMe = (CEcoLab1_18D23C4CPtr_t)me;
    if (me == 0) return 0;

    --pCMe->m_cRef;
    if (pCMe->m_cRef == 0) {
        pCMe->Delete(pCMe);
        return 0;
    }

    return pCMe->m_cRef;
}

static int16_t ECOCALLMETHOD CEcoLab1_18D23C4C_roots(IEcoPolynomialMathPtr_t me, const double* coeffs, uint32_t num_coeffs, EcoComplexD* out_roots, uint32_t* out_count) {
    if (me == 0) return ECO_POLY_ERR_ARG;
    return EcoPoly_RootsWithContextD(EcoPolyDK_Core, (void*)me, coeffs, num_coeffs, out_roots, out_count);
}

static int16_t ECOCALLMETHOD CEcoLab1_18D23C4C_rootsf(IEcoPolynomialMathPtr_t me, const float* coeffs, uint32_t num_coeffs, EcoComplexF* out_roots, uint32_t* out_count) {
    if (me == 0) return ECO_POLY_ERR_ARG;
    return EcoPoly_RootsWithContextF(EcoPolyDK_Core, (void*)me, coeffs, num_coeffs, out_roots, out_count);
}

static int16_t ECOCALLMETHOD CEcoLab1_18D23C4C_rootsl(IEcoPolynomialMathPtr_t me, const long double* coeffs, uint32_t num_coeffs, EcoComplexL* out_roots, uint32_t* out_count) {
    if (me == 0) return ECO_POLY_ERR_ARG;
    return EcoPoly_RootsWithContextL(EcoPolyDK_Core, (void*)me, coeffs, num_coeffs, out_roots, out_count);
}

static int16_t ECOCALLMETHOD initCEcoLab1_18D23C4C(CEcoLab1_18D23C4CPtr_t me, IEcoUnknownPtr_t pIUnkSystem) {
    CEcoLab1_18D23C4CPtr_t pCMe = me;
    IEcoInterfaceBus1* pIBus = 0;
    IEcoInterfaceBus1MemExt* pIMemExt = 0;
    int16_t result;
    UGUID* rcid = (UGUID*)&CID_EcoMemoryManager1;

    if (me == 0 || pIUnkSystem == 0) return ERR_ECO_POINTER;

    pCMe->m_pConnectionPoint = 0;
    pCMe->m_pIMem = 0;
    pCMe->m_pISys = 0;

    pIUnkSystem->pVTbl->AddRef(pIUnkSystem);
    pCMe->m_pISys = (IEcoSystem1*)pIUnkSystem;

    result = pCMe->m_pISys->pVTbl->QueryInterface(pCMe->m_pISys, &IID_IEcoInterfaceBus1, (void**)&pIBus);
    if (result != ERR_ECO_SUCCESS || pIBus == 0) {
        pCMe->m_pISys->pVTbl->Release(pCMe->m_pISys);
        pCMe->m_pISys = 0;
        return result != ERR_ECO_SUCCESS ? result : ERR_ECO_NOINTERFACE;
    }

    result = pIBus->pVTbl->QueryInterface(pIBus, &IID_IEcoInterfaceBus1MemExt, (void**)&pIMemExt);
    if (result == ERR_ECO_SUCCESS && pIMemExt != 0) {
        rcid = (UGUID*)pIMemExt->pVTbl->get_Manager(pIMemExt);
        pIMemExt->pVTbl->Release(pIMemExt);
        pIMemExt = 0;
    }

    result = pIBus->pVTbl->QueryComponent(pIBus, rcid, 0, &IID_IEcoMemoryAllocator1, (void**)&pCMe->m_pIMem);

    if (result != ERR_ECO_SUCCESS || pCMe->m_pIMem == 0) {
        pIBus->pVTbl->Release(pIBus);
        pCMe->m_pISys->pVTbl->Release(pCMe->m_pISys);
        pCMe->m_pISys = 0;
        return result != ERR_ECO_SUCCESS ? result : ERR_ECO_GET_MEMORY_ALLOCATOR;
    }

    result = CEcoLab1ConnectionPoint_Create(pCMe);

    pIBus->pVTbl->Release(pIBus);

    if (result != ERR_ECO_SUCCESS) {
        pCMe->m_pIMem->pVTbl->Release(pCMe->m_pIMem);
        pCMe->m_pIMem = 0;
        pCMe->m_pISys->pVTbl->Release(pCMe->m_pISys);
        pCMe->m_pISys = 0;
        return result;
    }

    return ERR_ECO_SUCCESS;
}

static int16_t ECOCALLMETHOD createCEcoLab1_18D23C4C(CEcoLab1_18D23C4CPtr_t pCMe, IEcoUnknownPtr_t pIUnkSystem, IEcoUnknownPtr_t pIUnkOuter) {
    if (pCMe == 0) return ERR_ECO_POINTER;
    return ERR_ECO_SUCCESS;
}

static void ECOCALLMETHOD deleteCEcoLab1_18D23C4C(CEcoLab1_18D23C4CPtr_t pCMe) {
    IEcoMemoryAllocator1* pIMem;

    if (pCMe == 0) return;

    pIMem = pCMe->m_pIMem;
    CEcoLab1ConnectionPoint_Destroy(pCMe);

    if (pCMe->m_pISys != 0) {
        pCMe->m_pISys->pVTbl->Release(pCMe->m_pISys);
        pCMe->m_pISys = 0;
    }

    if (pIMem != 0) {
        pCMe->m_pIMem = 0;
        pIMem->pVTbl->Free(pIMem, pCMe);
        pIMem->pVTbl->Release(pIMem);
    }
}

IEcoPolynomialMathVTbl g_xFDF2ECDE99324C0AAEDF2125217B6AE3VTbl_18D23C4C = {
    CEcoLab1_18D23C4C_QueryInterface,
    CEcoLab1_18D23C4C_AddRef,
    CEcoLab1_18D23C4C_Release,
    CEcoLab1_18D23C4C_roots,
    CEcoLab1_18D23C4C_rootsf,
    CEcoLab1_18D23C4C_rootsl
};

CEcoLab1_18D23C4C g_xCEcoLab1_18D23C4C = {
    &g_xFDF2ECDE99324C0AAEDF2125217B6AE3VTbl_18D23C4C,
    &g_xCEcoLab1ConnectionPointContainerVTbl,
    0,
    initCEcoLab1_18D23C4C,
    createCEcoLab1_18D23C4C,
    deleteCEcoLab1_18D23C4C,
    1,
    0,
    0
};
