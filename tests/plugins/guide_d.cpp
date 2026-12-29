#include <cstdio>
__import("guide_d.d");

int main() {
    report();                                       // a D function
    Account a{"carol", 50}, b{"dan", 0};            // a D struct
    a.pay(b, 20);
    std::printf("from C++: %lld %lld\n", a.balance, b.balance);
    __d::Array<long long> xs;                       // a D slice
    xs.push(1), xs.push(2);
    std::printf("total %lld\n", total(xs));
}
