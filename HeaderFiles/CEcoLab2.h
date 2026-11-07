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
 *   Здесь описан компонент CEcoLab2 (лабораторная 2, рис. 3).
 *   Включает компоненты A, D (D сам включает A) и C, и агрегирует компонент Eco.Lab1.
 *   Eco.Lab1 в свою очередь агрегирует B и включает E, поэтому X (из B) и Y (через E) доходят
 *   до клиента через Eco.Lab1 без обёрток в EcoLab2.
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2026. Все права защищены.
 * </автор>
 *
 */

#ifndef __C_ECOLAB2_H__
#define __C_ECOLAB2_H__

#include "IEcoLab2.h"
#include "IEcoPolynomialMath.h"
#include "IEcoCalculatorX.h"
#include "IEcoCalculatorY.h"
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"

typedef struct CEcoLab2* CEcoLab2Ptr_t;

/*
 * Первые два поля - указатели на таблицы функций, они должны стоять в начале структуры
 * именно в таком порядке (объект находят по указателю на интерфейс по положению таблицы).
 */
typedef struct CEcoLab2 {

    /* [0] IEcoLab2 interface function table (delegating IEcoUnknown) */
    IEcoLab2VTbl* m_pVTblIEcoLab2;

    /* [1] Non-delegating IEcoUnknown (the component can be aggregated as well) */
    IEcoUnknownVTbl* m_pVTblINondelegatingUnk;

    /* Instance initialization */
    int16_t (ECOCALLMETHOD *Init)(/*in*/ CEcoLab2Ptr_t pCMe, /* in */ IEcoUnknownPtr_t pIUnkSystem);

    /* Instance creation */
    int16_t (ECOCALLMETHOD *Create)(/*in*/ CEcoLab2Ptr_t pCMe, /* in */ IEcoUnknownPtr_t pIUnkSystem, /* in */ IEcoUnknownPtr_t pIUnkOuter);

    /* Deletion */
    void (ECOCALLMETHOD *Delete)(/*in*/ CEcoLab2Ptr_t pCMe);

    /* Reference counter */
    uint32_t m_cRef;

    /* Interface for memory operations */
    IEcoMemoryAllocator1* m_pIMem;

    /* System interface */
    IEcoSystem1* m_pISys;

    /* Delegating IEcoUnknown: the outer component (if aggregated) or the non-delegating IEcoUnknown */
    IEcoUnknown* m_pIUnkOuter;

    /* Включение A: IEcoCalculatorX (сложение, вычитание) */
    IEcoCalculatorX* m_pIncAX;

    /* Включение D: IEcoCalculatorY (умножение, деление) */
    IEcoCalculatorY* m_pIncDY;

    /* Включение C: IEcoCalculatorX и IEcoCalculatorY одного компонента (используются в CheckCalculators) */
    IEcoCalculatorX* m_pIncCX;
    IEcoCalculatorY* m_pIncCY;

    /* Агрегирование Eco.Lab1: его неделегирующий IEcoUnknown. Eco.Lab1 сам агрегирует B и
     * включает E, поэтому IEcoLab1, IEcoCalculatorX (из B) и IEcoCalculatorY (через E) доходят до клиента отсюда */
    IEcoUnknown* m_pLab1Unk;

} CEcoLab2;

#endif /* __C_ECOLAB2_H__ */

