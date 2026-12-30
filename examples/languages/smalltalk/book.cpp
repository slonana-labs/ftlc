// C++ owns the order feed; Smalltalk does the matching.
#include <cstdio>
__import("book.st");

struct Feed { bool buy; long long id, price, size; };

int main() {
    book_main();                                             // defines the classes
    using namespace __st;
    V order = class_value(cls("Order"));
    V book = send(class_value(cls("Book")), "new", {});

    const Feed feed[] = {{false, 1, 105, 10}, {false, 2, 103, 5}, {false, 3, 103, 7}, {true, 4, 101, 8},
                         {true, 5, 103, 9},   {true, 6, 110, 20}, {false, 7, 100, 4}};
    long long done = 0;
    for (const Feed& f : feed) {
        V o = send(order, "id:price:size:", {num(f.id), num(f.price), num(f.size)});
        send(book, f.buy ? "buy:" : "sell:", {o});
        V fills = send(book, "fills", {});
        for (long long k = done + 1; k <= send(fills, "size", {}).i; ++k, ++done) {
            V fill = send(fills, "at:", {num(k)});
            std::printf("order %lld fills %lld @ %lld against order %lld\n", f.id, send(fill, "at:", {num(3)}).i,
                        send(fill, "at:", {num(2)}).i, send(fill, "at:", {num(1)}).i);
        }
    }
    std::printf("best bid %lld, best ask %lld\n", send(book, "bestBid", {}).i, send(book, "bestAsk", {}).i);
}
