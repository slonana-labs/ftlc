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
