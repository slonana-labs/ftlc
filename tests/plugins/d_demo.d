// D: slices, associative arrays, templates, structs, foreach forms and formatting.
module d_demo;
import std.stdio;
import std.conv : to;
import std.format;
import std.algorithm : max;

enum Color { red, green, blue }
enum limit = 5;

struct Vec2 {
    double x, y;
    this(double s) { x = s; y = s; }
    this(double a, double b) { x = a; y = b; }
    double dot(in Vec2 o) const { return x * o.x + y * o.y; }
}

struct Stack(T) {
    T[] items;
    void push(T v) { items ~= v; }
    T pop() {
        T v = items[$ - 1];
        items = items[0 .. $ - 1];
        return v;
    }
}

void main() {
    int[] a = [5, 3, 8, 1];
    int[] view = a[1 .. 3];
    view[0] = 30;
    writeln(a, " ", view, " ", a.length);
    a ~= 7;
    a ~= [9, 9];
    writeln(a, " last=", a[$ - 1], " mid=", a[1 .. $ - 1]);
    int sum = 0;
    foreach (x; a) sum += x;
    foreach (i; 0 .. limit) sum += i;
    foreach_reverse (i; 0 .. 3) write(i, " ");
    writeln("sum=", sum);
    foreach (ref x; a) x *= 2;
    foreach (i, x; a) if (i < 2) writefln("a[%d]=%d", i, x);

    int[string] ages;
    ages["bo"] = 30;
    ages["al"] = 41;
    ages["al"]++;
    writeln(ages.length, " ", ages["al"] + ages["bo"]);

    string s = "hello" ~ ", " ~ "world";
    s ~= "!";
    writeln(s, " ", s.length, " ", s[0 .. 5]);

    string[] words = ["a", "b"];
    writeln(words, " ", words ~ ["c"]);

    auto v = Vec2(3, 4);
    auto w = Vec2(2.0);
    writeln(v.dot(w), " ", cast(int) v.dot(v));
    writefln("%.3f|%5d|%-5s|%x|%s", v.x / 7, 42, "ab", 255, true);

    Stack!int st;
    st.push(1); st.push(2); st.push(3);
    writeln(st.pop(), st.pop(), " ", st.items);

    writeln(square(7), " ", square!double(1.5), " ", greet("d"), " ", greet("d", 3));
    Color c = Color.blue;
    writeln(c == Color.blue, " ", to!int("123") + 1, " ", to!string(2.5) ~ "x");
    writefln("%s-%s", 1, [1, 2]);
    writeln(max(3, 9), " ", fib(20));
    int[3] fixed = [1, 2, 3];
    auto copy = fixed;
    copy[0] = 100;
    writeln(fixed, copy, fixed.length);
    int zero, other; double[] none; Vec2* p;
    writeln(zero, other, none.length, " ", p == null ? 1 : 0);
    writeln(c, " ", [Color.red, Color.green]);
    writefln("%s %d", c, c);
    foreach (x; a) if (a.length < 9) a ~= x;
    writeln(a.length, " ", format(1, 2));
    assert(sum > 0, "sum");
}

T square(T)(T v) { return v * v; }
string format(int a, int b) { return "mine"; }
string greet(string who, int times = 1) {
    string r;
    foreach (i; 0 .. times) r ~= "hi " ~ who ~ ";";
    return r;
}
long fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
unittest { assert(false); }
