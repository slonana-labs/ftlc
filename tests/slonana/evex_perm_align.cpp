// EVEX forms OpenSSL's AVX-512 code uses: vpermd, valignd/q and vbroadcasti32x4, with masks and memory operands.
#include <cstdio>
#include <cstdint>
alignas(64) static uint32_t A[16], B[16], I[16] = {15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0};
alignas(64) static uint32_t out[16 * 6 + 64];
static void dump(const uint32_t* p) { for (int i = 0; i < 16; ++i) printf("%u ", p[i]); printf("\n"); }
int main() {
  if (!__builtin_cpu_supports("avx512f") || !__builtin_cpu_supports("avx512vl")) { printf("skipped\n"); return 0; }
  for (int i = 0; i < 16; ++i) A[i] = 100 + i, B[i] = 200 + i;
  asm volatile("vmovdqa64 (%1), %%zmm0\n\t"
               "vmovdqa64 (%2), %%zmm1\n\t"
               "vmovdqa64 (%3), %%zmm2\n\t"
               "vpermd %%zmm0, %%zmm2, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, (%0)\n\t"
               "vpermd (%2), %%zmm2, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 64(%0)\n\t"
               "valignq $3, %%zmm1, %%zmm0, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 128(%0)\n\t"
               "valignd $5, 64(%1), %%zmm0, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 192(%0)\n\t"
               "vbroadcasti32x4 16(%2), %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 256(%0)\n\t"
               "vbroadcasti32x4 16(%1), %%ymm3\n\t"
               "vmovdqu64 %%zmm3, 320(%0)\n\t"
               "vzeroupper"
               :: "r"(out), "r"(A), "r"(B), "r"(I) : "memory", "xmm0", "xmm1", "xmm2", "xmm3");
  for (int r = 0; r < 6; ++r) dump(out + 16 * r);
}
