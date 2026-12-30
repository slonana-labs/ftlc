// MIT License, see LICENSE
// The C++ that __import("x.st") adds: Smalltalk values, message dispatch and the built-in classes.
#pragma once

namespace Ftl::Plugins::Smalltalk {

inline constexpr const char* support = R"ftlc(
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace __st {
enum T { NIL, BOOL, INT, FLT, CHR, STR, SYM, ARR, ORD, SORTED, SET, DICT, INTERVAL, BLOCK, OBJ, CLS, STREAM, ERR, TRANSCRIPT };
struct O;
struct V {
  T t = NIL;
  long long i = 0;
  double f = 0;
  std::shared_ptr<O> p;
};
using Args = std::vector<V>;
using Var = std::shared_ptr<V>;
using Method = V (*)(V, Args&);
struct Class {
  std::string name;
  Class* super = nullptr;
  int slots = 0;
  std::map<std::string, Method> methods, meta;
};
struct O {
  std::string s;
  std::vector<V> items;
  std::map<std::string, std::pair<V, V>> dict;
  std::function<V(Args&)> block;
  std::function<bool(const V&, const V&)> order;
  int arity = 0;
  long long from = 0, to = 0, step = 1;
  Class* cls = nullptr;
};
struct Error { std::string kind, message; };
struct Return { long long tag; V value; };
inline long long tags = 0;

[[noreturn]] inline void fail(const std::string& m, const char* kind = "Error") { throw Error{kind, m}; }
inline V make(T t) { V v; v.t = t; v.p = std::make_shared<O>(); return v; }
inline V nil() { return V{}; }
inline V boolean(bool b) { V v; v.t = BOOL, v.i = b; return v; }
inline V num(long long i) { V v; v.t = INT, v.i = i; return v; }
inline V flo(double f) { V v; v.t = FLT, v.f = f; return v; }
inline V chr(long long c) { V v; v.t = CHR, v.i = c; return v; }
inline V str(const std::string& s) { V v = make(STR); v.p->s = s; return v; }
inline V sym(const std::string& s) { V v = make(SYM); v.p->s = s; return v; }
inline V transcript() { V v; v.t = TRANSCRIPT; return v; }
inline Var var(V v = V{}) { return std::make_shared<V>(std::move(v)); }
inline V array(const Args& a) { V v = make(ARR); v.p->items = a; return v; }
inline Class* cls(const std::string& name, Class* super = nullptr) {
  static std::map<std::string, Class*> all;
  Class*& c = all[name];
  if (!c) {
    c = new Class{name, super};
    if (super) c->slots = super->slots;
  }
  return c;
}
inline V class_value(Class* c) { V v = make(CLS); v.p->cls = c; return v; }
inline V block(int arity, std::function<V(Args&)> f) { V v = make(BLOCK); v.p->arity = arity, v.p->block = std::move(f); return v; }

inline V send(const V& r, const std::string& s, Args a);
// recursion is bounded by the stack it uses, since frames differ in size
inline char* stack_base = nullptr;
inline void deeper() {
  char here;
  if (stack_base && stack_base - &here > 6 * 1024 * 1024) fail("recursion too deep");
}
inline V value(const V& b, Args a) {
  if (b.t != BLOCK) return send(b, "value", {});
  if ((int)a.size() != b.p->arity) fail("wrong argument count");
  deeper();
  return b.p->block(a);
}
inline bool truth(const V& v) {
  if (v.t != BOOL) fail("expected true, false or nil", "WrongClass");
  return v.i;
}
inline long long integer(const V& v) { if (v.t != INT) fail("an Integer was expected", "WrongClass"); return v.i; }
inline bool numeric(const V& v) { return v.t == INT || v.t == FLT; }
inline double real(const V& v) { if (!numeric(v)) fail("a Number was expected", "WrongClass"); return v.t == INT ? (double)v.i : v.f; }

inline std::string show_float(double f) {
  if (std::isinf(f) || std::isnan(f)) fail("float overflow");
  char b[48];
  for (int p = 0; p < 17; ++p) {
    std::snprintf(b, sizeof b, "%.*e", p, f);
    if (std::strtod(b, nullptr) == f) break;
  }
  std::string digits, sign = b[0] == '-' ? "-" : "";
  const char* c = b + (b[0] == '-');
  for (; *c && *c != 'e'; ++c) if (*c != '.') digits += *c;
  int point = (int)std::strtol(c + 1, nullptr, 10) + 1, n = (int)digits.size();
  while (n > 1 && digits[n - 1] == '0') --n;
  digits.resize(n);
  if (point <= -10 || point > 16) return sign + digits[0] + "." + (n > 1 ? digits.substr(1) : "0") + "e" + std::to_string(point - 1);
  if (point <= 0) return sign + "0." + std::string(-point, '0') + digits;
  if (point >= n) return sign + digits + std::string(point - n, '0') + ".0";
  return sign + digits.substr(0, point) + "." + digits.substr(point);
}
inline std::string article(const std::string& n) {
  bool vowel = !n.empty() && (n[0] == 'A' || n[0] == 'E' || n[0] == 'I' || n[0] == 'O' || n[0] == 'U');
  return (vowel ? "an " : "a ") + n;
}
inline const char* kind_name(T t) {
  switch (t) {
    case NIL: return "UndefinedObject";
    case BOOL: return "Boolean";
    case INT: return "SmallInteger";
    case FLT: return "FloatD";
    case CHR: return "Character";
    case STR: return "String";
    case SYM: return "Symbol";
    case ARR: return "Array";
    case ORD: return "OrderedCollection";
    case SORTED: return "SortedCollection";
    case SET: return "Set";
    case DICT: return "Dictionary";
    case INTERVAL: return "Interval";
    case BLOCK: return "BlockClosure";
    case STREAM: return "WriteStream";
    case ERR: return "Error";
    case TRANSCRIPT: return "TextCollector";
    case OBJ: case CLS: break;
  }
  return "Object";
}
inline Method find(Class* c, const std::string& s, bool meta) {
  for (; c; c = c->super) {
    auto& m = meta ? c->meta : c->methods;
    auto it = m.find(s);
    if (it != m.end()) return it->second;
  }
  return nullptr;
}
inline long long count_of(const V& v) {
  long long n = v.p->step > 0 ? (v.p->to - v.p->from) / v.p->step + 1 : (v.p->from - v.p->to) / -v.p->step + 1;
  if (v.p->step > 0 ? v.p->from > v.p->to : v.p->from < v.p->to) n = 0;
  return n;
}
inline Args elements(const V& v) {
  switch (v.t) {
    case ARR: case ORD: case SORTED: case SET: return v.p->items;
    case STR: case SYM: {
      Args a;
      for (unsigned char c : v.p->s) a.push_back(chr(c));
      return a;
    }
    case DICT: {
      Args a;
      for (auto& e : v.p->dict) a.push_back(e.second.second);
      return a;
    }
    case INTERVAL: {
      long long n = count_of(v);
      if (n > 10000000) fail("this interval is too large to expand");
      Args a;
      for (long long k = 0; k < n; ++k) a.push_back(num(v.p->from + k * v.p->step));
      return a;
    }
    default: break;
  }
  fail(std::string("not a collection: ") + kind_name(v.t), "WrongClass");
}
inline std::string print_string(const V& v, int depth = 0);
inline std::string show(const V& v, int depth) {
  if (depth > 100) fail("this object is too deep to print (or contains itself)");
  switch (v.t) {
    case NIL: return "nil";
    case BOOL: return v.i ? "true" : "false";
    case INT: return std::to_string(v.i);
    case FLT: return show_float(v.f);
    case CHR: return std::string("$") + (char)v.i;
    case SYM: return "#" + v.p->s;
    case STR: {
      std::string s = "'";
      for (char c : v.p->s) { if (c == '\'') s += c; s += c; }
      return s + "'";
    }
    case ARR: case ORD: case SORTED: case SET: {
      std::string s = v.t == ARR ? "(" : std::string(kind_name(v.t)) + " (";
      for (const V& x : v.p->items) s += print_string(x, depth + 1) + " ";
      return s + ")";
    }
    case DICT: {
      std::string s = "Dictionary (\n";
      for (auto& e : v.p->dict) s += "\t" + print_string(e.second.first, depth + 1) + "->" + print_string(e.second.second, depth + 1) + "\n";
      return s + ")";
    }
    case INTERVAL: {
      long long n = count_of(v), a = v.p->from, d = v.p->step;
      if (!n) return "Interval()";
      std::string s = "Interval(" + std::to_string(a);
      if (n > 1) s += " " + std::to_string(a + d);
      if (n == 3) s += " " + std::to_string(a + 2 * d);
      if (n > 3) s += " ... " + std::to_string(a + (n - 1) * d);
      return s + ")";
    }
    case BLOCK: return "a BlockClosure";
    case STREAM: return "a WriteStream";
    case ERR: return "An exception";
    case TRANSCRIPT: return "a TextCollector";
    case CLS: return v.p->cls->name;
    case OBJ: return article(v.p->cls->name);
  }
  return "";
}
inline std::string print_string(const V& v, int depth) {
  if (v.t == OBJ) {
    if (Method m = find(v.p->cls, "printOn:", false)) {
      if (depth > 100) fail("printOn: recurses");
      V s = make(STREAM);
      Args a{s};
      m(v, a);
      return s.p->s;
    }
  }
  return show(v, depth);
}
inline std::string display_string(const V& v) {
  if (v.t == STR) return v.p->s;
  if (v.t == CHR) return std::string(1, (char)v.i);
  if (v.t == SYM) return v.p->s;
  return print_string(v);
}
inline bool equal(const V& a, const V& b) {
  if (numeric(a) && numeric(b)) return a.t == INT && b.t == INT ? a.i == b.i : real(a) == real(b);
  if (a.t != b.t) return false;
  switch (a.t) {
    case NIL: case TRANSCRIPT: return true;
    case BOOL: case CHR: return a.i == b.i;
    case STR: case SYM: return a.p->s == b.p->s;
    case CLS: return a.p->cls == b.p->cls;
    case ARR: case ORD: case SORTED: case SET:
      if (a.p->items.size() != b.p->items.size()) return false;
      for (unsigned long k = 0; k < a.p->items.size(); ++k)
        if (!equal(a.p->items[k], b.p->items[k])) return false;
      return true;
    default: return a.p == b.p;
  }
}
inline std::string key(const V& v) {
  if (v.t == INT) { std::string s = std::to_string((unsigned long long)v.i ^ (1ull << 63)); return "i" + std::string(20 - s.size(), '0') + s; }
  if (v.t == STR) return "s" + v.p->s;
  if (v.t == SYM) return "y" + v.p->s;
  if (v.t == CHR) return std::string("c") + (char)v.i;
  return std::to_string((int)v.t) + ":" + show(v, 0) + (v.t == OBJ || v.t == BLOCK ? std::to_string((unsigned long long)v.p.get()) : "");
}
inline bool less(const V& a, const V& b) {
  if (a.t == INT && b.t == INT) return a.i < b.i;
  if (numeric(a)) return real(a) < real(b);
  if (a.t == CHR && b.t == CHR) return a.i < b.i;
  if ((a.t == STR || a.t == SYM) && (b.t == STR || b.t == SYM)) return a.p->s < b.p->s;
  return truth(send(a, "<", {b}));
}
inline V overflow() { fail("integer overflow (no large integers)"); }
// the arithmetic sends the compiler emits directly
inline V add(const V& a, const V& b) {
  long long r;
  if (a.t == INT && b.t == INT) return __builtin_add_overflow(a.i, b.i, &r) ? overflow() : num(r);
  if (!numeric(a)) return send(a, "+", {b});
  return flo(real(a) + real(b));
}
inline V sub(const V& a, const V& b) {
  long long r;
  if (a.t == INT && b.t == INT) return __builtin_sub_overflow(a.i, b.i, &r) ? overflow() : num(r);
  if (!numeric(a)) return send(a, "-", {b});
  return flo(real(a) - real(b));
}
inline V mul(const V& a, const V& b) {
  long long r;
  if (a.t == INT && b.t == INT) return __builtin_mul_overflow(a.i, b.i, &r) ? overflow() : num(r);
  if (!numeric(a)) return send(a, "*", {b});
  return flo(real(a) * real(b));
}
inline V lt(const V& a, const V& b) { return a.t == INT && b.t == INT ? boolean(a.i < b.i) : numeric(a) ? boolean(less(a, b)) : send(a, "<", {b}); }
inline V gt(const V& a, const V& b) { return a.t == INT && b.t == INT ? boolean(a.i > b.i) : numeric(a) ? boolean(less(b, a)) : send(a, ">", {b}); }
inline V le(const V& a, const V& b) { return a.t == INT && b.t == INT ? boolean(a.i <= b.i) : numeric(a) ? boolean(!less(b, a)) : send(a, "<=", {b}); }
inline V ge(const V& a, const V& b) { return a.t == INT && b.t == INT ? boolean(a.i >= b.i) : numeric(a) ? boolean(!less(a, b)) : send(a, ">=", {b}); }

// stays in bounds whatever the program's comparison answers, unlike std::stable_sort
template <class Vec, class Less> void merge_sort(Vec& v, const Less& less) {
  Vec out = v;
  for (unsigned long w = 1; w < v.size(); w *= 2) {
    for (unsigned long lo = 0; lo < v.size(); lo += 2 * w) {
      unsigned long mid = std::min(lo + w, (unsigned long)v.size()), hi = std::min(lo + 2 * w, (unsigned long)v.size());
      unsigned long a = lo, b = mid, k = lo;
      while (a < mid && b < hi) out[k++] = less(v[b], v[a]) ? v[b++] : v[a++];
      while (a < mid) out[k++] = v[a++];
      while (b < hi) out[k++] = v[b++];
    }
    v.swap(out);
  }
}
inline V collection(T t, const Args& a) { V v = make(t); v.p->items = a; return v; }
// a sort block may change the collection, so work on a copy and then put it back
inline void reorder(const V& v) {
  Args items = v.p->items;
  merge_sort(items, v.p->order);
  if (items.size() != v.p->items.size()) fail("the collection changed while it was being sorted");
  v.p->items = items;
}
inline void insert(const V& v, const V& x) {
  if (v.t == SET) {
    for (const V& y : v.p->items) if (equal(x, y)) return;
  }
  if (v.t == SORTED) {
    const Args items = v.p->items;
    unsigned long at = 0;
    while (at < items.size() && !v.p->order(x, items[at])) ++at;
    if (items.size() != v.p->items.size()) fail("the collection changed while it was being sorted");
    v.p->items.insert(v.p->items.begin() + at, x);
  } else {
    v.p->items.push_back(x);
  }
}
inline long long index_in(const V& v, const V& i) {
  long long k = integer(i), n = (long long)v.p->items.size();
  if (k < 1 || k > n) fail("Index value " + std::to_string(k) + " out of bounds", "IndexOutOfRange");
  return k - 1;
}
inline V same_species(const V& r, Args a) {
  if (r.t == STR) {
    std::string s;
    for (const V& c : a) { if (c.t != CHR) return array(a); s += (char)c.i; }
    return str(s);
  }
  T t = r.t == ORD || r.t == SET ? r.t : r.t == SORTED ? ORD : ARR;
  V v = make(t);
  for (const V& x : a) insert(v, x);
  return v;
}

[[noreturn]] inline void unknown(const V& r, const std::string& s) {
  fail((r.t == OBJ ? r.p->cls->name : r.t == CLS ? r.p->cls->name + " class" : std::string(kind_name(r.t))) + " does not understand #" + s,
       "MessageNotUnderstood");
}
inline bool kind_of(const V& r, const V& c) {
  const std::string& n = c.p->cls->name;
  if (n == "Object") return true;
  if (r.t == OBJ) {
    for (Class* k = r.p->cls; k; k = k->super) if (k == c.p->cls) return true;
    return false;
  }
  return n == kind_name(r.t) || (n == "Integer" && r.t == INT) || (n == "Number" && numeric(r)) || (n == "Float" && r.t == FLT);
}

inline V number(const V& r, const std::string& s, Args& a) {
  if (a.size() == 1) {
    const V& b = a[0];
    if (s == "+") return add(r, b);
    if (s == "-") return sub(r, b);
    if (s == "*") return mul(r, b);
    if (s == "/") {
      if (real(b) == 0) fail("The program attempted to divide a number by zero", "ZeroDivide");
      if (r.t == INT && b.t == INT) {
        if (b.i == -1) return sub(num(0), r);
        if (r.i % b.i) fail("fractions are not supported: use //, or asFloat first");
        return num(r.i / b.i);
      }
      return flo(real(r) / real(b));
    }
    if (s == "//" || s == "\\\\" || s == "rem:") {
      long long x = integer(r), y = integer(b);
      if (!y) fail("The program attempted to divide a number by zero", "ZeroDivide");
      if (y == -1) return s == "//" ? sub(num(0), r) : num(0);
      long long q = x / y, m = x % y;
      if (s == "rem:") return num(m);
      if (m && (m < 0) != (y < 0)) m += y, --q;
      return num(s == "//" ? q : m);
    }
    if (s == "<") return lt(r, b);
    if (s == ">") return gt(r, b);
    if (s == "<=") return le(r, b);
    if (s == ">=") return ge(r, b);
    if (s == "max:") return less(r, b) ? b : r;
    if (s == "min:") return less(b, r) ? b : r;
    if (s == "gcd:") {
      long long x = integer(r), y = integer(b);
      while (y) { long long t = y == -1 ? 0 : x % y; x = y, y = t; }
      return x < 0 ? sub(num(0), num(x)) : num(x);
    }
    if (s == "raisedTo:") {
      if (r.t == INT && b.t == INT && b.i >= 0) {
        long long x = r.i, n = b.i, out = 1;
        while (n) {
          if (n & 1 && __builtin_mul_overflow(out, x, &out)) return overflow();
          if ((n >>= 1) && __builtin_mul_overflow(x, x, &x)) return overflow();
        }
        return num(out);
      }
      return flo(std::pow(real(r), real(b)));
    }
    if (s == "bitAnd:") return num(integer(r) & integer(b));
    if (s == "bitOr:") return num(integer(r) | integer(b));
    if (s == "bitXor:") return num(integer(r) ^ integer(b));
    if (s == "to:") { V v = make(INTERVAL); v.p->from = integer(r), v.p->to = integer(b); return v; }
    if (s == "timesRepeat:") unknown(r, s);
  }
  if (s == "to:by:" && a.size() == 2) {
    V v = make(INTERVAL);
    v.p->from = integer(r), v.p->to = integer(a[0]), v.p->step = integer(a[1]);
    if (!v.p->step) fail("the step of an interval cannot be zero");
    return v;
  }
  if (s == "between:and:") return boolean(!less(r, a[0]) && !less(a[1], r));
  if (!a.empty()) unknown(r, s);
  if (s == "abs") return less(r, num(0)) ? sub(num(0), r) : r;
  if (s == "negated") return sub(num(0), r);
  if (s == "squared") return mul(r, r);
  if (s == "sqrt") return flo(std::sqrt(real(r)));
  if (s == "even") return boolean(integer(r) % 2 == 0);
  if (s == "odd") return boolean(integer(r) % 2 != 0);
  if (s == "isZero") return boolean(real(r) == 0);
  if (s == "positive") return boolean(real(r) >= 0);
  if (s == "negative") return boolean(real(r) < 0);
  if (s == "sign") return num(real(r) > 0 ? 1 : real(r) < 0 ? -1 : 0);
  if (s == "asFloat") return flo(real(r));
  if (s == "truncated" || s == "asInteger" || s == "floor" || s == "ceiling" || s == "rounded") {
    if (r.t == INT) return r;
    double x = s == "floor" ? std::floor(r.f) : s == "ceiling" ? std::ceil(r.f) : s == "rounded" ? std::round(r.f) : std::trunc(r.f);
    if (x >= 9.2e18 || x <= -9.2e18) return overflow();
    return num((long long)x);
  }
  if (s == "factorial") {
    long long out = 1;
    if (integer(r) < 0) fail("factorial of a negative number");
    for (long long k = 2; k <= r.i; ++k)
      if (__builtin_mul_overflow(out, k, &out)) return overflow();
    return num(out);
  }
  if (s == "asCharacter") return chr(integer(r));
  unknown(r, s);
}

inline V collections(const V& r, const std::string& s, Args& a) {
  unsigned long n = a.size();
  auto each = [&](const V& f, auto&& use) {
    for (const V& x : elements(r)) use(x, value(f, {x}));
  };
  if (s == "size") return num(r.t == STR || r.t == SYM ? (long long)r.p->s.size() : r.t == DICT ? (long long)r.p->dict.size()
                              : r.t == INTERVAL ? count_of(r) : (long long)r.p->items.size());
  if (s == "isEmpty") return boolean(!integer(collections(r, "size", a)));
  if (s == "notEmpty") return boolean(integer(collections(r, "size", a)));
  if (r.t == DICT) {
    auto& d = r.p->dict;
    if (s == "at:put:") { d[key(a[0])] = {a[0], a[1]}; return a[1]; }
    if (s == "at:" || s == "at:ifAbsent:" || s == "at:ifAbsentPut:") {
      auto it = d.find(key(a[0]));
      if (it != d.end()) return it->second.second;
      if (s == "at:") fail("key not found", "NotFound");
      V made = value(a[1], {});
      if (s == "at:ifAbsentPut:") d[key(a[0])] = {a[0], made};
      return made;
    }
    if (s == "includesKey:") return boolean(d.count(key(a[0])));
    if (s == "removeKey:") {
      auto it = d.find(key(a[0]));
      if (it == d.end()) fail("key not found", "NotFound");
      V old = it->second.second;
      d.erase(it);
      return old;
    }
    if (s == "keys") { V v = make(SET); for (auto& e : d) v.p->items.push_back(e.second.first); return v; }
    if (s == "values") return array(elements(r));
    if (s == "keysAndValuesDo:") {
      auto copy = d;
      for (auto& e : copy) value(a[0], {e.second.first, e.second.second});
      return r;
    }
  }
  if (s == "do:") { each(a[0], [](const V&, const V&) {}); return r; }
  if (s == "collect:" && r.t != DICT) {
    Args out;
    each(a[0], [&](const V&, const V& y) { out.push_back(y); });
    return same_species(r, out);
  }
  if ((s == "select:" || s == "reject:") && r.t != DICT) {
    Args out;
    bool want = s == "select:";
    each(a[0], [&](const V& x, const V& y) { if (truth(y) == want) out.push_back(x); });
    return same_species(r, out);
  }
  if (s == "detect:" || s == "detect:ifNone:") {
    for (const V& x : elements(r)) if (truth(value(a[0], {x}))) return x;
    if (n == 2) return value(a[1], {});
    fail("not found", "NotFound");
  }
  if (s == "anySatisfy:") { for (const V& x : elements(r)) if (truth(value(a[0], {x}))) return boolean(true); return boolean(false); }
  if (s == "allSatisfy:") { for (const V& x : elements(r)) if (!truth(value(a[0], {x}))) return boolean(false); return boolean(true); }
  if (s == "count:") { long long k = 0; each(a[0], [&](const V&, const V& y) { k += truth(y); }); return num(k); }
  if (s == "inject:into:") {
    V acc = a[0];
    for (const V& x : elements(r)) acc = value(a[1], {acc, x});
    return acc;
  }
  if (s == "includes:") { for (const V& x : elements(r)) if (equal(x, a[0])) return boolean(true); return boolean(false); }
  if (s == "indexOf:") { long long k = 0; for (const V& x : elements(r)) { ++k; if (equal(x, a[0])) return num(k); } return num(0); }
  if (s == "do:separatedBy:") {
    bool first = true;
    for (const V& x : elements(r)) { if (!first) value(a[1], {}); first = false; value(a[0], {x}); }
    return r;
  }
  if (s == "doWithIndex:" || s == "keysAndValuesDo:") {
    long long k = 0;
    for (const V& x : elements(r)) { ++k; if (s == "doWithIndex:") value(a[0], {x, num(k)}); else value(a[0], {num(k), x}); }
    return r;
  }
  if (s == "reverseDo:") { Args e = elements(r); for (unsigned long k = e.size(); k-- > 0;) value(a[0], {e[k]}); return r; }
  if (s == "asArray") return array(elements(r));
  if (s == "asOrderedCollection") return collection(ORD, elements(r));
  if (s == "asSet") { V v = make(SET); for (const V& x : elements(r)) insert(v, x); return v; }
  if (s == "asSortedCollection" || s == "asSortedCollection:") {
    V v = make(SORTED);
    V f = n ? a[0] : nil();
    v.p->order = [f](const V& x, const V& y) { return f.t == NIL ? less(x, y) : truth(value(f, {x, y})); };
    v.p->items = elements(r);
    reorder(v);
    return v;
  }
  if (r.t == INTERVAL) {
    V all = array(elements(r));
    return collections(all, s, a);
  }
  if (s == "at:") {
    if (r.t == STR || r.t == SYM) {
      long long k = integer(a[0]);
      if (k < 1 || k > (long long)r.p->s.size()) fail("Index value " + std::to_string(k) + " out of bounds", "IndexOutOfRange");
      return chr((unsigned char)r.p->s[k - 1]);
    }
    return r.p->items[index_in(r, a[0])];
  }
  if (s == "first" || s == "last") {
    Args e = elements(r);
    if (e.empty()) fail("the collection is empty", "EmptyCollection");
    return s == "first" ? e.front() : e.back();
  }
  if (s == "," ) {
    if (r.t == STR || r.t == SYM) {
      if (a[0].t != STR && a[0].t != SYM) {
        std::string t = r.p->s;
        for (const V& c : elements(a[0])) t += (char)integer(send(c, "asInteger", {}));
        return str(t);
      }
      return str(r.p->s + a[0].p->s);
    }
    Args e = elements(r), m = elements(a[0]);
    e.insert(e.end(), m.begin(), m.end());
    return same_species(r, e);
  }
  if (s == "copyWith:") { Args e = elements(r); e.push_back(a[0]); return same_species(r, e); }
  if (s == "reverse" || s == "reversed") {
    Args e = elements(r);
    std::reverse(e.begin(), e.end());
    return same_species(r, e);
  }
  if (s == "copyFrom:to:") {
    Args e = elements(r);
    long long from = integer(a[0]), to = integer(a[1]);
    if (from < 1 || to > (long long)e.size() || to < from - 1) fail("copyFrom:to: is out of bounds", "IndexOutOfRange");
    return same_species(r, Args(e.begin() + (from - 1), e.begin() + to));
  }
  if (r.t == STR || r.t == SYM) {
    const std::string& t = r.p->s;
    if (s == "asSymbol") return sym(t);
    if (s == "asString") return str(t);
    if (s == "asInteger" || s == "asNumber") {
      char* end = nullptr;
      long long v = std::strtoll(t.c_str(), &end, 10);
      return t.empty() || *end ? nil() : num(v);
    }
    if (s == "asUppercase" || s == "asLowercase") {
      std::string u = t;
      for (char& c : u)
        if (s == "asUppercase" && c >= 'a' && c <= 'z') c -= 32;
        else if (s == "asLowercase" && c >= 'A' && c <= 'Z') c += 32;
      return str(u);
    }
    if (s == "<") return boolean(less(r, a[0]));
    if (s == ">") return boolean(less(a[0], r));
    if (s == "substrings:") {
      V out = make(ORD);
      std::string sep = display_string(a[0]), cur;
      for (char c : t)
        if (sep.find(c) == std::string::npos) cur += c;
        else if (!cur.empty()) out.p->items.push_back(str(cur)), cur.clear();
      if (!cur.empty()) out.p->items.push_back(str(cur));
      return out;
    }
  }
  if (r.t == ARR && s == "at:put:") { r.p->items[index_in(r, a[0])] = a[1]; return a[1]; }
  if (r.t == ORD || r.t == SORTED || r.t == SET) {
    auto& v = r.p->items;
    if (s == "add:" || (s == "addLast:" && r.t == ORD)) { insert(r, a[0]); return a[0]; }
    if (s == "addFirst:" && r.t == ORD) { v.insert(v.begin(), a[0]); return a[0]; }
    if (s == "addAll:") { for (const V& x : elements(a[0])) insert(r, x); return a[0]; }
    if (s == "at:put:" && r.t == ORD) { v[index_in(r, a[0])] = a[1]; return a[1]; }
    if (s == "removeFirst" || s == "removeLast") {
      if (v.empty()) fail("the collection is empty", "EmptyCollection");
      V x = s == "removeFirst" ? v.front() : v.back();
      if (s == "removeFirst") v.erase(v.begin());
      else v.pop_back();
      return x;
    }
    if (s == "remove:" || s == "remove:ifAbsent:") {
      for (unsigned long k = 0; k < v.size(); ++k)
        if (equal(v[k], a[0])) { V x = v[k]; v.erase(v.begin() + k); return x; }
      if (n == 2) return value(a[1], {});
      fail("not found", "NotFound");
    }
  }
  unknown(r, s);
}

inline V print_out(const std::string& s) { std::fputs(s.c_str(), stdout); return nil(); }

inline V send(const V& r, const std::string& s, Args a) {
  deeper();
  if (r.t == OBJ) {
    if (Method m = find(r.p->cls, s, false)) return m(r, a);
  }
  if (r.t == CLS) {
    Class* c = r.p->cls;
    if (Method m = find(c, s, true)) return m(r, a);
    if (s == "new" || s == "new:") {
      const std::string& n = c->name;
      if (n == "OrderedCollection") return make(ORD);
      if (n == "Set") return make(SET);
      if (n == "Dictionary") return make(DICT);
      if (n == "Array") { V v = make(ARR); long long k = a.empty() ? 0 : integer(a[0]); if (k < 0 || k > 10000000) fail("bad array size"); v.p->items.resize(k); return v; }
      V v = make(OBJ);
      v.p->cls = c, v.p->items.resize(c->slots);
      return v;
    }
    if ((s == "with:" || s == "with:with:" || s == "with:with:with:") && (c->name == "Array" || c->name == "OrderedCollection" || c->name == "Set")) {
      V v = make(c->name == "Array" ? ARR : c->name == "Set" ? SET : ORD);
      for (const V& x : a) insert(v, x);
      return v;
    }
    if (s == "name") return str(c->name);
    if (s == "superclass") return c->super ? class_value(c->super) : nil();
  }
  if (s == "printNl") { print_out(print_string(r) + "\n"); return r; }
  if (s == "displayNl") { print_out(display_string(r) + "\n"); return r; }
  if (s == "printString") return str(print_string(r));
  if (s == "displayString") return str(display_string(r));
  if (s == "==") return boolean(r.t == a[0].t && (r.p ? r.p == a[0].p : r.i == a[0].i && r.f == a[0].f));
  if (s == "~~") return boolean(!truth(send(r, "==", a)));
  if (s == "=") return boolean(equal(r, a[0]));
  if (s == "~=") return boolean(!truth(send(r, "=", a)));
  if (s == "yourself") return r;
  if (s == "isNil") return boolean(r.t == NIL);
  if (s == "notNil") return boolean(r.t != NIL);
  if (s == "ifNil:") return r.t == NIL ? value(a[0], {}) : r;
  if (s == "ifNotNil:") return r.t == NIL ? r : value(a[0], a[0].p->arity ? Args{r} : Args{});
  if (s == "ifNil:ifNotNil:") return r.t == NIL ? value(a[0], {}) : value(a[1], a[1].p->arity ? Args{r} : Args{});
  if (s == "class") return r.t == OBJ ? class_value(r.p->cls) : class_value(cls(kind_name(r.t)));
  if (s == "isKindOf:") return boolean(kind_of(r, a[0]));
  if (s == "respondsTo:") return boolean(r.t == OBJ && find(r.p->cls, display_string(a[0]), false));
  if (s == "error:") fail(display_string(a[0]));
  if (s == "printOn:") { a[0].p->s += show(r, 0); return r; }

  switch (r.t) {
    case INT: case FLT:
      if (s == "printString:") {
        long long v = integer(r), base = integer(a[0]);
        if (base < 2 || base > 36) fail("bad radix");
        unsigned long long m = v < 0 ? -(unsigned long long)v : (unsigned long long)v;
        std::string d;
        do d = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[m % base] + d, m /= base; while (m);
        return str((v < 0 ? "-" : "") + d);
      }
      if (s == "asString") return str(print_string(r));
      return number(r, s, a);
    case BOOL:
      if (s == "not") return boolean(!r.i);
      if (s == "&") return boolean(r.i & truth(a[0]));
      if (s == "|") return boolean(r.i | truth(a[0]));
      if (s == "xor:") return boolean(r.i != truth(a[0]));
      if (s == "and:") return r.i ? value(a[0], {}) : r;
      if (s == "or:") return r.i ? r : value(a[0], {});
      if (s == "ifTrue:") return r.i ? value(a[0], {}) : nil();
      if (s == "ifFalse:") return r.i ? nil() : value(a[0], {});
      if (s == "ifTrue:ifFalse:") return value(a[r.i ? 0 : 1], {});
      if (s == "ifFalse:ifTrue:") return value(a[r.i ? 1 : 0], {});
      if (s == "asString") return str(print_string(r));
      break;
    case CHR:
      if (s == "value" || s == "asInteger" || s == "codePoint") return num(r.i);
      if (s == "asString") return str(std::string(1, (char)r.i));
      if (s == "<") return boolean(r.i < a[0].i);
      if (s == ">") return boolean(r.i > a[0].i);
      if (s == "isVowel") return boolean(std::string("aeiouAEIOU").find((char)r.i) != std::string::npos);
      if (s == "isDigit") return boolean(r.i >= '0' && r.i <= '9');
      if (s == "isLetter") return boolean((r.i >= 'a' && r.i <= 'z') || (r.i >= 'A' && r.i <= 'Z'));
      if (s == "asUppercase") return chr(r.i >= 'a' && r.i <= 'z' ? r.i - 32 : r.i);
      if (s == "asLowercase") return chr(r.i >= 'A' && r.i <= 'Z' ? r.i + 32 : r.i);
      break;
    case BLOCK:
      if (s == "value" || s == "value:" || s == "value:value:" || s == "value:value:value:") return value(r, a);
      if (s == "valueWithArguments:") return value(r, elements(a[0]));
      if (s == "numArgs") return num(r.p->arity);
      if (s == "whileTrue:" || s == "whileFalse:") {
        while (truth(value(r, {})) == (s == "whileTrue:")) value(a[0], {});
        return nil();
      }
      if (s == "on:do:") {
        try {
          return value(r, {});
        } catch (Error& e) {
          const std::string& want = a[0].p->cls->name;
          if (want != "Error" && want != "Exception" && want != e.kind) throw;
          V x = make(ERR);
          x.p->s = e.message;
          return value(a[1], a[1].p->arity ? Args{x} : Args{});
        }
      }
      if (s == "ensure:") {
        V out;
        try {
          out = value(r, {});
        } catch (...) {
          value(a[0], {});
          throw;
        }
        value(a[0], {});
        return out;
      }
      break;
    case STREAM:
      if (s == "nextPutAll:" || s == "<<") { r.p->s += display_string(a[0]); return r; }
      if (s == "nextPut:") { r.p->s += (char)a[0].i; return r; }
      if (s == "print:") { r.p->s += print_string(a[0]); return r; }
      if (s == "display:") { r.p->s += display_string(a[0]); return r; }
      if (s == "nl") { r.p->s += '\n'; return r; }
      if (s == "contents") return str(r.p->s);
      break;
    case TRANSCRIPT:
      if (s == "show:" || s == "showCr:") { print_out(display_string(a[0]) + (s == "showCr:" ? "\n" : "")); return r; }
      if (s == "display:") { print_out(display_string(a[0])); return r; }
      if (s == "print:") { print_out(print_string(a[0])); return r; }
      if (s == "cr" || s == "nl") { print_out("\n"); return r; }
      if (s == "tab") { print_out("\t"); return r; }
      if (s == "space") { print_out(" "); return r; }
      break;
    case ERR:
      if (s == "messageText") return str(r.p->s);
      if (s == "return:") return a[0];
      break;
    case STR: case SYM: case ARR: case ORD: case SORTED: case SET: case DICT: case INTERVAL:
      if (s == "asString") return str(display_string(r));
      return collections(r, s, a);
    case OBJ:
      if (s == "asString") return str(print_string(r));
      break;
    case NIL: case CLS:
      if (s == "asString") return str(print_string(r));
      break;
  }
  unknown(r, s);
}

// `super foo`: look the method up above the class that wrote it
inline V send_super(const V& self, Class* from, const std::string& s, Args a, bool meta) {
  if (Method m = find(from->super, s, meta)) return m(self, a);
  if (meta && (s == "new" || s == "new:")) {
    V v = make(OBJ);
    v.p->cls = self.p->cls, v.p->items.resize(self.p->cls->slots);
    return v;
  }
  if (s == "init" && from->super && from->super->name == "Object") return self;
  if (self.t == OBJ) {
    if (s == "printOn:") { a[0].p->s += article(self.p->cls->name); return self; }
    V bare = self;
    if (s == "=") return boolean(self.p == a[0].p);
    if (s == "printString") return str(article(self.p->cls->name));
    return send(bare, s, a);
  }
  return send(self, s, a);
}
inline void report(const Error& e) {
  std::fflush(stdout);
  std::fprintf(stderr, "smalltalk error: %s\n", e.message.c_str());
  std::exit(1);
}
}
)ftlc";

}
