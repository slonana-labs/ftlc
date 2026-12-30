# Plugins

A plugin adds to the language. It runs inside the compiler while your program builds: it reads a data file,
a SQL schema or a pattern and turns it into C++ that the compiler checks against your types. Its errors are
FTLC errors, at the line and column of the file they are about. It costs nothing at run time.

Use one where a program would otherwise parse, interpret or look something up at run time: the work moves into
the build, and what is left goes through the same optimizer as the rest of your code. A plugin can add a literal
(``re`[a-z]+` ``), load a file as typed constants (`__load("config.toml")`), import a file as code
(`__import("schema.sql")`) or act on an attribute (`[[soa::layout]]`).

The `ftlc` you install has no plugins. `plugins/` in this repository has six: data, sql,
regex, si, soa and layout. Plugins are experimental: how they are written may change between releases.

## Build a compiler with plugins

With an installed `ftlc`:

```sh
sh plugins/build.sh
```

It writes `ftlc-plugins` in the top directory of this repository and lists the plugins in it. `ftlc-plugins`
is used like `ftlc`, and is as fast. The first run builds it twice: the first build records the precompiled
runtime code that the second one carries, as in [build from source](build.md). Set `FTLC` to build with an
`ftlc` that is not on the `PATH`.

`plugins/ftlc_plugins.inc` lists the plugins to build in. The script writes it with all thirteen (dlang, holyc, lisp, prolog, smalltalk, json, csv,
toml, sql, re, si, soa, layout) when it is missing: leave some out, or add your own, and run the script again.

## D, HolyC, Common Lisp, Prolog and Smalltalk (experimental)

Complete programs where C++ calls each language: [examples/languages](../examples/languages/README.md).

**Experimental.** These translators are new, and reviews have found programs that built and gave wrong results.
Do not rely on them for anything that matters; check the output against the real language.

`__import` of a `.d`, `.hc`, `.lisp`, `.pl` or `.st` file translates it to C++ while
compiling. `main` of a D file is called `file_main()`; in the other languages `file_main()` runs the top-level
statements (Prolog: loads the clauses and runs the directives). Each covers a **subset** of its language. These
are not the real compilers or interpreters,
and code they accept may still differ in the cases below. Examples: `tests/plugins/*_demo.*`; run all with
`sh tests/plugins/run.sh ./ftlc-plugins <dir>`.

**D.** Structs, templates, `enum`, `alias`, slices, `~` and `~=`, `int[string]` maps, `foreach`, `ref`, `out`,
`in` parameters, `writeln`, `writef`, `format`, `to`, `assert`. No classes, exceptions, delegates, mixins,
`version`, `scope`, UFCS, ranges, `std.algorithm`, the `in` operator, `^^` or slice assignment. `import` lines are ignored.
Differences: a map iterates in key order; arguments of your own functions are not evaluated strictly left to
right; signed overflow is undefined; `float` starts at 0, not NaN; an array you append to keeps sharing with its
copies where D might move it; a map that was never written is shared when passed around; `%.2s` of a number and
widths on arrays format differently; reading a missing map key adds it instead
of stopping.

**HolyC.** Top-level code, string and char printing, calls without parentheses, `class`, `union`, postfix
casts, `Print`. No `asm`, exceptions, `lock`, `` ` ``, preprocessor or chained comparisons, and no mix of
operators that HolyC orders differently from C without parentheses. Arithmetic on narrow types follows
C++, not HolyC's 64-bit rule. There is no TempleOS library.

**Prolog.** Clauses, directives and `:- initialization`, backtracking, cut, `->`, `\+`, `catch`/`throw`,
`findall`, `assert`/`retract`, `format`, operators, and a small library (lists, `between`, `maplist`, `foldl`).
The source is read while compiling, so syntax errors and calls to unknown predicates fail the build. No modules,
`op/3`, grammar rules, `bagof`/`setof`, streams, big integers or garbage collector: a very long deterministic
recursion stops with "out of memory". Differences: variable names print differently, `'[]'` and `[]` are the
same atom, `retract` removes the first match only, and a failing directive or uncaught error stops the program
or warns on stderr in fewer words.

**Smalltalk.** Classes with inheritance, instance variables and class methods, blocks, non-local return,
cascades, `printOn:`, `on:do:`, `ensure:`, and `Array`, `OrderedCollection`, `SortedCollection`, `Set`,
`Dictionary`, `Interval`, `String` and `Transcript`. A message that nothing answers fails the build. No fractions
(an inexact `/` stops), large integers, class variables, streams on collections, or extending built-in classes.
Differences: `Dictionary` and `Set` iterate in another order than `gst`, an uncaught error ends the program
(`gst` prints a trace and continues), and an error object answers only `messageText` and `return:`. As in
`gst`, closures made inside `to:do:` share the loop variable.

**Common Lisp.** `defun` with `&optional` and `&rest`, `defvar`, closures, `let`, `setf`, `if`, `cond`, `case`,
`do`, `dotimes`, `dolist`, arrays (`make-array`, `aref`), single floats, simple
`loop`, lists, hash tables, `format` with `~a ~s ~d ~%`. No macros, packages, CLOS, conditions, multiple
values, characters or keyword arguments (only `:initial-value` and `:initial-element`). Integers are 64-bit (literals up to 18 digits) and stop with an error on
overflow; there are no
bignums or ratios. Memory is reference counted: a cycle leaks, and a very long list can overflow the stack
when freed.

### Calling rules

| | D | HolyC | Common Lisp |
|---|---|---|---|
| Import | `__import("x.d")` | `__import("x.hc")` | `__import("x.lisp")` |
| Runs the file | `x_main()` is D's `main` | `x_main()` runs the top-level statements | `x_main()` runs the top-level forms |
| A function from C++ | by its name | by its name | `f_name({args})`; other characters become `_` and two hex digits, so `make-account` is `f_make_2daccount` |
| Values | `long` is `long long`, `string` is `std::string`, `T[]` is `__d::Array<T>` | `I64` is `long long`, a class is a struct | `__cl::V`; `__cl::num(5)` makes one, `__cl::integer(v)` reads one |

Globals in HolyC and Lisp get their values when `x_main()` runs, so call it before the functions that read them.
After `x_main()`, C++ can query Prolog with `__pl::query` and send Smalltalk messages with `__st::send`.

Build once, then compile any file with it:

```sh
sh plugins/build.sh                       # writes ./ftlc-plugins
./ftlc-plugins app.cpp -o app && ./app    # app.cpp contains the __import
```

### D example

`guide_d.d`:

```d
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
```

The C++ file that uses it, `guide_d.cpp`:

```cpp
#include <cstdio>
__import("guide_d.d");

int main() {
    report();                                       // a D function
    Account a{"carol", 50}, b{"dan", 0};            // a D struct
    a.pay(b, 20);
    std::printf("from C++: %lld %lld\n", a.balance, b.balance);
    __d::Array<long long> xs;                       // a D slice
    xs.push(1), xs.push(2);
    std::printf("total %lld\n", total(xs));
}
```

Output:

```text
true 70 35
false 70
[10, 25, 30, 40] [25, 30] 105
a=3 b=1 
sell 1 | ftlc  | 0003.142
from C++: 30 20
total 3
```

### HolyC example

`guide_hc.hc`:

```c
class Order
{
  I64 price, qty;
};

I64 Notional(Order *o)
{
  return o->price * o->qty;
}

U0 Line()
{
  "----\n";
}

I64 Gcd(I64 a, I64 b)
{
  while (b) {
    I64 t = a % b;
    a = b;
    b = t;
  }
  return a;
}

// everything outside a function runs when guide_hc_main() is called
Order o;
o.price = 25;
o.qty = 4;
Line;                          // a call without parentheses
"notional=%d\n", Notional(&o); // a bare string prints
"gcd=%d hex=%x\n", Gcd(1071, 462), 255;
F64 ratio = 7.0 / 3;
"ratio=%.3f whole=%d\n", ratio, ratio(I64); // postfix cast
'ok';
'\n';
Line;
```

The C++ file that uses it, `guide_hc.cpp`:

```cpp
#include <cstdio>
__import("guide_hc.hc");

int main() {
    guide_hc_main();                       // the top-level statements
    Order o;                               // a HolyC class
    o.price = 3, o.qty = 7;
    std::printf("from C++: %lld %lld\n", Notional(&o), Gcd(48, 18));
}
```

Output:

```text
----
notional=100
gcd=21 hex=ff
ratio=2.333 whole=2
ok
----
from C++: 21 6
```

### Common Lisp example

`guide_lisp.lisp`:

```lisp
(defparameter *fee-bps* 30)

(defun fee (amount)
  (floor (* amount *fee-bps*) 10000))

(defun make-account (balance)
  ;; returns a closure: (funcall acct (quote deposit) 5)
  (lambda (op &rest args)
    (cond ((eq op 'deposit) (incf balance (first args)))
          ((eq op 'withdraw) (if (> (first args) balance)
                                 'insufficient
                                 (decf balance (first args))))
          (t balance))))

(defun report ()
  (let ((acct (make-account 1000)))
    (format t "~a ~a ~a~%" (funcall acct 'deposit 500) (funcall acct 'withdraw 9999) (funcall acct 'balance)))
  (let* ((amounts (list 10000 250000 999))
         (fees (mapcar #'fee amounts)))
    (format t "fees ~a total ~a~%" fees (reduce #'+ fees)))
  (let ((counts (make-hash-table)))
    (dolist (w '(a b a a))
      (incf (gethash w counts 0)))
    (format t "a=~a b=~a~%" (gethash 'a counts) (gethash 'b counts)))
  (format t "~a~%" (loop for i from 1 to 10 when (evenp i) collect (* i i))))
```

The C++ file that uses it, `guide_lisp.cpp`:

```cpp
#include <cstdio>
__import("guide_lisp.lisp");

int main() {
    guide_lisp_main();                         // top-level forms: here only definitions
    f_report({});                              // a Lisp function takes a list of values
    __cl::V r = f_fee({__cl::num(123456)});
    std::printf("from C++: %lld\n", __cl::integer(r));
}
```

Output:

```text
1500 INSUFFICIENT 1500
fees (30 750 2) total 782
a=3 b=1
(4 16 36 64 100)
from C++: 370
```

### Prolog example

`guide_pl.pl`:

```prolog
% who can reach whom, and by which route
edge(home, station, 4).
edge(home, park, 2).
edge(park, station, 1).
edge(station, office, 5).
edge(park, office, 9).

route(From, To, Route, Cost) :- walk(From, To, [From], Rev, Cost), reverse(Rev, Route).

walk(To, To, Seen, Seen, 0).
walk(From, To, Seen, Route, Cost) :-
    edge(From, Next, C),
    \+ member(Next, Seen),
    walk(Next, To, [Next|Seen], Route, Rest),
    Cost is C + Rest.

cheapest(From, To) :-
    findall(C-R, route(From, To, R, C), All),
    msort(All, [Cost-Route|_]),
    format("~w -> ~w: ~w, cost ~d~n", [From, To, Route, Cost]).

:- cheapest(home, office).
:- forall(route(home, office, R, C), (write(C-R), nl)).
```

The C++ file that uses it:

```cpp
__import("guide_pl.pl");
int main() { guide_pl_main(); }
```

It prints what SWI-Prolog prints:

```
home -> office: [home,park,station,office], cost 8
9-[home,station,office]
8-[home,park,station,office]
11-[home,park,office]
```

### Smalltalk example

The syntax is GNU Smalltalk's bracket form. `guide_st.st`:

```smalltalk
"a bank of accounts: classes, inheritance and blocks"
Object subclass: Account [
    | balance |
    Account class >> new [ ^super new init ]
    init [ balance := 0 ]
    balance [ ^balance ]
    deposit: amount [ balance := balance + amount ]
    withdraw: amount [
        amount > balance ifTrue: [ ^self error: 'not enough money' ].
        balance := balance - amount
    ]
    printOn: aStream [ aStream nextPutAll: 'balance '; print: balance ]
]
Account subclass: Savings [
    addInterest [ self deposit: balance // 20 ]
]
| accounts |
accounts := OrderedCollection new.
accounts add: (Account new deposit: 100; yourself).
accounts add: (Savings new deposit: 1000; yourself).
accounts do: [ :each | each printNl ].
(accounts at: 2) addInterest.
(accounts inject: 0 into: [ :sum :each | sum + each balance ]) printNl.
([ (accounts at: 1) withdraw: 500 ] on: Error do: [ :e | e messageText ]) displayNl.
((accounts collect: [ :each | each balance ]) asSortedCollection: [ :a :b | a > b ]) printNl.
```

```cpp
__import("guide_st.st");
int main() { guide_st_main(); }
```

It prints what `gst` prints:

```
balance 100
balance 1000
1150
not enough money
SortedCollection (1050 100 )
```


### Three languages in one program

`three_d.d`:

```d
long[] primesBelow(long n) {
    long[] found;
    foreach (i; 2 .. n) {
        bool prime = true;
        foreach (p; found) if (i % p == 0) { prime = false; break; }
        if (prime) found ~= i;
    }
    return found;
}
```

`three_hc.hc`:

```c
I64 SumOfSquares(I64 *xs, I64 n)
{
  I64 i, sum = 0;
  for (i = 0; i < n; i++)
    sum += xs[i] * xs[i];
  return sum;
}
```

`three_lisp.lisp`:

```lisp
(defun describe-sum (primes sum)
  (format t "primes ~a~%sum of squares ~a, ~a~%" primes sum (if (evenp sum) "even" "odd")))
```

`three.cpp`:

```cpp
// D finds the primes, HolyC adds their squares, Lisp reports. C++ converts between them.
__import("three_d.d");
__import("three_hc.hc");
__import("three_lisp.lisp");

int main() {
    auto primes = primesBelow(30);                              // D returns a slice
    long long sum = SumOfSquares(primes.begin(), primes.length());   // HolyC reads it in place
    __cl::V list;                                               // a Lisp list, built backwards
    for (auto i = primes.length(); i-- > 0;) list = __cl::cons(__cl::num(primes[i]), list);
    f_describe_2dsum({list, __cl::num(sum)});
}
```

Output:

```text
primes (2 3 5 7 11 13 17 19 23 29)
sum of squares 2397, odd
```

### All of D

The D plugin is a subset. For the whole language, build with `ldc2` instead. **This does not use ftlc:** ftlc
links only what it compiles, so it cannot take `ldc2`'s objects. Compile the C++ with `g++` and let `ldc2` link.

```d
// m.d
import std.algorithm, std.range, std.stdio;
extern(C++) long sum_squares(long n) { return iota(1, n + 1).map!(x => x * x).sum; }
```

```cpp
// app.cpp
#include <cstdio>
long sum_squares(long n);                       // extern(C++) in m.d
extern "C" int rt_init(); extern "C" int rt_term();   // start and stop the D runtime
int main() {
    rt_init();
    std::printf("%ld\n", sum_squares(10));      // 385
    std::fflush(stdout);
    rt_term();
}
```

```sh
ldc2 -c -O2 m.d -of=m.o
g++ -std=c++20 -O2 -c app.cpp -o app.o
ldc2 app.o m.o -of=app -L-lstdc++ && ./app
```

`ldc2 -HC -HCf=m.h m.d` writes the C++ declarations for you.

### When something is not supported

The build stops at the line in your source file. For `if (5 < i < 10)` in `range.hc`:

```text
range.hc:2:11: error: HolyC chained comparisons are not supported: write a && b
  2 │ if (5 < i < 10) "in range\n";
    │           ^
    note: in expansion of provider from plugin holyc
  1 │ __import("range.hc");
    │          ----------

1 error
```

To see the C++ a file turns into, compile with `--plugin-trace`. The examples above are in `tests/plugins/`
and run with the other plugin tests.

## data: JSON, CSV and TOML

`__load("file")` fills a variable from a data file while compiling. The file is found like `#include "file"`
and checked against the variable's type. The result is constant data, usable in `constexpr` code.

```cpp
struct Limits { int max_items; };
struct Config { std::string_view name; int port; Limits limits; };
constexpr Config config = __load("example.toml");
static_assert(config.port == 8080);
```

Keys fill fields of the same name; a key without a field of that name is an error. Arrays fill `T[]`,
`std::array` or `std::span`; a missing key or `null` fills a `std::optional`; `auto` takes the type from the
file. In a header, write `inline constexpr`, or each `.cpp` file gets its own copy. JSON follows RFC 8259 strictly, CSV RFC 4180 (a first row of field names is a
header; lines end with LF or CRLF; blank lines are skipped), TOML 1.0. Run the example:
`./ftlc-plugins plugins/data/example.cpp -o example && ./example`

## sql: tables as structs

`__import("schema.sql")` turns each `CREATE TABLE` into a struct with one field per column, typed by SQLite's
rules: `INTEGER` is `long long`, `TEXT` is `std::string`, `REAL` is `double`, `BLOB` is
`std::vector<unsigned char>`. Some types go by their name instead: `BOOLEAN` is `bool`; `DATE`, `DATETIME`,
`TIMESTAMP`, `JSON` and `UUID` are `std::string`; `NUMERIC` and `DECIMAL` are `double`. A column that can be NULL
is a `std::optional`; a primary key counts as NOT NULL. `sql_create` holds the statement. The structs are plain
data; the plugin does not connect to a database.

```cpp
__import("example.sql");  // CREATE TABLE users (id INTEGER PRIMARY KEY, name TEXT NOT NULL, email TEXT);
users u{1, "Ada", std::nullopt};
```

The output of `sqlite3`'s `.schema` and `.dump` can be imported as it is: views, triggers, indexes, other
statements and SQLite's own `sqlite_` tables are skipped. Run the example:
`./ftlc-plugins plugins/sql/example.cpp -o example && ./example`

## regex: patterns compiled while building

``re`pattern` `` becomes a matcher at compile time, and a bad pattern is a build error. The syntax is
ECMAScript's, on bytes, without backreferences, lookaround or `\b`. One search takes time linear in the
text. `find_all` and `count` run one search per match, so a pattern such as `a.*b|a` can take time that grows
with the square of a long line.

```cpp
bool ok = re`\d+(\.\d+)?`.match("3.14");
for (re::Found f : re`[a-z]+`.find_all(text)) n += f.text.size();  // also search, count, match_groups
```

Run the example: `./ftlc-plugins plugins/regex/example.cpp -o example && ./example`

## si: units in the type

``si`9.81 m/s^2` `` is a quantity: a `double` in SI base units whose type holds the unit, so adding meters to
seconds or passing a speed where a length is expected is a build error. `*` and `/` combine units
(`si::Length / si::Time` is `si::Velocity`); a quantity without units, such as meters over meters, is a plain
`double`. ``${x}`` puts a value in: ``si`${grams} g` ``. A literal without a number is one of its unit, which
`in` converts to.

```cpp
si::Velocity v = si`${km} km` / si`2 h`;
double kmh = v.in(si`km/h`);
auto bad = si`3 km` + si`2 s`;  // error: units do not match: length (m) and time (s)
```

Units: m, g, s, A, K, mol, Hz, N, Pa, J, W, C, V, F, ohm, H, T, Wh, eV, L, bar, t, and with SI prefixes from
`p` to `T` (`u` or `µ` for micro); min, h, day, in, ft, mi, nmi, kn, lb, psi, atm and rad take no prefix. A unit is
written as in `kg*m/s^2`, `kg m s^-2`, `J/(mol K)` or `m2`. `si::Length`, `si::Mass`, `si::Energy` and other aliases
name common units. Run the example: `./ftlc-plugins plugins/si/example.cpp -o example && ./example`

## soa: a struct stored as one array per field

`[[soa::layout]]` on a struct gives it `soa::Vector<T>`, a vector that keeps each field in an array of its own,
each starting a cache line. A loop that reads two fields of a million rows then reads only those two arrays,
and the compiler can vectorize it.

```cpp
struct [[soa::layout]] Particle { float x, y, vx, vy; int id; };
soa::Vector<Particle> ps;
ps.push_back({0, 0, 1, 2, 7});
for (float& x : ps.x()) x += 1;  // ps.x() is a std::span<float>
ps[0].id = 8;                    // a row reads and writes like the struct
```

`soa::Vector` has `push_back`, `pop_back`, `resize`, `reserve`, `clear`, `size`, `capacity`, `empty`,
`swap_remove` (removes a row in constant time, the last row taking its place) and a `std::span` per field; a
`const` vector gives spans of `const` and rows by value. Fields must be trivially copyable: not a
`std::string` (store an index or a view), a reference, a const field, a bit-field or a C array (use
`std::array`); the struct has no base classes. Run the example:
`./ftlc-plugins plugins/soa/example.cpp -o example && ./example`

## layout: rules for how a struct lies in memory

The attributes state what a struct's layout must be, and the build fails when it is not, with the order of
fields that would meet the rule.

```cpp
struct [[layout::tight]] Order { double price; long id; int quantity; char side; };  // error: 3 bytes of padding
struct [[layout::fits(64)]] Node { Node* children[5]; unsigned keys[4]; };          // at most 64 bytes
struct alignas(64) Ring {
    alignas(64) [[layout::alone]] std::atomic<long> head;  // no other field on its cache line
    alignas(64) [[layout::alone]] std::atomic<long> tail;
};
struct [[layout::show]] Trade { char side; double price; bool open; };              // only drawn
```

The rules are checked over the whole program, when it links (with `-c`, at the final link). Every struct
with one of these is drawn in `layout.svg`: one row per cache line, a box per field, padding
hatched. Like every file a plugin writes, it goes in `<output>.out/` (`example.out/layout.svg` for
`-o example`), or in the directory `--plugin-out` names. Run the example:
`./ftlc-plugins plugins/layout/example.cpp -o example && ./example`

## Write a plugin

A plugin is one C++ file that includes `plugin/plugin.h` and registers with `FTLC_PLUGIN`. This one turns
``upper`hi` `` into the string `"HI"`:

```cpp
#include "plugin/plugin.h"
void upper(const Ftl::Plugin::LiteralIn& in, Ftl::Plugin::Out& out) {
    std::string s(in.text);
    for (char& c : s) if (c >= 'a' && c <= 'z') c -= 32;
    out.string(s, 0);
}
FTLC_PLUGIN({.name = "upper", .literals = {"upper"}, .literal = upper});
```

Save it as `plugins/upper.cpp`, add `#include "upper.cpp"` to `plugins/ftlc_plugins.inc` and run
`sh plugins/build.sh` again. `--plugins` now lists `upper`, and ``std::puts(upper`hi`);`` prints `HI`.
`./ftlc-plugins --plugin-trace file.cpp` shows the C++ that plugins write.

A literal's function gets the text between the backticks and writes C++: `out.code(text, at)` adds code,
`out.string(value, at)` a string literal, `out.error(at, "message")` an error. `at` is a byte offset in the
input, so the error shows at that place in the user's file. Instead of `.literals`, `.providers = {".sql"}`
with `.provide` (a `FileIn` with the file's `bytes`, the same `Out`) declares things for `__import`, and
`.loaders = {".json"}` with `.load` (from `plugin/load.h`) reads a format for `__load`, filling a `Doc`: a
tree of values that the compiler fits to the variable's type.

Attributes reach a plugin in two ways. `.derives = {"layout"}` with `.derive` runs on each declaration marked
`[[soa::layout]]`: it gets a `DeriveIn`, the declaration as the compiler sees it (its fields with their names,
types, sizes and offsets), and writes C++ that goes right after it; `out.code_at(text, field.pos)` puts code,
and so its errors, at a field. `.attributes = {"tight", "fits"}` declares marks for the whole-program hooks:
`.check` gets the `Program` (every declaration of every file, after parsing) and reports errors and warnings
with `out.error(pos, "message")` and `out.note(pos, ...)`, and `.emit` gets the same and writes files with
`files.write("layout.svg", bytes)`. `.support` is C++ added once to each file that uses the plugin (`si::Q`,
`soa::Vector`); `.named_use = true` counts `si::...` as a use. `.explain` rewrites the compiler's errors about the
plugin's types in its own words. A function must not throw and may run on several threads at once.

Full examples: `plugins/regex/re.cpp` (a literal), `plugins/sql/sql.cpp` (an import), `plugins/data/json.cpp` (a
loader), `plugins/si/si.cpp` (a literal with support code and an explainer), `plugins/soa/soa.cpp` (a derive)
and `plugins/layout/layout.cpp` (a check and an emitter).

## Highlighting in VS Code

`./ftlc-plugins --emit-vscode=<dir>` writes a small VS Code extension to `<dir>` (`package.json` and grammars in
`<dir>/syntaxes`) and exits. In C++ files it shows tagged literals such as ``re`[a-z]+` `` as strings and
`__load` and `__import` as built-ins; a plugin that sets `.grammar` (a TextMate scope such as `"source.sql"`) and
`.language` (a VS Code language id such as `"sql"`) has its literals highlighted as that language. Copy `<dir>`
into `~/.vscode/extensions/` and restart VS Code. Run it again after you change the plugins you build in.
