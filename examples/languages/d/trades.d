// Trade analytics. C++ builds the trades; D summarizes them.
import std.format;

struct Trade {
    string symbol;
    long price;     // in cents
    long size;
}

struct Stats {
    string symbol;
    long count;
    long volume;
    long notional;
    long high;
    long low;

    // volume-weighted average price, in cents
    long vwap() { return volume ? notional / volume : 0; }

    void add(Trade t) {
        if (count == 0 || t.price > high) high = t.price;
        if (count == 0 || t.price < low) low = t.price;
        ++count;
        volume += t.size;
        notional += t.price * t.size;
    }

    string line() {
        return format("%-5s trades=%d volume=%d vwap=%d.%02d range=%d..%d",
                      symbol, count, volume, vwap() / 100, vwap() % 100, low, high);
    }
}

// one entry per symbol, in the order first seen
Stats[] summarize(Trade[] trades) {
    Stats[] all;
    foreach (t; trades) {
        bool known = false;
        foreach (ref s; all)
            if (s.symbol == t.symbol) { s.add(t); known = true; break; }
        if (!known) {
            Stats s;
            s.symbol = t.symbol;
            s.add(t);
            all ~= s;
        }
    }
    return all;
}

// trades at least `factor` times the average size
Trade[] outliers(Trade[] trades, long factor) {
    long total = 0;
    foreach (t; trades) total += t.size;
    Trade[] found;
    foreach (t; trades)
        if (t.size * trades.length >= total * factor) found ~= t;
    return found;
}
