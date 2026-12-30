// C++ sets up the board and runs the loop; HolyC computes and draws each generation.
#include <cstdio>
#include <utility>
__import("life.hc");

int main() {
    constexpr int w = 12, h = 8;
    unsigned char a[w * h] = {}, b[w * h] = {};
    const char* glider[] = {".#.", "..#", "###"};
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x) a[(y + 1) * w + x + 1] = glider[y][x] == '#';

    unsigned char *now = a, *next = b;
    for (int gen = 1; gen <= 8; ++gen) {
        long long alive = Step(now, next, w, h);
        std::swap(now, next);
        if (gen % 4) continue;
        std::printf("generation %d: %lld alive\n", gen, alive);
        std::fflush(stdout);
        Show(now, w, h);
        std::fflush(stdout);
    }
}
