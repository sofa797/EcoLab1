/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   EcoLab1
 * </summary>
 *
 * <description>
 *   This source file is the entry point (console client / unit test).
 *   Task 43: roots of a polynomial. Three components (algorithms) implement the same
 *   interface IEcoPolynomialMath; the client chooses the algorithm by choosing the component (CID).
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 *
 */


/* Eco OS */
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"
#include "IdEcoInterfaceBus1.h"
#include "IdEcoFileSystemManagement1.h"
#include "IdEcoLab1.h"
#include "IdEcoPolyAberth.h"
#include "IdEcoPolyLaguerre.h"
#include "IEcoLab1Events.h"
#include "IEcoConnectionPointContainer.h"
#include "IEcoConnectionPoint.h"
#include "IEcoEnumConnectionPoints.h"
#include "IEcoEnumConnections.h"

/* The test client may use libc (only the components themselves must not) */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#if !defined(_WIN32)
#include <unistd.h>
#include <sys/ioctl.h>
#endif

/*
 * Algorithm selection ("calculator" mode):
 *   0 - run all three algorithms and compare them with each other
 *   1 - Durand-Kerner (component EcoLab1)
 *   2 - Aberth-Ehrlich (component EcoPolyAberth)
 *   3 - Laguerre (component EcoPolyLaguerre)
 */
#define ALGORITHM_CHOICE   0
#define ALGORITHM_COUNT    3

static const char* AlgoName(int n) {
    if (n == 1) return "Durand-Kerner (EcoLab1)";
    if (n == 2) return "Aberth-Ehrlich (EcoPolyAberth)";
    return "Laguerre (EcoPolyLaguerre)";
}

static const UGUID* AlgoCID(int n) {
    if (n == 1) return &CID_EcoLab1;
    if (n == 2) return &CID_EcoPolyAberth;
    return &CID_EcoPolyLaguerre;
}

static int g_total  = 0;
static int g_passed = 0;

static double TestAbs(double x) { return (x < 0.0) ? -x : x; }

/* Is there a root (re, im) among the found ones (tolerance tol)? The used one is marked. */
static int TestHasRoot(const EcoComplexD* r, int* used, uint32_t n, double re, double im, double tol) {
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (!used[i] && TestAbs(r[i].re - re) <= tol && TestAbs(r[i].im - im) <= tol) {
            used[i] = 1;
            return 1;
        }
    }
    return 0;
}

/* One test: coeffs[num] -> expected roots exp[expN][2] (re, im). */
static void RunRootsTest(IEcoPolynomialMath* pI, const char* name,
                         const double* coeffs, uint32_t num,
                         const double exp[][2], uint32_t expN, double tol) {
    EcoComplexD roots[ECO_POLY_MAX_DEGREE];
    int used[ECO_POLY_MAX_DEGREE];
    uint32_t cnt = 0, i;
    int16_t res;
    int ok = 1;

    for (i = 0; i < ECO_POLY_MAX_DEGREE; i++) used[i] = 0;
    res = pI->pVTbl->roots(pI, coeffs, num, roots, &cnt);
    if (res < 0 || cnt != expN) {
        ok = 0;
    } else {
        for (i = 0; i < expN; i++) {
            if (!TestHasRoot(roots, used, cnt, exp[i][0], exp[i][1], tol)) ok = 0;
        }
    }
    g_total++;
    if (ok) g_passed++;
    printf("[%s] %s (code=%d, n=%u)\n", ok ? "PASS" : "FAIL", name, (int)res, (unsigned)cnt);
    if (!ok) {
        for (i = 0; i < cnt; i++) {
            printf("      x%u = % .15f %c %.15f i\n", (unsigned)(i + 1), roots[i].re,
                   roots[i].im < 0 ? '-' : '+', roots[i].im < 0 ? -roots[i].im : roots[i].im);
        }
    }
}

static void RunErrorTest(const char* name, int16_t got, int16_t expected) {
    g_total++;
    if (got == expected) g_passed++;
    printf("[%s] %s (code=%d, expected %d)\n", got == expected ? "PASS" : "FAIL", name, (int)got, (int)expected);
}

static void TestRoots(IEcoPolynomialMath* pI) {
    /* 1. x^2 - 3x + 2 */
    static const double c1[] = { 1, -3, 2 };
    static const double e1[][2] = { {2,0}, {1,0} };
    /* 2. x^3 - 6x^2 + 11x - 6 */
    static const double c2[] = { 1, -6, 11, -6 };
    static const double e2[][2] = { {3,0}, {2,0}, {1,0} };
    /* 3. x^2 + 1 */
    static const double c3[] = { 1, 0, 1 };
    static const double e3[][2] = { {0,1}, {0,-1} };
    /* 4. x^4 - 1 */
    static const double c4[] = { 1, 0, 0, 0, -1 };
    static const double e4[][2] = { {1,0}, {-1,0}, {0,1}, {0,-1} };
    /* 5. x^3 - 1 */
    static const double c5[] = { 1, 0, 0, -1 };
    static const double e5[][2] = { {1,0}, {-0.5, 0.866025403784438647}, {-0.5, -0.866025403784438647} };
    /* 6. 2x^2 - 8  (leading coefficient != 1) */
    static const double c6[] = { 2, 0, -8 };
    static const double e6[][2] = { {2,0}, {-2,0} };
    /* 7. x^3 - x^2 = x^2 (x - 1)  (zero roots) */
    static const double c7[] = { 1, -1, 0, 0 };
    static const double e7[][2] = { {1,0}, {0,0}, {0,0} };
    /* 8. 0x^3 + x^2 - 1  (leading zero coefficient) */
    static const double c8[] = { 0, 1, 0, -1 };
    static const double e8[][2] = { {1,0}, {-1,0} };
    /* 9. 2x - 4 */
    static const double c9[] = { 2, -4 };
    static const double e9[][2] = { {2,0} };
    /* 10. (x-1)(x-2)...(x-6) */
    static const double c10[] = { 1, -21, 175, -735, 1624, -1764, 720 };
    static const double e10[][2] = { {6,0}, {5,0}, {4,0}, {3,0}, {2,0}, {1,0} };
    /* 11. x^5 + x + 1 */
    static const double c11[] = { 1, 0, 0, 0, 1, 1 };
    static const double e11[][2] = { {-0.754877666246693, 0}, {0.877438833123346, 0.744861766619744},
                                     {0.877438833123346, -0.744861766619744}, {-0.5, 0.866025403784439},
                                     {-0.5, -0.866025403784439} };
    /* 12. 3x^2 + 2x + 1 : complex pair */
    static const double c12[] = { 3, 2, 1 };
    static const double e12[][2] = { {-0.333333333333333, 0.471404520791032}, {-0.333333333333333, -0.471404520791032} };
    /* 13. (x-1)^3 : triple root (reduced accuracy is expected) */
    static const double c13[] = { 1, -3, 3, -1 };
    static const double e13[][2] = { {1,0}, {1,0}, {1,0} };
    /* 14. x^10 - 1 : roots of unity (symmetric polynomial) */
    static const double c14[] = { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1 };
    static const double e14[][2] = { {1,0}, {-1,0},
        {0.809016994374947, 0.587785252292473}, {0.809016994374947, -0.587785252292473},
        {-0.809016994374947, 0.587785252292473}, {-0.809016994374947, -0.587785252292473},
        {0.309016994374947, 0.951056516295154}, {0.309016994374947, -0.951056516295154},
        {-0.309016994374947, 0.951056516295154}, {-0.309016994374947, -0.951056516295154} };

    static const double zero[] = { 0, 0, 0 };
    static const double konst[] = { 5 };
    static const double big[ECO_POLY_MAX_DEGREE + 2] = { 1 };
    EcoComplexD out[ECO_POLY_MAX_DEGREE];
    uint32_t cnt = 0;

    printf("\n--- roots (double) ---\n");
    RunRootsTest(pI, "x^2-3x+2",                c1,  3, e1,  2, 1e-12);
    RunRootsTest(pI, "x^3-6x^2+11x-6",          c2,  4, e2,  3, 1e-12);
    RunRootsTest(pI, "x^2+1",                   c3,  3, e3,  2, 1e-12);
    RunRootsTest(pI, "x^4-1",                   c4,  5, e4,  4, 1e-12);
    RunRootsTest(pI, "x^3-1",                   c5,  4, e5,  3, 1e-12);
    RunRootsTest(pI, "2x^2-8",                  c6,  3, e6,  2, 1e-12);
    RunRootsTest(pI, "x^3-x^2 (zero roots)",    c7,  4, e7,  3, 1e-12);
    RunRootsTest(pI, "leading zero: 0x^3+x^2-1", c8, 4, e8,  2, 1e-12);
    RunRootsTest(pI, "2x-4",                    c9,  2, e9,  1, 1e-12);
    RunRootsTest(pI, "(x-1)...(x-6)",           c10, 7, e10, 6, 1e-9);
    RunRootsTest(pI, "x^5+x+1",                 c11, 6, e11, 5, 1e-10);
    RunRootsTest(pI, "3x^2+2x+1",               c12, 3, e12, 2, 1e-12);
    RunRootsTest(pI, "(x-1)^3 (triple root)",   c13, 4, e13, 3, 1e-4);
    RunRootsTest(pI, "x^10-1 (symmetric)",      c14, 11, e14, 10, 1e-12);

    printf("--- errors and edge cases ---\n");
    RunErrorTest("coeffs == NULL",   pI->pVTbl->roots(pI, 0, 3, out, &cnt), ECO_POLY_ERR_ARG);
    RunErrorTest("out == NULL",      pI->pVTbl->roots(pI, c1, 3, 0, &cnt), ECO_POLY_ERR_ARG);
    RunErrorTest("count == NULL",    pI->pVTbl->roots(pI, c1, 3, out, 0), ECO_POLY_ERR_ARG);
    RunErrorTest("num_coeffs == 0",  pI->pVTbl->roots(pI, c1, 0, out, &cnt), ECO_POLY_ERR_ARG);
    RunErrorTest("zero polynomial",  pI->pVTbl->roots(pI, zero, 3, out, &cnt), ECO_POLY_ERR_ZERO);
    RunErrorTest("degree > MAX",     pI->pVTbl->roots(pI, big, ECO_POLY_MAX_DEGREE + 2, out, &cnt), ECO_POLY_ERR_DEGREE);
    RunErrorTest("constant (no roots)", pI->pVTbl->roots(pI, konst, 1, out, &cnt), ECO_POLY_OK);
    g_total++;
    if (cnt == 0) g_passed++;
    printf("[%s] constant: count == 0 (count=%u)\n", cnt == 0 ? "PASS" : "FAIL", (unsigned)cnt);
}

static void TestRootsFloatLong(IEcoPolynomialMath* pI) {
    static const float  cf[] = { 1.0f, -3.0f, 2.0f };
    static const long double cl[] = { 1.0L, 0.0L, 1.0L };
    EcoComplexF rf[2];
    EcoComplexL rl[2];
    uint32_t n = 0;
    int16_t res;
    int ok;

    printf("--- rootsf / rootsl ---\n");
    res = pI->pVTbl->rootsf(pI, cf, 3, rf, &n);
    ok = (res >= 0 && n == 2 && TestAbs(rf[0].re - 2.0) < 1e-5 && TestAbs(rf[1].re - 1.0) < 1e-5);
    g_total++; if (ok) g_passed++;
    printf("[%s] rootsf x^2-3x+2: %f, %f\n", ok ? "PASS" : "FAIL", rf[0].re, rf[1].re);

    res = pI->pVTbl->rootsl(pI, cl, 3, rl, &n);
    ok = (res >= 0 && n == 2 && TestAbs((double)rl[0].im - 1.0) < 1e-12 && TestAbs((double)rl[1].im + 1.0) < 1e-12);
    g_total++; if (ok) g_passed++;
    printf("[%s] rootsl x^2+1: %.15f%+.15fi, %.15f%+.15fi\n", ok ? "PASS" : "FAIL",
           (double)rl[0].re, (double)rl[0].im, (double)rl[1].re, (double)rl[1].im);
}

/* ------------------------------------------------------------------ */
/* Polynomials used for the comparison of algorithms and for the dump  */
/* ------------------------------------------------------------------ */
typedef struct DumpCase {
    const char* id;
    const char* name;
    uint32_t    num;
    double      c[ECO_POLY_MAX_DEGREE + 1];
    double      tol;     /* tolerance for the comparison of algorithms with each other */
} DumpCase;

static const DumpCase g_Cases[] = {
    {"P1",  "x^2-3x+2",                    3,  {1, -3, 2}, 1e-9},
    {"P2",  "x^3-6x^2+11x-6",              4,  {1, -6, 11, -6}, 1e-9},
    {"P3",  "x^2+1",                       3,  {1, 0, 1}, 1e-9},
    {"P4",  "x^4-1",                       5,  {1, 0, 0, 0, -1}, 1e-9},
    {"P5",  "x^3-1",                       4,  {1, 0, 0, -1}, 1e-9},
    {"P6",  "(x-1)...(x-6)",               7,  {1, -21, 175, -735, 1624, -1764, 720}, 1e-8},
    {"P7",  "x^5+x+1",                     6,  {1, 0, 0, 0, 1, 1}, 1e-9},
    {"P8",  "x^3-x^2",                     4,  {1, -1, 0, 0}, 1e-9},
    {"P9",  "(x-1)^3",                     4,  {1, -3, 3, -1}, 1e-3},
    {"P10", "x^8-2x^7+3x^5-x^3+4x-7",      9,  {1, -2, 0, 3, 0, -1, 0, 4, -7}, 1e-9},
    {"P11", "2x^4+3x^3-5x^2+x-9",          5,  {2, 3, -5, 1, -9}, 1e-9},
    {"P12", "x^10-1",                      11, {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1}, 1e-9},
    {"P13", "(x-1)...(x-10)",              11, {1, -55, 1320, -18150, 157773, -902055, 3416930, -8409500, 12753576, -10628640, 3628800}, 1e-5}
};
#define CASE_COUNT ((int)(sizeof(g_Cases) / sizeof(g_Cases[0])))

/* Compare algorithms: roots of algorithm a must coincide with roots of the first algorithm */
static void CrossCheck(IEcoPolynomialMath** pAlg, int first, int last) {
    EcoComplexD ref[ECO_POLY_MAX_DEGREE];
    EcoComplexD cur[ECO_POLY_MAX_DEGREE];
    uint32_t nr, nc, i, j;
    int a, c, ok, found;
    double dre, dim;

    if (first == last) {
        return;
    }
    printf("\n--- comparison of algorithms with %s ---\n", AlgoName(first));
    for (a = first + 1; a <= last; a++) {
        for (c = 0; c < CASE_COUNT; c++) {
            nr = 0; nc = 0;
            pAlg[first]->pVTbl->roots(pAlg[first], g_Cases[c].c, g_Cases[c].num, ref, &nr);
            pAlg[a]->pVTbl->roots(pAlg[a], g_Cases[c].c, g_Cases[c].num, cur, &nc);
            ok = (nr == nc);
            for (i = 0; ok && i < nc; i++) {
                found = 0;
                for (j = 0; j < nr && !found; j++) {
                    dre = cur[i].re - ref[j].re;
                    dim = cur[i].im - ref[j].im;
                    if (TestAbs(dre) <= g_Cases[c].tol && TestAbs(dim) <= g_Cases[c].tol) found = 1;
                }
                if (!found) ok = 0;
            }
            g_total++;
            if (ok) g_passed++;
            printf("[%s] algorithm %d vs %d: %s %s\n", ok ? "PASS" : "FAIL", a, first, g_Cases[c].id, g_Cases[c].name);
        }
    }
}

/*
 * Data dump for plots / comparison tables (see python/plot_roots.py).
 * Copy everything between CSV_BEGIN and CSV_END from the console into a text file.
 */
static void DumpCSV(IEcoPolynomialMath** pAlg, int first, int last) {
    EcoComplexD roots[ECO_POLY_MAX_DEGREE];
    uint32_t k, cnt, rep;
    int a, c, kk;
    int16_t res;
    clock_t t0;
    double usec;

    printf("\nCSV_BEGIN\n");
    for (a = first; a <= last; a++) {
        printf("ALG;%d;%s\n", a, AlgoName(a));
    }
    for (a = first; a <= last; a++) {
        for (c = 0; c < CASE_COUNT; c++) {
            cnt = 0;
            res = pAlg[a]->pVTbl->roots(pAlg[a], g_Cases[c].c, g_Cases[c].num, roots, &cnt);
            printf("POLY;%d;%s;%s;", a, g_Cases[c].id, g_Cases[c].name);
            for (kk = 0; kk < (int)g_Cases[c].num; kk++) {
                printf("%s%.17g", kk ? "," : "", g_Cases[c].c[kk]);
            }
            printf(";%d;%u\n", (int)res, (unsigned)cnt);
            for (k = 0; k < cnt; k++) {
                printf("ROOT;%d;%s;%u;%.17g;%.17g\n", a, g_Cases[c].id, (unsigned)k, roots[k].re, roots[k].im);
            }
            /* time of one call, microseconds (average over 2000 calls) */
            t0 = clock();
            for (rep = 0; rep < 2000; rep++) {
                pAlg[a]->pVTbl->roots(pAlg[a], g_Cases[c].c, g_Cases[c].num, roots, &cnt);
            }
            usec = ((double)(clock() - t0)) * 1.0e6 / (double)CLOCKS_PER_SEC / 2000.0;
            printf("TIME;%d;%s;%.3f\n", a, g_Cases[c].id, usec);
        }
    }
    printf("CSV_END\n");
}

/* ====================================================================== */
/*  Задание 3: события и точки подключения                                */
/* ====================================================================== */

/*
 * Три компонента (Дюран-Кернер, Аберт-Эрлих, Лагерр) - «издатели»: каждый имеет точку подключения
 * исходящего интерфейса IEcoLab1Events. Клиент - «подписчик»: он реализует этот интерфейс в своих
 * приёмниках (sink) и подключает их через IEcoConnectionPoint::Advise.
 *
 * Приёмники:
 *   SinkStat - считает события и запоминает шаги итераций (для проверок и графиков);
 *   SinkView - печатает журнал событий (строки);
 *   SinkLive - показывает ход алгоритма на комплексной плоскости: оси с метками, следы, найденные корни,
 *              таблицу приближений; в интерактивном режиме принимает команды.
 *
 * Схемы подключения, которые проверяются ниже:
 *   один приёмник  -> несколько объектов (все три алгоритма),
 *   несколько приёмников -> один объект,
 *   несколько приёмников -> несколько объектов (каждый с каждым).
 */

/*
 * 1 - после всех тестов (после строки TOTAL) запустить интерактивный сеанс: выбор многочлена и алгоритма,
 *     пошаговый показ с командами. 0 - сеанса нет, программа ничего не спрашивает.
 */
#ifndef EV_INTERACTIVE
#define EV_INTERACTIVE   1
#endif
/* Сколько значений шага запоминает SinkStat на один алгоритм */
#define EV_MAX_TRACE     400

/* Номер алгоритма по названию, которое компонент передаёт в событие (0 - ДК, 1 - Аберт, 2 - Лагерр) */
static int EvAlgoIdx(const char_t* name) {
    if (name[0] == 'D') return 0;
    if (name[0] == 'A') return 1;
    return 2;
}

static double EvAbs(double x) { return (x < 0.0) ? -x : x; }

/* ---------------- приёмник SinkStat ---------------- */

typedef struct SinkStat {
    IEcoLab1VTblEvents* pVTbl;            /* первое поле: указатель на таблицу интерфейса */
    uint32_t cRef;
    const char* tag;
    uint32_t nStart[3], nIter[3], nRoot[3], nColl[3], nFinish[3];
    uint32_t rootIter[3][ECO_POLY_MAX_DEGREE];   /* итерация, на которой сошёлся корень с данным номером */
    EcoComplexD rootVal[3][ECO_POLY_MAX_DEGREE]; /* его значение в момент события */
    uint32_t finIters[3], finCount[3];
    int16_t  finCode[3];
    EcoComplexD finRoots[3][ECO_POLY_MAX_DEGREE];
    uint32_t nTrace[3];
    double   trace[3][EV_MAX_TRACE];
    uint32_t selfStopAt;                  /* > 0: отключиться на итерации с этим номером */
    IEcoConnectionPoint* pCP;             /* точка, к которой подключён приёмник (для самоотключения) */
    uint32_t cookie;
} SinkStat;

static int16_t ECOCALLMETHOD SinkStat_QI(struct IEcoLab1Events* me, const UGUID* riid, voidptr_t* ppv) {
    if (me == 0 || ppv == 0) return ERR_ECO_POINTER;
    if (IsEqualUGUID(riid, &IID_IEcoLab1Events) || IsEqualUGUID(riid, &IID_IEcoUnknown)) {
        *ppv = me;
        me->pVTbl->AddRef(me);
        return ERR_ECO_SUCCESS;
    }
    *ppv = 0;
    return ERR_ECO_NOINTERFACE;
}

/* Приёмники лежат в статической памяти клиента, поэтому счётчик ссылок нужен только для проверок */
static uint32_t ECOCALLMETHOD SinkStat_AddRef(struct IEcoLab1Events* me) { return ++((SinkStat*)me)->cRef; }
static uint32_t ECOCALLMETHOD SinkStat_Release(struct IEcoLab1Events* me) { return --((SinkStat*)me)->cRef; }

static int16_t ECOCALLMETHOD SinkStat_OnStart(struct IEcoLab1Events* me, const char_t* algorithm,
                                              uint32_t degree, const double* coeffs, uint32_t count) {
    SinkStat* s = (SinkStat*)me;
    int k = EvAlgoIdx(algorithm);
    (void)degree; (void)coeffs; (void)count;
    s->nStart[k]++;
    s->nTrace[k] = 0;
    return 0;
}

static int16_t ECOCALLMETHOD SinkStat_OnIteration(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, const EcoComplexD* z, uint32_t count, double step) {
    SinkStat* s = (SinkStat*)me;
    int k = EvAlgoIdx(algorithm);
    (void)z; (void)count;
    s->nIter[k]++;
    if (s->nTrace[k] < EV_MAX_TRACE) {
        s->trace[k][s->nTrace[k]++] = step;
    }
    if (s->selfStopAt != 0 && iteration == s->selfStopAt && s->pCP != 0) {
        /* приёмник отключается прямо в обработчике события */
        s->pCP->pVTbl->Unadvise(s->pCP, s->cookie);
        s->pCP = 0;
    }
    return 0;
}

static int16_t ECOCALLMETHOD SinkStat_OnRootFound(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, uint32_t index, const EcoComplexD* root) {
    SinkStat* s = (SinkStat*)me;
    int k = EvAlgoIdx(algorithm);
    s->nRoot[k]++;
    if (index < ECO_POLY_MAX_DEGREE) {
        s->rootIter[k][index] = iteration;
        s->rootVal[k][index] = *root;
    }
    return 0;
}

static int16_t ECOCALLMETHOD SinkStat_OnCollision(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, uint32_t index) {
    SinkStat* s = (SinkStat*)me;
    (void)iteration; (void)index;
    s->nColl[EvAlgoIdx(algorithm)]++;
    return 0;
}

static int16_t ECOCALLMETHOD SinkStat_OnFinish(struct IEcoLab1Events* me, const char_t* algorithm,
                                               int16_t code, uint32_t iterations, const EcoComplexD* roots, uint32_t count) {
    SinkStat* s = (SinkStat*)me;
    int k = EvAlgoIdx(algorithm);
    uint32_t i;
    s->nFinish[k]++;
    s->finCode[k] = code;
    s->finIters[k] = iterations;
    s->finCount[k] = count;
    for (i = 0; i < count && i < ECO_POLY_MAX_DEGREE; i++) {
        s->finRoots[k][i] = roots[i];
    }
    return 0;
}

static IEcoLab1VTblEvents g_SinkStatVTbl = {
    SinkStat_QI, SinkStat_AddRef, SinkStat_Release,
    SinkStat_OnStart, SinkStat_OnIteration, SinkStat_OnRootFound, SinkStat_OnCollision, SinkStat_OnFinish
};

static void SinkStat_Init(SinkStat* s, const char* tag) {
    uint32_t i;
    char* p = (char*)s;
    for (i = 0; i < sizeof(SinkStat); i++) p[i] = 0;
    s->pVTbl = &g_SinkStatVTbl;
    s->cRef = 1;                 /* ссылка самого клиента */
    s->tag = tag;
}

/* ---------------- приёмник SinkView ---------------- */

typedef struct SinkView {
    IEcoLab1VTblEvents* pVTbl;
    uint32_t cRef;
    const char* tag;
    uint32_t every;              /* показывать каждую every-ю итерацию (первые две - всегда) */
    uint32_t shown;              /* сколько кадров/строк показано (для проверок) */
} SinkView;

static int16_t ECOCALLMETHOD SinkView_QI(struct IEcoLab1Events* me, const UGUID* riid, voidptr_t* ppv) {
    return SinkStat_QI(me, riid, ppv);
}
static uint32_t ECOCALLMETHOD SinkView_AddRef(struct IEcoLab1Events* me) { return ++((SinkView*)me)->cRef; }
static uint32_t ECOCALLMETHOD SinkView_Release(struct IEcoLab1Events* me) { return --((SinkView*)me)->cRef; }

static int16_t ECOCALLMETHOD SinkView_OnStart(struct IEcoLab1Events* me, const char_t* algorithm,
                                              uint32_t degree, const double* coeffs, uint32_t count) {
    SinkView* s = (SinkView*)me;
    uint32_t i;
    printf("  [%s] %s: старт, степень %u, коэффициенты:", s->tag, algorithm, (unsigned)degree);
    for (i = 0; i < count; i++) printf(" %g", coeffs[i]);
    printf("\n");
    s->shown++;
    return 0;
}

static int16_t ECOCALLMETHOD SinkView_OnIteration(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, const EcoComplexD* z, uint32_t count, double step) {
    SinkView* s = (SinkView*)me;
    if (iteration > 2 && (iteration % s->every) != 0) {
        return 0;
    }
    /* показываем последнее приближение из набора: у ДК/Аберта это z[n-1], у Лагерра - текущий уточняемый корень */
    printf("  [%s] %s: итерация %u, шаг %.3e, z[%u] = %.6f%+.6fi\n", s->tag, algorithm, (unsigned)iteration, step,
           (unsigned)(count - 1), z[count - 1].re, z[count - 1].im);
    s->shown++;
    return 0;
}

static int16_t ECOCALLMETHOD SinkView_OnRootFound(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, uint32_t index, const EcoComplexD* root) {
    SinkView* s = (SinkView*)me;
    printf("  [%s] %s: итерация %u, корень %u сошёлся: %.10f%+.10fi\n", s->tag, algorithm, (unsigned)iteration,
           (unsigned)index, root->re, root->im);
    s->shown++;
    return 0;
}

static int16_t ECOCALLMETHOD SinkView_OnCollision(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, uint32_t index) {
    SinkView* s = (SinkView*)me;
    printf("  [%s] %s: итерация %u, приближение %u совпало с другим и сдвинуто\n", s->tag, algorithm,
           (unsigned)iteration, (unsigned)index);
    s->shown++;
    return 0;
}

static int16_t ECOCALLMETHOD SinkView_OnFinish(struct IEcoLab1Events* me, const char_t* algorithm,
                                               int16_t code, uint32_t iterations, const EcoComplexD* roots, uint32_t count) {
    SinkView* s = (SinkView*)me;
    uint32_t i;
    printf("  [%s] %s: конец, код %d, итераций %u, корни:\n", s->tag, algorithm, (int)code, (unsigned)iterations);
    for (i = 0; i < count; i++) {
        printf("      x%u = % .10f %c %.10f i\n", (unsigned)(i + 1), roots[i].re,
               roots[i].im < 0 ? '-' : '+', roots[i].im < 0 ? -roots[i].im : roots[i].im);
    }
    s->shown++;
    return 0;
}

static IEcoLab1VTblEvents g_SinkViewVTbl = {
    SinkView_QI, SinkView_AddRef, SinkView_Release,
    SinkView_OnStart, SinkView_OnIteration, SinkView_OnRootFound, SinkView_OnCollision, SinkView_OnFinish
};

static void SinkView_Init(SinkView* s, const char* tag, uint32_t every) {
    s->pVTbl = &g_SinkViewVTbl;
    s->cRef = 1;
    s->tag = tag;
    s->every = every;
    s->shown = 0;
}

/* ---------------- вспомогательные функции клиента ---------------- */

static void EvCheck(const char* name, int ok) {
    g_total++;
    if (ok) g_passed++;
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
}

/* Точка подключения компонента для интерфейса IEcoLab1Events (через IEcoConnectionPointContainer) */
static IEcoConnectionPoint* EvGetCP(IEcoPolynomialMath* pAlg) {
    IEcoConnectionPointContainer* pCPC = 0;
    IEcoConnectionPoint* pCP = 0;
    if (pAlg->pVTbl->QueryInterface(pAlg, &IID_IEcoConnectionPointContainer, (void**)&pCPC) != 0 || pCPC == 0) {
        return 0;
    }
    if (pCPC->pVTbl->FindConnectionPoint(pCPC, &IID_IEcoLab1Events, &pCP) != 0) {
        pCP = 0;
    }
    pCPC->pVTbl->Release(pCPC);
    return pCP;
}

/* Сколько подключений сейчас у точки (через IEcoEnumConnections) */
static uint32_t EvCountConnections(IEcoConnectionPoint* pCP) {
    IEcoEnumConnections* pEnum = 0;
    EcoConnectionData cd[ECO_LAB1_MAX_CONNECTIONS];
    uint32_t got = 0, i;
    if (pCP->pVTbl->EnumConnections(pCP, &pEnum) != 0 || pEnum == 0) {
        return (uint32_t)-1;
    }
    pEnum->pVTbl->Next(pEnum, ECO_LAB1_MAX_CONNECTIONS, cd, &got);
    for (i = 0; i < got; i++) {
        cd[i].pUnk->pVTbl->Release(cd[i].pUnk);
    }
    pEnum->pVTbl->Release(pEnum);
    return got;
}

/* Многочлен x^4 - 10x^3 + 35x^2 - 50x + 24 = (x-1)(x-2)(x-3)(x-4) для проверок событий */
static const double g_EvPoly[]  = { 1, -10, 35, -50, 24 };
/* Многочлен x^5 - 1 для наглядного показа: корни лежат на окружности */
static const double g_EvPoly5[] = { 1, 0, 0, 0, 0, -1 };

static int16_t EvSolve(IEcoPolynomialMath* pAlg, const double* c, uint32_t num, EcoComplexD* roots, uint32_t* cnt) {
    *cnt = 0;
    return pAlg->pVTbl->roots(pAlg, c, num, roots, cnt);
}

static int EvSameRoots(const EcoComplexD* a, const EcoComplexD* b, uint32_t n) {
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (a[i].re != b[i].re || a[i].im != b[i].im) return 0;
    }
    return 1;
}

/* ====================================================================== */
/*  Интерактивная визуализация: приёмник SinkLive                         */
/* ====================================================================== */

/*
 * SinkLive рисует ход алгоритма на комплексной плоскости и после каждого кадра может ждать команду
 * (если interactive == 1). Кроме точек приближений кадр содержит:
 *   - метки '+' на осях через «круглый» шаг, чтобы по рисунку можно было прочесть значения;
 *   - следы последних шагов ('.') - так видно, куда и как быстро движется каждое приближение;
 *   - значок '*' на месте приближения, которое уже сошлось (событие OnRootFound);
 *   - таблицу приближений со статусами, полоску точности и историю шага.
 * Команды можно вводить прямо в консоль: Enter, число, r, c, t, a, + и -, q, h.
 */

#define EV_TRAIL     10      /* сколько прошлых шагов показывать следами */
#define EV_LIVE_W    71      /* размер «рисунка» в символах */
#define EV_LIVE_H    25
#define EV_ROWS      12      /* сколько строк таблицы приближений показывать */

/* Десятичный логарифм без libm: x = m * 10^e, ln(m) считается рядом по y = (m-1)/(m+1) */
static double EvLog10(double x) {
    double y, y2, term, sum;
    int e = 0, k;
    if (x <= 0.0) return -99.0;
    while (x >= 10.0) { x /= 10.0; e++; }
    while (x < 1.0)   { x *= 10.0; e--; }
    y = (x - 1.0) / (x + 1.0);
    y2 = y * y;
    term = y;
    sum = 0.0;
    for (k = 1; k < 40; k += 2) {
        sum += term / k;
        term *= y2;
    }
    return (double)e + 2.0 * sum / 2.302585092994046;
}

/* Корень степени k из x (x > 0) методом деления отрезка пополам */
static double EvKRoot(double x, uint32_t k) {
    double lo = 0.0, hi = (x > 1.0) ? x + 1.0 : 1.0, mid, p;
    uint32_t i, j;
    for (i = 0; i < 100; i++) {
        mid = 0.5 * (lo + hi);
        p = 1.0;
        for (j = 0; j < k; j++) p *= mid;
        if (p > x) hi = mid; else lo = mid;
    }
    return 0.5 * (lo + hi);
}

/* «Круглый» шаг меток на оси (1, 2 или 5 на степень десяти), около трёх меток в каждую сторону */
static double EvNiceStep(double r) {
    double t = r / 3.0, p = 1.0;
    while (p * 10.0 <= t) p *= 10.0;
    while (p > t)         p /= 10.0;
    if (5.0 * p <= t) return 5.0 * p;
    if (2.0 * p <= t) return 2.0 * p;
    return p;
}

typedef struct SinkLive {
    IEcoLab1VTblEvents* pVTbl;
    uint32_t cRef;
    /* поведение */
    int interactive;           /* 1 - ждать команду после кадра, 0 - просто печатать кадры */
    uint32_t every;            /* для interactive == 0: показывать каждую every-ю итерацию (первые две - всегда) */
    int trails;                /* рисовать следы */
    int autoscale;             /* масштаб по текущим точкам; иначе фиксированный по границе корней */
    double zoom;               /* множитель фиксированного масштаба: меньше - ближе */
    uint32_t skip;             /* сколько ещё итераций пройти без остановки */
    int toRoot;                /* идти до следующего OnRootFound */
    int quiet;                 /* показывать только найденные корни и итог */
    int detached;              /* приёмник отключился командой q */
    IEcoConnectionPoint* pCP;  /* точка, к которой подключён приёмник (для команды q) */
    uint32_t cookie;
    /* данные текущего запуска */
    uint32_t degree;
    double scale;              /* фиксированный масштаб окна: по эталонным корням, иначе по оценке Фудзивары */
    EcoComplexD ref[ECO_POLY_MAX_DEGREE];   /* эталонные корни: клиент находит их заранее без приёмников */
    uint32_t nRef;
    uint32_t nDone;
    int done[ECO_POLY_MAX_DEGREE];
    uint32_t doneIter[ECO_POLY_MAX_DEGREE];
    uint32_t histLen;
    uint32_t histCnt[EV_TRAIL];
    EcoComplexD hist[EV_TRAIL][ECO_POLY_MAX_DEGREE];
    uint32_t nSteps;
    double steps[EV_MAX_TRACE];
    /* текущий кадр */
    EcoComplexD cur[ECO_POLY_MAX_DEGREE];
    uint32_t curCount, curIter;
    double curStep;
    const char_t* algo;
    uint32_t shown;            /* сколько кадров показано (для проверок) */
} SinkLive;

static char EvMark(uint32_t i) {
    return (char)((i < 10) ? ('0' + i) : ('A' + (i - 10)));
}

/* Цвета приближений (те же, что в анимации) */
static const unsigned char g_EvLiveCol[12] = { 75, 203, 41, 214, 141, 45, 205, 148, 250, 172, 37, 161 };

/* Можно ли рисовать цветную Unicode-версию (настоящий терминал) */
static int EvLiveCanColor(void) {
#if !defined(_WIN32)
    const char* term = getenv("TERM");
    return isatty(1) && term != 0 && term[0] != 0 && !(term[0] == 'd' && term[1] == 'u');
#else
    return 0;
#endif
}

/* Рисунок плоскости с метками на осях, следами и приближениями.
 * В настоящем терминале — цветная Unicode-версия (как в анимации), иначе обычный ASCII. */
static void EvLivePlot(const SinkLive* s) {
    double rx = 1.0e-3, ry, v, st, a;
    uint32_t i, h, outside = 0;
    int r, c, cx = EV_LIVE_W / 2, cy = EV_LIVE_H / 2, k, km;
    int fancy = EvLiveCanColor();

    if (s->autoscale) {
        for (i = 0; i < s->curCount; i++) {
            v = s->cur[i].re < 0 ? -s->cur[i].re : s->cur[i].re;
            if (v > rx) rx = v;
            v = (s->cur[i].im < 0 ? -s->cur[i].im : s->cur[i].im) / 0.686;
            if (v > rx) rx = v;
        }
        rx *= 1.15;
    } else {
        rx = s->scale * s->zoom;
    }
    ry = rx * 0.686;           /* символ вдвое выше своей ширины: окружность остаётся окружностью */
    st = EvNiceStep(rx);
    km = (int)(rx / st);

    if (fancy) {
        /* kind: 0 пусто, 1 ось Re, 2 центр/засечка, 3 эталон, 4 след, 5 ищет, 6 сошлось, 7 ось Im */
        static unsigned char kind[EV_LIVE_H][EV_LIVE_W];
        static unsigned char clr[EV_LIVE_H][EV_LIVE_W];
        static const char* const glyph[8] = { " ", "─", "┼", "○", "•", "●", "◉", "│" };
        int cur = -2;

        for (r = 0; r < EV_LIVE_H; r++)
            for (c = 0; c < EV_LIVE_W; c++) { kind[r][c] = 0; clr[r][c] = 0; }

        for (c = 0; c < EV_LIVE_W; c++) kind[cy][c] = 1;
        for (r = 0; r < EV_LIVE_H; r++) kind[r][cx] = 7;       /* вертикальная ось */
        kind[cy][cx] = 2;

        for (k = 1; k <= km; k++) {
            a = k * st;
            c = (int)((a + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
            if (c >= 0 && c < EV_LIVE_W) kind[cy][c] = 2;
            c = (int)((-a + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
            if (c >= 0 && c < EV_LIVE_W) kind[cy][c] = 2;
            if (a <= ry) {
                r = (int)((ry - a) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
                if (r >= 0 && r < EV_LIVE_H) kind[r][cx] = 2;
                r = (int)((ry + a) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
                if (r >= 0 && r < EV_LIVE_H) kind[r][cx] = 2;
            }
        }

        for (i = 0; i < s->nRef; i++) {
            c = (int)((s->ref[i].re + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
            r = (int)((ry - s->ref[i].im) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
            if (c >= 0 && c < EV_LIVE_W && r >= 0 && r < EV_LIVE_H) kind[r][c] = 3;
        }

        if (s->trails) {
            for (h = 0; h < s->histLen; h++) {
                for (i = 0; i < s->histCnt[h]; i++) {
                    c = (int)((s->hist[h][i].re + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
                    r = (int)((ry - s->hist[h][i].im) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
                    if (c >= 0 && c < EV_LIVE_W && r >= 0 && r < EV_LIVE_H &&
                        (kind[r][c] == 0 || kind[r][c] == 3 || kind[r][c] == 4)) {
                        if (kind[r][c] != 3) {
                            kind[r][c] = 4;
                            clr[r][c] = g_EvLiveCol[i % 12];
                        }
                    }
                }
            }
        }

        for (i = 0; i < s->curCount; i++) {
            c = (int)((s->cur[i].re + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
            r = (int)((ry - s->cur[i].im) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
            if (c >= 0 && c < EV_LIVE_W && r >= 0 && r < EV_LIVE_H && s->cur[i].re == s->cur[i].re) {
                kind[r][c] = (unsigned char)(s->done[i] ? 6 : 5);
                clr[r][c] = g_EvLiveCol[i % 12];
            } else {
                outside++;
            }
        }

        for (r = 0; r < EV_LIVE_H; r++) {
            printf("  ");
            cur = -2;
            for (c = 0; c < EV_LIVE_W; c++) {
                int col;
                switch (kind[r][c]) {
                case 0: col = -1; break;
                case 1: case 2: case 7: col = 240; break;
                case 3: col = 245; break;
                default: col = clr[r][c]; break;
                }
                if (cur != col) {
                    if (col < 0) printf("\033[0m");
                    else printf("\033[38;5;%dm", col);
                    cur = col;
                }
                if (kind[r][c] == 6) printf("\033[1m");
                fputs(glyph[kind[r][c]], stdout);
                if (kind[r][c] == 6) printf("\033[22m");
            }
            printf("\033[0m\n");
        }
        printf("  \033[90mRe от %.3g до %.3g, Im от %.3g до %.3g; метки через %.3g%s\033[0m",
               -rx, rx, -ry, ry, st, s->autoscale ? "; масштаб автоматический" : "");
        if (outside > 0) printf("\033[90m; за окном: %u\033[0m", (unsigned)outside);
        printf("\n");
        printf("  \033[38;5;75m●\033[0m ищет   \033[38;5;75m\033[1m◉\033[0m сошлось   \033[90m○\033[0m эталон   \033[38;5;75m•\033[0m след\n");
    } else {
        /* старый ASCII-режим (Xcode, перенаправление в файл) */
        char g[EV_LIVE_H][EV_LIVE_W + 1];

        for (r = 0; r < EV_LIVE_H; r++) {
            for (c = 0; c < EV_LIVE_W; c++) g[r][c] = ' ';
            g[r][EV_LIVE_W] = 0;
        }
        for (c = 0; c < EV_LIVE_W; c++) g[cy][c] = '-';
        for (r = 0; r < EV_LIVE_H; r++) g[r][cx] = '|';
        g[cy][cx] = '+';

        for (k = 1; k <= km; k++) {
            a = k * st;
            c = (int)((a + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
            if (c >= 0 && c < EV_LIVE_W) g[cy][c] = '+';
            c = (int)((-a + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
            if (c >= 0 && c < EV_LIVE_W) g[cy][c] = '+';
            if (a <= ry) {
                r = (int)((ry - a) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
                if (r >= 0 && r < EV_LIVE_H) g[r][cx] = '+';
                r = (int)((ry + a) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
                if (r >= 0 && r < EV_LIVE_H) g[r][cx] = '+';
            }
        }

        for (i = 0; i < s->nRef; i++) {
            c = (int)((s->ref[i].re + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
            r = (int)((ry - s->ref[i].im) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
            if (c >= 0 && c < EV_LIVE_W && r >= 0 && r < EV_LIVE_H) g[r][c] = 'o';
        }

        if (s->trails) {
            for (h = 0; h < s->histLen; h++) {
                for (i = 0; i < s->histCnt[h]; i++) {
                    c = (int)((s->hist[h][i].re + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
                    r = (int)((ry - s->hist[h][i].im) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
                    if (c >= 0 && c < EV_LIVE_W && r >= 0 && r < EV_LIVE_H && g[r][c] == ' ') g[r][c] = '.';
                }
            }
        }

        for (i = 0; i < s->curCount; i++) {
            c = (int)((s->cur[i].re + rx) / (2.0 * rx) * (EV_LIVE_W - 1) + 0.5);
            r = (int)((ry - s->cur[i].im) / (2.0 * ry) * (EV_LIVE_H - 1) + 0.5);
            if (c >= 0 && c < EV_LIVE_W && r >= 0 && r < EV_LIVE_H && s->cur[i].re == s->cur[i].re) {
                g[r][c] = s->done[i] ? '*' : EvMark(i);
            } else {
                outside++;
            }
        }
        for (r = 0; r < EV_LIVE_H; r++) printf("  %s\n", g[r]);
        printf("  Re от %.3g до %.3g, Im от %.3g до %.3g; метки '+' на осях через %.3g%s",
               -rx, rx, -ry, ry, st, s->autoscale ? "; масштаб автоматический" : "");
        if (outside > 0) printf("; за окном: %u", (unsigned)outside);
        printf("\n");
    }

    if (outside > 0 && outside == s->curCount) {
        printf("  (все приближения за окном: команда a включает автоматический масштаб, - отдаляет окно)\n");
    }
}

/* Таблица приближений, полоска точности и история шага */
static void EvLiveInfo(const SinkLive* s) {
    uint32_t i, n, from, w;
    double digits;
    char bar[33], hist[EV_MAX_TRACE + 1];
    int filled, lv;

    int fancy = EvLiveCanColor();

    if (fancy) printf("  приближения (цвет значка такой же, как у точки на рисунке; ◉ - сошлось, ○ - эталонный корень):\n");
    else printf("  приближения (цифра на рисунке - номер; '*' - сошлось; 'o' - эталонный корень):\n");
    for (i = 0; i < s->curCount && i < EV_ROWS; i++) {
        if (fancy) printf("    \033[38;5;%dm%s\033[0m [%c]", g_EvLiveCol[i % 12], s->done[i] ? "◉" : "●", EvMark(i));
        else printf("    [%c]", EvMark(i));
        printf(" % .8f %c %.8f i   %s", s->cur[i].re, s->cur[i].im < 0 ? '-' : '+',
               s->cur[i].im < 0 ? -s->cur[i].im : s->cur[i].im, s->done[i] ? "сошлось" : "уточняется");
        if (s->done[i]) printf(" (итерация %u)", (unsigned)s->doneIter[i]);
        printf("\n");
    }
    if (s->curCount > EV_ROWS) printf("    ... и ещё %u\n", (unsigned)(s->curCount - EV_ROWS));

    /* шаг - квадрат относительной поправки, поэтому верных цифр примерно -log10(шаг) / 2 */
    digits = -EvLog10(s->curStep) / 2.0;
    if (digits < 0.0) digits = 0.0;
    if (digits > 15.0) digits = 15.0;
    filled = (int)(digits / 15.0 * 32.0 + 0.5);
    for (w = 0; w < 32; w++) bar[w] = ((int)w < filled) ? '#' : '.';
    bar[32] = 0;
    printf("  шаг %.2e, верных цифр около %.1f  [%s]\n", s->curStep, digits, bar);

    n = s->nSteps;
    from = (n > 60) ? n - 60 : 0;
    for (w = 0, i = from; i < n; i++, w++) {
        lv = (int)(-EvLog10(s->steps[i]) / 4.0);
        if (lv < 0) lv = 0;
        if (lv > 7) lv = 7;
        hist[w] = ".:-=+*#@"[lv];
    }
    hist[w] = 0;
    printf("  история шага (чем плотнее знак, тем меньше шаг): %s\n", hist);
}

static void EvLiveHelp(void) {
    printf("  Enter - один шаг; число - столько шагов без остановки; r - до следующего найденного корня;\n"
           "  c - до конца без остановок; t - следы вкл/выкл; a - масштаб авто/фиксированный; + и - - приблизить/отдалить;\n"
           "  q - отключить приёмник (Unadvise) - алгоритм дорабатывает без показа; h - эта справка.\n");
}

/* Читает команду. Возвращает 1, если кадр нужно перерисовать (изменилась настройка), иначе 0 */
static int EvLivePrompt(SinkLive* s) {
    char line[64];
    int c, n;
    printf("  [Enter] шаг  [число] N шагов  [r] до корня  [c] до конца  [t] следы  [a] масштаб  [+/-] зум  [q] отключить  [h] справка\n  > ");
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == 0) {
        s->quiet = 1;               /* ввод закончился: досчитываем без остановок */
        return 0;
    }
    c = line[0];
    if (c == '\n' || c == '\r' || c == 0) return 0;
    if (c >= '0' && c <= '9') {
        n = 0;
        for (c = 0; line[c] >= '0' && line[c] <= '9'; c++) n = n * 10 + (line[c] - '0');
        s->skip = (n > 0) ? (uint32_t)(n - 1) : 0;
        return 0;
    }
    switch (c) {
    case 'r': case 'R': s->toRoot = 1; return 0;
    case 'c': case 'C': s->quiet = 1; return 0;
    case 't': case 'T': s->trails = !s->trails; return 1;
    case 'a': case 'A': s->autoscale = !s->autoscale; return 1;
    case '+': case '=': s->zoom *= 0.5; s->autoscale = 0; return 1;
    case '-': case '_': s->zoom *= 2.0; s->autoscale = 0; return 1;
    case 'q': case 'Q':
        if (s->pCP != 0 && !s->detached) {
            /* отключение прямо из обработчика события: компонент рассылает события по копии списка */
            s->pCP->pVTbl->Unadvise(s->pCP, s->cookie);
            s->detached = 1;
            printf("  приёмник отключён (Unadvise), алгоритм досчитывает без показа\n");
        }
        return 0;
    default:
        EvLiveHelp();
        return 1;
    }
}

static int16_t ECOCALLMETHOD SinkLive_QI(struct IEcoLab1Events* me, const UGUID* riid, voidptr_t* ppv) {
    return SinkStat_QI(me, riid, ppv);
}
static uint32_t ECOCALLMETHOD SinkLive_AddRef(struct IEcoLab1Events* me) { return ++((SinkLive*)me)->cRef; }
static uint32_t ECOCALLMETHOD SinkLive_Release(struct IEcoLab1Events* me) { return --((SinkLive*)me)->cRef; }

static int16_t ECOCALLMETHOD SinkLive_OnStart(struct IEcoLab1Events* me, const char_t* algorithm,
                                              uint32_t degree, const double* coeffs, uint32_t count) {
    SinkLive* s = (SinkLive*)me;
    double v, m = 0.0, a;
    uint32_t k;

    s->degree = degree;
    s->algo = algorithm;
    s->nDone = 0;
    s->histLen = 0;
    s->nSteps = 0;
    s->curCount = 0;
    for (k = 0; k < ECO_POLY_MAX_DEGREE; k++) {
        s->done[k] = 0;
        s->doneIter[k] = 0;
    }
    /* Оценка Фудзивары: |корень| <= 2 * max( |a_k / a_0|^(1/k) ), для последнего коэффициента берётся половина */
    for (k = 1; k < count; k++) {
        a = coeffs[k] / coeffs[0];
        if (a < 0.0) a = -a;
        if (k == count - 1) a *= 0.5;
        v = (a > 0.0) ? EvKRoot(a, k) : 0.0;
        if (v > m) m = v;
    }
    s->scale = (m > 0.0) ? 2.0 * m * 1.1 : 1.0;
    if (s->nRef > 0) {
        /* окно по эталонным корням: так их хорошо видно; начальные приближения могут оказаться за окном */
        m = 1.0e-3;
        for (k = 0; k < s->nRef; k++) {
            v = s->ref[k].re < 0 ? -s->ref[k].re : s->ref[k].re;
            if (v > m) m = v;
            v = (s->ref[k].im < 0 ? -s->ref[k].im : s->ref[k].im) / 0.686;
            if (v > m) m = v;
        }
        s->scale = m * 1.4;
    }
    s->zoom = 1.0;

    if (!s->quiet) {
        printf("\n  ===== %s: степень %u =====\n", algorithm, (unsigned)degree);
    }
    return 0;
}

static int16_t ECOCALLMETHOD SinkLive_OnIteration(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, const EcoComplexD* z, uint32_t count, double step) {
    SinkLive* s = (SinkLive*)me;
    uint32_t i, h;
    int show;

    /* запоминаем данные кадра и историю для следов */
    s->curIter = iteration;
    s->curCount = count;
    s->curStep = step;
    for (i = 0; i < count && i < ECO_POLY_MAX_DEGREE; i++) s->cur[i] = z[i];
    if (s->nSteps < EV_MAX_TRACE) s->steps[s->nSteps++] = step;

    if (s->detached) return 0;

    if (s->interactive) {
        show = !(s->quiet || s->toRoot || s->skip > 0);
        if (s->skip > 0) s->skip--;
    } else {
        show = (iteration <= 2 || (iteration % s->every) == 0);
    }
    if (show) {
        do {
            printf("\n  --- %s, итерация %u ---\n", algorithm, (unsigned)iteration);
            EvLivePlot(s);
            EvLiveInfo(s);
            s->shown++;
        } while (s->interactive && EvLivePrompt(s));
    }

    /* следы: сдвигаем историю и запоминаем этот кадр */
    if (s->histLen == EV_TRAIL) {
        for (h = 1; h < EV_TRAIL; h++) {
            s->histCnt[h - 1] = s->histCnt[h];
            for (i = 0; i < s->histCnt[h]; i++) s->hist[h - 1][i] = s->hist[h][i];
        }
        s->histLen--;
    }
    s->histCnt[s->histLen] = count;
    for (i = 0; i < count && i < ECO_POLY_MAX_DEGREE; i++) s->hist[s->histLen][i] = z[i];
    s->histLen++;
    return 0;
}

static int16_t ECOCALLMETHOD SinkLive_OnRootFound(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, uint32_t index, const EcoComplexD* root) {
    SinkLive* s = (SinkLive*)me;
    if (index < ECO_POLY_MAX_DEGREE && !s->done[index]) {
        s->done[index] = 1;
        s->doneIter[index] = iteration;
        s->nDone++;
        if (index < s->curCount) s->cur[index] = *root;
    }
    if (s->detached) return 0;
    if (!s->interactive || !s->quiet) {
        printf("  >>> %s: итерация %u, корень [%c] сошёлся: %.10f %c %.10f i  (найдено %u из %u)\n", algorithm,
               (unsigned)iteration, EvMark(index), root->re, root->im < 0 ? '-' : '+',
               root->im < 0 ? -root->im : root->im, (unsigned)s->nDone, (unsigned)s->degree);
    }
    if (s->interactive && s->toRoot) {
        s->toRoot = 0;                       /* остановимся на следующем кадре */
    }
    if (s->nDone == s->degree && s->interactive && !s->quiet) {
        printf("  >>> все корни уже найдены; дальнейшие итерации - ожидание критерия остановки (шаг перестал убывать)\n");
    }
    return 0;
}

static int16_t ECOCALLMETHOD SinkLive_OnCollision(struct IEcoLab1Events* me, const char_t* algorithm,
                                                  uint32_t iteration, uint32_t index) {
    SinkLive* s = (SinkLive*)me;
    if (!s->detached) {
        printf("  !!! %s: итерация %u, приближение [%c] совпало с другим и сдвинуто\n", algorithm, (unsigned)iteration,
               EvMark(index));
    }
    return 0;
}

static int16_t ECOCALLMETHOD SinkLive_OnFinish(struct IEcoLab1Events* me, const char_t* algorithm,
                                               int16_t code, uint32_t iterations, const EcoComplexD* roots, uint32_t count) {
    SinkLive* s = (SinkLive*)me;
    uint32_t i;
    if (s->detached) return 0;
    printf("\n  ===== %s: конец, код %d, итераций %u, корни: =====\n", algorithm, (int)code, (unsigned)iterations);
    for (i = 0; i < count; i++) {
        printf("      x%u = % .10f %c %.10f i\n", (unsigned)(i + 1), roots[i].re, roots[i].im < 0 ? '-' : '+',
               roots[i].im < 0 ? -roots[i].im : roots[i].im);
    }
    return 0;
}

static IEcoLab1VTblEvents g_SinkLiveVTbl = {
    SinkLive_QI, SinkLive_AddRef, SinkLive_Release,
    SinkLive_OnStart, SinkLive_OnIteration, SinkLive_OnRootFound, SinkLive_OnCollision, SinkLive_OnFinish
};

static void SinkLive_Init(SinkLive* s, int interactive, uint32_t every) {
    char* p = (char*)s;
    uint32_t i;
    for (i = 0; i < sizeof(SinkLive); i++) p[i] = 0;
    s->pVTbl = &g_SinkLiveVTbl;
    s->cRef = 1;
    s->interactive = interactive;
    s->every = (every > 0) ? every : 1;
    s->trails = 1;
    s->autoscale = 0;
    s->zoom = 1.0;
}

/* Эталонные корни: найдены заранее при отключённых приёмниках, на рисунке отмечаются буквой 'o' */
static void SinkLive_SetRef(SinkLive* s, const EcoComplexD* roots, uint32_t n) {
    uint32_t i;
    s->nRef = (n > ECO_POLY_MAX_DEGREE) ? ECO_POLY_MAX_DEGREE : n;
    for (i = 0; i < s->nRef; i++) s->ref[i] = roots[i];
}

/* ---------------- запись хода алгоритмов и html-визуализация ---------------- */

/*
 * EV_HTML - 1: по окончании показа клиент записывает html-файл со всем ходом алгоритмов
 *           (анимация приближений на комплексной плоскости, график шага, журнал событий).
 * EV_HTML_OPEN - 1: после первой записи файл открывается в браузере сам (macOS: open, Windows: start, Linux: xdg-open).
 * Файл EcoLab3_viz.html кладётся рядом с этим исходным файлом; если там писать нельзя - в текущую папку.
 */
#ifndef EV_HTML
#define EV_HTML       0
#endif
#ifndef EV_HTML_OPEN
#define EV_HTML_OPEN  1
#endif
#define EV_HTML_NAME  "EcoLab3_viz.html"
#define EV_REC_FR     2100            /* кадров на алгоритм: больше, чем ECO_POLY_MAX_ITER */
#define EV_REC_EV     64              /* событий OnRootFound / OnCollision на алгоритм */

typedef struct EvRecAlgo {
    int used;
    int16_t code;
    uint32_t iters;
    uint32_t nFrames, nFound, nColl;
    double step[EV_REC_FR];
    uint32_t cnt[EV_REC_FR];
    EcoComplexD z[EV_REC_FR][ECO_POLY_MAX_DEGREE];
    uint32_t fIter[EV_REC_EV], fIdx[EV_REC_EV];
    EcoComplexD fRoot[EV_REC_EV];
    uint32_t cIter[EV_REC_EV], cIdx[EV_REC_EV];
} EvRecAlgo;

/* Запись одного запуска: три алгоритма, статический массив (около 3 МБ) */
static EvRecAlgo g_EvRec[3];

typedef struct SinkRec {
    IEcoLab1VTblEvents* pVTbl;
    uint32_t cRef;
} SinkRec;

static void EvRecReset(void) {
    char* p = (char*)g_EvRec;
    size_t i;
    for (i = 0; i < sizeof(g_EvRec); i++) p[i] = 0;
}

static int16_t ECOCALLMETHOD SinkRec_QI(struct IEcoLab1Events* me, const UGUID* riid, voidptr_t* ppv) {
    return SinkStat_QI(me, riid, ppv);
}
static uint32_t ECOCALLMETHOD SinkRec_AddRef(struct IEcoLab1Events* me) { return ++((SinkRec*)me)->cRef; }
static uint32_t ECOCALLMETHOD SinkRec_Release(struct IEcoLab1Events* me) { return --((SinkRec*)me)->cRef; }

static int16_t ECOCALLMETHOD SinkRec_OnStart(struct IEcoLab1Events* me, const char_t* algorithm,
                                             uint32_t degree, const double* coeffs, uint32_t count) {
    EvRecAlgo* r = &g_EvRec[EvAlgoIdx(algorithm)];
    char* p = (char*)r;
    size_t i;
    (void)me; (void)degree; (void)coeffs; (void)count;
    for (i = 0; i < sizeof(EvRecAlgo); i++) p[i] = 0;
    r->used = 1;
    return 0;
}

static int16_t ECOCALLMETHOD SinkRec_OnIteration(struct IEcoLab1Events* me, const char_t* algorithm,
                                                 uint32_t iteration, const EcoComplexD* z, uint32_t count, double step) {
    EvRecAlgo* r = &g_EvRec[EvAlgoIdx(algorithm)];
    uint32_t i;
    (void)me; (void)iteration;
    if (r->nFrames < EV_REC_FR) {
        r->step[r->nFrames] = step;
        r->cnt[r->nFrames] = (count > ECO_POLY_MAX_DEGREE) ? ECO_POLY_MAX_DEGREE : count;
        for (i = 0; i < r->cnt[r->nFrames]; i++) r->z[r->nFrames][i] = z[i];
        r->nFrames++;
    }
    return 0;
}

static int16_t ECOCALLMETHOD SinkRec_OnRootFound(struct IEcoLab1Events* me, const char_t* algorithm,
                                                 uint32_t iteration, uint32_t index, const EcoComplexD* root) {
    EvRecAlgo* r = &g_EvRec[EvAlgoIdx(algorithm)];
    (void)me;
    if (r->nFound < EV_REC_EV) {
        r->fIter[r->nFound] = iteration;
        r->fIdx[r->nFound] = index;
        r->fRoot[r->nFound] = *root;
        r->nFound++;
    }
    return 0;
}

static int16_t ECOCALLMETHOD SinkRec_OnCollision(struct IEcoLab1Events* me, const char_t* algorithm,
                                                 uint32_t iteration, uint32_t index) {
    EvRecAlgo* r = &g_EvRec[EvAlgoIdx(algorithm)];
    (void)me;
    if (r->nColl < EV_REC_EV) {
        r->cIter[r->nColl] = iteration;
        r->cIdx[r->nColl] = index;
        r->nColl++;
    }
    return 0;
}

static int16_t ECOCALLMETHOD SinkRec_OnFinish(struct IEcoLab1Events* me, const char_t* algorithm,
                                              int16_t code, uint32_t iterations, const EcoComplexD* roots, uint32_t count) {
    EvRecAlgo* r = &g_EvRec[EvAlgoIdx(algorithm)];
    (void)me; (void)roots; (void)count;
    r->code = code;
    r->iters = iterations;
    return 0;
}

static IEcoLab1VTblEvents g_SinkRecVTbl = {
    SinkRec_QI, SinkRec_AddRef, SinkRec_Release,
    SinkRec_OnStart, SinkRec_OnIteration, SinkRec_OnRootFound, SinkRec_OnCollision, SinkRec_OnFinish
};

static void SinkRec_Init(SinkRec* s) {
    s->pVTbl = &g_SinkRecVTbl;
    s->cRef = 1;
}

#if EV_HTML
#include "EcoLab3Viz.inc"

/* Число в json: нечисла и бесконечности превращаются в null */
static void EvJsonNum(FILE* f, double x) {
    if (x != x || x > 1.0e300 || x < -1.0e300) fputs("null", f);
    else fprintf(f, "%.17g", x);
}

static void EvJsonStr(FILE* f, const char* s) {
    fputc('"', f);
    for (; *s; s++) {
        if (*s == '"' || *s == '\\') fputc('\\', f);
        if ((unsigned char)*s >= 0x20) fputc(*s, f);
    }
    fputc('"', f);
}

/* Путь файла: папка этого исходного файла + имя; если не получилось - просто имя */
static void EvVizPath(char* out, size_t size) {
    const char* src = __FILE__;
    size_t n = 0, cut = 0, i, k = 0;
    while (src[n]) {
        if (src[n] == '/' || src[n] == '\\') cut = n + 1;
        n++;
    }
    if (cut + sizeof(EV_HTML_NAME) < size) {
        for (i = 0; i < cut; i++) out[k++] = src[i];
    }
    for (i = 0; EV_HTML_NAME[i]; i++) out[k++] = EV_HTML_NAME[i];
    out[k] = 0;
}

/* Записывает html: шаблон, данные (var DATA = {...}), остаток шаблона. 0 - успех */
static int EvWriteHtml(const char* path, const char* title, const double* coeffs, uint32_t num,
                       const EcoComplexD* ref, uint32_t nref) {
    FILE* f = fopen(path, "wb");
    uint32_t i, k, a, j, first;
    if (f == 0) return -1;
    for (i = 0; g_EvVizHead[i] != 0; i++) fputs(g_EvVizHead[i], f);
    fputs("var DATA = {\n  \"title\": ", f);
    EvJsonStr(f, title);
    fputs(",\n  \"coeffs\": [", f);
    for (i = 0; i < num; i++) { if (i) fputs(", ", f); EvJsonNum(f, coeffs[i]); }
    fputs("],\n  \"ref\": [", f);
    for (i = 0; i < nref; i++) {
        if (i) fputs(", ", f);
        fputc('[', f); EvJsonNum(f, ref[i].re); fputs(", ", f); EvJsonNum(f, ref[i].im); fputc(']', f);
    }
    fputs("],\n  \"algos\": [\n", f);
    first = 1;
    for (a = 0; a < 3; a++) {
        EvRecAlgo* r = &g_EvRec[a];
        if (!r->used || r->nFrames == 0) continue;
        if (!first) fputs(",\n", f);
        first = 0;
        fprintf(f, "  { \"idx\": %u, \"code\": %d, \"iters\": %u,\n    \"frames\": [\n", (unsigned)a, (int)r->code, (unsigned)r->iters);
        for (i = 0; i < r->nFrames; i++) {
            fprintf(f, "      {\"it\": %u, \"step\": ", (unsigned)(i + 1));
            EvJsonNum(f, r->step[i]);
            fputs(", \"z\": [", f);
            for (k = 0; k < r->cnt[i]; k++) {
                if (k) fputc(',', f);
                EvJsonNum(f, r->z[i][k].re); fputc(',', f); EvJsonNum(f, r->z[i][k].im);
            }
            fputs(i + 1 < r->nFrames ? "]},\n" : "]}\n", f);
        }
        fputs("    ],\n    \"found\": [", f);
        for (j = 0; j < r->nFound; j++) {
            if (j) fputs(", ", f);
            fprintf(f, "{\"it\": %u, \"idx\": %u, \"re\": ", (unsigned)r->fIter[j], (unsigned)r->fIdx[j]);
            EvJsonNum(f, r->fRoot[j].re); fputs(", \"im\": ", f); EvJsonNum(f, r->fRoot[j].im); fputc('}', f);
        }
        fputs("],\n    \"coll\": [", f);
        for (j = 0; j < r->nColl; j++) {
            if (j) fputs(", ", f);
            fprintf(f, "{\"it\": %u, \"idx\": %u}", (unsigned)r->cIter[j], (unsigned)r->cIdx[j]);
        }
        fputs("] }", f);
    }
    fputs("\n  ]\n};\n", f);
    for (i = 0; g_EvVizTail[i] != 0; i++) fputs(g_EvVizTail[i], f);
    return (fclose(f) == 0) ? 0 : -1;
}

#endif /* EV_HTML */

/* Записывает файл и (один раз за запуск программы) открывает его в браузере */
static void EvVizPublish(const char* title, const double* coeffs, uint32_t num, const EcoComplexD* ref, uint32_t nref) {
#if EV_HTML
    static int opened = 0;
    char path[1024];
    int rc;
    EvVizPath(path, sizeof(path));
    rc = EvWriteHtml(path, title, coeffs, num, ref, nref);
    if (rc != 0) {
        /* рядом с исходником писать нельзя (другая машина, права): пробуем текущую папку */
        rc = EvWriteHtml(EV_HTML_NAME, title, coeffs, num, ref, nref);
        if (rc == 0) {
            path[0] = 0;
            { size_t i; for (i = 0; EV_HTML_NAME[i]; i++) { path[i] = EV_HTML_NAME[i]; path[i + 1] = 0; } }
        }
    }
    if (rc != 0) {
        printf("  Визуализация в браузере: не удалось записать файл %s\n", EV_HTML_NAME);
        return;
    }
    printf("  Визуализация в браузере записана: %s\n", path);
#if EV_HTML_OPEN
    if (!opened) {
        char cmd[1400];
#if defined(_WIN32)
        sprintf(cmd, "start \"\" \"%s\"", path);
#elif defined(__APPLE__)
        sprintf(cmd, "open \"%s\" >/dev/null 2>&1", path);
#else
        sprintf(cmd, "xdg-open \"%s\" >/dev/null 2>&1", path);
#endif
        opened = 1;
        if (system(cmd) == 0) printf("  Страница открыта в браузере (если нет - откройте файл вручную).\n");
        else printf("  Автоматически открыть не получилось - откройте файл вручную.\n");
    } else {
        printf("  Если страница уже открыта, обновите её (Cmd+R / F5).\n");
    }
#else
    printf("  Откройте файл в браузере (двойной щелчок или команда open).\n");
    (void)opened;
#endif
#else
    (void)title; (void)coeffs; (void)num; (void)ref; (void)nref;
#endif
}

/* ---------------- анимация в самой консоли (терминал с ANSI-кодами) ---------------- */

/*
 * EV_ANIM - 1: если вывод идёт в настоящий терминал (Terminal.app, iTerm, любой Linux-терминал), то после тестов
 *           записанный ход алгоритмов проигрывается прямо в консоли: цветные приближения, следы, кадр перерисовывается
 *           на месте. В консоли Xcode и при перенаправлении вывода в файл анимации нет (там нет управляющих кодов).
 * EV_ANIM_SEC - сколько секунд примерно длится показ одного алгоритма.
 */
#ifndef EV_ANIM
#define EV_ANIM       1
#endif
#ifndef EV_ANIM_SEC
#define EV_ANIM_SEC   5
#endif
#define EV_AN_MAXW    121
#define EV_AN_MAXH    41

/* 256-цветная палитра: цвет приближения по номеру */
static const unsigned char g_EvAnimCol[12] = { 75, 203, 41, 214, 141, 45, 205, 148, 250, 172, 37, 161 };

/* цвет знака истории шага: от серого (шаг большой) к зелёному (шаг крошечный) */
static const unsigned char g_EvAnimSpark[8] = { 245, 215, 214, 185, 150, 114, 78, 40 };

/* Эталонные корни для рисунка: заполняются перед показом (сценарий x^5 - 1 или выбор в меню) */
static EcoComplexD g_EvAnimRef[ECO_POLY_MAX_DEGREE];
static uint32_t g_EvAnimNRef = 0;

/* Терминал ли это и какого он размера. 1 - анимация возможна */
static int EvAnimTerminal(int* rows, int* cols) {
#if EV_ANIM && !defined(_WIN32)
    struct winsize ws;
    const char* term = getenv("TERM");
    if (!isatty(1) || term == 0 || term[0] == 0 || (term[0] == 'd' && term[1] == 'u')) return 0;
    *rows = 24;
    *cols = 80;
    if (ioctl(1, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0 && ws.ws_col > 0) {
        *rows = ws.ws_row;
        *cols = ws.ws_col;
    }
    return 1;
#else
    (void)rows; (void)cols;
    return 0;
#endif
}

static void EvAnimSetColor(int* cur, int c) {
    if (*cur != c) {
        if (c < 0) printf("\033[0m");
        else printf("\033[38;5;%dm", c);
        *cur = c;
    }
}

/* Один кадр: возвращает число напечатанных строк. it - номер кадра, считая с 1 */
static int EvAnimFrame(const EvRecAlgo* r, const char* title, uint32_t it, uint32_t degree,
                       double rx, int W, int H) {
    static unsigned char kind[EV_AN_MAXH][EV_AN_MAXW];
    static unsigned char clr[EV_AN_MAXH][EV_AN_MAXW];
    /* kind: 0 пусто, 1 ось -, 2 ось |, 3 центр, 4 засечка, 5 эталон, 6 след, 7 ищет, 8 сошлось */
    static const char* const glyph[9] = { " ", "─", "│", "┼", "┼", "○", "•", "●", "◉" };
    double ry = rx * (2.0 * H) / W, st, a, digits, v;
    int row, c, cx = W / 2, cy = H / 2, cur = -2, k, filled, lines = 0;
    uint32_t i, j, cnt, nDone = 0, from, w;
    int done[ECO_POLY_MAX_DEGREE];
    int level;

    for (row = 0; row < H; row++) for (c = 0; c < W; c++) { kind[row][c] = 0; clr[row][c] = 0; }
    for (c = 0; c < W; c++) kind[cy][c] = 1;
    for (row = 0; row < H; row++) kind[row][cx] = 2;
    kind[cy][cx] = 3;
    st = EvNiceStep(rx);
    for (k = 1; k * st <= rx; k++) {
        a = k * st;
        c = (int)((a + rx) / (2.0 * rx) * (W - 1) + 0.5);       if (c >= 0 && c < W) kind[cy][c] = 4;
        c = (int)((-a + rx) / (2.0 * rx) * (W - 1) + 0.5);      if (c >= 0 && c < W) kind[cy][c] = 4;
        if (a <= ry) {
            row = (int)((ry - a) / (2.0 * ry) * (H - 1) + 0.5); if (row >= 0 && row < H) kind[row][cx] = 4;
            row = (int)((ry + a) / (2.0 * ry) * (H - 1) + 0.5); if (row >= 0 && row < H) kind[row][cx] = 4;
        }
    }
    for (i = 0; i < g_EvAnimNRef; i++) {
        c = (int)((g_EvAnimRef[i].re + rx) / (2.0 * rx) * (W - 1) + 0.5);
        row = (int)((ry - g_EvAnimRef[i].im) / (2.0 * ry) * (H - 1) + 0.5);
        if (c >= 0 && c < W && row >= 0 && row < H) kind[row][c] = 5;
    }
    cnt = r->cnt[it - 1];
    /* следы: все прошлые кадры */
    for (j = 0; j + 1 < it; j++) {
        for (i = 0; i < r->cnt[j]; i++) {
            if (r->z[j][i].re != r->z[j][i].re) continue;
            c = (int)((r->z[j][i].re + rx) / (2.0 * rx) * (W - 1) + 0.5);
            row = (int)((ry - r->z[j][i].im) / (2.0 * ry) * (H - 1) + 0.5);
            if (c >= 0 && c < W && row >= 0 && row < H && (kind[row][c] == 0 || kind[row][c] == 5 || kind[row][c] == 6)) {
                if (kind[row][c] != 5) { kind[row][c] = 6; clr[row][c] = g_EvAnimCol[i % 12]; }
            }
        }
    }
    for (i = 0; i < ECO_POLY_MAX_DEGREE; i++) done[i] = 0;
    for (j = 0; j < r->nFound; j++) {
        if (r->fIter[j] <= it && r->fIdx[j] < ECO_POLY_MAX_DEGREE && !done[r->fIdx[j]]) { done[r->fIdx[j]] = 1; nDone++; }
    }
    for (i = 0; i < cnt; i++) {
        if (r->z[it - 1][i].re != r->z[it - 1][i].re) continue;
        c = (int)((r->z[it - 1][i].re + rx) / (2.0 * rx) * (W - 1) + 0.5);
        row = (int)((ry - r->z[it - 1][i].im) / (2.0 * ry) * (H - 1) + 0.5);
        if (c >= 0 && c < W && row >= 0 && row < H) {
            kind[row][c] = (unsigned char)(done[i] ? 8 : 7);
            clr[row][c] = g_EvAnimCol[i % 12];
        }
    }

    /* заголовок */
    printf("\r\033[K\033[1m%s\033[0m   итерация %u из %u   найдено корней: %u из %u\n", title, (unsigned)it,
           (unsigned)r->nFrames, (unsigned)nDone, (unsigned)degree);
    lines++;
    for (row = 0; row < H; row++) {
        printf("\r\033[K");
        cur = -2;
        for (c = 0; c < W; c++) {
            switch (kind[row][c]) {
            case 0: EvAnimSetColor(&cur, -1); break;
            case 1: case 2: case 3: case 4: EvAnimSetColor(&cur, 240); break;
            case 5: EvAnimSetColor(&cur, 245); break;
            default: EvAnimSetColor(&cur, clr[row][c]); break;
            }
            if (kind[row][c] == 8) printf("\033[1m");
            fputs(glyph[kind[row][c]], stdout);
            if (kind[row][c] == 8) { printf("\033[22m"); }
        }
        printf("\033[0m\n");
        lines++;
    }
    /* подписи и легенда */
    printf("\r\033[K\033[90mRe от %.3g до %.3g, Im от %.3g до %.3g, засечки через %.3g\033[0m\n", -rx, rx, -ry, ry, st);
    printf("\r\033[K\033[38;5;75m●\033[0m ищет   \033[38;5;75m\033[1m◉\033[0m сошлось   \033[90m○\033[0m эталонный корень   "
           "\033[38;5;75m•\033[0m след   (цвет - номер приближения)\n");
    lines += 2;
    v = r->step[it - 1];
    digits = -EvLog10(v) / 2.0;
    if (digits < 0.0) digits = 0.0;
    if (digits > 15.0) digits = 15.0;
    filled = (int)(digits / 15.0 * 30.0 + 0.5);
    printf("\r\033[K шаг %.2e, верных цифр около %4.1f  [\033[32m", v, digits);
    for (k = 0; k < 30; k++) fputs(k < filled ? "█" : "░", stdout);
    printf("\033[0m]\n");
    lines++;
    from = (it > 60) ? it - 60 : 0;
    printf("\r\033[K история шага: ");
    for (w = from; w < it; w++) {
        level = (int)(-EvLog10(r->step[w]) / 4.0);
        if (level < 0) level = 0;
        if (level > 7) level = 7;
        printf("\033[38;5;%dm%c", g_EvAnimSpark[level], ".:-=+*#@"[level]);
    }
    printf("\033[0m\n");
    lines++;
    fflush(stdout);
    return lines;
}

/* Проигрывает записанный ход одного алгоритма. 1 - показано */
static int EvAnimReplay(int a, const char* title, uint32_t degree) {
    const EvRecAlgo* r = &g_EvRec[a];
    int rows, cols, W, H, lines = 0, ms;
    uint32_t i, stepF, shown;
    double rx = 0.5, v;

    if (!r->used || r->nFrames == 0 || !EvAnimTerminal(&rows, &cols)) return 0;
    H = rows - 8;
    if (H > 25) H = 25;
    if (H < 9) H = 9;
    H |= 1;                                          /* нечётные размеры: у оси есть средняя клетка */
    W = (3 * H > cols - 2) ? cols - 2 : 3 * H;
    if (W > EV_AN_MAXW - 1) W = EV_AN_MAXW - 1;
    if (W < 21) W = 21;
    W |= 1;
    if (H >= EV_AN_MAXH) H = EV_AN_MAXH - 2;
    /* окно по эталонным корням; эталона нет - по последнему кадру */
    if (g_EvAnimNRef > 0) {
        for (i = 0; i < g_EvAnimNRef; i++) {
            v = EvAbs(g_EvAnimRef[i].re); if (v > rx) rx = v;
            v = EvAbs(g_EvAnimRef[i].im) / 0.686; if (v > rx) rx = v;
        }
    } else {
        for (i = 0; i < r->cnt[r->nFrames - 1]; i++) {
            v = EvAbs(r->z[r->nFrames - 1][i].re); if (v > rx) rx = v;
            v = EvAbs(r->z[r->nFrames - 1][i].im) / 0.686; if (v > rx) rx = v;
        }
    }
    rx *= 1.5;
    stepF = (r->nFrames > 150) ? (r->nFrames + 149) / 150 : 1;       /* не больше ~150 кадров */
    shown = (r->nFrames + stepF - 1) / stepF;
    ms = (int)(EV_ANIM_SEC * 1000 / (shown > 0 ? shown : 1));
    if (ms < 30) ms = 30;
    if (ms > 400) ms = 400;

    printf("\033[?25l");                             /* спрятать курсор на время показа */
    for (i = 1; i <= r->nFrames; i += stepF) {
        if (lines > 0) printf("\033[%dA", lines);   /* вернуться к началу кадра и перерисовать на месте */
        lines = EvAnimFrame(r, title, i, degree, rx, W, H);
        usleep((useconds_t)ms * 1000);
    }
    if (((r->nFrames - 1) % stepF) != 0) {          /* последний кадр показываем всегда */
        printf("\033[%dA", lines);
        EvAnimFrame(r, title, r->nFrames, degree, rx, W, H);
    }
    printf("\033[?25h");
    usleep(900000);
    return 1;
}

/* Показ всех записанных алгоритмов по очереди; ничего не делает вне терминала */
static void EvAnimAll(const char* title) {
    static const char* const names[3] = { "Дюран-Кернер (EcoLab1)", "Аберт-Эрлих (EcoPolyAberth)", "Лагерр (EcoPolyLaguerre)" };
    int a, rows, cols;
    uint32_t degree = g_EvAnimNRef;
    char head[200];
    if (!EvAnimTerminal(&rows, &cols)) {
#if EV_ANIM
        printf("\nПодсказка: анимация хода алгоритмов идёт только в настоящем терминале (Terminal.app, iTerm).\n"
               "В консоли Xcode нет цвета и перерисовки на месте. Запустите собранную программу из Terminal.\n");
#endif
        return;
    }
    printf("\n################ Анимация в консоли: %s ################\n", title);
    for (a = 0; a < 3; a++) {
        if (degree == 0 && g_EvRec[a].used && g_EvRec[a].nFrames > 0) degree = g_EvRec[a].cnt[g_EvRec[a].nFrames - 1];
        sprintf(head, "%s", names[a]);
        EvAnimReplay(a, head, degree);
    }
    printf("\n");
}

/* ---------------- сводка и график сходимости по данным SinkStat ---------------- */

/* Таблица: сколько итераций сделал каждый алгоритм и когда нашёл последний корень */
static void EvSummary(const SinkStat* st, int first, int last) {
    int a, k;
    uint32_t i, lastRoot;
    printf("\n  Сводка по событиям (приёмник SinkStat):\n");
    printf("  %-32s %9s %18s %6s\n", "алгоритм", "итераций", "последний корень", "код");
    for (a = first; a <= last; a++) {
        k = a - 1;
        lastRoot = 0;
        for (i = 0; i < st->nRoot[k] && i < ECO_POLY_MAX_DEGREE; i++) {
            if (st->rootIter[k][i] > lastRoot) lastRoot = st->rootIter[k][i];
        }
        printf("  %-32s %9u %18u %6d\n", AlgoName(a), (unsigned)st->finIters[k], (unsigned)lastRoot, (int)st->finCode[k]);
    }
    printf("  (у Лагерра итерация - один шаг одного корня, у Дюрана-Кернера и Аберта - проход по всем приближениям)\n");
}

/* График: по горизонтали итерации, по вертикали шаг (каждая строка - два порядка). D - Дюран-Кернер, A - Аберт, L - Лагерр */
static void EvChart(const SinkStat* st, int first, int last) {
    char g[17][EV_MAX_TRACE + 1];
    static const char mark[3] = { 'D', 'A', 'L' };
    uint32_t i, w = 0, n;
    int a, k, r, c;
    double lv;

    for (a = first; a <= last; a++) {
        n = st->nTrace[a - 1];
        if (n > w) w = n;
    }
    if (w > 70) w = 70;
    if (w == 0) return;
    for (r = 0; r < 17; r++) {
        for (c = 0; c < (int)w; c++) g[r][c] = ' ';
        g[r][w] = 0;
    }
    for (a = first; a <= last; a++) {
        k = a - 1;
        for (i = 0; i < st->nTrace[k] && i < w; i++) {
            lv = -EvLog10(st->trace[k][i]);
            r = (int)(lv / 2.0);
            if (r < 0) r = 0;
            if (r > 16) r = 16;
            g[r][i] = (g[r][i] == ' ' || g[r][i] == mark[k]) ? mark[k] : '*';
        }
    }
    printf("\n  Шаг на каждой итерации (D - Дюран-Кернер, A - Аберт, L - Лагерр, * - совпали в одной клетке):\n");
    for (r = 0; r < 17; r++) {
        printf("  1e-%02d |%s\n", 2 * r, g[r]);
    }
    printf("        +");
    for (c = 0; c < (int)w; c++) printf("%c", ((c + 1) % 10 == 0) ? '+' : '-');
    printf("\n         итерации 1..%u (метка '+' - каждая десятая)\n", (unsigned)w);
}

/* ---------------- интерактивный сеанс ---------------- */

typedef struct EvPolyItem {
    const char* name;
    double c[8];
    uint32_t num;
} EvPolyItem;

static const EvPolyItem g_EvMenu[] = {
    { "x^5 - 1 (пять корней на окружности)",                    { 1, 0, 0, 0, 0, -1 }, 6 },
    { "(x-1)(x-2)(x-3)(x-4) (корни 1, 2, 3, 4)",                { 1, -10, 35, -50, 24 }, 5 },
    { "x^5 + x + 1 (действительный и комплексные корни)",       { 1, 0, 0, 0, 1, 1 }, 6 },
    { "(x-1)^3 (кратный корень: хуже всего для методов)",       { 1, -3, 3, -1 }, 4 },
    { "x^6 - 1 (шесть корней, два из них на оси Re)",           { 1, 0, 0, 0, 0, 0, -1 }, 7 },
    { "x^2 + 1 (два чисто мнимых корня +i и -i)",               { 1, 0, 1 }, 3 },
    { "x^3 - 1 (корень 1 и пара комплексно сопряжённых)",       { 1, 0, 0, -1 }, 4 },
    { "x^7 - 1 (семь корней на окружности)",                    { 1, 0, 0, 0, 0, 0, 0, -1 }, 8 },
    { "2x^4 + 3x^3 - 5x^2 + x - 9 (два действительных, два комплексных)", { 2, 3, -5, 1, -9 }, 5 }
};
#define EV_MENU_COUNT 9

/* Читает ли программа ввод с клавиатуры (а не из файла или канала): только тогда меню имеет смысл */
static int EvStdinTerminal(void) {
#if !defined(_WIN32)
    return isatty(0);
#else
    return 1;
#endif
}

/* Читает строку из консоли; 0 - ввод закончился */
static int EvReadLine(char* buf, int size) {
    if (fgets(buf, size, stdin) == 0) return 0;
    return 1;
}

/* Разбирает числа из строки; возвращает их количество */
static uint32_t EvParseNumbers(const char* s, double* out, uint32_t max) {
    uint32_t n = 0;
    char* end;
    double v;
    while (n < max) {
        while (*s == ' ' || *s == '\t' || *s == ',' || *s == ';') s++;
        if (*s == 0 || *s == '\n' || *s == '\r') break;
        v = strtod(s, &end);
        if (end == s) return 0;
        out[n++] = v;
        s = end;
    }
    return n;
}

static void EvSession(IEcoPolynomialMath** pAlg) {
    char line[256];
    double custom[ECO_POLY_MAX_DEGREE + 2];
    const double* coeffs;
    uint32_t num, i, cnt, choice, algo;
    int a, first, last, ok, anim, rows, cols;
    SinkLive live;
    SinkStat stat;
    SinkRec rec;
    IEcoConnectionPoint* pCP[4];
    uint32_t ckStat[4], ckRec[4];
    EcoComplexD roots[ECO_POLY_MAX_DEGREE];

    printf("\n################ Интерактивная визуализация ################\n");
    printf("Приёмники SinkLive (рисунок и команды) и SinkStat (счётчики для сводки) подключаются к компонентам\n");
    printf("через Advise. Ввод пустой строки в меню или конец ввода завершают сеанс.\n");
    for (;;) {
        printf("\nМногочлен:\n");
        for (i = 0; i < EV_MENU_COUNT; i++) printf("  %u - %s\n", (unsigned)(i + 1), g_EvMenu[i].name);
        printf("  %u - ввести свои коэффициенты (от старшего, через пробел)\n  0 - выход\n> ", (unsigned)(EV_MENU_COUNT + 1));
        fflush(stdout);
        if (!EvReadLine(line, sizeof(line))) break;
        if (line[0] == '\n' || line[0] == 0 || line[0] == '0') break;
        choice = 0;
        for (i = 0; line[i] >= '0' && line[i] <= '9'; i++) choice = choice * 10 + (uint32_t)(line[i] - '0');
        if (choice >= 1 && choice <= EV_MENU_COUNT) {
            coeffs = g_EvMenu[choice - 1].c;
            num = g_EvMenu[choice - 1].num;
        } else if (choice == EV_MENU_COUNT + 1) {
            printf("Коэффициенты от старшего к младшему, например: 1 0 -2 5\n> ");
            fflush(stdout);
            if (!EvReadLine(line, sizeof(line))) break;
            num = EvParseNumbers(line, custom, ECO_POLY_MAX_DEGREE + 1);
            if (num < 2) {
                printf("Нужно минимум два числа (степень не ниже первой).\n");
                continue;
            }
            coeffs = custom;
        } else {
            printf("Нет такого пункта.\n");
            continue;
        }

        printf("\nАлгоритм: 1 - Дюран-Кернер, 2 - Аберт-Эрлих, 3 - Лагерр, 4 - все три по очереди и сравнение\n> ");
        fflush(stdout);
        if (!EvReadLine(line, sizeof(line))) break;
        algo = (uint32_t)(line[0] - '0');
        if (algo < 1 || algo > 4) {
            printf("Нет такого пункта.\n");
            continue;
        }
        first = (algo == 4) ? 1 : (int)algo;
        last  = (algo == 4) ? ALGORITHM_COUNT : (int)algo;

        /* в настоящем терминале можно выбрать: анимация сама или пошагово с командами */
        anim = 0;
        if (EvAnimTerminal(&rows, &cols)) {
            printf("\nРежим показа: 1 - анимация (идёт сама, с цветом), 2 - пошагово (Enter - шаг, команды)\n> ");
            fflush(stdout);
            if (!EvReadLine(line, sizeof(line))) break;
            if (line[0] == '2') {
                anim = 0;
            } else if (line[0] == '1' || line[0] == '\n' || line[0] == 0) {
                anim = 1;
            } else {
                printf("Нет такого пункта.\n");
                continue;
            }
        }

        /* эталон: корни считаются заранее, пока приёмников нет - так окно рисунка подбирается по ним */
        SinkStat_Init(&stat, "стат");
        SinkRec_Init(&rec);
        EvRecReset();
        SinkLive_Init(&live, 1, 1);
        if (EvSolve(pAlg[first], coeffs, num, roots, &cnt) >= 0) {
            SinkLive_SetRef(&live, roots, cnt);
        }
        ok = 1;
        for (a = first; a <= last; a++) {
            pCP[a] = EvGetCP(pAlg[a]);
            ok = ok && pCP[a] != 0 && pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&stat, &ckStat[a]) == 0
                    && pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&rec, &ckRec[a]) == 0;
        }
        if (!ok) {
            printf("Не удалось подключить приёмники.\n");
            break;
        }
        for (a = first; a <= last; a++) {
            if (!anim) {
                /* состояние показа сбрасывается для каждого алгоритма, настройки t/a остаются */
                live.skip = 0;
                live.toRoot = 0;
                live.quiet = 0;
                live.detached = 0;
                live.pCP = pCP[a];
                pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&live, &live.cookie);
            }
            EvSolve(pAlg[a], coeffs, num, roots, &cnt);
            if (!anim && !live.detached) {
                pCP[a]->pVTbl->Unadvise(pCP[a], live.cookie);
            }
        }
        for (a = first; a <= last; a++) {
            pCP[a]->pVTbl->Unadvise(pCP[a], ckStat[a]);
            pCP[a]->pVTbl->Unadvise(pCP[a], ckRec[a]);
            pCP[a]->pVTbl->Release(pCP[a]);
        }
        if (anim) {
            /* анимация в терминале: записанный ход проигрывается цветом, кадр перерисовывается на месте */
            for (i = 0; i < live.nRef; i++) g_EvAnimRef[i] = live.ref[i];
            g_EvAnimNRef = live.nRef;
            for (a = first; a <= last; a++) {
                EvAnimReplay(a - 1, a == 1 ? "Дюран-Кернер" : (a == 2 ? "Аберт-Эрлих" : "Лагерр"), live.nRef);
            }
            printf("\nКорни (эталон):\n");
            for (i = 0; i < live.nRef; i++) {
                printf("  [%u] %+.10f %+.10f i\n", (unsigned)(i + 1), live.ref[i].re, live.ref[i].im);
            }
        }
        EvSummary(&stat, first, last);
        EvChart(&stat, first, last);
        /* страница для браузера: тот же ход, но с анимацией, цветом и графиком */
        EvVizPublish((choice >= 1 && choice <= EV_MENU_COUNT) ? g_EvMenu[choice - 1].name : "Свой многочлен",
                     coeffs, num, live.ref, live.nRef);
    }
    printf("\nСеанс завершён.\n");
}

/* ---------------- сценарии ---------------- */

/* 1. Компонент - контейнер точек подключения: перечисление, поиск, обратная ссылка */
static void EvTestDiscovery(IEcoPolynomialMath** pAlg) {
    IEcoConnectionPointContainer* pCPC = 0;
    IEcoEnumConnectionPoints* pEnumCP = 0;
    IEcoConnectionPoint* pCP = 0;
    IEcoConnectionPoint* pCP2 = 0;
    IEcoConnectionPointContainer* pBack = 0;
    UGUID iid;
    uint32_t got = 0;
    int a, ok;

    printf("\n--- 1. Контейнер точек подключения ---\n");
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        ok = (pAlg[a]->pVTbl->QueryInterface(pAlg[a], &IID_IEcoConnectionPointContainer, (void**)&pCPC) == 0 && pCPC != 0);
        EvCheck("QueryInterface(IID_IEcoConnectionPointContainer)", ok);
        if (!ok) continue;

        ok = (pCPC->pVTbl->EnumConnectionPoints(pCPC, &pEnumCP) == 0 && pEnumCP != 0);
        ok = ok && (pEnumCP->pVTbl->Next(pEnumCP, 1, &pCP, &got) == 0 && got == 1 && pCP != 0);
        EvCheck("EnumConnectionPoints: у компонента одна точка подключения", ok);
        if (ok) {
            ok = (pEnumCP->pVTbl->Next(pEnumCP, 1, &pCP2, &got) != 0 && got == 0);
            EvCheck("EnumConnectionPoints: вторая точка отсутствует", ok);
            pEnumCP->pVTbl->Reset(pEnumCP);
            ok = (pEnumCP->pVTbl->Next(pEnumCP, 1, &pCP2, &got) == 0 && got == 1 && pCP2 == pCP);
            EvCheck("Reset возвращает перечислитель в начало", ok);
            if (pCP2 != 0) pCP2->pVTbl->Release(pCP2);

            ok = (pCP->pVTbl->GetConnectionInterface(pCP, &iid) == 0 && IsEqualUGUID(&iid, &IID_IEcoLab1Events));
            EvCheck("GetConnectionInterface возвращает IID_IEcoLab1Events", ok);
            ok = (pCP->pVTbl->GetConnectionPointContainer(pCP, &pBack) == 0 && pBack == pCPC);
            EvCheck("GetConnectionPointContainer возвращает тот же контейнер", ok);
            if (pBack != 0) pBack->pVTbl->Release(pBack);
            ok = (EvCountConnections(pCP) == 0);
            EvCheck("новый компонент: подключений нет", ok);
            pCP->pVTbl->Release(pCP);
        }
        pEnumCP->pVTbl->Release(pEnumCP);

        pCP = 0;
        ok = (pCPC->pVTbl->FindConnectionPoint(pCPC, &IID_IEcoLab1Events, &pCP) == 0 && pCP != 0);
        EvCheck("FindConnectionPoint(IID_IEcoLab1Events)", ok);
        if (pCP != 0) pCP->pVTbl->Release(pCP);
        pCP = 0;
        ok = (pCPC->pVTbl->FindConnectionPoint(pCPC, &IID_IEcoPolynomialMath, &pCP) == ERR_ECO_NOINTERFACE && pCP == 0);
        EvCheck("FindConnectionPoint для чужого IID возвращает ошибку", ok);
        pCPC->pVTbl->Release(pCPC);
    }
}

/* 2. Ошибки Advise/Unadvise и предел числа подключений */
static void EvTestErrors(IEcoPolynomialMath* pAlg) {
    SinkStat sinks[ECO_LAB1_MAX_CONNECTIONS + 1];
    uint32_t cookies[ECO_LAB1_MAX_CONNECTIONS + 1];
    IEcoConnectionPoint* pCP = EvGetCP(pAlg);
    uint32_t cookie = 0, i;
    int16_t r;
    int ok;

    printf("\n--- 2. Ошибки и предел числа подключений ---\n");
    if (pCP == 0) {
        EvCheck("точка подключения найдена", 0);
        return;
    }
    r = pCP->pVTbl->Advise(pCP, (IEcoUnknown*)pAlg, &cookie);
    EvCheck("Advise объекта без IEcoLab1Events отклоняется (ECO_LAB1_ERR_NOT_CONNECTABLE)", r == ECO_LAB1_ERR_NOT_CONNECTABLE);
    r = pCP->pVTbl->Advise(pCP, 0, &cookie);
    EvCheck("Advise(0) возвращает ERR_ECO_POINTER", r == ERR_ECO_POINTER);
    r = pCP->pVTbl->Unadvise(pCP, 12345);
    EvCheck("Unadvise с неизвестным cookie (ECO_LAB1_ERR_NO_CONNECTION)", r == ECO_LAB1_ERR_NO_CONNECTION);

    ok = 1;
    for (i = 0; i < ECO_LAB1_MAX_CONNECTIONS; i++) {
        SinkStat_Init(&sinks[i], "S");
        ok = ok && (pCP->pVTbl->Advise(pCP, (IEcoUnknown*)&sinks[i], &cookies[i]) == 0);
        ok = ok && (sinks[i].cRef == 2);     /* точка взяла на приёмник ссылку */
    }
    EvCheck("подключено максимальное число приёмников, у каждого cRef == 2", ok);
    SinkStat_Init(&sinks[ECO_LAB1_MAX_CONNECTIONS], "лишний");
    r = pCP->pVTbl->Advise(pCP, (IEcoUnknown*)&sinks[ECO_LAB1_MAX_CONNECTIONS], &cookie);
    EvCheck("лишний приёмник отклоняется (ECO_LAB1_ERR_LIMIT), ссылка на него не берётся",
            r == ECO_LAB1_ERR_LIMIT && sinks[ECO_LAB1_MAX_CONNECTIONS].cRef == 1);
    EvCheck("EnumConnections видит все подключения", EvCountConnections(pCP) == ECO_LAB1_MAX_CONNECTIONS);

    ok = 1;
    for (i = 0; i < ECO_LAB1_MAX_CONNECTIONS; i++) {
        ok = ok && (pCP->pVTbl->Unadvise(pCP, cookies[i]) == 0);
        ok = ok && (sinks[i].cRef == 1);
    }
    EvCheck("все приёмники отключены, ссылки возвращены (cRef == 1)", ok);
    EvCheck("повторный Unadvise того же cookie отклоняется",
            pCP->pVTbl->Unadvise(pCP, cookies[0]) == ECO_LAB1_ERR_NO_CONNECTION);
    EvCheck("после отключения подключений нет", EvCountConnections(pCP) == 0);
    pCP->pVTbl->Release(pCP);
}

/* 3. Один приёмник - три объекта */
/* Схема «один к одному»: один приёмник - один подключаемый объект, все пять событий */
static void EvTestOneToOne(IEcoPolynomialMath** pAlg) {
    SinkStat s;
    IEcoConnectionPoint* pCP1;
    IEcoConnectionPoint* pCP2;
    EcoComplexD roots[ECO_POLY_MAX_DEGREE];
    uint32_t cookie, cnt, it, nIt;
    int16_t res;

    printf("\n--- 3. Один приёмник, один объект (все события) ---\n");
    SinkStat_Init(&s, "один-к-одному");
    pCP1 = EvGetCP(pAlg[1]);                 /* Дюран-Кернер */
    pCP2 = EvGetCP(pAlg[2]);                 /* Аберт-Эрлих: к нему приёмник НЕ подключается */
    EvCheck("приёмник подключён к одной точке, у неё одно подключение",
            pCP1 != 0 && pCP2 != 0 && pCP1->pVTbl->Advise(pCP1, (IEcoUnknown*)&s, &cookie) == 0
            && s.cRef == 2 && EvCountConnections(pCP1) == 1 && EvCountConnections(pCP2) == 0);
    res = EvSolve(pAlg[1], g_EvPoly, 5, roots, &cnt);
    EvCheck("OnStart и OnFinish пришли по одному разу, итерации посчитаны",
            res >= 0 && s.nStart[0] == 1 && s.nFinish[0] == 1 && s.nIter[0] > 0 && s.nIter[0] == s.finIters[0]);
    EvCheck("OnRootFound: по событию на каждый из 4 корней", s.nRoot[0] == cnt && cnt == 4);
    EvCheck("корни из OnFinish равны результату roots()", s.finCode[0] == res && EvSameRoots(s.finRoots[0], roots, cnt));
    nIt = s.nIter[0];
    /* второй компонент работает, но к нему приёмник не подключён: событий нет */
    EvSolve(pAlg[2], g_EvPoly, 5, roots, &cnt);
    EvCheck("чужой компонент без подключения ничего не присылает",
            s.nStart[1] == 0 && s.nIter[1] == 0 && s.nFinish[1] == 0 && s.nStart[0] == 1);
    EvCheck("Unadvise возвращает ссылку (cRef == 1)", pCP1->pVTbl->Unadvise(pCP1, cookie) == 0 && s.cRef == 1);
    EvSolve(pAlg[1], g_EvPoly, 5, roots, &cnt);
    it = s.nIter[0];
    EvCheck("после отключения события больше не приходят", it == nIt && s.nStart[0] == 1);
    pCP1->pVTbl->Release(pCP1);
    pCP2->pVTbl->Release(pCP2);
}

static void EvTestOneSinkManyObjects(IEcoPolynomialMath** pAlg) {
    SinkStat s;
    IEcoConnectionPoint* pCP[4];
    uint32_t cookie[4];
    EcoComplexD roots[3][ECO_POLY_MAX_DEGREE];
    uint32_t cnt[3], i;
    int16_t res[3];
    int a, ok;

    printf("\n--- 4. Один приёмник, три объекта ---\n");
    SinkStat_Init(&s, "один");
    ok = 1;
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        pCP[a] = EvGetCP(pAlg[a]);
        ok = ok && pCP[a] != 0 && pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&s, &cookie[a]) == 0;
    }
    EvCheck("один и тот же приёмник подключён к трём компонентам", ok && s.cRef == 4);
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        res[a - 1] = EvSolve(pAlg[a], g_EvPoly, 5, roots[a - 1], &cnt[a - 1]);
    }
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        i = (uint32_t)(a - 1);
        EvCheck(AlgoName(a), res[i] >= 0 && s.nStart[i] == 1 && s.nFinish[i] == 1 && s.nIter[i] > 0);
        EvCheck("  число OnIteration совпадает с числом итераций из OnFinish", s.nIter[i] == s.finIters[i]);
        {
            uint32_t q, found = 1;
            for (q = 0; q < cnt[i]; q++) {
                /* каждый из корней, о которых сообщило OnRootFound, совпал с одним из итоговых */
                uint32_t w, hit = 0;
                for (w = 0; w < cnt[i]; w++) {
                    if (EvAbs(s.rootVal[i][q].re - roots[i][w].re) < 1.0e-6 && EvAbs(s.rootVal[i][q].im - roots[i][w].im) < 1.0e-6) hit = 1;
                }
                found = found && hit;
            }
            EvCheck("  OnRootFound: по одному событию на каждый из 4 корней, значения совпадают с итоговыми",
                    s.nRoot[i] == cnt[i] && found);
        }
        EvCheck("  корни из OnFinish равны результату roots()", s.finCode[i] == res[i] && s.finCount[i] == cnt[i]
                && EvSameRoots(s.finRoots[i], roots[i], cnt[i]));
        printf("      итераций: %u, шагов запомнено: %u, OnRootFound: %u, столкновений: %u\n", (unsigned)s.nIter[i], (unsigned)s.nTrace[i],
               (unsigned)s.nRoot[i], (unsigned)s.nColl[i]);
    }
    ok = 1;
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        ok = ok && pCP[a]->pVTbl->Unadvise(pCP[a], cookie[a]) == 0;
        pCP[a]->pVTbl->Release(pCP[a]);
    }
    EvCheck("приёмник отключён от всех трёх компонентов, cRef == 1", ok && s.cRef == 1);

    /* Данные для графика сходимости (шаг на каждой итерации), см. python/plot_events.py */
    printf("\nEVT_CSV_BEGIN\n");
    for (a = 0; a < 3; a++) {
        for (i = 0; i < s.nTrace[a]; i++) {
            printf("STEP;%d;%u;%.6e\n", a + 1, (unsigned)(i + 1), s.trace[a][i]);
        }
    }
    for (a = 0; a < 3; a++) {
        for (i = 0; i < 4; i++) {
            printf("ROOTFOUND;%d;%u;%u\n", a + 1, (unsigned)i, (unsigned)s.rootIter[a][i]);
        }
    }
    printf("EVT_CSV_END\n");
}

/* 4. Несколько приёмников - один объект */
static void EvTestManySinksOneObject(IEcoPolynomialMath* pAlg) {
    SinkStat s[3];
    IEcoConnectionPoint* pCP = EvGetCP(pAlg);
    uint32_t cookie[3];
    EcoComplexD roots[ECO_POLY_MAX_DEGREE];
    uint32_t cnt, i;
    int ok;

    printf("\n--- 5. Несколько приёмников, один объект (%s) ---\n", AlgoName(1));
    if (pCP == 0) {
        EvCheck("точка подключения найдена", 0);
        return;
    }
    for (i = 0; i < 3; i++) {
        SinkStat_Init(&s[i], "S");
        pCP->pVTbl->Advise(pCP, (IEcoUnknown*)&s[i], &cookie[i]);
    }
    EvCheck("к одной точке подключено три приёмника", EvCountConnections(pCP) == 3);
    EvSolve(pAlg, g_EvPoly, 5, roots, &cnt);
    ok = 1;
    for (i = 0; i < 3; i++) {
        ok = ok && s[i].nStart[0] == 1 && s[i].nFinish[0] == 1 && s[i].nIter[0] == s[0].nIter[0]
                && EvSameRoots(s[i].finRoots[0], roots, cnt);
    }
    EvCheck("все три приёмника получили одинаковый набор событий", ok && s[0].nIter[0] > 0);

    pCP->pVTbl->Unadvise(pCP, cookie[1]);
    EvSolve(pAlg, g_EvPoly, 5, roots, &cnt);
    EvCheck("после Unadvise второй приёмник ничего не получает, остальные получают",
            s[1].nStart[0] == 1 && s[1].nFinish[0] == 1 && s[0].nStart[0] == 2 && s[2].nStart[0] == 2
            && s[0].nFinish[0] == 2 && s[2].nFinish[0] == 2);
    EvCheck("cRef отключённого приёмника вернулся к 1", s[1].cRef == 1 && s[0].cRef == 2);
    pCP->pVTbl->Unadvise(pCP, cookie[0]);
    pCP->pVTbl->Unadvise(pCP, cookie[2]);
    EvSolve(pAlg, g_EvPoly, 5, roots, &cnt);
    EvCheck("после отключения всех приёмников события не приходят", s[0].nStart[0] == 2 && s[2].nStart[0] == 2);
    pCP->pVTbl->Release(pCP);
}

/* 5. Несколько приёмников - несколько объектов (каждый с каждым) */
static void EvTestManyToMany(IEcoPolynomialMath** pAlg) {
    SinkStat sa, sb;
    SinkView sv;
    IEcoConnectionPoint* pCP[4];
    IEcoEnumConnections* pEnum = 0;
    IEcoEnumConnections* pClone = 0;
    EcoConnectionData cd[ECO_LAB1_MAX_CONNECTIONS];
    uint32_t cka[4], ckb[4], ckv[4];
    EcoComplexD roots[ECO_POLY_MAX_DEGREE];
    uint32_t cnt, i, got = 0;
    int a, ok;

    printf("\n--- 6. Несколько приёмников, несколько объектов ---\n");
    SinkStat_Init(&sa, "A");
    SinkStat_Init(&sb, "B");
    SinkView_Init(&sv, "журнал", 5);
    ok = 1;
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        pCP[a] = EvGetCP(pAlg[a]);
        ok = ok && pCP[a] != 0
              && pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&sa, &cka[a]) == 0
              && pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&sb, &ckb[a]) == 0
              && pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&sv, &ckv[a]) == 0;
    }
    EvCheck("три приёмника подключены к каждому из трёх компонентов (9 подключений)", ok && sa.cRef == 4 && sv.cRef == 4);

    /* перечислитель подключений: Next / Skip / Reset / Clone */
    ok = (pCP[1]->pVTbl->EnumConnections(pCP[1], &pEnum) == 0 && pEnum != 0);
    ok = ok && pEnum->pVTbl->Next(pEnum, ECO_LAB1_MAX_CONNECTIONS, cd, &got) == 1 && got == 3;
    ok = ok && cd[0].cCookie == cka[1] && cd[1].cCookie == ckb[1] && cd[2].cCookie == ckv[1];
    for (i = 0; ok && i < got; i++) {
        cd[i].pUnk->pVTbl->Release(cd[i].pUnk);
    }
    EvCheck("EnumConnections: три подключения, cookie совпадают с выданными Advise", ok);
    pEnum->pVTbl->Reset(pEnum);
    pEnum->pVTbl->Skip(pEnum, 1);
    ok = (pEnum->pVTbl->Clone(pEnum, &pClone) == 0 && pClone != 0);
    ok = ok && pClone->pVTbl->Next(pClone, 1, cd, &got) == 0 && got == 1 && cd[0].cCookie == ckb[1];
    if (ok) cd[0].pUnk->pVTbl->Release(cd[0].pUnk);
    EvCheck("Skip и Clone: клон продолжает с той же позиции", ok);
    if (pClone != 0) pClone->pVTbl->Release(pClone);
    pEnum->pVTbl->Release(pEnum);

    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        printf("\n  %s\n", AlgoName(a));
        EvSolve(pAlg[a], g_EvPoly, 5, roots, &cnt);
    }
    ok = 1;
    for (a = 0; a < 3; a++) {
        ok = ok && sa.nStart[a] == 1 && sa.nFinish[a] == 1 && sa.nIter[a] > 0
                && sa.nIter[a] == sb.nIter[a] && sa.nIter[a] == sa.finIters[a]
                && sa.finCount[a] == 4 && sa.finCount[a] == sb.finCount[a];
    }
    EvCheck("приёмники A и B получили от каждого алгоритма одинаковые наборы событий", ok);
    EvCheck("журнальный приёмник показал события всех трёх алгоритмов", sv.shown >= 3 * 3);

    ok = 1;
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        ok = ok && pCP[a]->pVTbl->Unadvise(pCP[a], cka[a]) == 0
                && pCP[a]->pVTbl->Unadvise(pCP[a], ckb[a]) == 0
                && pCP[a]->pVTbl->Unadvise(pCP[a], ckv[a]) == 0
                && EvCountConnections(pCP[a]) == 0;
        pCP[a]->pVTbl->Release(pCP[a]);
    }
    EvCheck("все 9 подключений сняты, cRef приёмников == 1", ok && sa.cRef == 1 && sb.cRef == 1 && sv.cRef == 1);
}

/* 6. Приёмник отключается прямо в обработчике события */
/* pAlg - компонент Аберта-Эрлиха, его события приходят под номером 1 */
static void EvTestSelfUnadvise(IEcoPolynomialMath* pAlg) {
    SinkStat a, b;
    IEcoConnectionPoint* pCP = EvGetCP(pAlg);
    uint32_t cb;
    EcoComplexD roots[ECO_POLY_MAX_DEGREE];
    uint32_t cnt;

    printf("\n--- 7. Отключение приёмника внутри обработчика события ---\n");
    if (pCP == 0) {
        EvCheck("точка подключения найдена", 0);
        return;
    }
    SinkStat_Init(&a, "A");
    SinkStat_Init(&b, "B");
    a.selfStopAt = 3;
    a.pCP = pCP;
    pCP->pVTbl->Advise(pCP, (IEcoUnknown*)&a, &a.cookie);
    pCP->pVTbl->Advise(pCP, (IEcoUnknown*)&b, &cb);
    EvSolve(pAlg, g_EvPoly, 5, roots, &cnt);
    EvCheck("приёмник A получил ровно 3 итерации и не получил OnFinish", a.nIter[1] == 3 && a.nFinish[1] == 0);
    EvCheck("приёмник B получил все события", b.nStart[1] == 1 && b.nFinish[1] == 1 && b.nIter[1] > 3
            && EvSameRoots(b.finRoots[1], roots, cnt));
    EvCheck("A отключён (cRef == 1), остался один приёмник", a.cRef == 1 && EvCountConnections(pCP) == 1);
    pCP->pVTbl->Unadvise(pCP, cb);
    pCP->pVTbl->Release(pCP);
}

/* 7. Подключение приёмников не меняет результат вычислений */
static void EvTestNoSideEffect(IEcoPolynomialMath** pAlg) {
    SinkStat s;
    IEcoConnectionPoint* pCP;
    EcoComplexD r0[ECO_POLY_MAX_DEGREE], r1[ECO_POLY_MAX_DEGREE];
    uint32_t n0, n1, ck;
    int16_t c0, c1;
    int a, c, ok = 1;

    printf("\n--- 8. Результат с приёмниками и без них ---\n");
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        pCP = EvGetCP(pAlg[a]);
        for (c = 0; c < CASE_COUNT; c++) {
            SinkStat_Init(&s, "S");
            c0 = EvSolve(pAlg[a], g_Cases[c].c, g_Cases[c].num, r0, &n0);
            pCP->pVTbl->Advise(pCP, (IEcoUnknown*)&s, &ck);
            c1 = EvSolve(pAlg[a], g_Cases[c].c, g_Cases[c].num, r1, &n1);
            pCP->pVTbl->Unadvise(pCP, ck);
            ok = ok && c0 == c1 && n0 == n1 && EvSameRoots(r0, r1, n0);
            /* событие OnFinish приходит ровно тогда, когда вычисления дошли до конца */
            if (c1 >= 0 && g_Cases[c].num > 1) {
                ok = ok && s.nFinish[a - 1] == 1 && s.finCount[a - 1] == n1;
            }
        }
        pCP->pVTbl->Release(pCP);
    }
    EvCheck("корни и коды возврата совпадают для всех тестовых многочленов и трёх алгоритмов", ok);
}

/* 8. Компонент удаляется, пока приёмник ещё подключён */
static void EvTestLifetime(IEcoInterfaceBus1* pIBus) {
    IEcoPolynomialMath* p = 0;
    IEcoConnectionPoint* pCP;
    SinkStat s;
    uint32_t ck;
    int a, ok = 1;

    printf("\n--- 9. Удаление компонента при подключённом приёмнике ---\n");
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        SinkStat_Init(&s, "S");
        ok = ok && pIBus->pVTbl->QueryComponent(pIBus, AlgoCID(a), 0, &IID_IEcoPolynomialMath, (void**)&p) == 0 && p != 0;
        pCP = EvGetCP(p);
        ok = ok && pCP != 0 && pCP->pVTbl->Advise(pCP, (IEcoUnknown*)&s, &ck) == 0 && s.cRef == 2;
        pCP->pVTbl->Release(pCP);
        p->pVTbl->Release(p);          /* последняя ссылка: компонент удаляется, Unadvise не вызывался */
        ok = ok && s.cRef == 1;
    }
    EvCheck("при удалении компонента подключённые приёмники отпущены (cRef == 1)", ok);
}

/* 9. Показ работы алгоритмов без остановок: кадры SinkLive, одновременно SinkStat для сводки и графика */
static void EvDemoVisual(IEcoPolynomialMath** pAlg) {
    SinkLive v;
    SinkStat st;
    SinkRec rec;
    IEcoConnectionPoint* pCP[4];
    uint32_t ck[4], cks[4], ckr[4], cnt;
    EcoComplexD roots[ECO_POLY_MAX_DEGREE];
    int a;

    printf("\n--- 10. Визуализация: x^5 - 1, приближения корней на комплексной плоскости ---\n");
    printf("    (цифра - номер приближения, '*' - сошлось, 'o' - эталонный корень, '.' - след, '+' - метки на осях;\n");
    printf("     кадры: итерации 1, 2 и каждая 4-я)\n");
    SinkLive_Init(&v, 0, 4);
    SinkStat_Init(&st, "стат");
    SinkRec_Init(&rec);
    EvRecReset();
    if (EvSolve(pAlg[1], g_EvPoly5, 6, roots, &cnt) >= 0) {
        SinkLive_SetRef(&v, roots, cnt);          /* эталонные корни для окна и значков 'o' */
    }
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        pCP[a] = EvGetCP(pAlg[a]);
        pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&v, &ck[a]);
        pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&st, &cks[a]);
        pCP[a]->pVTbl->Advise(pCP[a], (IEcoUnknown*)&rec, &ckr[a]);   /* запись хода для html-страницы */
    }
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        EvSolve(pAlg[a], g_EvPoly5, 6, roots, &cnt);
    }
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        pCP[a]->pVTbl->Unadvise(pCP[a], ck[a]);
        pCP[a]->pVTbl->Unadvise(pCP[a], cks[a]);
        pCP[a]->pVTbl->Unadvise(pCP[a], ckr[a]);
        pCP[a]->pVTbl->Release(pCP[a]);
    }
    EvSummary(&st, 1, ALGORITHM_COUNT);
    EvChart(&st, 1, ALGORITHM_COUNT);
    EvCheck("показ выполнен, три приёмника отключены", v.cRef == 1 && st.cRef == 1 && rec.cRef == 1 && v.shown > 0);
    /* то же самое в браузере: анимация, цвета, график шага, журнал событий */
    EvVizPublish("", g_EvPoly5, 6, v.ref, v.nRef);
    /* эталон и степень для анимации в терминале (она идёт в конце, после результата тестов) */
    for (a = 0; a < (int)v.nRef; a++) g_EvAnimRef[a] = v.ref[a];
    g_EvAnimNRef = v.nRef;
}

static void TestEvents(IEcoPolynomialMath** pAlg, IEcoInterfaceBus1* pIBus) {
    printf("\n################ Задание 3: события и точки подключения ################\n");
    EvTestDiscovery(pAlg);
    EvTestErrors(pAlg[1]);
    EvTestOneToOne(pAlg);
    EvTestOneSinkManyObjects(pAlg);
    EvTestManySinksOneObject(pAlg[1]);
    EvTestManyToMany(pAlg);
    EvTestSelfUnadvise(pAlg[2]);
    EvTestNoSideEffect(pAlg);
    EvTestLifetime(pIBus);
    EvDemoVisual(pAlg);
}

/*
 *
 * <summary>
 *   EcoMain Function
 * </summary>
 *
 * <description>
 *   EcoMain function - entry point
 * </description>
 *
 */
int16_t EcoMain(IEcoUnknown* pIUnk) {
    int16_t result = -1;
    /* Pointer to the system interface */
    IEcoSystem1* pISys = 0;
    /* Pointer to the interface for working with the system interface bus */
    IEcoInterfaceBus1* pIBus = 0;
    /* Pointers to the tested interfaces (index = algorithm number 1..3) */
    IEcoPolynomialMath* pAlg[ALGORITHM_COUNT + 1] = { 0, 0, 0, 0 };
    int a, first, last;

    /* System interface check and creation */
    if (pISys == 0) {
        result = pIUnk->pVTbl->QueryInterface(pIUnk, &GID_IEcoSystem, (void **)&pISys);
        if (result != 0 && pISys == 0) {
        /* Free the system interface in case of an error */
            goto Release;
        }
    }

    /* Getting the interface for working with the interface bus */
    result = pISys->pVTbl->QueryInterface(pISys, &IID_IEcoInterfaceBus1, (void **)&pIBus);
    if (result != 0 || pIBus == 0) {
        /* Free in case of an error */
        goto Release;
    }
#ifdef ECO_LIB
    /* Registration of the static components (one library contains all three) */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoLab1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_011BF193DAAC48E0B83B3A8618D23C4C);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoPolyAberth, (IEcoUnknown*)GetIEcoComponentFactoryPtr_C1642CE594A740DE8F79D08B659EAEED);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoPolyLaguerre, (IEcoUnknown*)GetIEcoComponentFactoryPtr_9EEDAACC3D7144FAA5608DB94D0499F1);
    if (result != 0 ) {
        goto Release;
    }
#endif

    /* Choice of the algorithm = choice of the component to load */
    first = (ALGORITHM_CHOICE == 0) ? 1 : ALGORITHM_CHOICE;
    last  = (ALGORITHM_CHOICE == 0) ? ALGORITHM_COUNT : ALGORITHM_CHOICE;
    for (a = first; a <= last; a++) {
        result = pIBus->pVTbl->QueryComponent(pIBus, AlgoCID(a), 0, &IID_IEcoPolynomialMath, (void**) &pAlg[a]);
        if (result != 0 || pAlg[a] == 0) {
            /* Free interfaces in case of an error */
            goto Release;
        }
    }

    /* ---------------- Task 43: roots of a polynomial ---------------- */
    for (a = first; a <= last; a++) {
        printf("\n################ Algorithm %d: %s ################\n", a, AlgoName(a));
        TestRoots(pAlg[a]);
        TestRootsFloatLong(pAlg[a]);
    }
    CrossCheck(pAlg, first, last);
    if (first == 1 && last == ALGORITHM_COUNT) {
        /* Задание 3: события (нужны все три компонента) */
        TestEvents(pAlg, pIBus);
    }
    printf("\nTOTAL: %d of %d tests passed\n", g_passed, g_total);
    DumpCSV(pAlg, first, last);
    result = (g_passed == g_total) ? 0 : -1;
    if (first == 1 && last == ALGORITHM_COUNT) {
        if (EV_INTERACTIVE && EvStdinTerminal()) {
            /* Выбор примера и показ: после результата тестов, чтобы не задерживать его.
             * Если ввод идёт не с клавиатуры (файл, канал, автоматический запуск), меню не показывается. */
            EvSession(pAlg);
        } else {
            /* без меню: анимация примера x^5 - 1 (в терминале) или только подсказка */
            EvAnimAll("x^5 - 1");
        }
    }

Release:

    /* Free the tested interfaces */
    for (a = 1; a <= ALGORITHM_COUNT; a++) {
        if (pAlg[a] != 0) {
            pAlg[a]->pVTbl->Release(pAlg[a]);
        }
    }

    /* Free the interface for working with the interface bus */
    if (pIBus != 0) {
        pIBus->pVTbl->Release(pIBus);
    }

    /* Free the system interface */
    if (pISys != 0) {
        pISys->pVTbl->Release(pISys);
    }

    return result;
}
