/* Minimal test harness: CHECK() records failures, TEST_END() sets the exit code. */
#ifndef HOST_TEST_H
#define HOST_TEST_H
#include <stdio.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
static int t_fail = 0, t_count = 0;
#define CHECK(cond, ...) do { t_count++; if (!(cond)) { t_fail++; \
    printf("FAIL %s:%d: %s | ", __FILE__, __LINE__, #cond); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define CHECK_NEAR(a, b, tol, what) CHECK(fabs((double)(a) - (double)(b)) <= (tol), \
    "%s: got %.6g want %.6g tol %.3g", what, (double)(a), (double)(b), (double)(tol))
#define TEST_END() do { printf("%s: %d checks, %d failed\n", __FILE__, t_count, t_fail); return t_fail ? 1 : 0; } while (0)
#endif
