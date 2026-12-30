// C++ turns postfix text into Lisp lists; Lisp differentiates them.
#include <cctype>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>
__import("deriv.lisp");

__cl::V parse(const std::string& postfix) {
    std::vector<__cl::V> stack;
    std::istringstream words(postfix);
    for (std::string w; words >> w;) {
        if (w == "+" || w == "*") {
            __cl::V b = stack.back(); stack.pop_back();
            __cl::V a = stack.back(); stack.pop_back();
            stack.push_back(__cl::list_of({__cl::sym(w.c_str()), a, b}));
        } else if (std::isdigit((unsigned char)w[0])) {
            stack.push_back(__cl::num(std::atoll(w.c_str())));
        } else {
            for (char& c : w) c = (char)std::toupper((unsigned char)c);    // Lisp reads symbols in upper case
            stack.push_back(__cl::sym(w.c_str()));
        }
    }
    return stack.back();
}

int main() {
    deriv_main();
    for (const char* text : {"x 3 +", "x x *", "3 x * x * 5 +", "a x * b +"}) f_show_2dderivative({parse(text)});
}
