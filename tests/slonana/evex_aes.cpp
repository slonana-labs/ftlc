#include <cstdio>
__attribute__((noinline, target("vaes,avx512f"))) void enc(const unsigned char* k, unsigned char* s) {
  asm volatile("vmovdqu64 (%1), %%zmm1\n\tvmovdqu64 (%0), %%zmm2\n\tvaesenc %%zmm1, %%zmm2, %%zmm3\n\tvaesenclast %%zmm1, %%zmm3, %%zmm3\n\tvaesdec %%zmm1, %%zmm3, %%zmm4\n\tvaesdeclast %%zmm1, %%zmm4, %%zmm4\n\tvaesenc %%ymm1, %%ymm4, %%ymm5\n\tvaesenc 64(%1), %%zmm5, %%zmm20\n\tvmovdqu64 %%zmm20, (%0)\n\t" :: "r"(s), "r"(k) : "memory", "zmm1", "zmm2", "zmm3", "zmm4", "zmm5", "zmm20");
}
int main() { unsigned char k[128], s[64]; for (int i = 0; i < 128; ++i) k[i] = i * 7; for (int i = 0; i < 64; ++i) s[i] = i;
  if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("vaes")) { enc(k, s); for (int i = 0; i < 64; ++i) printf("%02x", s[i]); puts(""); } else puts("no avx512 here"); }
