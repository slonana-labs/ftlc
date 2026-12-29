/* stands in for the .init call in x86_64cpuid.s */
void OPENSSL_cpuid_setup(void);
__attribute__((constructor)) static void run_cpuid_setup(void) { OPENSSL_cpuid_setup(); }
