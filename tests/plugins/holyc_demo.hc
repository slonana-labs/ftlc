// HolyC: top-level code, string printing, calls without parentheses, classes and postfix casts.
class Point
{
  I64 x, y;
};

U0 Banner()
{
  "== HolyC ==\n";
}

I64 Fib(I64 n)
{
  if (n < 2) return n;
  return Fib(n - 1) + Fib(n - 2);
}

F64 Dist2(Point *p)
{
  return p->x * p->x + p->y * p->y;
}

Banner;
I64 i, total = 0;
for (i = 1; i <= 10; i++)
  total += i;
"sum=%d fib=%d\n", total, Fib(20);
I64 big = 3000000000;
"big=%d hex=%x pad=[%5d]\n", big * 3, 255, 42;
Point pt;
pt.x = 3;
pt.y = 4;
"d2=%.1f as int %d\n", Dist2(&pt), Dist2(&pt)(I64);
U8 *name = "temple";
"hello %s %c\n", name, 'A';
'!';
'\n';
if (total > 50)
  "big total\n";
else
  "small total\n";
I64 two = 'Hi';
'Hi';
'\n';
Print("%d\n", two);
