// A class instantiated at a case label inside a function must not leave its constant temporaries to that function
// (the compiler crashed, or called a destructor on a null this).
#include <cstdio>
#include <variant>
#include <vector>
#include <string>
namespace {
template <class T> struct Tag {};
}
struct Block { std::vector<std::string> v; };
using Packet = std::variant<std::monostate, Block, int>;
template <class T, class V> struct Idx;
template <class T, class... Ts> struct Idx<T, std::variant<Ts...>> : std::integral_constant<size_t, std::variant<Tag<Ts>...>{Tag<T>{}}.index()> {};
struct Impl {
    int NextBlock(Packet packet) {
        switch (packet.index()) {
        case Idx<Block, decltype(packet)>(): return 1;
        case Idx<std::monostate, decltype(packet)>(): return 0;
        default: return 2;
        }
    }
};
int main() { Impl i; printf("%d %d %d\n", i.NextBlock(Block{}), i.NextBlock(Packet{}), i.NextBlock(Packet{7})); }
