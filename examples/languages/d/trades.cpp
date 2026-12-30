// C++ parses the input; D does the analytics on the same structs.
#include <cstdio>
__import("trades.d");

int main() {
    const char* input[] = {"AAPL 19010 100", "MSFT 41550 50",   "AAPL 19025 200", "AAPL 18990 50",
                           "MSFT 41600 70",  "AAPL 19000 1500", "NVDA 13820 300"};
    __d::Array<Trade> trades;
    for (const char* line : input) {
        char symbol[8];
        long price, size;
        if (std::sscanf(line, "%7s %ld %ld", symbol, &price, &size) == 3) trades.push(Trade{symbol, price, size});
    }

    auto stats = summarize(trades);                          // a D array of D structs
    for (unsigned long i = 0; i < stats.length(); ++i) std::puts(stats[i].line().c_str());

    auto big = outliers(trades, 3);
    for (unsigned long i = 0; i < big.length(); ++i)
        std::printf("large: %s %ld x %ld\n", big[i].symbol.c_str(), big[i].size, big[i].price);
}
