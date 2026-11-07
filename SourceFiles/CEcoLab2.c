/*
 * <кодировка>
 *   Кириллица (UTF-8 с сигнатурой) - кодовая страница 65001
 * </кодировка>
 *
 * <сводка>
 *   CEcoLab2
 * </сводка>
 *
 * <описание>
 *   Здесь описана реализация интерфейсов компонента CEcoLab2 (лабораторная 2, рис. 3).
 *
 *   Внутренние компоненты:
 *     A, D, C  - включение. EcoLab2 создаёт их сам и вызывает через собственные указатели
 *                (D сам включает A). Они используются в HornerInt и CheckCalculators.
 *     Eco.Lab1 - агрегирование. Eco.Lab1 получает наш управляющий IEcoUnknown, а все остальные
 *                запрошенные интерфейсы (IEcoPolynomialMath, IEcoCalculatorX, IEcoCalculatorY)
 *                отдаются клиенту напрямую. Сам Eco.Lab1 агрегирует B и включает E.
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2026. Все права защищены.
 * </автор>
 *
 */

#include "IEcoSystem1.h"
#include "IEcoInterfaceBus1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "CEcoLab2.h"
#include "IdEcoLab1.h"
#include "IdEcoCalculatorA.h"
#include "IdEcoCalculatorC.h"
#include "IdEcoCalculatorD.h"
#include "IdEcoCalculatorE.h"

#define ECOLAB2_FROM_INONDELEGATING(me) ((CEcoLab2*)((char*)(me) - 1 * sizeof(void*)))
#define ECOLAB2_ADDREF_OUTER(pCMe)      ((pCMe)->m_pIUnkOuter->pVTbl->AddRef((pCMe)->m_pIUnkOuter))

/* ===================================================================== */
/*  Non-delegating IEcoUnknown                                           */
/* ===================================================================== */

static int16_t ECOCALLMETHOD CEcoLab2_NondelegatingQueryInterface(/* in */ IEcoUnknownPtr_t me, /* in */ const UGUID* riid, /* out */ void** ppv) {
    CEcoLab2* pCMe = 0;

    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    pCMe = ECOLAB2_FROM_INONDELEGATING(me);

    if ( IsEqualUGUID(riid, &IID_IEcoLab2) ) {
        *ppv = &pCMe->m_pVTblIEcoLab2;
        ECOLAB2_ADDREF_OUTER(pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoUnknown) ) {
        /* identity of the component */
        *ppv = &pCMe->m_pVTblINondelegatingUnk;
        ++pCMe->m_cRef;
    }
    else {
        /* Агрегирование Eco.Lab1: всё остальное (IEcoLab1 = IEcoPolynomialMath, IEcoCalculatorX из B,
         * IEcoCalculatorY через E) запрашиваем у агрегированного компонента, его указатель уходит клиенту напрямую */
        if (pCMe->m_pLab1Unk == 0) {
            *ppv = 0;
            return ERR_ECO_NOINTERFACE;
        }
        return pCMe->m_pLab1Unk->pVTbl->QueryInterface(pCMe->m_pLab1Unk, riid, ppv);
    }
    return ERR_ECO_SUCCESS;
}

static uint32_t ECOCALLMETHOD CEcoLab2_NondelegatingAddRef(/* in */ IEcoUnknownPtr_t me) {
    if (me == 0) {
        return -1; /* ERR_ECO_POINTER */
    }
    return ++ECOLAB2_FROM_INONDELEGATING(me)->m_cRef;
}

static uint32_t ECOCALLMETHOD CEcoLab2_NondelegatingRelease(/* in */ IEcoUnknownPtr_t me) {
    CEcoLab2* pCMe = 0;

    if (me == 0) {
        return -1; /* ERR_ECO_POINTER */
    }
    pCMe = ECOLAB2_FROM_INONDELEGATING(me);
    --pCMe->m_cRef;
    if ( pCMe->m_cRef == 0 ) {
        pCMe->Delete(pCMe);
        return 0;
    }
    return pCMe->m_cRef;
}

/* ===================================================================== */
/*  IEcoLab2 (delegating IEcoUnknown)                                    */
/* ===================================================================== */

static int16_t ECOCALLMETHOD CEcoLab2_QueryInterface(/* in */ IEcoLab2Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoLab2* pCMe = (CEcoLab2*)me;

    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }
    return pCMe->m_pIUnkOuter->pVTbl->QueryInterface(pCMe->m_pIUnkOuter, riid, ppv);
}

static uint32_t ECOCALLMETHOD CEcoLab2_AddRef(/* in */ IEcoLab2Ptr_t me) {
    CEcoLab2* pCMe = (CEcoLab2*)me;

    if (me == 0) {
        return -1; /* ERR_ECO_POINTER */
    }
    return pCMe->m_pIUnkOuter->pVTbl->AddRef(pCMe->m_pIUnkOuter);
}

static uint32_t ECOCALLMETHOD CEcoLab2_Release(/* in */ IEcoLab2Ptr_t me) {
    CEcoLab2* pCMe = (CEcoLab2*)me;

    if (me == 0) {
        return -1; /* ERR_ECO_POINTER */
    }
    return pCMe->m_pIUnkOuter->pVTbl->Release(pCMe->m_pIUnkOuter);
}

#define ECOLAB2_FITS_INT16(v) ((v) >= -32768L && (v) <= 32767L)

/* Схема Горнера с целыми коэффициентами: арифметику выполняют только калькуляторы */
static int16_t ECOCALLMETHOD CEcoLab2_HornerInt(/* in */ IEcoLab2Ptr_t me, /* in */ const int16_t* coeffs, /* in */ uint32_t num_coeffs, /* in */ int16_t x, /* out */ int32_t* result) {
    CEcoLab2* pCMe = (CEcoLab2*)me;
    int32_t r = 0;
    uint32_t i;

    if (me == 0 || coeffs == 0 || result == 0 || num_coeffs == 0) {
        return ECOLAB2_ERR_ARG;
    }
    if (pCMe->m_pIncAX == 0 || pCMe->m_pIncDY == 0) {
        return ECOLAB2_ERR_NOCALC;
    }
    r = coeffs[0];
    for (i = 1; i < num_coeffs; i++) {
        if (!ECOLAB2_FITS_INT16(r)) {
            return ECOLAB2_ERR_RANGE;
        }
        /* r = r * x   (IEcoCalculatorY включённого D) */
        r = pCMe->m_pIncDY->pVTbl->Multiplication(pCMe->m_pIncDY, (int16_t)r, x);
        if (!ECOLAB2_FITS_INT16(r)) {
            return ECOLAB2_ERR_RANGE;
        }
        /* r = r + c[i]   (IEcoCalculatorX включённого A) */
        r = pCMe->m_pIncAX->pVTbl->Addition(pCMe->m_pIncAX, (int16_t)r, coeffs[i]);
    }
    *result = r;
    return ECOLAB2_OK;
}

/*
 * Одни и те же четыре операции через A+D, через C и через агрегированный Eco.Lab1 (B агрегирован, E включён)
     * должны давать одинаковый результат. Указатели агрегированного компонента берутся только на время вызова:
     * сохранённый интерфейс собственного агрегата держал бы ссылку на нас самих.
 */
static int16_t ECOCALLMETHOD CEcoLab2_CheckCalculators(/* in */ IEcoLab2Ptr_t me, /* in */ int16_t a, /* in */ int16_t b) {
    CEcoLab2* pCMe = (CEcoLab2*)me;
    IEcoCalculatorX* pBX = 0;
    IEcoCalculatorY* pEY = 0;
    int32_t ref;
    int16_t res = ECOLAB2_OK;

    if (me == 0 || b == 0) {
        return ECOLAB2_ERR_ARG;
    }
    if (pCMe->m_pIncAX == 0 || pCMe->m_pIncDY == 0 || pCMe->m_pIncCX == 0 || pCMe->m_pIncCY == 0 || pCMe->m_pLab1Unk == 0) {
        return ECOLAB2_ERR_NOCALC;
    }
    if (pCMe->m_pLab1Unk->pVTbl->QueryInterface(pCMe->m_pLab1Unk, &IID_IEcoCalculatorX, (void**)&pBX) != 0 || pBX == 0 ||
        pCMe->m_pLab1Unk->pVTbl->QueryInterface(pCMe->m_pLab1Unk, &IID_IEcoCalculatorY, (void**)&pEY) != 0 || pEY == 0) {
        res = ECOLAB2_ERR_NOCALC;
        goto Done;
    }

    /* 1. Сложение: A, C, B */
    ref = pCMe->m_pIncAX->pVTbl->Addition(pCMe->m_pIncAX, a, b);
    if (pCMe->m_pIncCX->pVTbl->Addition(pCMe->m_pIncCX, a, b) != ref || pBX->pVTbl->Addition(pBX, a, b) != ref) {
        res = 1; goto Done;
    }
    /* 2. Вычитание: A, C, B */
    ref = pCMe->m_pIncAX->pVTbl->Subtraction(pCMe->m_pIncAX, a, b);
    if (pCMe->m_pIncCX->pVTbl->Subtraction(pCMe->m_pIncCX, a, b) != ref || pBX->pVTbl->Subtraction(pBX, a, b) != ref) {
        res = 2; goto Done;
    }
    /* 3. Умножение: D, C, E */
    ref = pCMe->m_pIncDY->pVTbl->Multiplication(pCMe->m_pIncDY, a, b);
    if (pCMe->m_pIncCY->pVTbl->Multiplication(pCMe->m_pIncCY, a, b) != ref || pEY->pVTbl->Multiplication(pEY, a, b) != ref) {
        res = 3; goto Done;
    }
    /* 4. Деление: D, C, E */
    ref = pCMe->m_pIncDY->pVTbl->Division(pCMe->m_pIncDY, a, b);
    if (pCMe->m_pIncCY->pVTbl->Division(pCMe->m_pIncCY, a, b) != ref || pEY->pVTbl->Division(pEY, a, b) != ref) {
        res = 4; goto Done;
    }

Done:
    if (pEY != 0) {
        pEY->pVTbl->Release(pEY);
    }
    if (pBX != 0) {
        pBX->pVTbl->Release(pBX);
    }
    return res;
}

/* ===================================================================== */
/*  Init / Create / Delete                                               */
/* ===================================================================== */

static int16_t ECOCALLMETHOD initCEcoLab2(/*in*/ CEcoLab2Ptr_t me, /* in */ IEcoUnknownPtr_t pIUnkSystem) {
    CEcoLab2* pCMe = (CEcoLab2*)me;
    IEcoInterfaceBus1* pIBus = 0;
    IEcoInterfaceBus1MemExt* pIMemExt = 0;
    int16_t result = ERR_ECO_POINTER;
    UGUID* rcid = (UGUID*)&CID_EcoMemoryManager1;

    if (me == 0) {
        return result;
    }

    /* Компонент берёт свою ссылку на системный интерфейс (отпускается в Delete) */
    result = pIUnkSystem->pVTbl->QueryInterface(pIUnkSystem, &GID_IEcoSystem, (void**)&pCMe->m_pISys);
    if (result != 0 || pCMe->m_pISys == 0) {
        pCMe->m_pISys = 0;
        return ERR_ECO_NOSYSTEM;
    }

    result = pCMe->m_pISys->pVTbl->QueryInterface(pCMe->m_pISys, &IID_IEcoInterfaceBus1, (void**)&pIBus);
    if (result != 0 || pIBus == 0) {
        return ERR_ECO_NOBUS;
    }

    /* Memory allocator */
    result = pIBus->pVTbl->QueryInterface(pIBus, &IID_IEcoInterfaceBus1MemExt, (void**)&pIMemExt);
    if (result == 0 && pIMemExt != 0) {
        rcid = (UGUID*)pIMemExt->pVTbl->get_Manager(pIMemExt);
        pIMemExt->pVTbl->Release(pIMemExt);
    }
    result = pIBus->pVTbl->QueryComponent(pIBus, rcid, 0, &IID_IEcoMemoryAllocator1, (void**)&pCMe->m_pIMem);
    if (result != 0 || pCMe->m_pIMem == 0) {
        pIBus->pVTbl->Release(pIBus);
        return ERR_ECO_GET_MEMORY_ALLOCATOR;
    }

    /* Включение A: IEcoCalculatorX */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorA, 0, &IID_IEcoCalculatorX, (void**)&pCMe->m_pIncAX);
    if (result != 0 || pCMe->m_pIncAX == 0) {
        goto Fail;
    }

    /* Включение D: IEcoCalculatorY */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorD, 0, &IID_IEcoCalculatorY, (void**)&pCMe->m_pIncDY);
    if (result != 0 || pCMe->m_pIncDY == 0) {
        goto Fail;
    }

    /* INCLUSION of C: IEcoCalculatorX and, through it, IEcoCalculatorY */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorC, 0, &IID_IEcoCalculatorX, (void**)&pCMe->m_pIncCX);
    if (result != 0 || pCMe->m_pIncCX == 0) {
        goto Fail;
    }
    result = pCMe->m_pIncCX->pVTbl->QueryInterface(pCMe->m_pIncCX, &IID_IEcoCalculatorY, (void**)&pCMe->m_pIncCY);
    if (result != 0 || pCMe->m_pIncCY == 0) {
        goto Fail;
    }

    /* AGGREGATION of Eco.Lab1: our controlling IEcoUnknown is passed as the outer one,
     * IID_IEcoUnknown is requested (the rule of the aggregation) */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoLab1, pCMe->m_pIUnkOuter, &IID_IEcoUnknown, (void**)&pCMe->m_pLab1Unk);
    if (result != 0 || pCMe->m_pLab1Unk == 0) {
        goto Fail;
    }

    pIBus->pVTbl->Release(pIBus);
    return ERR_ECO_SUCCESS;

Fail:
    /* the references are released by Delete (the factory releases the instance) */
    pIBus->pVTbl->Release(pIBus);
    return (result != 0) ? result : ERR_ECO_POINTER;
}

static int16_t ECOCALLMETHOD createCEcoLab2(/* in */ CEcoLab2Ptr_t pCMe, /* in */ IEcoUnknownPtr_t pIUnkSystem, /* in */ IEcoUnknownPtr_t pIUnkOuter) {
    if (pCMe == 0) {
        return ERR_ECO_POINTER;
    }
    if (pIUnkOuter != 0) {
        pCMe->m_pIUnkOuter = pIUnkOuter;
    }
    else {
        pCMe->m_pIUnkOuter = (IEcoUnknown*)&pCMe->m_pVTblINondelegatingUnk;
    }
    return ERR_ECO_SUCCESS;
}

static void ECOCALLMETHOD deleteCEcoLab2(/* in */ CEcoLab2Ptr_t pCMe) {
    IEcoMemoryAllocator1* pIMem = 0;

    if (pCMe != 0) {
        pIMem = pCMe->m_pIMem;

        /* Включённые калькуляторы A, D и C */
        if (pCMe->m_pIncAX != 0) { pCMe->m_pIncAX->pVTbl->Release(pCMe->m_pIncAX); pCMe->m_pIncAX = 0; }
        if (pCMe->m_pIncDY != 0) { pCMe->m_pIncDY->pVTbl->Release(pCMe->m_pIncDY); pCMe->m_pIncDY = 0; }
        if (pCMe->m_pIncCX != 0) { pCMe->m_pIncCX->pVTbl->Release(pCMe->m_pIncCX); pCMe->m_pIncCX = 0; }
        if (pCMe->m_pIncCY != 0) { pCMe->m_pIncCY->pVTbl->Release(pCMe->m_pIncCY); pCMe->m_pIncCY = 0; }
        /* Aggregated Eco.Lab1: release the reference we own (non-delegating Release) */
        if (pCMe->m_pLab1Unk != 0) { pCMe->m_pLab1Unk->pVTbl->Release(pCMe->m_pLab1Unk); pCMe->m_pLab1Unk = 0; }

        if (pCMe->m_pISys != 0) {
            pCMe->m_pISys->pVTbl->Release(pCMe->m_pISys);
        }
        if (pIMem != 0) {
            pIMem->pVTbl->Free(pIMem, pCMe);
            pIMem->pVTbl->Release(pIMem);
        }
    }
}

/* IEcoLab2 Virtual Table */
static IEcoLab2VTbl g_x9B3E7A1258C44D068F21C4A0D7E69B35VTbl = {
    CEcoLab2_QueryInterface,
    CEcoLab2_AddRef,
    CEcoLab2_Release,
    CEcoLab2_HornerInt,
    CEcoLab2_CheckCalculators
};

/* Non-delegating IEcoUnknown Virtual Table */
static IEcoUnknownVTbl g_x000000000000000000000000000000AAVTblLab2 = {
    CEcoLab2_NondelegatingQueryInterface,
    CEcoLab2_NondelegatingAddRef,
    CEcoLab2_NondelegatingRelease
};

/* Object Instance (prototype that the factory copies) */
CEcoLab2 g_xCEcoLab2 = {
    &g_x9B3E7A1258C44D068F21C4A0D7E69B35VTbl,
    &g_x000000000000000000000000000000AAVTblLab2,

    initCEcoLab2,
    createCEcoLab2,
    deleteCEcoLab2,
    1, /* m_cRef */
    0, /* m_pIMem */
    0, /* m_pISys */
    0, /* m_pIUnkOuter */
    0,    /* m_pIncAX */
    0,    /* m_pIncDY */
    0, 0, /* m_pIncCX, m_pIncCY */
    0     /* m_pLab1Unk */
};

