long[] primesBelow(long n) {
    long[] found;
    foreach (i; 2 .. n) {
        bool prime = true;
        foreach (p; found) if (i % p == 0) { prime = false; break; }
        if (prime) found ~= i;
    }
    return found;
}
