// MIT License, see LICENSE
// The C++ that __import("x.d") adds: D's slices, associative arrays and formatting.
#pragma once

namespace Ftl::Plugins::Dlang {

inline constexpr const char* support = R"ftlc(
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

namespace __d {
using string = std::string;

// a slice: copies share the elements, and append grows in place while this slice ends the buffer
template <class T> struct Array {
  struct Buf { std::unique_ptr<T[]> p; unsigned long used = 0, cap = 0; };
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
  T v[N] = {};
  Static() {}
  template <class U> Static(const Array<U>& a) { for (unsigned long i = 0; i < N && i < a.len; ++i) v[i] = a[i]; }
  unsigned long length() const { return N; }
  T* begin() { return v; }
  T* end() { return v + N; }
  const T* begin() const { return v; }
  const T* end() const { return v + N; }
  const T& operator[](unsigned long i) const { return const_cast<Static*>(this)->operator[](i); }
  T& operator[](unsigned long i) {
    if (i >= N) std::fprintf(stderr, "range violation: index %lu of %lu\n", i, N), std::exit(1);
    return v[i];
  }
  Array<T> slice() const { Array<T> r; for (unsigned long i = 0; i < N; ++i) r.push(v[i]); return r; }
  Array<T> slice(unsigned long i, unsigned long j) const { return slice().slice(i, j); }
  Array<T> dup() const { return slice(); }
};
template <class K, class V> struct AA {
  std::shared_ptr<std::map<K, V>> m = std::make_shared<std::map<K, V>>();
  unsigned long length() const { return m->size(); }
  V& operator[](const K& k) const { return (*m)[k]; }
  bool remove(const K& k) const { return m->erase(k); }
};

template <class T> Array<T> lit_of() { return Array<T>(); }
template <class T, class... R> auto lit(T first, R... rest) {
  using E = std::common_type_t<T, R...>;
  Array<E> a;
  a.push(first);
  (a.push(rest), ...);
  return a;
}
template <class T> auto lit(T first) { Array<T> a; a.push(first); return a; }
inline Array<string> lit(const char* first) { Array<string> a; a.push(first); return a; }
template <class... R> Array<string> lit(const char* first, const char* second, R... rest) {
  Array<string> a;
  a.push(first), a.push(second);
  (a.push(rest), ...);
  return a;
}

template <class A, class... I> auto slice(A&& a, I... i) requires requires { a.slice(i...); } { return a.slice(i...); }
template <class A, class I> requires (!std::is_same_v<std::remove_cvref_t<A>, string>) decltype(auto) at(A&& a, const I& i) { return a[i]; }
inline char& at(string& s, unsigned long i) {
  if (i >= s.size()) std::fprintf(stderr, "range violation: index %lu of %zu\n", i, s.size()), std::exit(1);
  return s[i];
}
inline char at(const string& s, unsigned long i) { return at(const_cast<string&>(s), i); }
inline string slice(const string& s) { return s; }
inline string slice(const string& s, unsigned long i, unsigned long j) {
  if (i > j || j > s.size()) std::fprintf(stderr, "range violation: [%lu..%lu] of %zu\n", i, j, s.size()), std::exit(1);
  return s.substr(i, j - i);
}
// a copy of the slice keeps the buffer alive if the loop body appends
template <class T> Array<T> each(const Array<T>& a) { return a; }
template <class T, unsigned long N> Static<T, N>& each(Static<T, N>& a) { return a; }
inline string each(const string& s) { return s; }
template <class K, class V> Array<V> each(const AA<K, V>& a) { Array<V> r; for (auto& [k, v] : *a.m) r.push(v); return r; }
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
    if (*f == '%' && f[1] == '%') ++f;
    out += *f;
  }
}
template <class T, class... R> void format_to(string& out, const char* f, const T& v, const R&... rest) {
  for (; *f; ++f) {
    if (*f != '%') { out += *f; continue; }
    if (f[1] == '%') { out += '%'; ++f; continue; }
    char spec[32] = {'%'};
    int n = 1;
    for (++f; *f && n < 24 && (*f == '-' || *f == '+' || *f == '.' || *f == ' ' || (*f >= '0' && *f <= '9')); ++f) spec[n++] = *f;
    char c = *f ? *f++ : 's';
    const char* allowed = std::is_integral_v<T> || std::is_enum_v<T> ? "sdiuxXoc" : std::is_floating_point_v<T> ? "seEfFgGaA" : "s";
    if (!std::strchr(allowed, c)) std::fprintf(stderr, "format: %%%c does not fit its argument\n", c), std::exit(1);
    char buf[512];
    if constexpr (std::is_integral_v<T> || std::is_enum_v<T>) {
      if (c != 's') {
        spec[n] = 'l', spec[n + 1] = 'l', spec[n + 2] = c;
        std::snprintf(buf, sizeof buf, spec, (long long)v);
        out += buf;
        format_to(out, f, rest...);
        return;
      }
    } else if constexpr (std::is_floating_point_v<T>) {
      if (c != 's') {
        spec[n] = c;
        std::snprintf(buf, sizeof buf, spec, (double)v);
        out += buf;
        format_to(out, f, rest...);
        return;
      }
    }
    spec[n] = 's';
    std::snprintf(buf, sizeof buf, spec, str(v).c_str());
    out += buf;
    format_to(out, f, rest...);
    return;
  }
}
template <class... A> string format(const string& f, const A&... a) { string s; format_to(s, f.c_str(), a...); return s; }
template <class... A> struct writef { writef(const string& f, const A&... a) { std::fputs(format(f, a...).c_str(), stdout); } };
template <class... A> writef(const string&, const A&...) -> writef<A...>;
template <class... A> struct writefln { writefln(const string& f, const A&... a) { std::fputs(format(f, a...).c_str(), stdout); std::putchar('\n'); } };
template <class... A> writefln(const string&, const A&...) -> writefln<A...>;

template <class T, class U> T to(const U& v) {
  if constexpr (std::is_same_v<T, string>) return str(v);
  else if constexpr (std::is_convertible_v<const U&, string>) {
    const string s = v;
    if constexpr (std::is_floating_point_v<T>) return (T)std::strtod(s.c_str(), nullptr);
    else return (T)std::strtoll(s.c_str(), nullptr, 10);
  } else return (T)v;
}
template <class A, class B> auto max(const A& a, const B& b) { return a < b ? b : a; }
template <class A, class B> auto min(const A& a, const B& b) { return b < a ? b : a; }
inline void check(bool ok, const char* msg = "Assertion failure") {
  if (!ok) std::fprintf(stderr, "%s\n", msg), std::exit(1);
}
}
)ftlc";

}
