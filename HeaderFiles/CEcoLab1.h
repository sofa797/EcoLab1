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
#include "IEcoCalculatorX.h"
#include "IEcoCalculatorY.h"
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"

typedef struct CEcoLab1_18D23C4C* CEcoLab1_18D23C4CPtr_t;

/*
 * Первые три поля - указатели на таблицы функций, они должны стоять в начале структуры
 * именно в таком порядке. Несколько интерфейсов одного объекта различаются положением указателя
 * на таблицу: объект находят по указателю на интерфейс, вычитая (индекс * sizeof(указателя)).
 */
typedef struct CEcoLab1_18D23C4C {

    /* [0] IEcoPolynomialMath interface function table (delegating IEcoUnknown) */
    IEcoPolynomialMathVTbl* m_pVTblIEcoPolynomialMath;

    /* [1] Non-delegating IEcoUnknown (aggregation support: this component can be aggregated) */
    IEcoUnknownVTbl* m_pVTblINondelegatingUnk;

    /* [2] Таблица функций IEcoCalculatorY (обёртка над ВКЛЮЧЁННЫМ компонентом E) */
    IEcoCalculatorYVTbl* m_pVTblIY;

    /* Instance initialization */
    int16_t (ECOCALLMETHOD *Init)(/*in*/ CEcoLab1_18D23C4CPtr_t pCMe, /* in */ IEcoUnknownPtr_t pIUnkSystem);

    /* Instance creation */
    int16_t (ECOCALLMETHOD *Create)(/*in*/ CEcoLab1_18D23C4CPtr_t pCMe, /* in */ IEcoUnknownPtr_t pIUnkSystem, /* in */ IEcoUnknownPtr_t pIUnkOuter);

    /* Deletion */
    void (ECOCALLMETHOD *Delete)(/*in*/ CEcoLab1_18D23C4CPtr_t pCMe);

    /* Reference counter */
    uint32_t m_cRef;

    /* Interface for memory operations */
    IEcoMemoryAllocator1* m_pIMem;

    /* System interface */
    IEcoSystem1* m_pISys;

    /* Delegating IEcoUnknown: the outer component (if aggregated) or the non-delegating IEcoUnknown */
    IEcoUnknown* m_pIUnkOuter;

    /* Включение E: IEcoCalculatorY компонента E (методы вызывает сам EcoLab1) */
    IEcoCalculatorY* m_pIncY;

    /* Агрегирование B: неделегирующий IEcoUnknown компонента B; IEcoCalculatorX из B уходит клиенту напрямую */
    IEcoUnknown* m_pAggUnk;

    /* The component is stateless as far as the algorithm is concerned (service approach):
     * all data are passed to the methods as parameters */
} CEcoLab1_18D23C4C;

#endif /* __C_ECOLAB1_H__ */

