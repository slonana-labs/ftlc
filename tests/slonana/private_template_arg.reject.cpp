// A private member named in a template argument of an ordinary variable is still private.
class C { static const int K = 4; };
template <int N> int num() { return N; }
int b = num<C::K>();
int main() { return b; }
