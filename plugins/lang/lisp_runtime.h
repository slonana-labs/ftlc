// MIT License, see LICENSE
// The C++ that __import("x.lisp") adds: Lisp values, printing and builtins.
#pragma once

namespace Ftl::Plugins::Lisp {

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

namespace __cl {
struct Obj;
struct V { std::shared_ptr<Obj> p; };
using Args = std::vector<V>;
using Fn = std::function<V(const Args&)>;
enum class T { Int, Float, Str, Sym, Cons, Fun, Table, Vec };
struct Obj {
  T t;
  long long i = 0;
  double f = 0;
  std::string s;
  V car, cdr;
  Fn fn;
  std::map<std::string, std::pair<V, V>> table;
  std::vector<V> vec;
};
using Var = std::shared_ptr<V>;
struct Return { long long tag; V value; };

[[noreturn]] inline void die(const std::string& m) { std::fprintf(stderr, "lisp error: %s\n", m.c_str()); std::exit(1); }
inline V make(T t) { V v{std::make_shared<Obj>()}; v.p->t = t; return v; }
inline V nil() { return V{}; }
inline V num(long long i) { V v = make(T::Int); v.p->i = i; return v; }
inline V flo(double f) { V v = make(T::Float); v.p->f = (float)f; return v; }
inline V str(const std::string& s) { V v = make(T::Str); v.p->s = s; return v; }
inline V sym(const char* s) { V v = make(T::Sym); v.p->s = s; return v; }
inline V tee() { static V t = sym("T"); return t; }
inline V boolean(bool b) { return b ? tee() : nil(); }
inline bool truth(const V& v) { return (bool)v.p; }
inline V fun(Fn f) { V v = make(T::Fun); v.p->fn = std::move(f); return v; }
inline Var var(V v) { return std::make_shared<V>(std::move(v)); }
inline V cons(const V& a, const V& d) { V v = make(T::Cons); v.p->car = a, v.p->cdr = d; return v; }
inline bool is(const V& v, T t) { return v.p && v.p->t == t; }

inline V car(const V& v) { if (!v.p) return v; if (!is(v, T::Cons)) die("car of a non-list"); return v.p->car; }
inline V cdr(const V& v) { if (!v.p) return v; if (!is(v, T::Cons)) die("cdr of a non-list"); return v.p->cdr; }
inline Args items(V l) {
  Args a;
  for (; l.p; l = cdr(l)) a.push_back(car(l));
  return a;
}
inline V list_of(const Args& a, V tail = V{}) {
  for (unsigned long i = a.size(); i-- > 0;) tail = cons(a[i], tail);
  return tail;
}
// the arguments from index i, as a list
inline V rest_of(const Args& a, unsigned long i) { return i < a.size() ? list_of(Args(a.begin() + i, a.end())) : nil(); }
inline const V& arg(const Args& a, unsigned long i) {
  if (i >= a.size()) die("too few arguments");
  return a[i];
}
inline void arity(const Args& a, unsigned long lo, unsigned long hi) {
  if (a.size() < lo || a.size() > hi) die("wrong number of arguments: " + std::to_string(a.size()));
}
inline long long integer(const V& v) { if (!is(v, T::Int)) die("not an integer"); return v.p->i; }
inline double real(const V& v) {
  if (is(v, T::Int)) return (double)v.p->i;
  if (!is(v, T::Float)) die("not a number");
  return v.p->f;
}
inline bool floats(const V& a, const V& b) { real(a), real(b); return a.p->t == T::Float || b.p->t == T::Float; }

// the shortest digits that read back as the same single float
inline std::string show_float(float f) {
  if (f == 0) return std::signbit(f) ? "-0.0" : "0.0";
  char b[64];
  for (int p = 0; p < 9; ++p) {
    std::snprintf(b, sizeof b, "%.*e", p, (double)f);
    if (std::strtof(b, nullptr) == f) break;
  }
  std::string digits, sign = f < 0 ? "-" : "";
  const char* c = b + (f < 0);
  for (; *c && *c != 'e'; ++c) if (*c != '.') digits += *c;
  int e = (int)std::strtol(c + 1, nullptr, 10);
  while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
  float m = std::fabs(f);
  if (m < 1e-3f || m >= 1e7f) return sign + digits[0] + "." + (digits.size() > 1 ? digits.substr(1) : "0") + "e" + std::to_string(e);
  if (e < 0) return sign + "0." + std::string(-e - 1, '0') + digits;
  while ((int)digits.size() < e + 2) digits += '0';
  return sign + digits.substr(0, e + 1) + "." + digits.substr(e + 1);
}
inline std::string show(const V& v, bool readable) {
  if (!v.p) return "NIL";
  Obj& o = *v.p;
  switch (o.t) {
    case T::Int: return std::to_string(o.i);
    case T::Float: return show_float((float)o.f);
    case T::Vec: {
      std::string s = "#(";
      for (unsigned long i = 0; i < o.vec.size(); ++i) s += (i ? " " : "") + show(o.vec[i], readable);
      return s + ")";
    }
    case T::Str: {
      if (!readable) return o.s;
      std::string s = "\"";
      for (char c : o.s) { if (c == '"' || c == '\\') s += '\\'; s += c; }
      return s + "\"";
    }
    case T::Sym: return !readable && o.s[0] == ':' ? o.s.substr(1) : o.s;
    case T::Fun: return "#<FUNCTION>";
    case T::Table: return "#<HASH-TABLE>";
    case T::Cons: break;
  }
  std::string s = "(";
  V l = v;
  for (bool first = true; l.p; first = false) {
    if (!is(l, T::Cons)) { s += " . " + show(l, readable); break; }
    s += (first ? "" : " ") + show(l.p->car, readable);
    l = l.p->cdr;
  }
  return s + ")";
}
inline void out(const std::string& s) { std::fputs(s.c_str(), stdout); }

inline V add(const Args& a) {
  V r = num(0);
  for (const V& v : a) {
    if (floats(r, v)) r = flo(real(r) + real(v));
    else { long long x; if (__builtin_add_overflow(integer(r), integer(v), &x)) die("integer overflow (no bignums)"); r = num(x); }
  }
  return r;
}
inline V mul(const Args& a) {
  V r = num(1);
  for (const V& v : a) {
    if (floats(r, v)) r = flo(real(r) * real(v));
    else { long long x; if (__builtin_mul_overflow(integer(r), integer(v), &x)) die("integer overflow (no bignums)"); r = num(x); }
  }
  return r;
}
inline V sub(const Args& a) {
  V r = arg(a, 0);
  if (a.size() == 1) r = num(0);
  for (unsigned long i = a.size() == 1 ? 0 : 1; i < a.size(); ++i) {
    if (floats(r, a[i])) r = flo(real(r) - real(a[i]));
    else { long long x; if (__builtin_sub_overflow(integer(r), integer(a[i]), &x)) die("integer overflow (no bignums)"); r = num(x); }
  }
  return r;
}
inline void fits(long long x, long long y) { if (y == -1 && (unsigned long long)x == 1ull << 63) die("integer overflow (no bignums)"); }
inline V div(const Args& a) {
  V r = arg(a, 0);
  if (a.size() == 1) r = num(1);
  for (unsigned long i = a.size() == 1 ? 0 : 1; i < a.size(); ++i) {
    if (real(a[i]) == 0) die("division by zero");
    if (floats(r, a[i])) r = flo(real(r) / real(a[i]));
    else if (fits(integer(r), integer(a[i])), integer(r) % integer(a[i])) die("ratios are not supported: use floor, truncate or a float");
    else r = num(integer(r) / integer(a[i]));
  }
  return r;
}
template <class C> V chain(const Args& a, C c) {
  real(arg(a, 0));
  for (unsigned long i = 1; i < a.size(); ++i)
    if (!(floats(a[i - 1], a[i]) ? c(real(a[i - 1]), real(a[i])) : c(integer(a[i - 1]), integer(a[i])))) return nil();
  return tee();
}
inline V num_eq(const Args& a) { return chain(a, [](auto x, auto y) { return x == y; }); }
inline V num_ne(const Args& a) {
  for (unsigned long i = 0; i < a.size(); ++i)
    for (unsigned long j = i + 1; j < a.size(); ++j)
      if (truth(num_eq({a[i], a[j]}))) return nil();
  return tee();
}
inline V lt(const Args& a) { return chain(a, [](auto x, auto y) { return x < y; }); }
inline V gt(const Args& a) { return chain(a, [](auto x, auto y) { return x > y; }); }
inline V le(const Args& a) { return chain(a, [](auto x, auto y) { return x <= y; }); }
inline V ge(const Args& a) { return chain(a, [](auto x, auto y) { return x >= y; }); }
inline V inc(const Args& a) { arity(a, 1, 1); return add({a[0], num(1)}); }
inline V dec(const Args& a) { arity(a, 1, 1); return sub({a[0], num(1)}); }
inline V divide(const Args& a, bool down) {
  arity(a, 1, 2);
  V d = a.size() > 1 ? a[1] : num(1);
  if (real(d) == 0) die("division by zero");
  if (floats(a[0], d)) {
    double q = real(a[0]) / real(d);
    return num((long long)(down ? std::floor(q) : std::trunc(q)));
  }
  fits(integer(a[0]), integer(d));
  long long x = integer(a[0]), y = integer(d), q = x / y;
  if (down && x % y && ((x < 0) != (y < 0))) --q;
  return num(q);
}
inline V floor_(const Args& a) { return divide(a, true); }
inline V truncate_(const Args& a) { return divide(a, false); }
inline bool by_minus_one(const Args& a) { return is(a[0], T::Int) && is(a[1], T::Int) && a[1].p->i == -1; }
inline V mod(const Args& a) { arity(a, 2, 2); if (by_minus_one(a)) return num(0); return sub({a[0], mul({a[1], floor_(a)})}); }
inline V rem(const Args& a) { arity(a, 2, 2); if (by_minus_one(a)) return num(0); return sub({a[0], mul({a[1], truncate_(a)})}); }
inline V abs_(const Args& a) { arity(a, 1, 1); return real(a[0]) < 0 ? sub({a[0]}) : a[0]; }
inline V max_(const Args& a) { V r = arg(a, 0); for (const V& v : a) if (truth(gt({v, r}))) r = v; return r; }
inline V min_(const Args& a) { V r = arg(a, 0); for (const V& v : a) if (truth(lt({v, r}))) r = v; return r; }
inline V sqrt_(const Args& a) { arity(a, 1, 1); if (real(a[0]) < 0) die("complex numbers are not supported"); return flo(std::sqrt(real(a[0]))); }
inline V expt(const Args& a) {
  arity(a, 2, 2);
  if (floats(a[0], a[1])) return flo(std::pow(real(a[0]), real(a[1])));
  if (integer(a[1]) < 0) die("ratios are not supported");
  V r = num(1);
  for (long long i = 0; i < integer(a[1]); ++i) r = mul({r, a[0]});
  return r;
}
inline V evenp(const Args& a) { return boolean(!(integer(arg(a, 0)) & 1)); }
inline V oddp(const Args& a) { return boolean(integer(arg(a, 0)) & 1); }
inline V zerop(const Args& a) { return boolean(real(arg(a, 0)) == 0); }
inline V plusp(const Args& a) { return boolean(real(arg(a, 0)) > 0); }
inline V minusp(const Args& a) { return boolean(real(arg(a, 0)) < 0); }

inline bool eql_(const V& a, const V& b) {
  if (a.p == b.p) return true;
  if (!a.p || !b.p || a.p->t != b.p->t) return false;
  if (a.p->t == T::Int) return a.p->i == b.p->i;
  if (a.p->t == T::Float) return a.p->f == b.p->f;
  if (a.p->t == T::Sym) return a.p->s == b.p->s;
  return false;
}
inline bool equal_(const V& a, const V& b) {
  if (eql_(a, b)) return true;
  if (is(a, T::Str) && is(b, T::Str)) return a.p->s == b.p->s;
  return is(a, T::Cons) && is(b, T::Cons) && equal_(a.p->car, b.p->car) && equal_(a.p->cdr, b.p->cdr);
}
inline V eql(const Args& a) { arity(a, 2, 2); return boolean(eql_(a[0], a[1])); }
inline V equal(const Args& a) { arity(a, 2, 2); return boolean(equal_(a[0], a[1])); }
inline V not_(const Args& a) { arity(a, 1, 1); return boolean(!truth(a[0])); }
inline V consp(const Args& a) { return boolean(is(arg(a, 0), T::Cons)); }
inline V atom(const Args& a) { return boolean(!is(arg(a, 0), T::Cons)); }
inline V listp(const Args& a) { return boolean(!arg(a, 0).p || is(a[0], T::Cons)); }
inline V numberp(const Args& a) { return boolean(is(arg(a, 0), T::Int) || is(a[0], T::Float)); }
inline V stringp(const Args& a) { return boolean(is(arg(a, 0), T::Str)); }
inline V symbolp(const Args& a) { return boolean(!arg(a, 0).p || is(a[0], T::Sym)); }

inline V cons_(const Args& a) { arity(a, 2, 2); return cons(a[0], a[1]); }
inline V car_(const Args& a) { arity(a, 1, 1); return car(a[0]); }
inline V cdr_(const Args& a) { arity(a, 1, 1); return cdr(a[0]); }
inline V second(const Args& a) { arity(a, 1, 1); return car(cdr(a[0])); }
inline V third(const Args& a) { arity(a, 1, 1); return car(cdr(cdr(a[0]))); }
inline V list(const Args& a) { return list_of(a); }
inline V list_star(const Args& a) { arg(a, 0); return list_of(Args(a.begin(), a.end() - 1), a.back()); }
inline V append(const Args& a) {
  V r = a.empty() ? nil() : a.back();
  for (unsigned long i = a.size(); i-- > 1;) r = list_of(items(a[i - 1]), r);
  return r;
}
inline V reverse(const Args& a) {
  arity(a, 1, 1);
  if (is(a[0], T::Str)) return str(std::string(a[0].p->s.rbegin(), a[0].p->s.rend()));
  V r;
  for (V l = a[0]; l.p; l = cdr(l)) r = cons(car(l), r);
  return r;
}
inline V length(const Args& a) {
  arity(a, 1, 1);
  if (is(a[0], T::Str)) return num((long long)a[0].p->s.size());
  if (is(a[0], T::Vec)) return num((long long)a[0].p->vec.size());
  return num((long long)items(a[0]).size());
}
inline V nthcdr(const Args& a) {
  arity(a, 2, 2);
  V l = a[1];
  for (long long n = integer(a[0]); n > 0 && l.p; --n) l = cdr(l);
  return l;
}
inline V nth(const Args& a) { return car(nthcdr(a)); }
inline V last(const Args& a) { arity(a, 1, 1); V l = a[0]; while (is(cdr(l), T::Cons)) l = cdr(l); return l; }
inline V member(const Args& a) {
  arity(a, 2, 2);
  for (V l = a[1]; l.p; l = cdr(l)) if (eql_(a[0], car(l))) return l;
  return nil();
}
inline V assoc(const Args& a) {
  arity(a, 2, 2);
  for (V l = a[1]; l.p; l = cdr(l)) if (car(l).p && eql_(a[0], car(car(l)))) return car(l);
  return nil();
}

inline V call(const V& f, const Args& a) { if (!is(f, T::Fun)) die("not a function: " + show(f, true)); return f.p->fn(a); }
inline V funcall(const Args& a) { arg(a, 0); return call(a[0], Args(a.begin() + 1, a.end())); }
inline V apply(const Args& a) {
  arity(a, 2, 1000);
  Args r(a.begin() + 1, a.end() - 1);
  for (const V& v : items(a.back())) r.push_back(v);
  return call(a[0], r);
}
inline V mapcar(const Args& a) {
  arity(a, 2, 1000);
  Args ls(a.begin() + 1, a.end()), r;
  for (;;) {
    Args one;
    for (V& l : ls) { if (!l.p) return list_of(r); one.push_back(car(l)); l = cdr(l); }
    r.push_back(call(a[0], one));
  }
}
inline V mapc(const Args& a) { arity(a, 2, 2); for (const V& v : items(a[1])) call(a[0], {v}); return a[1]; }
inline V reduce(const Args& a) {
  arity(a, 2, 2);
  Args l = items(a[1]);
  if (l.empty()) return call(a[0], {});
  V r = l[0];
  for (unsigned long i = 1; i < l.size(); ++i) r = call(a[0], {r, l[i]});
  return r;
}
inline V keep(const Args& a, bool want) {
  arity(a, 2, 2);
  Args r;
  for (const V& v : items(a[1])) if (truth(call(a[0], {v})) == want) r.push_back(v);
  return list_of(r);
}
inline V remove_if(const Args& a) { return keep(a, false); }
inline V remove_if_not(const Args& a) { return keep(a, true); }
inline V find_if(const Args& a) { arity(a, 2, 2); for (const V& v : items(a[1])) if (truth(call(a[0], {v}))) return v; return nil(); }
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
inline V sort(const Args& a) {
  arity(a, 2, 2);
  Args l = items(a[0]);
  merge_sort(l, [&](const V& x, const V& y) { return truth(call(a[1], {x, y})); });
  return list_of(l);
}

inline V reduce_(const Args& a) {
  if (a.size() == 4) {
    if (!is(a[2], T::Sym) || a[2].p->s != ":INITIAL-VALUE") die("reduce: only :initial-value is supported");
    V r = a[3];
    for (const V& v : items(a[1])) r = call(a[0], {r, v});
    return r;
  }
  return reduce(a);
}
inline V find_(const Args& a) {
  arity(a, 2, 2);
  for (const V& v : items(a[1])) if (eql_(a[0], v)) return v;
  return nil();
}
inline V position(const Args& a) {
  arity(a, 2, 2);
  long long i = 0;
  for (const V& v : items(a[1])) { if (eql_(a[0], v)) return num(i); ++i; }
  return nil();
}
inline V count(const Args& a) {
  arity(a, 2, 2);
  long long n = 0;
  for (const V& v : items(a[1])) n += eql_(a[0], v);
  return num(n);
}
inline V every(const Args& a) { arity(a, 2, 2); for (const V& v : items(a[1])) if (!truth(call(a[0], {v}))) return nil(); return tee(); }
inline V some(const Args& a) { arity(a, 2, 2); for (const V& v : items(a[1])) { V r = call(a[0], {v}); if (truth(r)) return r; } return nil(); }
inline V string_(const Args& a) { arity(a, 1, 1); return str(show(a[0], false)); }
inline V string_eq(const Args& a) {
  arity(a, 2, 2);
  return boolean(show(a[0], false) == show(a[1], false));
}
inline V subseq(const Args& a) {
  arity(a, 2, 3);
  bool s = is(a[0], T::Str);
  Args l = s ? Args() : items(a[0]);
  long long n = s ? (long long)a[0].p->s.size() : (long long)l.size(), i = integer(a[1]),
            j = a.size() > 2 && a[2].p ? integer(a[2]) : n;
  if (i < 0 || j < i || j > n) die("subseq: bounds " + std::to_string(i) + " " + std::to_string(j) + " of " + std::to_string(n));
  if (s) return str(a[0].p->s.substr(i, j - i));
  return list_of(Args(l.begin() + i, l.begin() + j));
}
inline V make_array(const Args& a) {
  arity(a, 1, 3);
  long long n = integer(a[0]);
  if (n < 0 || n > (1 << 26)) die("make-array: bad size");
  V init;
  if (a.size() > 1) {
    if (a.size() != 3 || !is(a[1], T::Sym) || a[1].p->s != ":INITIAL-ELEMENT") die("make-array: only :initial-element is supported");
    init = a[2];
  }
  V v = make(T::Vec);
  v.p->vec.assign((unsigned long)n, init);
  return v;
}
inline V& element(const V& v, const V& i) {
  if (!is(v, T::Vec)) die("aref: not an array");
  long long k = integer(i);
  if (k < 0 || k >= (long long)v.p->vec.size()) die("aref: index " + std::to_string(k) + " is out of range");
  return v.p->vec[k];
}
inline V aref(const Args& a) { arity(a, 2, 2); return element(a[0], a[1]); }

// eql by default: numbers and symbols by value, everything else by identity; :test equal by contents
inline std::string key(const V& v, bool equal) {
  if (!v.p) return "n";
  T t = v.p->t;
  bool by_value = t == T::Int || t == T::Float || t == T::Sym || (equal && (t == T::Str || t == T::Cons));
  return std::to_string((int)t) + (by_value ? show(v, true) : std::to_string((unsigned long long)v.p.get()));
}
inline V make_hash_table(const Args& a) {
  V h = make(T::Table);
  if (!a.empty()) {
    if (a.size() != 2 || !is(a[0], T::Sym) || a[0].p->s != ":TEST") die("make-hash-table: only :test is supported");
    bool equal = false;
    if (is(a[1], T::Fun)) equal = truth(call(a[1], {str("a"), str("a")}));
    else if (is(a[1], T::Sym) && (a[1].p->s == "EQUAL" || a[1].p->s == "EQ" || a[1].p->s == "EQL")) equal = a[1].p->s == "EQUAL";
    else die("make-hash-table: only eq, eql and equal tests are supported");
    h.p->i = equal;
  }
  return h;
}
inline Obj& table(const V& v) { if (!is(v, T::Table)) die("not a hash table"); return *v.p; }
inline V gethash(const Args& a) {
  arity(a, 2, 3);
  Obj& h = table(a[1]);
  auto& m = h.table;
  auto it = m.find(key(a[0], h.i));
  return it != m.end() ? it->second.second : a.size() > 2 ? a[2] : nil();
}
inline V puthash(const V& k, const V& h, const V& v) { Obj& t = table(h); t.table[key(k, t.i)] = {k, v}; return v; }
inline V remhash(const Args& a) { arity(a, 2, 2); Obj& t = table(a[1]); return boolean(t.table.erase(key(a[0], t.i))); }
// each entry into a function gets its own tag, so return-from leaves the activation that made it
inline long long tags = 0;
inline V hash_table_count(const Args& a) { arity(a, 1, 1); return num((long long)table(a[0]).table.size()); }

inline V concatenate(const Args& a) {
  if (!is(arg(a, 0), T::Sym) || a[0].p->s != "STRING") die("concatenate: only 'string is supported");
  std::string s;
  for (unsigned long i = 1; i < a.size(); ++i) { if (!is(a[i], T::Str)) die("concatenate: not a string"); s += a[i].p->s; }
  return str(s);
}
inline V string_upcase(const Args& a) {
  arity(a, 1, 1);
  std::string s = show(a[0], false);
  for (char& c : s) if (c >= 'a' && c <= 'z') c -= 32;
  return str(s);
}
inline V print(const Args& a) { arity(a, 1, 1); out("\n" + show(a[0], true) + " "); return a[0]; }
inline V princ(const Args& a) { arity(a, 1, 1); out(show(a[0], false)); return a[0]; }
inline V prin1(const Args& a) { arity(a, 1, 1); out(show(a[0], true)); return a[0]; }
inline V terpri(const Args&) { out("\n"); return nil(); }
inline V write_line(const Args& a) { arity(a, 1, 1); out(show(a[0], false) + "\n"); return a[0]; }
inline V write_string(const Args& a) { arity(a, 1, 1); out(show(a[0], false)); return a[0]; }
inline V format(const Args& a) {
  arity(a, 2, 1000);
  if (!is(a[1], T::Str)) die("format: the control string must be a string");
  const std::string& f = a[1].p->s;
  std::string s;
  unsigned long next = 2;
  for (unsigned long i = 0; i < f.size(); ++i) {
    if (f[i] != '~') { s += f[i]; continue; }
    unsigned long width = 0;
    for (++i; i < f.size() && f[i] >= '0' && f[i] <= '9' && width < 10000; ++i) width = width * 10 + (f[i] - '0');
    char c = i < f.size() ? f[i] : 0;
    auto pad = [&](const std::string& x, bool left) {
      std::string fill(x.size() < width ? width - x.size() : 0, ' ');
      s += left ? fill + x : x + fill;
    };
    if (c == '%') s += '\n';
    else if (c == '~') s += '~';
    else if (c == 'a' || c == 'A') pad(show(arg(a, next++), false), false);
    else if (c == 's' || c == 'S') pad(show(arg(a, next++), true), false);
    else if (c == 'd' || c == 'D') pad(show(arg(a, next++), false), true);
    else die(std::string("format: unsupported directive ~") + c);
  }
  if (!a[0].p) return str(s);
  out(s);
  return nil();
}
}
)ftlc";

}
