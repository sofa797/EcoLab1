#include "EcoLab1_Test.h"
#include "IEcoConnectionPoint.h"
#include "IEcoConnectionPointContainer.h"
#include "IEcoLab1Events.h"
#include "ErrEcoCodes.h"
#include <stdio.h>
#include <string.h>

typedef struct TestEventSink {
    IEcoLab1Events m_events;
    uint32_t refCount;
    uint32_t eventCount;
} TestEventSink;

static int16_t ECOCALLMETHOD TestEventSink_QueryInterface(IEcoLab1EventsPtr_t me, const UGUID* riid, voidptr_t* ppv) {
    TestEventSink* pSink = (TestEventSink*)me;
    if (me == 0 || riid == 0 || ppv == 0) return ERR_ECO_POINTER;
    *ppv = 0;
    if (memcmp(riid, &IID_IEcoLab1Events, sizeof(UGUID)) == 0) {
        *ppv = me;
        pSink->refCount++;
        return ERR_ECO_SUCCESS;
    }
    return ERR_ECO_NOINTERFACE;
}

static uint32_t ECOCALLMETHOD TestEventSink_AddRef(IEcoLab1EventsPtr_t me) {
    TestEventSink* pSink = (TestEventSink*)me;
    return ++pSink->refCount;
}

static uint32_t ECOCALLMETHOD TestEventSink_Release(IEcoLab1EventsPtr_t me) {
    TestEventSink* pSink = (TestEventSink*)me;
    if (pSink->refCount > 0) pSink->refCount--;
    return pSink->refCount;
}

static int16_t ECOCALLMETHOD TestEventSink_OnIteration(IEcoLab1EventsPtr_t me, uint32_t iteration, double maxstep) {
    TestEventSink* pSink = (TestEventSink*)me;
    pSink->eventCount++;
    printf("[EVENT] Iteration %u, maxstep = %.12g\n", iteration, maxstep);
    return ERR_ECO_SUCCESS;
}

static IEcoLab1EventsVTbl g_TestEventSink_VTbl = {
    TestEventSink_QueryInterface,
    TestEventSink_AddRef,
    TestEventSink_Release,
    TestEventSink_OnIteration
};

int16_t TestLab1Events(IEcoPolynomialMath* pAlg) {
    IEcoConnectionPointContainer* pCPC = 0;
    IEcoConnectionPoint* pCP = 0;
    uint32_t cookie = 0;
    uint32_t subscribed = 0;
    int16_t result = ERR_ECO_FAIL;
    int16_t cleanupResult = ERR_ECO_SUCCESS;
    uint32_t rootCount = 0;
    double eventCoeffs[] = {1.0, -3.0, 2.0};
    EcoComplexD roots[2];
    TestEventSink eventSink;

    if (pAlg == 0) return ERR_ECO_POINTER;

    eventSink.m_events.pVTbl = &g_TestEventSink_VTbl;
    eventSink.refCount = 1;
    eventSink.eventCount = 0;

    result = pAlg->pVTbl->QueryInterface(pAlg, &IID_IEcoConnectionPointContainer, (void**)&pCPC);
    if (result != ERR_ECO_SUCCESS || pCPC == 0) {
        printf("[FAIL] Cannot get connection point container\n");
        return ERR_ECO_FAIL;
    }

    result = pCPC->pVTbl->FindConnectionPoint(pCPC, &IID_IEcoLab1Events, &pCP);
    if (result != ERR_ECO_SUCCESS || pCP == 0) {
        printf("[FAIL] Cannot find event connection point\n");
        goto Cleanup;
    }

    result = pCP->pVTbl->Advise(pCP, (IEcoUnknownPtr_t)&eventSink.m_events, &cookie);
    if (result != ERR_ECO_SUCCESS) {
        printf("[FAIL] Cannot subscribe to events\n");
        goto Cleanup;
    }

    subscribed = 1;
    printf("[EVENT TEST] Successfully subscribed, cookie = %u\n", cookie);

    result = pAlg->pVTbl->roots(pAlg, eventCoeffs, 3, roots, &rootCount);
    if (result != ERR_ECO_SUCCESS) {
        printf("[FAIL] Roots call failed during event test\n");
        result = ERR_ECO_FAIL;
        goto Cleanup;
    }

    if (eventSink.eventCount > 0) {
        printf("[PASS] OnIteration received %u event(s)\n", eventSink.eventCount);
        result = ERR_ECO_SUCCESS;
    }
    else {
        printf("[FAIL] OnIteration was not received\n");
        result = ERR_ECO_FAIL;
    }

Cleanup:
    if (subscribed != 0 && pCP != 0) {
        cleanupResult = pCP->pVTbl->Unadvise(pCP, cookie);
        if (cleanupResult == ERR_ECO_SUCCESS) {
            printf("[EVENT TEST] Successfully unsubscribed\n");
        }
        else {
            printf("[FAIL] Cannot unsubscribe from events, error = %d\n", cleanupResult);
            result = ERR_ECO_FAIL;
        }
    }

    if (pCP != 0) {
        pCP->pVTbl->Release(pCP);
    }
    if (pCPC != 0) {
        pCPC->pVTbl->Release(pCPC);
    }

    return result;
}
