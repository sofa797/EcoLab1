/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   IEcoLab1Events
 * </summary>
 *
 * <description>
 *   Исходящий (outgoing) интерфейс событий компонентов «корни многочлена» (задание 3).
 *   Интерфейс ОПРЕДЕЛЯЕТСЯ компонентом, а РЕАЛИЗУЕТ клиент (приёмник, sink). Компонент вызывает методы
 *   приёмника и этим показывает пошаговую работу алгоритма. Один и тот же интерфейс используют все три
 *   компонента: EcoLab1 (Дюран-Кернер), EcoPolyAberth (Аберт-Эрлих) и EcoPolyLaguerre (Лагерр),
 *   поэтому один приёмник может слушать сразу несколько алгоритмов.
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 *
 */

#ifndef __I_ECOLAB1EVENTS_H__
#define __I_ECOLAB1EVENTS_H__

#include "IEcoBase1.h"
#include "IEcoPolynomialMath.h"

/* IEcoLab1Events IID = {3F2A9C74-6D1B-4E58-9A07-B4C8E1D5F203} */
#ifndef __IID_IEcoLab1Events
#define __IID_IEcoLab1Events
static const UGUID IID_IEcoLab1Events = {0x01, 0x10, {0x3F, 0x2A, 0x9C, 0x74, 0x6D, 0x1B, 0x4E, 0x58, 0x9A, 0x07, 0xB4, 0xC8, 0xE1, 0xD5, 0xF2, 0x03}};
#endif /* __IID_IEcoLab1Events */

/* Коды ошибок точки подключения (дополнительно к кодам SDK) */
#define ECO_LAB1_ERR_NOT_CONNECTABLE   -101   /* приёмник не реализует IEcoLab1Events                 */
#define ECO_LAB1_ERR_LIMIT             -102   /* достигнут предел числа подключений к точке           */
#define ECO_LAB1_ERR_NO_CONNECTION     -103   /* подключения с таким cookie нет                       */
#define ECO_LAB1_ERR_DETACHED          -104   /* компонент уже удалён, точка подключения недействительна */

/* Максимальное число одновременных подключений к одной точке подключения */
#define ECO_LAB1_MAX_CONNECTIONS        8

typedef struct IEcoLab1Events* IEcoLab1EventsPtr_t;

struct IEcoLab1Events;

typedef struct IEcoLab1VTblEvents {

    /* IEcoUnknown */
    int16_t (ECOCALLMETHOD *QueryInterface)(/* in */ struct IEcoLab1Events* me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv);
    uint32_t (ECOCALLMETHOD *AddRef)(/* in */ struct IEcoLab1Events* me);
    uint32_t (ECOCALLMETHOD *Release)(/* in */ struct IEcoLab1Events* me);

    /* IEcoLab1Events */

    /*
     * OnStart: алгоритм начал работу. Многочлен уже подготовлен (убраны нулевые старшие коэффициенты,
     * нулевые корни, многочлен приведён к виду со старшим коэффициентом 1).
     *   algorithm - название алгоритма
     *   degree    - степень подготовленного многочлена n
     *   coeffs    - его коэффициенты c[0..n] (c[0] == 1), count = n + 1
     */
    int16_t (ECOCALLMETHOD *OnStart)(/* in */ struct IEcoLab1Events* me, /* in */ const char_t* algorithm,
                                     /* in */ uint32_t degree, /* in */ const double* coeffs, /* in */ uint32_t count);

    /*
     * OnIteration: завершена очередная итерация.
     *   iteration - номер итерации (с 1)
     *   z, count  - текущие приближения корней (для метода Лагерра: найденные корни и текущее приближение)
     *   step      - размер последнего шага (квадрат относительной поправки), по нему видна сходимость
     */
    int16_t (ECOCALLMETHOD *OnIteration)(/* in */ struct IEcoLab1Events* me, /* in */ const char_t* algorithm,
                                         /* in */ uint32_t iteration, /* in */ const EcoComplexD* z,
                                         /* in */ uint32_t count, /* in */ double step);

    /*
     * OnRootFound: очередное приближение сошлось (шаг меньше порога), корень можно считать найденным.
     * Для каждого корня событие приходит один раз.
     *   iteration - номер итерации, на которой это произошло
     *   index     - номер корня (приближения)
     *   root      - значение корня на этот момент
     */
    int16_t (ECOCALLMETHOD *OnRootFound)(/* in */ struct IEcoLab1Events* me, /* in */ const char_t* algorithm,
                                         /* in */ uint32_t iteration, /* in */ uint32_t index,
                                         /* in */ const EcoComplexD* root);

    /*
     * OnCollision: два приближения совпали (или метод попал в вырожденную точку),
     * приближение с номером index слегка сдвинуто, чтобы продолжить вычисления.
     */
    int16_t (ECOCALLMETHOD *OnCollision)(/* in */ struct IEcoLab1Events* me, /* in */ const char_t* algorithm,
                                         /* in */ uint32_t iteration, /* in */ uint32_t index);

    /*
     * OnFinish: алгоритм закончил работу.
     *   code       - код возврата (ECO_POLY_OK, ECO_POLY_WARN_LOWACC или ошибка)
     *   iterations - сколько итераций выполнено
     *   roots      - найденные корни (после сортировки, вместе с нулевыми), count - их число
     */
    int16_t (ECOCALLMETHOD *OnFinish)(/* in */ struct IEcoLab1Events* me, /* in */ const char_t* algorithm,
                                      /* in */ int16_t code, /* in */ uint32_t iterations,
                                      /* in */ const EcoComplexD* roots, /* in */ uint32_t count);

} IEcoLab1VTblEvents, *IEcoLab1VTblEventsPtr;

interface IEcoLab1Events {
    struct IEcoLab1VTblEvents *pVTbl;
} IEcoLab1Events;

#endif /* __I_ECOLAB1EVENTS_H__ */
