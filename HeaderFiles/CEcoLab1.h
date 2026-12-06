/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   CEcoLab1_18D23C4C
 * </summary>
 *
 * <description>
 *   This header describes the implementation of the CEcoLab1_18D23C4C component
 *   Algorithm: Durand-Kerner method
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 *
 */

#ifndef __C_ECOLAB1_H__
#define __C_ECOLAB1_H__

#include "IEcoPolynomialMath.h"
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"

#include "IEcoConnectionPoint.h"
#include "IEcoConnectionPointContainer.h"

typedef struct CEcoLab1_18D23C4C* CEcoLab1_18D23C4CPtr_t;

typedef struct CEcoLab1_18D23C4C {
    IEcoPolynomialMathVTbl* m_pVTblIEcoPolynomialMath;
    IEcoConnectionPointContainerVTbl* m_pVTblIEcoConnectionPointContainer;
    IEcoConnectionPoint* m_pConnectionPoint;
    int16_t (ECOCALLMETHOD *Init)(/*in*/ CEcoLab1_18D23C4CPtr_t pCMe, /* in */ IEcoUnknownPtr_t pIUnkSystem);
    int16_t (ECOCALLMETHOD *Create)(/*in*/ CEcoLab1_18D23C4CPtr_t pCMe, /* in */ IEcoUnknownPtr_t pIUnkSystem, IEcoUnknownPtr_t pIUnkOuter);
    void (ECOCALLMETHOD *Delete)(/*in*/ CEcoLab1_18D23C4CPtr_t pCMe);
    uint32_t m_cRef;
    IEcoMemoryAllocator1* m_pIMem;
    IEcoSystem1* m_pISys;
} CEcoLab1_18D23C4C;

#endif /* __C_ECOLAB1_H__ */
