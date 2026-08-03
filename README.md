# LBYARCH_MP2
This project compares a vector dot product written in C against x86-64 assembly. The assembly kernel uses scalar SIMD registers to compute single-precision floating-point operations across large vector sizes. Both versions are timed and averaged over 20 runs to evaluate performance, using C to verify the correctness of the assembly output.
