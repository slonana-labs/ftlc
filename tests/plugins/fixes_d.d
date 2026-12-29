import std.stdio, std.format, std.conv, std.algorithm : max;

enum limit = 3;
int helper(int x) { return x + limit; }
struct S { int f() { return helper(1); } }
void reset(out int x) {}
void fill(int[] s) { foreach (ref v; s) v = 7; }
int calls;
int[] make() { ++calls; return [1, 2, 3]; }
int counter;
int next() { return ++counter; }

void run() {
    int[3] st = [1, 2, 3];
    int[] s = st[];
    s[0] = 99;
    writeln(st, " ", s);
    fill(st[]);
    writeln(st);
    auto copy = st;
    copy[1] = 0;
    writeln(st, copy);
    writeln(cast(int)~6, " ", ~cast(int) 0);
    int x = 5;
    reset(x);
    writeln(x);
    int[string] aa;
    aa["a"] = 1; aa["b"] = 2;
    foreach (ref v; aa) v *= 10;
    writeln(aa["a"] + aa["b"]);
    int[] a = [10, 20];
    int[] b = [0, 0, 0, 1];
    writeln(a[b[$ - 1]], " ", a[$ - 1], " ", a[0 .. $ - 1]);
    foreach (i; 0 .. a.length) a ~= cast(int) i;
    writeln(a);
    foreach (i; 0 .. 4) { writeln(i); i += 10; }
    foreach_reverse (i; 0 .. 3) write(i);
    writeln();
    writeln(make()[$ - 1], " ", calls);
    writeln([next(), next(), next()]);
    int y = 1, z;
    int c, d = 2, e;
    writeln(y, z, c, d, e);
    string longer;
    foreach (i; 0 .. 100) longer ~= "0123456789";
    writeln(format("%s", longer).length);
    writefln("%x %d %x %.2f", -1, ulong.max, cast(byte) -1, 3);
    writeln(max(-1, a.length));
    writeln(to!int("123") + to!long("-5"));
    int[] p = [1];
    int* first = &p[0];
    foreach (i; 0 .. 20) p ~= i;
    writeln(*first);
    auto h = "hi";
    h ~= " x";
    writeln(h.length, " ", h[0], h[$ - 1]);
    S obj;
    writeln(obj.f());
}
