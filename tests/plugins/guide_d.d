module guide_d;
import std.stdio;

struct Account {
    string owner;
    long balance;
    bool pay(ref Account to, long amount) {
        if (amount > balance) return false;
        balance -= amount;
        to.balance += amount;
        return true;
    }
}

enum Side { buy, sell }

long total(in long[] xs) {
    long sum = 0;
    foreach (x; xs) sum += x;
    return sum;
}

void report() {
    auto alice = Account("alice", 100);
    auto bob = Account("bob", 5);
    writeln(alice.pay(bob, 30), " ", alice.balance, " ", bob.balance);
    writeln(alice.pay(bob, 500), " ", alice.balance);

    long[] fills = [10, 20, 30, 40];
    long[] middle = fills[1 .. $ - 1];
    middle[0] = 25;                      // a slice shares the elements
    writeln(fills, " ", middle, " ", total(fills));

    int[string] seen;
    foreach (word; ["a", "b", "a", "a"]) seen[word]++;
    foreach (word, count; seen) write(word, "=", count, " ");
    writeln();

    writefln("%s %d | %-6s| %08.3f", Side.sell, Side.sell, "ftlc", 3.14159);
}
