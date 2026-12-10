/**
 * @file minitest.h
 * @brief Micro-framework de tests, sans dépendance (utilisable aussi depuis le C++).
 *
 *   TEST(nom) { CHECK(cond); CHECK_EQ_INT(a, b); CHECK_NEAR(a, b, eps); }
 *   int main(void) { RUN(nom); return minitest_report(); }
 *
 * SKIP("raison") en première ligne d'un test le marque comme « ignoré » :
 * c'est ainsi que sont signalés les tests des tickets pas encore faits.
 */
#ifndef SOUFFLE_MINITEST_H
#define SOUFFLE_MINITEST_H

#include <math.h>
#include <stdio.h>

static int minitest_failures = 0;
static int minitest_passed = 0;
static int minitest_skipped = 0;
static int minitest_current_failed = 0;
static int minitest_current_skipped = 0;

#define TEST(name) static void name(void)

#define RUN(name)                                                              \
    do {                                                                       \
        minitest_current_failed = 0;                                           \
        minitest_current_skipped = 0;                                          \
        name();                                                                \
        if (minitest_current_skipped) {                                        \
            minitest_skipped++;                                                \
        } else if (minitest_current_failed) {                                  \
            minitest_failures++;                                               \
            printf("  ✗ %s\n", #name);                                         \
        } else {                                                               \
            minitest_passed++;                                                 \
            printf("  ✓ %s\n", #name);                                         \
        }                                                                      \
    } while (0)

#define SKIP(reason)                                                           \
    do {                                                                       \
        printf("  - %s (ignoré : %s)\n", __func__, reason);                    \
        minitest_current_skipped = 1;                                          \
        return;                                                                \
    } while (0)

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            printf("    %s:%d : échec de « %s »\n", __FILE__, __LINE__, #cond);  \
            minitest_current_failed = 1;                                       \
        }                                                                      \
    } while (0)

#define CHECK_EQ_INT(a, b)                                                     \
    do {                                                                       \
        long long va_ = (long long)(a), vb_ = (long long)(b);                  \
        if (va_ != vb_) {                                                      \
            printf("    %s:%d : %s == %lld, attendu %lld\n", __FILE__, __LINE__, \
                   #a, va_, vb_);                                              \
            minitest_current_failed = 1;                                       \
        }                                                                      \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                  \
    do {                                                                       \
        double va_ = (double)(a), vb_ = (double)(b);                           \
        if (fabs(va_ - vb_) > (eps)) {                                         \
            printf("    %s:%d : %s == %g, attendu %g (± %g)\n", __FILE__,      \
                   __LINE__, #a, va_, vb_, (double)(eps));                     \
            minitest_current_failed = 1;                                       \
        }                                                                      \
    } while (0)

static int minitest_report(void)
{
    printf("\n%d réussi(s), %d échoué(s), %d ignoré(s)\n", minitest_passed,
           minitest_failures, minitest_skipped);
    return minitest_failures == 0 ? 0 : 1;
}

#endif /* SOUFFLE_MINITEST_H */
