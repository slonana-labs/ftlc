// Two files repeat a using-directive through different headers; the second file must still see it.
#include "using_across_files_u.h"
#include <cstdio>
namespace net { namespace gossip {
Hash U::h() { return Hash{7}; }
} }
int main() { printf("%d\n", net::gossip::U::h().v); }
