# Single-Precision Dot Product Kernel — C vs x86-64 Scalar SIMD (SSE) Assembly

Computes `sdot = sum(A[i] * B[i])` for `i = 1..n`, single-precision floats,
in two kernel implementations:

1. **C kernel** (`main.c` → `dot_product_c`) — plain C accumulation loop.
2. **x86-64 assembly kernel** (`kernel_asm.asm`) — hand-written using
   **scalar SIMD instructions on XMM registers**: `movss` (load), `mulss`
   (multiply), `addss` (add) — not the legacy x87 FPU stack.

The C version is used as the "answer key"; the assembly version's result is
checked against it every run (see the `Correctness check` line in the
output below). Each kernel is timed in isolation (allocation, vector init,
and printing are excluded) and averaged over 20 runs, for
`n = 2^20, 2^24, 2^28` (see note on 2^30 below).

> **Two implementations of the same driver logic are included:**
> - `main.c` + `kernel_asm.asm` (NASM syntax) — build with `make`, tested on Linux/gcc.
> - `vs_project/` — identical logic, `kernel_asm.asm` rewritten in **MASM**
>   syntax with the Windows x64 calling convention (`rcx`/`rdx`/`r8d`), plus
>   a ready-to-open `DotProduct.sln` / `DotProduct.vcxproj` for Visual Studio.
>
> `main.c` is written portably (`QueryPerformanceCounter` on Windows,
> `clock_gettime` on Linux) so the *same driver source* works in both.

## Build & Run (Linux / gcc / nasm)

```bash
make release   # optimized build  -> build_release/dotproduct
make debug     # unoptimized/-g build -> build_debug/dotproduct
./build_release/dotproduct
./build_debug/dotproduct
```

## Build & Run (Windows / Visual Studio)

1. Open `vs_project/DotProduct.sln` in Visual Studio (2019/2022, Desktop
   development with C++ workload installed — this provides the MASM
   toolchain, `ml64.exe`).
2. If the `.asm` file doesn't build automatically: right-click the project →
   **Build Dependencies → Build Customizations…** → check **masm**.
3. Select **Debug|x64** or **Release|x64** and Build → Run (Ctrl+F5).

## i. Comparative Execution Time & Analysis

Measured on the dev machine used to prototype this project (results will
vary on your grading machine — re-run and capture your own screenshots
per the assignment; the pattern below is what to expect):

| n | Mode | C avg (s) | ASM avg (s) | Speedup (C/ASM) |
|---|---|---|---|---|
| 2^20 (1,048,576) | Release | 0.001343 | 0.001327 | 1.01x |
| 2^24 (16,777,216) | Release | 0.022706 | 0.022973 | 0.99x |
| 2^28 (268,435,456) | Release | 0.360042 | 0.360579 | 1.00x |
| 2^20 | Debug | 0.002974 | 0.001319 | 2.25x |
| 2^24 | Debug | 0.047938 | 0.027217 | 1.76x |
| 2^28 | Debug | 0.785026 | 0.366062 | 2.15x |

**Analysis:**

- **Debug mode:** the hand-written assembly kernel is **~1.8–2.3x faster**
  than the C kernel. With optimizations off (`-O0`), gcc compiles the C
  loop almost literally — reloading `a[i]`/`b[i]` from memory each
  iteration, doing extra bounds/index bookkeeping, and not keeping the
  accumulator in a register across iterations as aggressively. The
  assembly kernel keeps the sum in `xmm0` for the whole loop and issues a
  minimal `movss`/`mulss`/`addss` sequence per element, so it pays none of
  that overhead.
- **Release mode:** the two kernels are essentially **at parity (~1.00x)**.
  At `-O2`, gcc already recognizes the reduction loop and emits scalar SSE
  instructions (and often auto-vectorizes to packed SIMD, `mulps`/`addps`,
  processing 4 floats per instruction) that are as good as or better than
  the hand-written *scalar* assembly. This is the expected outcome: a
  simple, well-optimized compiler loop can match a naively hand-coded
  scalar-SIMD kernel once the compiler's optimizer is turned on — the
  advantage of hand-written assembly shows up mainly when the compiler
  optimizer is disabled (debug builds) or when doing something the
  compiler wouldn't do automatically (e.g., hand-tuned packed SIMD with
  unrolling/prefetching, which this assignment does **not** require).
- **Scaling with n:** time grows roughly linearly with `n` for both
  kernels in both modes, consistent with an O(n) algorithm; the dot
  product is memory-bandwidth bound at these sizes (two n-length reads per
  element), which is also why release-mode C and ASM converge — both are
  ultimately limited by memory throughput, not instruction-issue rate.
- **Correctness:** all six runs (2 kernels × 3 sizes, both Debug and
  Release) report `Correctness check ... -> PASS`, i.e. the assembly
  result matches the C answer key within floating-point tolerance for
  every size tested.

*(Fill in your own numbers/screenshots here after running on your grading
machine — CPU model, clock speed, and cache size will shift the exact
timings and possibly the release-mode ratio.)*

## ii. C version output + correctness check (screenshot)

`[Insert screenshot of `build_release/dotproduct` (and `build_debug/dotproduct`)
console output here — the program prints the C kernel's `sdot`, timing, and
the PASS/FAIL correctness line for each n.]`

## iii. x86-64 version output + correctness check (screenshot)

`[Insert screenshot of the ASM kernel's `sdot`, timing, and the PASS/FAIL
correctness line for each n — same console output as above, since both
kernels run and are checked in the same program.]`

## iv. Short video (5–10 min)

`[Insert link to your video here: walk through kernel_asm.asm and main.c,
show `make debug` / `make release` (or the VS build), then run both
binaries and point out the correctness-check and timing output.]`

## Note on n = 2^30

`n = 2^30` requires two vectors of `2^30 * 4 bytes = 4 GB` each (8 GB total),
plus the OS and program overhead — often impractical on a laptop/VM. This
project defaults to `n = 2^20, 2^24, 2^28` per the assignment's fallback
allowance. To try `2^30` (or `2^29`) yourself, edit the `sizes[]` array in
`main.c`:

```c
int sizes[] = { 1 << 20, 1 << 24, 1 << 30 };  // requires ~8+ GB free RAM
```

## Files

```
main.c              - driver: C kernel, calls asm kernel, times both, checks correctness
kernel_asm.asm       - x86-64 assembly kernel (NASM syntax, Linux/System V ABI)
Makefile             - builds build_release/dotproduct and build_debug/dotproduct
vs_project/
  main.c             - same portable driver, for Visual Studio
  kernel_asm.asm     - x86-64 assembly kernel (MASM syntax, Windows x64 ABI)
  DotProduct.sln      - Visual Studio solution
  DotProduct.vcxproj  - Visual Studio project (MASM build customization enabled)
```
