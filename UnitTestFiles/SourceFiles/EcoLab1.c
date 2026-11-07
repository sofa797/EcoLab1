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
/* Lab 2: calculators (A, B, C, D, E), the interfaces of EcoLab1 and the component EcoLab2 */
#include "IEcoLab1.h"
#include "IEcoCalculatorX.h"
#include "IEcoCalculatorY.h"
#include "IdEcoCalculatorA.h"
#include "IdEcoCalculatorB.h"
#include "IdEcoCalculatorC.h"
#include "IdEcoCalculatorD.h"
#include "IdEcoCalculatorE.h"
#include "IEcoLab2.h"
#include "IdEcoLab2.h"

/* The test client may use libc (only the components themselves must not) */
#include <stdio.h>
#include <time.h>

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

/*  Лаб. 2: проверка включения и агрегирования калькуляторов            */

static void Check(const char* name, int ok) {
    g_total++;
    if (ok) g_passed++;
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
}

/* Вызывает QueryInterface через указатель на любой интерфейс */
static int16_t Qi(void* p, const UGUID* iid, void** out) {
    IEcoUnknown* pU = (IEcoUnknown*)p;
    return pU->pVTbl->QueryInterface(pU, iid, out);
}

/* Отпускает ссылку на интерфейс (Release). Для нулевого указателя ничего не делает,
 * поэтому её можно вызывать и без предварительной проверки */
static uint32_t Rel(void* p) {
    IEcoUnknown* pU = (IEcoUnknown*)p;
    return (p != 0) ? pU->pVTbl->Release(pU) : 0;
}

/* Проверяет, что решатель многочленов из лабы 1 по-прежнему работает после подключения
 * калькуляторов: для x^2 - 3x + 2 должно получиться два корня, 2 и 1 */
static int RootsOk(IEcoLab1* pIEcoLab1) {
    static const double c[] = { 1, -3, 2 };
    EcoComplexD r[ECO_POLY_MAX_DEGREE];
    uint32_t n = 0;
    int16_t res = pIEcoLab1->pVTbl->roots(pIEcoLab1, c, 3, r, &n);
    return res >= 0 && n == 2 &&
           ((TestAbs(r[0].re - 2.0) < 1e-9 && TestAbs(r[1].re - 1.0) < 1e-9) ||
            (TestAbs(r[0].re - 1.0) < 1e-9 && TestAbs(r[1].re - 2.0) < 1e-9));
}

/*
 * Проверка калькуляторов через уже полученный указатель на IEcoLab1
 * Сначала просим у него интерфейс сложения и вычитания (X) и вызываем обе операции
 * Затем просим у X интерфейс умножения и деления (Y) и вызываем эти операции
 * Так мы убеждаемся, что X и Y принадлежат одному объекту и доступны друг из друга
 * Возвращает 1, если все четыре результата верны, иначе 0
 */
static int Chain(IEcoLab1* pLab1) {
    IEcoCalculatorX* pX = 0;
    IEcoCalculatorY* pY = 0;
    int ok = 0;
    int16_t sum, dif, mul, quo;
    
    /* получаем интерфейс X (сложение, вычитание) */
    if (pLab1->pVTbl->QueryInterface(pLab1, &IID_IEcoCalculatorX, (void**)&pX) != 0 || pX == 0) return 0;
    /* вызываем сложение и вычитание */
    sum = pX->pVTbl->Addition(pX, 3, 5);
    dif = pX->pVTbl->Subtraction(pX, 9, 4);
    /* из X получаем интерфейс Y (умножение, деление) */
    if (pX->pVTbl->QueryInterface(pX, &IID_IEcoCalculatorY, (void**)&pY) == 0 && pY != 0) {
        /* вызываем деление и умножение */
        quo = pY->pVTbl->Division(pY, 42, 6);
        mul = pY->pVTbl->Multiplication(pY, 6, 7);
        printf("      Addition(3,5)=%d  Subtraction(9,4)=%d  Division(42,6)=%d  Multiplication(6,7)=%d\n",
               (int)sum, (int)dif, (int)quo, (int)mul);
        /* сравниваем с ожидаемыми значениями */
        ok = (sum == 8 && dif == 5 && quo == 7 && mul == 42);
        Rel(pY);
    }
    Rel(pX);
    return ok;
}

/* Через шину получаем EcoLab2, из него агрегированный Eco.Lab1,
 * а дальше проверяем калькуляторы X и Y и собственные методы EcoLab2 */
static void DemoLab2(IEcoInterfaceBus1* pIBus) {
    IEcoLab2* pLab2 = 0;
    IEcoLab1* pLab1 = 0;
    int32_t v = 0;
    static const int16_t c1[] = { 1, -6, 11, -6 };   /* коэффициенты многочлена x^3 - 6x^2 + 11x - 6 */

    printf("\nEcoLab2 (Fig.3): bus -> EcoLab2 -> EcoLab1 -> X -> Y\n");
    
    /* получаем компонент EcoLab2 с шины */
    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoLab2, 0, &IID_IEcoLab2, (void**)&pLab2);
    Check("1)  bus -> QueryComponent -> pLab2 (IEcoLab2)", pLab2 != 0);
    if (pLab2 == 0) return;
    /* 1a */ pLab2->pVTbl->QueryInterface(pLab2, &IID_IEcoLab1, (void**)&pLab1);
    Check("1a) pLab2 -> QueryInterface -> pLab1 (IEcoLab1, aggregated Eco.Lab1)", pLab1 != 0);
    if (pLab1 != 0) {
        Check("2-5) pLab1 -> pX (Addition, Subtraction) -> pX -> pY (Division, Multiplication)", Chain(pLab1));
        Check("    the solver of EcoLab1 works through the pointer obtained from EcoLab2", RootsOk(pLab1));
    }
    Check("    EcoLab2 own method: HornerInt (x^3-6x^2+11x-6 at x=4) = 6 (multiplication in D, addition in A)",
          pLab2->pVTbl->HornerInt(pLab2, c1, 4, 4, &v) == 0 && v == 6);
    Check("    EcoLab2 own method: CheckCalculators - A, D, C and the B, E of Eco.Lab1 give the same results",
          pLab2->pVTbl->CheckCalculators(pLab2, 7, 3) == 0);
    Rel(pLab1);
    Rel(pLab2);
}

/* Eco.Lab1 сам по себе, без EcoLab2. B агрегирован (интерфейс X клиент получает
 * напрямую из B), E включен (интерфейс Y Eco.Lab1 отдаёт сам и вызывает E внутри) */

static void DemoLab1(IEcoInterfaceBus1* pIBus) {
    IEcoLab1* pLab1 = 0;

    printf("\nEcoLab1 (Fig.2): B aggregated, E included \n");
    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoLab1, 0, &IID_IEcoLab1, (void**)&pLab1);
    Check("bus -> QueryComponent -> pLab1 (IEcoLab1)", pLab1 != 0);
    if (pLab1 == 0) return;
    Check("pLab1 -> pX (B) -> pY (E): Addition, Subtraction, Division, Multiplication", Chain(pLab1));
    Check("the solver of EcoLab1 works", RootsOk(pLab1));
    Rel(pLab1);
}

/* Проверяем каждый калькулятор по отдельности, получив его с шины:
 * какие операции он умеет и откуда у него берётся второй интерфейс (X или Y) */
static void DemoComponents(IEcoInterfaceBus1* pIBus) {
    IEcoCalculatorX* pX = 0;
    IEcoCalculatorY* pY = 0;

    printf("\nCalculators A, B, C, D, E on their own \n");

    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorA, 0, &IID_IEcoCalculatorX, (void**)&pX);
    Check("A: Addition(3,5) = 8, Subtraction(9,4) = 5; IEcoCalculatorY is not supported",
          pX != 0 && pX->pVTbl->Addition(pX, 3, 5) == 8 && pX->pVTbl->Subtraction(pX, 9, 4) == 5 &&
          Qi(pX, &IID_IEcoCalculatorY, (void**)&pY) != 0 && pY == 0);
    Rel(pX); pX = 0; pY = 0;

    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorB, 0, &IID_IEcoCalculatorX, (void**)&pX);
    Check("B: Addition(3,5) = 8, Subtraction(9,4) = 5 (B can be aggregated)",
          pX != 0 && pX->pVTbl->Addition(pX, 3, 5) == 8 && pX->pVTbl->Subtraction(pX, 9, 4) == 5);
    Rel(pX); pX = 0;

    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorC, 0, &IID_IEcoCalculatorX, (void**)&pX);
    Check("C: IEcoCalculatorX and, through it, IEcoCalculatorY (all four operations)",
          pX != 0 && pX->pVTbl->Addition(pX, 3, 5) == 8 &&
          Qi(pX, &IID_IEcoCalculatorY, (void**)&pY) == 0 && pY != 0 &&
          pY->pVTbl->Multiplication(pY, 6, 7) == 42 && pY->pVTbl->Division(pY, 42, 6) == 7);
    Rel(pY); Rel(pX); pX = 0; pY = 0;

    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorD, 0, &IID_IEcoCalculatorY, (void**)&pY);
    Check("D: Multiplication(6,7) = 42, Division(42,6) = 7; IEcoCalculatorX comes from the included A",
          pY != 0 && pY->pVTbl->Multiplication(pY, 6, 7) == 42 && pY->pVTbl->Division(pY, 42, 6) == 7 &&
          Qi(pY, &IID_IEcoCalculatorX, (void**)&pX) == 0 && pX != 0 && pX->pVTbl->Addition(pX, 3, 5) == 8);
    Rel(pX); Rel(pY); pX = 0; pY = 0;

    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoCalculatorE, 0, &IID_IEcoCalculatorY, (void**)&pY);
    Check("E: Multiplication(6,7) = 42, Division(42,6) = 7; IEcoCalculatorX comes from the aggregated B",
          pY != 0 && pY->pVTbl->Multiplication(pY, 6, 7) == 42 && pY->pVTbl->Division(pY, 42, 6) == 7 &&
          Qi(pY, &IID_IEcoCalculatorX, (void**)&pX) == 0 && pX != 0 && pX->pVTbl->Addition(pX, 3, 5) == 8);
    Rel(pX); Rel(pY);
}

/* Узнаёт текущее значение счётчика ссылок объекта: AddRef увеличивает его на 1,
 * Release уменьшает на 1 и возвращает значение, то есть исходное число */
static uint32_t RefCount(void* p) {
    IEcoUnknown* pU = (IEcoUnknown*)p;
    pU->pVTbl->AddRef(pU);
    return pU->pVTbl->Release(pU);
}

/* Проверяем свойства интерфейсов одного объекта: из любого указателя (IEcoLab2, IEcoLab1,
 * X, Y) можно получить любой другой - всего 4 указателя x 4 интерфейса = 16 проверок */
static void DemoProperties(IEcoInterfaceBus1* pIBus) {
    IEcoLab2* pLab2 = 0;
    void* p[4];
    const UGUID* id[4];
    void* t;
    void* u0 = 0;
    void* u;
    int i, j, ok = 1, same = 1;

    printf("\nProperties of the interfaces \n");

    id[0] = &IID_IEcoLab2; id[1] = &IID_IEcoLab1; id[2] = &IID_IEcoCalculatorX; id[3] = &IID_IEcoCalculatorY;
    pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoLab2, 0, &IID_IEcoLab2, (void**)&pLab2);
    p[0] = pLab2; p[1] = p[2] = p[3] = 0;
    if (pLab2 == 0) { Check("EcoLab2 is created", 0); return; }
    for (j = 1; j < 4; j++) {
        if (Qi(p[0], id[j], &p[j]) != 0 || p[j] == 0) ok = 0;
    }
    for (i = 0; i < 4 && ok; i++) {
        for (j = 0; j < 4; j++) {
            t = 0;
            if (Qi(p[i], id[j], &t) != 0 || t == 0) ok = 0;
            else { if (i == j && t != p[j]) same = 0; Rel(t); }
        }
    }
    Check("from each of IEcoLab2, IEcoLab1, IEcoCalculatorX, IEcoCalculatorY any other one is obtained (16 of 16)", ok);
    Check("QueryInterface to the own interface returns the same pointer", same);
    for (i = 0; i < 4 && ok; i++) {
        u = 0;
        Qi(p[i], &IID_IEcoUnknown, &u);
        if (i == 0) u0 = u; else { if (u != u0) same = 0; Rel(u); }
    }
    Check("IEcoUnknown obtained through any of them is the same pointer (one component)", same && u0 != 0);
    Rel(u0);
    /* идём по кругу IEcoLab2 -> X -> Y -> IEcoLab2: должны вернуться к самому первому указателю */
    t = 0;
    Check("IEcoLab2 -> IEcoCalculatorX -> IEcoCalculatorY -> IEcoLab2 returns the pointer we started from",
          Qi(p[3], &IID_IEcoLab2, &t) == 0 && t == p[0]);
    Rel(t);
    /* запрашиваем интерфейс, которого у компонента нет: должна вернуться ошибка и нулевой указатель */
    t = p[0];
    Check("an unsupported interface (the bus) gives an error code and a NULL pointer",
          Qi(p[3], &IID_IEcoInterfaceBus1, &t) != 0 && t == 0);
    /* у всего агрегата один общий счётчик ссылок (EcoLab2, агрегированный EcoLab1, B и E за
     * интерфейсами X и Y), поэтому через любой интерфейс его значение должно быть одинаковым */
    Check("AddRef/Release through IEcoLab2, IEcoLab1, IEcoCalculatorX and IEcoCalculatorY see one reference counter",
          RefCount(p[1]) == RefCount(p[0]) && RefCount(p[2]) == RefCount(p[0]) && RefCount(p[3]) == RefCount(p[0]));
    for (j = 3; j >= 0; j--) Rel(p[j]);
}

/* Проверяем утечки ссылок: после создания и освобождения любого компонента счётчики
 * системного интерфейса и шины должны вернуться к прежним значениям */
static void TestRefCounts(IEcoSystem1* pISys, IEcoInterfaceBus1* pIBus) {
    static const UGUID* cid[] = { &CID_EcoLab1, &CID_EcoLab2, &CID_EcoCalculatorA, &CID_EcoCalculatorB,
                                  &CID_EcoCalculatorC, &CID_EcoCalculatorD, &CID_EcoCalculatorE };
    static const char* nm[] = { "EcoLab1", "EcoLab2", "A", "B", "C", "D", "E" };
    void* p;
    uint32_t s0, b0;
    char name[96];
    int i, ok;

    printf("\nReference counters of the system interface and of the bus \n");
    for (i = 0; i < 7; i++) {
        s0 = RefCount(pISys);
        b0 = RefCount(pIBus);
        p = 0;
        ok = (pIBus->pVTbl->QueryComponent(pIBus, cid[i], 0, &IID_IEcoUnknown, &p) == 0 && p != 0);
        Rel(p);
        ok = ok && RefCount(pISys) == s0 && RefCount(pIBus) == b0;
        sprintf(name, "%s: create + release leaves the counters of the system and of the bus unchanged", nm[i]);
        Check(name, ok);
    }
}

#ifdef ECO_LIB
static void TestLab2All(IEcoSystem1* pISys, IEcoInterfaceBus1* pIBus) {
    DemoLab2(pIBus);
    DemoLab1(pIBus);
    DemoComponents(pIBus);
    DemoProperties(pIBus);
    TestRefCounts(pISys, pIBus);
}
#endif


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
    /* Lab 2: registration of the calculators A, B, C, D, E and of the component EcoLab2 */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorA, (IEcoUnknown*)GetIEcoComponentFactoryPtr_4828F6552E4540E78121EBD220DC360E);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorB, (IEcoUnknown*)GetIEcoComponentFactoryPtr_AE202E543CE54550899603BD70C62565);
    if (result != 0 ) {
        goto Release;
    }
    /* C has its own CID here (see the report): in the lessons it has the CID of A and replaces it */
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorC, (IEcoUnknown*)GetIEcoComponentFactoryPtr_A4D0E5C17B3F4E2A9C581F6B2D8E3A47);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorD, (IEcoUnknown*)GetIEcoComponentFactoryPtr_3A8E44677E82475CB4A3719ED8397E61);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoCalculatorE, (IEcoUnknown*)GetIEcoComponentFactoryPtr_872FEF1DE3314B87AD44D1E7C232C2F0);
    if (result != 0 ) {
        goto Release;
    }
    result = pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoLab2, (IEcoUnknown*)GetIEcoComponentFactoryPtr_2C8F6E4B1D934A57B0E65A7C93D1F482);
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
    /* Lab 2: inclusion / aggregation of the calculators, EcoLab2, properties of the interfaces */
#ifdef ECO_LIB
    /* the components of lab 2 are registered only in the static build */
    TestLab2All(pISys, pIBus);
#endif
    printf("\nTOTAL: %d of %d tests passed\n", g_passed, g_total);
    DumpCSV(pAlg, first, last);
    result = (g_passed == g_total) ? 0 : -1;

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

