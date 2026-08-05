/* Choa, Bryan Erving & Laborada, Nathan S25D */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#if defined(_WIN32)
    #include <windows.h>
#else
    #include <time.h>
#endif

/* ---------- Kernel 1: C version ---------- */
float dot_product_c(const float *a, const float *b, int n)
{
    float sdot = 0.0f;
    for (int i = 0; i < n; i++) {
        sdot += a[i] * b[i];
    }
    return sdot;
}

/* ---------- Kernel 2: x86-64 assembly version (kernel_asm.asm) ---------- */
extern float dot_product_asm(const float *a, const float *b, int n);

/* ---------- helpers ---------- */
#if defined(_WIN32)
static double now_seconds(void)
{
    static LARGE_INTEGER freq;
    static int have_freq = 0;
    LARGE_INTEGER counter;
    if (!have_freq) {
        QueryPerformanceFrequency(&freq);
        have_freq = 1;
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
}
#else
static double now_seconds(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}
#endif

static void init_vectors(float *a, float *b, int n)
{
    for (int i = 0; i < n; i++) {
        a[i] = (float)(rand() % 1000) / 100.0f;
        b[i] = (float)(rand() % 1000) / 100.0f;
    }
}

#define NUM_RUNS 20

static void run_size(int n)
{
    printf("\n================  n = %d (2^%d)  ================\n",
           n, (int)round(log2((double)n)));

    float *A = (float *)malloc((size_t)n * sizeof(float));
    float *B = (float *)malloc((size_t)n * sizeof(float));
    if (!A || !B) {
        fprintf(stderr, "Allocation failed for n=%d\n", n);
        free(A); free(B);
        return;
    }

    srand(42);
    init_vectors(A, B, n);

    /* ---------------- C kernel timing ---------------- */
    double c_total = 0.0;
    float  sdot_c  = 0.0f;
    for (int run = 0; run < NUM_RUNS; run++) {
        double t0 = now_seconds();
        sdot_c = dot_product_c(A, B, n);
        double t1 = now_seconds();
        c_total += (t1 - t0);
    }
    double c_avg = c_total / NUM_RUNS;

    /* ---------------- x86-64 asm kernel timing ---------------- */
    double asm_total = 0.0;
    float  sdot_asm  = 0.0f;
    for (int run = 0; run < NUM_RUNS; run++) {
        double t0 = now_seconds();
        sdot_asm = dot_product_asm(A, B, n);
        double t1 = now_seconds();
        asm_total += (t1 - t0);
    }
    double asm_avg = asm_total / NUM_RUNS;

    /* ---------------- correctness check ---------------- */
    float diff = fabsf(sdot_c - sdot_asm);
    float rel_tol = fabsf(sdot_c) * 1e-3f + 1e-3f; 
    int correct = diff <= rel_tol;

    printf("C   kernel : sdot = %f   avg time = %.6f sec (over %d runs)\n",
           sdot_c, c_avg, NUM_RUNS);
    printf("ASM kernel : sdot = %f   avg time = %.6f sec (over %d runs)\n",
           sdot_asm, asm_avg, NUM_RUNS);
    printf("Correctness check (ASM vs C answer key): |diff| = %g  -> %s\n",
           diff, correct ? "PASS" : "FAIL");
    printf("Speedup (C_time / ASM_time) = %.3fx\n", c_avg / asm_avg);

    free(A);
    free(B);
}

int main(void)
{
    printf("Single-Precision Dot Product Kernel Benchmark\n");
    printf("C kernel vs x86-64 scalar-SIMD (SSE) assembly kernel\n");
    printf("Each size run %d times; kernel-only time reported.\n", NUM_RUNS);

    int sizes[] = {
        1 << 20,
        1 << 24,
        1 << 30    

    };
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);

    for (int i = 0; i < num_sizes; i++) {
        run_size(sizes[i]);
    }

    return 0;
}
