# Using other languages from C++ (experimental)

Each folder is one program: the C++ file owns the data and the control flow, and calls into a file written in
another language for the logic. Build the compiler with the plugins (`sh plugins/build.sh`), then:

```sh
cd examples/languages/prolog
../../../ftlc-plugins -std=c++23 -O2 access.cpp -o access && ./access
```

| Folder | What it does | How C++ calls it |
|---|---|---|
| `prolog` | access-control rules: inherited roles, suspensions, "who may restart?" | `__pl::query("allowed", {__pl::atom("ann"), nullptr})` returns one row per solution |
| `smalltalk` | a price-time order book matching a feed of orders | `__st::send(book, "buy:", {order})` |
| `d` | per-symbol volume, average price and large trades | D functions and structs are C++ functions and structs |
| `holyc` | Conway's Life on a board in C++ memory | HolyC functions take C++ pointers |
| `lisp` | symbolic differentiation of expressions read by C++ | `(defun show-derivative ...)` is `f_show_2dderivative` (`-` is written `_2d`) |

Call `x_main()` first for `x.lisp`, `x.hc`, `x.st` and `x.pl`: it runs the top-level code and, for Smalltalk and
Prolog, defines the classes or loads the clauses.

The translators cover subsets of their languages; see [docs/plugins.md](../../docs/plugins.md).

## prolog

```
ann  deploy   allow via(admin)
ben  deploy   deny  needs(admin)
ben  read     allow via(viewer)
cho  restart  deny  needs(operator)
dee  read     deny  account is suspended
may restart: ann ben
```

## smalltalk

```
order 5 fills 5 @ 103 against order 2
order 5 fills 4 @ 103 against order 3
order 6 fills 3 @ 103 against order 3
order 6 fills 10 @ 105 against order 1
order 7 fills 4 @ 110 against order 6
best bid 110, best ask 0
```

## d

```
AAPL  trades=4 volume=1850 vwap=190.02 range=18990..19025
MSFT  trades=2 volume=120 vwap=415.79 range=41550..41600
NVDA  trades=1 volume=300 vwap=138.20 range=13820..13820
large: AAPL 1500 x 19000
```

## holyc

```
generation 4: 5 alive
............
............
...#........
....#.......
..###.......
............
............
............
generation 8: 5 alive
............
............
............
....#.......
.....#......
...###......
............
............
```

## lisp

```
d/dx (X + 3) = 1
d/dx (X * X) = (X + X)
d/dx (((3 * X) * X) + 5) = ((3 * X) + (3 * X))
d/dx ((A * X) + B) = A
```
