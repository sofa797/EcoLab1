/*
 * <character encoding>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </character encoding>
 *
 * <summary>
 *   IEcoPolyComplex - shared complex/polynomial types
 * </summary>
 *
 * <description>
 *   Complex numbers and polynomial limits shared between all root-finding
 *   components (Durand-Kerner, Aberth-Ehrlich, Laguerre).
 *   No libc functions are used; memory is stack-allocated only.
 * </description>
 *
 * <author>
 *   Copyright (c) 2026 . All rights reserved.
 * </author>
 */
#ifndef __I_ECOPOLY_COMPLEX_H__
#define __I_ECOPOLY_COMPLEX_H__

#include "IEcoBase1.h"

/* Maximum polynomial degree supported (stack-only, no malloc) */
#define ECO_POLY_MAX_DEGREE   32

/* Return codes */
#define ECO_POLY_OK            0
#define ECO_POLY_WARN_LOWACC   1
#define ECO_POLY_ERR_ARG      -1
#define ECO_POLY_ERR_ZERO     -2
#define ECO_POLY_ERR_DEGREE   -3
#define ECO_POLY_ERR_NOCONV   -4

typedef struct EcoComplexF { float        re; float        im; } EcoComplexF;
typedef struct EcoComplexD { double       re; double       im; } EcoComplexD;
typedef struct EcoComplexL { long double  re; long double  im; } EcoComplexL;

#endif /* __I_ECOPOLY_COMPLEX_H__ */
