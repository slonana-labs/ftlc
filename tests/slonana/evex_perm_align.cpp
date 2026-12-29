// EVEX forms OpenSSL's AVX-512 code uses: vpermd, valignd/q and vbroadcasti32x4, with masks and memory operands.
#include <cstdio>
#include <cstdint>
alignas(64) static uint32_t A[16], B[16], I[16] = {15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0};
alignas(64) static uint32_t out[16 * 20 + 64];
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
               "vpshufd $0x1b, %%zmm0, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 384(%0)\n\t"
               "movl $0x5a5a, %%eax\n\t"
               "kmovw %%eax, %%k1\n\t"
               "vpblendmq %%zmm1, %%zmm0, %%zmm3%{%%k1%}\n\t"
               "vmovdqu64 %%zmm3, 448(%0)\n\t"
               "vpbroadcastq 8(%2), %%zmm3%{%%k1%}%{z%}\n\t"
               "vmovdqu64 %%zmm3, 512(%0)\n\t"
               "vmovdqa64 %%xmm1, %%xmm4\n\t"
               "vpbroadcastd %%xmm4, %%zmm3%{%%k1%}%{z%}\n\t"
               "vmovdqu64 %%zmm3, 576(%0)\n\t"
               "movq $0x700000009, %%rax\n\t"
               "vpbroadcastq %%rax, %%ymm3\n\t"
               "vmovdqu64 %%zmm3, 640(%0)\n\t"
               "vpshufd $0x4e, 64(%1), %%ymm3\n\t"
               "vmovdqu64 %%zmm3, 704(%0)\n\t"
               "vextracti32x4 $2, %%zmm0, %%xmm3\n\t"
               "vmovdqu64 %%zmm3, 768(%0)\n\t"
               "vextracti32x4 $3, %%zmm1, 832(%0)\n\t"
               "vpermq $0x93, %%zmm0, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 896(%0)\n\t"
               "vpermq %%zmm0, %%zmm2, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 960(%0)\n\t"
               "vextracti64x4 $1, %%zmm0, %%ymm3\n\t"
               "vmovdqu64 %%zmm3, 1024(%0)\n\t"
               "vshufi32x4 $0x4e, %%zmm1, %%zmm0, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 1088(%0)\n\t"
               "vinserti64x4 $1, (%2), %%zmm0, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 1152(%0)\n\t"
               "vinserti32x4 $2, %%xmm1, %%zmm0, %%zmm3\n\t"
               "vmovdqu64 %%zmm3, 1216(%0)\n\t"
               "vzeroupper"
               :: "r"(out), "r"(A), "r"(B), "r"(I) : "memory", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "rax");
  for (int r = 0; r < 20; ++r) dump(out + 16 * r);
}
