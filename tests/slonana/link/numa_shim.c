#include <numa.h>
int numa_node_to_cpus_v2(int, struct bitmask *);
int numa_node_to_cpus_v2_int(int n, struct bitmask *m) { return numa_node_to_cpus(n, m); }
