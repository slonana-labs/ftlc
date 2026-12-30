import std.stdio, std.algorithm : min;
enum E { a = 5, b }
void sq(in int a, out int r) { r = a * a; }
void first(out E e) {}
enum base = (2 + 3);
enum twice = base * 2;
void run() {
    int[] s = [0];
    foreach (i; 0 .. 200000) { s = s[0 .. $ - 1]; s ~= i; }
    writeln(s);
    int[] q = [0, 1, 2];
    foreach (i; 0 .. 100000) { q = q[1 .. $]; q ~= i; }
    writeln(q);
    writeln([10, 20, 30][1]);
    writeln([1, 2, 3][1 .. 3]);
    writeln([[1, 2], [3]][1]);
    writeln(["a", "b"][1]);
    writeln(pick());
    int m = -1;
    writeln(min(m, 1u));
    int x = 7;
    sq(x, x);
    writeln(x);
    E e = E.b;
    first(e);
    writeln(e);
    writeln(twice);
}
int pick() { int i = 2; return [10, 20, 30][i]; }
