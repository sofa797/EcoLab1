
#ifndef __I_ECO_LAB1_EVENTS_H__
#define __I_ECO_LAB1_EVENTS_H__

#include "IEcoBase1.h"

/* IID интерфейса событий */
static const UGUID IID_IEcoLab1Events = {
    0x01, 0x10,
    {0x29, 0xEE, 0xA0, 0x95, 0x7A, 0x26, 0x41, 0x8C,
     0x99, 0x26, 0x55, 0x0C, 0xEE, 0x12, 0x53, 0x09}
};

typedef struct IEcoLab1Events* IEcoLab1EventsPtr_t;

typedef struct IEcoLab1EventsVTbl {
    int16_t (ECOCALLMETHOD *QueryInterface)(
        IEcoLab1EventsPtr_t me,
        const UGUID* riid,
        void** ppv);

    uint32_t (ECOCALLMETHOD *AddRef)(
        IEcoLab1EventsPtr_t me);

    uint32_t (ECOCALLMETHOD *Release)(
        IEcoLab1EventsPtr_t me);

    int16_t (ECOCALLMETHOD *OnIteration)(
        IEcoLab1EventsPtr_t me,
        uint32_t iteration,
        double maxstep);

} IEcoLab1EventsVTbl;

typedef struct IEcoLab1Events {
    IEcoLab1EventsVTbl* pVTbl;
} IEcoLab1Events;

#endif
