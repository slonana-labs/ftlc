U0 Hello() { "hello\n"; }
I64 Zero() { return 0; }
I64 i = 1;
switch (i) {
  case 1: "one\n"; break;
  case 2: "two\n"; break;
}
do "again\n"; while (--i > 0);
switch (1) { case 1: Hello; break; }
if (Zero) "yes\n"; else "no\n";
"%d\n", Zero + 2;
"%d %d\n", (1 + 2) << 3, 6 & (3 == 2);
'\x41\x42';
'\n';
if (TRUE) "t\n";
