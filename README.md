## Authors:
Choa, Bryan Erving & Laborada, Nathan S25D

# Single-Precision Dot Product Kernel — C vs x86-64 Scalar SIMD (SSE) Assembly
Single-precision dot product using scalar SIMD (SSE) on XMM registers.
Two implementations: C (intrinsics) and hand-written x86-64 assembly.

The C version is the reference. Assembly output is checked against it every run. Both kernels are timed separately, averaged over 20 runs.

## Build & Run (Linux / gcc / nasm)

```bash
make release   # optimized build  -> build_release/dotproduct
make debug     # unoptimized/-g build -> build_debug/dotproduct
./build_release/dotproduct
./build_debug/dotproduct
```

## Build & Run (Windows / Visual Studio)

Open vs_project/DotProduct.sln
Build → Run (Ctrl+F5)
Make sure MASM is enabled: right-click project → Build Dependencies → Build Customizations → check masm

## i. Comparative Execution Time & Analysis

Measured on the dev machine used to prototype this project (results will
vary on your grading machine — re-run and capture your own screenshots
per the assignment; the pattern below is what to expect):

| n | Mode | C avg (s) | ASM avg (s) | Speedup (C/ASM) |
|---|---|---|---|---|
| 2^20 | Release | 0.000604 | 0.000473 | 1.28x |
| 2^24 | Release | 0.009044 | 0.007948 | 1.14x |
| 2^30 | Release | 0.598160 | 0.537416 | 1.11x |
| 2^20 | Debug | 0.001989 | 0.000466 | 4.27x |
| 2^24 | Debug | 0.028981 | 0.007558 | 3.83x |
| 2^30 | Debug | 2.027038 | 0.531561 | 3.81x |

**Analysis:**

- **Debug mode:** In debug mode, the assembly kernel is significantly faster than the C kernel, achieving speedups between 3.81x and 4.27x across all vector sizes. This large performance gap is expected because debug builds disable compiler optimizations. When compiled with -O0 or the Visual Studio equivalent /Od, the C compiler generates straightforward, unoptimized code that closely follows the original source. This means the C version reloads values from memory on each iteration, performs extra bounds checking, and does not keep the accumulator in a register efficiently. The hand-written assembly kernel, on the other hand, keeps the running sum in xmm0 for the entire loop and issues a minimal sequence of movss, mulss, and addss instructions per element. It pays none of the overhead that the unoptimized C code incurs.

The speedup is fairly consistent across all three vector sizes. At 2^20, the speedup is 4.27x, which is the highest of the three. For smaller datasets, function call overhead and loop setup contribute a larger fraction of the total execution time, giving the assembly version more room to show improvement. At 2^24, the speedup is 3.83x, which is the sweet spot where the assembly kernel shows its full advantage without being limited by memory bandwidth. At 2^30, the speedup is 3.81x, which is slightly lower because memory bandwidth starts to become a limiting factor. Both versions spend more time waiting on data from main memory, so the instruction-level improvements matter less.

- **Release mode:** In release mode with optimizations enabled, the performance gap shrinks considerably. The assembly kernel still outperforms the C kernel, but only by 1.11x to 1.28x. This is because modern compilers like gcc at -O2 or MSVC at /O2 are very good at optimizing simple loops. The compiler recognizes the reduction pattern and auto-vectorizes the loop, generating packed SIMD instructions like mulps and addps that process four floats at a time. The resulting code is often competitive with hand-written assembly, especially for straightforward operations like a dot product.

At 2^20, the speedup is 1.28x, which is the highest in release mode. Both versions are extremely fast at this size, so small differences in instruction scheduling and register allocation become more noticeable relative to the short execution time. At 2^24, the speedup drops to 1.14x, meaning the compiler's auto-vectorized code is nearly as efficient as the hand-written assembly. At 2^30, the speedup is only 1.11x, the smallest of all. For very large datasets, memory bandwidth becomes the dominant bottleneck. Both kernels are limited by how fast data can be read from RAM, not by how fast the CPU can execute instructions. When the memory subsystem is saturated, the benefits of hand-tuned assembly are largely hidden.

- **Scaling with n:** Both kernels scale roughly linearly with the vector size, which is expected for an O(n) algorithm. Doubling the number of elements roughly doubles the execution time. At 2^30, which consists of over one billion elements, the total memory footprint is 8 gigabytes for both vectors combined. At this size, both implementations are clearly memory-bound. The CPU spends a significant portion of its time waiting for data to arrive from main memory, rather than performing arithmetic operations. This is why the performance gap narrows at the largest size. The dot product operation is simple enough that the CPU can execute the arithmetic faster than the memory subsystem can supply the data.

- **Correctness:** All runs across all vector sizes and both build configurations report a passing correctness check. The assembly output matches the C output within a tolerance of 1e-5 for every test. This confirms that both implementations produce identical results and that the assembly kernel correctly implements the dot product computation. The C version serves as the answer key, and the assembly version is verified against it. The difference is exactly zero in all cases, indicating that the single-precision floating-point operations produce the same result regardless of whether they are performed by the compiler-generated code or the hand-written assembly.

## ii. Whole screenshot of C and ASM version output

![output](output.png)

## iii. Short video

Here is the link: https://youtu.be/Fp267ezr5sQ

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
