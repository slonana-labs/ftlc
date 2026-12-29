#include <cstdio>
__import("guide_lisp.lisp");

int main() {
    guide_lisp_main();                         // top-level forms: here only definitions
    f_report({});                              // a Lisp function takes a list of values
    __cl::V r = f_fee({__cl::num(123456)});
    std::printf("from C++: %lld\n", __cl::integer(r));
}
