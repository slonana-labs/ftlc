#include <cstdio>
__import("guide_hc.hc");

int main() {
    guide_hc_main();                       // the top-level statements
    Order o;                               // a HolyC class
    o.price = 3, o.qty = 7;
    std::printf("from C++: %lld %lld\n", Notional(&o), Gcd(48, 18));
}
