#include <vector>
#include <cstdio>
static const unsigned char D[] = {1,2,3};
struct H { static const std::vector<unsigned char> M; };
const std::vector<unsigned char> H::M(D, D + sizeof(D));
namespace n { namespace { static const std::vector<unsigned char> W(D, D + sizeof(D)); } }
int main(){ const std::vector<unsigned char> L(D, D+3); static const std::vector<unsigned char> Q(D, D+3); printf("%zu %zu %zu %zu\n", H::M.size(), n::W.size(), L.size(), Q.size()); }
