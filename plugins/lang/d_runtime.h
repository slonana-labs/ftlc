// MIT License, see LICENSE
// The C++ that __import("x.d") adds: D's slices, associative arrays and formatting.
#pragma once

namespace Ftl::Plugins::Dlang {

inline constexpr const char* support = R"ftlc(
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace __d {
using string = std::string;

// a slice: copies share the elements, and append grows in place while this slice ends the buffer
template <class T> struct Array {
  // the last few outgrown buffers stay alive, so a pointer or ref taken just before an append stays valid
  struct Buf { std::shared_ptr<T[]> p, older[8]; unsigned long used = 0, cap = 0; };
  std::shared_ptr<Buf> b;
  unsigned long off = 0, len = 0;
  Array() {}
  explicit Array(unsigned long n) { grow(n); len = b ? b->used = n : 0; }
  static void fits(unsigned long n) {
    if (n > (~0ul >> 2) / sizeof(T)) std::fprintf(stderr, "out of memory: array of %lu elements\n", n), std::exit(1);
  }
  template <class U> Array(const Array<U>& o) { for (const U& x : o) push((T)x); }
  unsigned long length() const { return len; }
  T* begin() const { return b ? b->p.get() + off : nullptr; }
  T* end() const { return begin() + len; }
  T& operator[](unsigned long i) const {
    if (i >= len) std::fprintf(stderr, "range violation: index %lu of %lu\n", i, len), std::exit(1);
    return begin()[i];
  }
  Array slice() const { return *this; }
  Array slice(unsigned long i, unsigned long j) const {
    if (i > j || j > len) std::fprintf(stderr, "range violation: [%lu..%lu] of %lu\n", i, j, len), std::exit(1);
    Array r = *this;
    r.off += i, r.len = j - i;
    return r;
  }
  void grow(unsigned long n) {
    fits(n);
    if (b && off + n <= b->cap && off + len == b->used) return;
    unsigned long cap = n < 4 ? 4 : n * 2;
    auto nb = std::make_shared<Buf>();
    nb->p.reset(new T[cap]());
    for (unsigned long i = 0; i < len; ++i) nb->p[i] = begin()[i];
    nb->used = len, nb->cap = cap;
    if (b) {
      nb->older[0] = b->p;
      for (int k = 1; k < 8; ++k) nb->older[k] = b->older[k - 1];
    }
    b = nb, off = 0;
  }
  void push(T v) { grow(len + 1); b->p[off + len] = std::move(v); b->used = off + ++len; }
  Array dup() const { Array r; for (const T& x : *this) r.push(x); return r; }
  Array& operator+=(const T& v) { push(v); return *this; }
  Array& operator+=(const Array& o) { Array c = o.dup(); for (const T& x : c) push(x); return *this; }
  friend Array operator+(const Array& a, const Array& c) { Array r = a.dup(); r += c; return r; }
  friend Array operator+(const Array& a, const T& v) { Array r = a.dup(); r.push(v); return r; }
  friend bool operator==(const Array& a, const Array& c) {
    if (a.len != c.len) return false;
    for (unsigned long i = 0; i < a.len; ++i)
      if (!(a.begin()[i] == c.begin()[i])) return false;
    return true;
  }
};
template <class T, unsigned long N> struct Static {
  // the elements live in a buffer, so a slice of it shares them; copying the array copies them
  Array<T> v;
  Static() : v(N) {}
  Static(const Static& o) : v(o.v.dup()) {}
  Static& operator=(const Static& o) { for (unsigned long i = 0; i < N; ++i) v[i] = o.v[i]; return *this; }
  template <class U> Static(const Array<U>& a) : v(N) {
    if (a.len != N) std::fprintf(stderr, "range violation: %lu elements for an array of %lu\n", a.len, N), std::exit(1);
    for (unsigned long i = 0; i < N; ++i) v[i] = a[i];
  }
  unsigned long length() const { return N; }
  T* begin() const { return v.begin(); }
  T* end() const { return v.end(); }
  T& operator[](unsigned long i) const { return v[i]; }
  Array<T> slice() const { return v; }
  Array<T> slice(unsigned long i, unsigned long j) const { return v.slice(i, j); }
  Array<T> dup() const { return v.dup(); }
};
template <class K, class V> struct AA {
  std::shared_ptr<std::map<K, V>> m = std::make_shared<std::map<K, V>>();
  unsigned long length() const { return m->size(); }
  V& operator[](const K& k) const { return (*m)[k]; }
  bool remove(const K& k) const { return m->erase(k); }
};

// an array literal; a braced list, so its elements are evaluated left to right
template <class... A> struct Lit {
  using C = std::common_type_t<A...>;
  Array<std::conditional_t<std::is_same_v<C, const char*>, string, C>> v;
  Lit(const A&... a) { (v.push(a), ...); }
  auto operator()() { return v; }
};
template <class... A> Lit(A...) -> Lit<A...>;
template <class L> auto take(L l) { return l(); }
// what an `out` parameter starts from: D's init of an enum is its first member
template <class T> T init_of(const T& v) {
  if constexpr (std::is_enum_v<T>) return first_of(v);
  else return T{};
}

// an index or bound that used `$` is a function of the length
template <class A, class I> decltype(auto) pick(A&& a, const I& i) {
  if constexpr (std::is_invocable_v<const I&, unsigned long>) return i((unsigned long)a.length());
  else return (i);
}
template <class A> auto slice(A&& a) requires requires { a.slice(); } { return a.slice(); }
template <class A, class I, class J> auto slice(A&& a, const I& i, const J& j) requires requires { a.slice(0ul, 0ul); } {
  return a.slice(pick(a, i), pick(a, j));
}
template <class A, class I> requires (!std::is_same_v<std::remove_cvref_t<A>, string>) decltype(auto) at(A&& a, const I& i) {
  return a[pick(a, i)];
}
template <class I> char& at(string& s, const I& x) {
  unsigned long i = pick(s, x);
  if (i >= s.size()) std::fprintf(stderr, "range violation: index %lu of %zu\n", i, s.size()), std::exit(1);
  return s[i];
}
template <class I> char at(const string& s, const I& i) { return at(const_cast<string&>(s), i); }
inline string slice(const string& s) { return s; }
template <class I, class J> string slice(const string& s, const I& x, const J& y) {
  unsigned long i = pick(s, x), j = pick(s, y);
  if (i > j || j > s.size()) std::fprintf(stderr, "range violation: [%lu..%lu] of %zu\n", i, j, s.size()), std::exit(1);
  return s.substr(i, j - i);
}

// foreach over lo .. hi: both read once, the variable is a copy
template <class T> struct Range {
  T a, b;
  struct It {
    T i;
    T operator*() const { return i; }
    void operator++() { ++i; }
    bool operator!=(const It& o) const { return i < o.i; }
  };
  It begin() const { return {a}; }
  It end() const { return {b}; }
};
template <class T> struct Reverse {
  T a, b;
  struct It {
    T i;
    T operator*() const { return i - 1; }
    void operator++() { --i; }
    bool operator!=(const It& o) const { return i > o.i; }
  };
  It begin() const { return {b}; }
  It end() const { return {a}; }
};
template <class A, class B> auto range(A a, B b) { using T = std::common_type_t<A, B>; return Range<T>{(T)a, (T)b}; }
template <class A, class B> auto rrange(A a, B b) { using T = std::common_type_t<A, B>; return Reverse<T>{(T)a, (T)b}; }

// a copy of the slice keeps the buffer alive if the loop body appends
template <class T> Array<T> each(const Array<T>& a) { return a; }
template <class T, unsigned long N> Static<T, N>& each(Static<T, N>& a) { return a; }
inline string each(const string& s) { return s; }
// the values of a map in place, so `foreach (ref v; aa)` changes the map
template <class K, class V> struct Values {
  std::shared_ptr<std::map<K, V>> m;
  struct It {
    typename std::map<K, V>::iterator i;
    V& operator*() const { return i->second; }
    void operator++() { ++i; }
    bool operator!=(const It& o) const { return i != o.i; }
  };
  It begin() const { return {m->begin()}; }
  It end() const { return {m->end()}; }
};
template <class K, class V> Values<K, V> each(const AA<K, V>& a) { return {a.m}; }
template <class A> auto pairs(const A& a) {
  using V = std::remove_cvref_t<decltype(*a.begin())>;
  Array<std::pair<unsigned long, V>> r;
  unsigned long i = 0;
  for (const V& v : a) r.push({i++, v});
  return r;
}
template <class K, class V> auto pairs(const AA<K, V>& a) {
  Array<std::pair<K, V>> r;
  for (auto& [k, v] : *a.m) r.push({k, v});
  return r;
}

inline string str(bool b) { return b ? "true" : "false"; }
inline string str(char c) { return string(1, c); }
inline string str(const string& s) { return s; }
inline string str(const char* s) { return s; }
inline string str(double v) { char b[64]; std::snprintf(b, sizeof b, "%g", v); return b; }
inline string str(float v) { return str((double)v); }
template <class T> requires std::is_integral_v<T> string str(T v) {
  if constexpr (std::is_signed_v<T>) return std::to_string((long long)v);
  else return std::to_string((unsigned long long)v);
}

template <class T> string elem(const T& v) {
  if constexpr (std::is_same_v<T, string>) return "\"" + v + "\"";
  else if constexpr (std::is_same_v<T, char>) return "'" + string(1, v) + "'";
  else return str(v);
}
template <class It> string list(It b, It e) {
  string s = "[";
  for (It i = b; i != e; ++i) s += (i == b ? "" : ", ") + elem(*i);
  return s + "]";
}
template <class T> string str(const Array<T>& a) { return list(a.begin(), a.end()); }
template <class T, unsigned long N> string str(const Static<T, N>& a) { return list(a.begin(), a.end()); }
template <class K, class V> string str(const AA<K, V>& a) {
  string s = "[";
  for (auto& [k, v] : *a.m) s += (s.size() > 1 ? ", " : "") + elem(k) + ":" + elem(v);
  return s + "]";
}

// objects, not functions: a braced list evaluates its arguments left to right, as D does
template <class... A> struct write { write(const A&... a) { (std::fputs(str(a).c_str(), stdout), ...); } };
template <class... A> write(const A&...) -> write<A...>;
template <class... A> struct writeln { writeln(const A&... a) { (std::fputs(str(a).c_str(), stdout), ...); std::putchar('\n'); } };
template <class... A> writeln(const A&...) -> writeln<A...>;

inline void format_to(string& out, const char* f) {
  for (; *f; ++f) {
    if (*f == '%') {
      if (f[1] != '%') std::fprintf(stderr, "format: orphan specifier %s\n", f), std::exit(1);
      ++f;
    }
    out += *f;
  }
}
template <class... X> string print_one(const char* spec, X... x) {
  int n = std::snprintf(nullptr, 0, spec, x...);
  string s(n > 0 ? n : 0, '\0');
  if (n > 0) std::snprintf(s.data(), s.size() + 1, spec, x...);
  return s;
}
inline bool one_of(char c, const char* set) {
  for (; *set; ++set)
    if (*set == c) return true;
  return false;
}
template <class T, class... R> void format_to(string& out, const char* f, const T& v, const R&... rest) {
  for (; *f; ++f) {
    if (*f != '%') { out += *f; continue; }
    if (f[1] == '%') { out += '%'; ++f; continue; }
    char spec[32] = {'%'};
    int n = 1;
    for (++f; *f && n < 24 && (one_of(*f, "-+. ") || (*f >= '0' && *f <= '9')); ++f) spec[n++] = *f;
    char c = *f ? *f++ : 's';
    constexpr bool whole = std::is_integral_v<T> || std::is_enum_v<T>;
    constexpr bool real = std::is_floating_point_v<T>;
    const char* allowed = whole ? "sdiuxXoceEfFgGaA" : real ? "seEfFgGaA" : "s";
    if (!one_of(c, allowed)) std::fprintf(stderr, "format: %%%c does not fit its argument\n", c), std::exit(1);
    bool done = false;
    if constexpr (whole || real) {
      if (one_of(c, "eEfFgGaA")) spec[n] = c, out += print_one(spec, (double)v), done = true;
    }
    if constexpr (whole) {
      if (!done && c != 's') {
        unsigned long long bits;
        bool negative = false;
        // %x and %o show the bits of the value's own width, as D does
        if constexpr (std::is_enum_v<T> || std::is_same_v<T, bool>) bits = (unsigned long long)(long long)v;
        else {
          negative = std::is_signed_v<decltype(+v)>;
          if (one_of(c, "xXo")) bits = (unsigned long long)(std::make_unsigned_t<T>)v;
          else bits = (unsigned long long)(long long)v;
        }
        if (c == 'c') out += (char)bits;
        else {
          char conv = (c == 'd' || c == 'i') && !negative ? 'u' : c;
          spec[n] = 'l', spec[n + 1] = 'l', spec[n + 2] = conv;
          out += print_one(spec, bits);
        }
        done = true;
      }
    }
    if (!done) spec[n] = 's', out += print_one(spec, str(v).c_str());
    format_to(out, f, rest...);
    return;
  }
}
template <class... A> string format(const string& f, const A&... a) { string s; format_to(s, f.c_str(), a...); return s; }
template <class... A> struct writef { writef(const string& f, const A&... a) { std::fputs(format(f, a...).c_str(), stdout); } };
template <class... A> writef(const string&, const A&...) -> writef<A...>;
template <class... A> struct writefln { writefln(const string& f, const A&... a) { std::fputs(format(f, a...).c_str(), stdout); std::putchar('\n'); } };
template <class... A> writefln(const string&, const A&...) -> writefln<A...>;

template <class T> constexpr bool counts = std::is_integral_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, char>;
// std.conv.to: text that is not a number, or a number that does not fit, stops the program
template <class T, class U> T to(const U& v) {
  auto bad = [] { std::fprintf(stderr, "std.conv.ConvException: conversion does not fit\n"); std::exit(1); };
  if constexpr (std::is_same_v<T, string>) return str(v);
  else if constexpr (std::is_convertible_v<const U&, string>) {
    const string s = v;
    char* end = nullptr;
    errno = 0;
    if (s.empty() || s[0] == ' ') bad();
    T r{};
    if constexpr (std::is_floating_point_v<T>) r = (T)std::strtod(s.c_str(), &end);
    else if constexpr (std::is_unsigned_v<T>) {
      unsigned long long x = std::strtoull(s.c_str(), &end, 10);
      if (s[0] == '-' || (unsigned long long)(T)x != x) bad();
      r = (T)x;
    } else {
      long long x = std::strtoll(s.c_str(), &end, 10);
      if ((long long)(T)x != x) bad();
      r = (T)x;
    }
    if (errno || end != s.c_str() + s.size()) bad();
    return r;
  } else {
    if constexpr (counts<T> && counts<U>) {
      if (!std::in_range<T>(v)) bad();
    }
    return (T)v;
  }
}
// T.max and T.min of the integer types
template <class T> constexpr T max_of = std::is_signed_v<T> ? (T)(~0ull >> (65 - 8 * sizeof(T))) : (T)~0ull;
template <class T> constexpr T min_of = std::is_signed_v<T> ? (T)(-max_of<T> - 1) : (T)0;
// mixed signedness compares by value
template <class A, class B> bool below(const A& a, const B& b) {
  if constexpr (counts<A> && counts<B>) return std::cmp_less(a, b);
  else return a < b;
}
template <class A, class B> auto max(const A& a, const B& b) { using C = std::common_type_t<A, B>; return below(a, b) ? (C)b : (C)a; }
template <class A, class B> auto min(const A& a, const B& b) {
  if constexpr (counts<A> && counts<B> && std::is_signed_v<A> != std::is_signed_v<B>) {
    using C = std::make_signed_t<std::common_type_t<A, B>>;
    return below(b, a) ? (C)b : (C)a;
  } else {
    using C = std::common_type_t<A, B>;
    return below(b, a) ? (C)b : (C)a;
  }
}
inline void check(bool ok, const char* msg = "Assertion failure") {
  if (!ok) std::fprintf(stderr, "%s\n", msg), std::exit(1);
}
}
)ftlc";

}
