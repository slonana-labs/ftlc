#include <pthread.h>
int __register_atfork(void (*a)(void), void (*b)(void), void (*c)(void), void *d) { (void)d; return pthread_atfork(a, b, c); }
