// D finds the primes, HolyC adds their squares, Lisp reports. C++ converts between them.
__import("three_d.d");
__import("three_hc.hc");
__import("three_lisp.lisp");

int main() {
    auto primes = primesBelow(30);                              // D returns a slice
    long long sum = SumOfSquares(primes.begin(), primes.length());   // HolyC reads it in place
    __cl::V list;                                               // a Lisp list, built backwards
    for (auto i = primes.length(); i-- > 0;) list = __cl::cons(__cl::num(primes[i]), list);
    f_describe_2dsum({list, __cl::num(sum)});
}
