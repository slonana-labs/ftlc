// MIT License, see LICENSE
// The C++ that __import("x.pl") adds: terms, unification, the solver and builtins.
#pragma once

namespace Ftl::Plugins::Prolog {

inline constexpr const char* support = R"ftlc(
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace __pl {
enum Tag { REF, ATM, INT, FLT, STR, CMP, ARG };
struct Term {
  Tag tag;
  int name = 0, n = 0;
  long long i = 0;
  double f = 0;
  Term* ref = nullptr;
  Term** args = nullptr;
};
[[noreturn]] inline void die(const std::string& m) { std::fflush(stdout); std::fprintf(stderr, "prolog error: %s\n", m.c_str()); std::exit(1); }

inline std::vector<std::string>& names() { static std::vector<std::string> v; return v; }
inline int intern(const std::string& s) {
  static std::map<std::string, int> m;
  auto it = m.find(s);
  if (it != m.end()) return it->second;
  names().push_back(s);
  return m[s] = (int)names().size() - 1;
}

// terms made while solving live here and are dropped on backtracking
struct Arena {
  static constexpr unsigned long size = 1 << 20;
  std::vector<char*> blocks;
  unsigned long block = 0, used = 0;
  void* get(unsigned long n) {
    n = (n + 15) & ~15ul;
    if (n > size) die("a term is too large");
    if (blocks.empty()) blocks.push_back((char*)std::malloc(size));
    if (used + n > size) {
      if (++block == blocks.size()) {
        if (blocks.size() > 2048) die("out of memory: this recursion is too deep for the plugin, which has no garbage collector");
        blocks.push_back((char*)std::malloc(size));
      }
      used = 0;
    }
    void* p = blocks[block] + used;
    used += n;
    return p;
  }
};
inline Arena& arena() { static Arena a; return a; }

inline Term* node(Tag t, bool keep) {
  Term* p = keep ? new Term : new (arena().get(sizeof(Term))) Term;
  p->tag = t;
  return p;
}
inline Term* var(bool keep = false) { Term* p = node(REF, keep); p->ref = p; return p; }
inline Term* atom(const std::string& s, bool keep = false) { Term* p = node(ATM, keep); p->name = intern(s); return p; }
inline Term* num(long long i, bool keep = false) { Term* p = node(INT, keep); p->i = i; return p; }
inline Term* flo(double f, bool keep = false) { Term* p = node(FLT, keep); p->f = f; return p; }
inline Term* str(const std::string& s, bool keep = false) { Term* p = node(STR, keep); p->name = intern(s); return p; }
inline Term* comp(int name, int n, bool keep = false) {
  Term* p = node(CMP, keep);
  p->name = name, p->n = n;
  p->args = keep ? new Term*[n] : (Term**)arena().get(n * sizeof(Term*));
  return p;
}
inline Term* deref(Term* t) {
  while (t->tag == REF && t->ref != t) t = t->ref;
  return t;
}
inline Term* mk(const std::string& f, const std::vector<Term*>& a, bool keep = false) {
  Term* p = comp(intern(f), (int)a.size(), keep);
  for (unsigned long k = 0; k < a.size(); ++k) p->args[k] = a[k];
  return p;
}
inline bool is_atom(Term* t, const char* s) { return t->tag == ATM && names()[t->name] == s; }
inline bool is_comp(Term* t, const char* s, int n) { return t->tag == CMP && t->n == n && names()[t->name] == s; }

struct Thrown { Term* ball; };
[[noreturn]] inline void raise(Term* formal) { throw Thrown{mk("error", {formal, var()})}; }
[[noreturn]] inline void instantiation() { raise(atom("instantiation_error")); }
[[noreturn]] inline void type_error(const char* what, Term* t) { raise(mk("type_error", {atom(what), t})); }

// ---- writing
struct Op { const char* name; int prec; const char* type; };
inline const Op* find_op(const std::string& s, bool prefix) {
  static const Op ops[] = {{":-", 1200, "xfx"}, {"-->", 1200, "xfx"}, {":-", 1200, "fx"}, {"?-", 1200, "fx"}, {"dynamic", 1150, "fx"},
    {";", 1100, "xfy"}, {"|", 1100, "xfy"}, {"->", 1050, "xfy"}, {",", 1000, "xfy"}, {"\\+", 900, "fy"}, {"=", 700, "xfx"},
    {"\\=", 700, "xfx"}, {"==", 700, "xfx"}, {"\\==", 700, "xfx"}, {"@<", 700, "xfx"}, {"@>", 700, "xfx"}, {"@=<", 700, "xfx"},
    {"@>=", 700, "xfx"}, {"=..", 700, "xfx"}, {"is", 700, "xfx"}, {"=:=", 700, "xfx"}, {"=\\=", 700, "xfx"}, {"<", 700, "xfx"},
    {">", 700, "xfx"}, {"=<", 700, "xfx"}, {">=", 700, "xfx"}, {"+", 500, "yfx"}, {"-", 500, "yfx"}, {"/\\", 500, "yfx"},
    {"\\/", 500, "yfx"}, {"xor", 500, "yfx"}, {"*", 400, "yfx"}, {"/", 400, "yfx"}, {"//", 400, "yfx"}, {"mod", 400, "yfx"},
    {"rem", 400, "yfx"}, {"div", 400, "yfx"}, {"<<", 400, "yfx"}, {">>", 400, "yfx"}, {"**", 200, "xfx"}, {"^", 200, "xfy"},
    {"-", 200, "fy"}, {"+", 200, "fy"}, {"\\", 200, "fy"}};
  for (const Op& o : ops)
    if (s == o.name && (o.type[0] == 'f') == prefix) return &o;
  return nullptr;
}
inline bool symbol_char(char c) { for (const char* p = "+-*/\\^<>=~:.?@#&$"; *p; ++p) if (*p == c) return true; return false; }
inline bool word_char(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }
inline std::string quote_atom(const std::string& s) {
  if (s == "[]" || s == "!" || s == ";" || s == "{}") return s;
  bool plain = !s.empty() && s[0] >= 'a' && s[0] <= 'z';
  for (char c : s) plain &= word_char(c);
  bool sym = !s.empty();
  for (char c : s) sym &= symbol_char(c);
  if (plain || sym) return s;
  std::string r = "'";
  for (char c : s) {
    if (c == '\'' || c == '\\') r += '\\', r += c;
    else if (c == '\n') r += "\\n";
    else r += c;
  }
  return r + "'";
}
// the shortest digits, placed as SWI-Prolog places them
inline std::string show_float(double f) {
  if (std::isinf(f) || std::isnan(f)) die("float overflow");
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
  if (point <= -4 || point > n + 3 && f != 0 || point > 16) {
    std::snprintf(b, sizeof b, "e%+03d", point - 1);
    return sign + digits[0] + "." + (n > 1 ? digits.substr(1) : "0") + b;
  }
  if (point <= 0) return sign + "0." + std::string(-point, '0') + digits;
  if (point >= n) return sign + digits + std::string(point - n, '0') + ".0";
  return sign + digits.substr(0, point) + "." + digits.substr(point);
}
inline void append(std::string& out, const std::string& s) {
  // keep two symbol or word runs apart
  if (!out.empty() && !s.empty() && ((symbol_char(out.back()) && symbol_char(s[0])) || (word_char(out.back()) && word_char(s[0]))))
    out += ' ';
  out += s;
}
inline void show(std::string& out, Term* t, bool quoted, int max, int depth) {
  if (depth > 3000) die("a term is too deep to write (or cyclic)");
  t = deref(t);
  if (t->tag == REF) return append(out, "_G" + std::to_string((unsigned long long)t % 100000));
  if (t->tag == INT) return append(out, std::to_string(t->i));
  if (t->tag == FLT) return append(out, show_float(t->f));
  if (t->tag == STR) return append(out, quoted ? "\"" + names()[t->name] + "\"" : names()[t->name]);
  const std::string& f = names()[t->name];
  if (t->tag == ATM) {
    std::string s = quoted ? quote_atom(f) : f;
    bool op = (find_op(f, false) || find_op(f, true)) && max < 999;
    return append(out, op ? "(" + s + ")" : s);
  }
  if (f == "[|]" && t->n == 2) {
    append(out, "[");
    for (;;) {
      show(out, t->args[0], quoted, 999, depth + 1);
      Term* rest = deref(t->args[1]);
      if (is_comp(rest, "[|]", 2)) { out += ','; t = rest; if (++depth > 100000) die("a list is too long to write"); continue; }
      if (!is_atom(rest, "[]")) { out += '|'; show(out, rest, quoted, 999, depth + 1); }
      break;
    }
    out += ']';
    return;
  }
  if (f == "$VAR" && t->n == 1 && deref(t->args[0])->tag == INT) {
    long long v = deref(t->args[0])->i;
    return append(out, std::string(1, char('A' + v % 26)) + (v >= 26 ? std::to_string(v / 26) : ""));
  }
  if (f == "{}" && t->n == 1) {
    out += '{';
    show(out, t->args[0], quoted, 1200, depth + 1);
    out += '}';
    return;
  }
  const Op* o = t->n == 2 ? find_op(f, false) : t->n == 1 ? find_op(f, true) : nullptr;
  std::string name = quoted ? quote_atom(f) : f;
  if (o) {
    int left = o->type[0] == 'y' ? o->prec : o->prec - 1, right = o->type[o->type[1] == 'f' ? 2 : 1] == 'y' ? o->prec : o->prec - 1;
    bool paren = o->prec > max;
    if (paren) append(out, "(");
    if (t->n == 2) {
      show(out, t->args[0], quoted, left, depth + 1);
      if (f == ",") out += ",";
      else if (f == "->" || f == ":-" || f == "-->") out += f;
      else if (word_char(f[0])) out += " " + f + " ";
      else append(out, f);
      show(out, t->args[1], quoted, right, depth + 1);
    } else {
      append(out, name);
      Term* a = deref(t->args[0]);
      // -(1) is not the number -1, and -(-(a)) is not --
      if ((f == "-" || f == "+") && (a->tag == INT || a->tag == FLT)) out += ' ';
      else if (word_char(f.back()) || (a->tag == ATM && find_op(names()[a->name], false))) out += ' ';
      show(out, a, quoted, right, depth + 1);
    }
    if (paren) out += ')';
    return;
  }
  append(out, name);
  out += '(';
  for (int k = 0; k < t->n; ++k) {
    if (k) out += ',';
    show(out, t->args[k], quoted, 999, depth + 1);
  }
  out += ')';
}
inline std::string text_of(Term* t, bool quoted = false) {
  std::string s;
  show(s, t, quoted, 1200, 0);
  return s;
}

// ---- the database
struct Clause { Term* head; Term* body; int vars; };
struct Pred { std::shared_ptr<std::vector<Clause*>> clauses = std::make_shared<std::vector<Clause*>>(); };
inline std::map<std::pair<int, int>, Pred>& database() { static std::map<std::pair<int, int>, Pred> d; return d; }

inline Term* rename(Term* t, Term** vars) {
  if (t->tag == ARG) {
    Term*& v = vars[t->i];
    if (!v) v = var();
    return v;
  }
  if (t->tag != CMP) return t;
  Term* c = comp(t->name, t->n);
  for (int k = 0; k < t->n; ++k) c->args[k] = rename(t->args[k], vars);
  return c;
}
// a copy outside the arena, its variables numbered
inline Term* keep(Term* t, std::vector<Term*>& seen, int depth = 0) {
  if (depth > 100000) die("a term is too deep to copy (or cyclic)");
  t = deref(t);
  if (t->tag == REF) {
    for (unsigned long k = 0; k < seen.size(); ++k)
      if (seen[k] == t) { Term* a = node(ARG, true); a->i = (long long)k; return a; }
    seen.push_back(t);
    Term* a = node(ARG, true);
    a->i = (long long)seen.size() - 1;
    return a;
  }
  if (t->tag != CMP) { Term* c = new Term(*t); return c; }
  Term* c = comp(t->name, t->n, true);
  for (int k = 0; k < t->n; ++k) c->args[k] = keep(t->args[k], seen, depth + 1);
  return c;
}
inline void add_clause(Term* head, Term* body, int vars, bool front) {
  head = deref(head);
  if (head->tag != ATM && head->tag != CMP) type_error("callable", head);
  Pred& p = database()[{head->name, head->n}];
  if (p.clauses.use_count() > 1) p.clauses = std::make_shared<std::vector<Clause*>>(*p.clauses);
  Clause* c = new Clause{head, body, vars};
  if (front) p.clauses->insert(p.clauses->begin(), c);
  else p.clauses->push_back(c);
}
inline void assert_term(Term* t, bool front) {
  t = deref(t);
  Term* body = atom("true");
  if (is_comp(t, ":-", 2)) body = t->args[1], t = deref(t->args[0]);
  if (t->tag != ATM && t->tag != CMP) type_error("callable", t);
  std::vector<Term*> seen;
  Term* h = keep(t, seen);
  Term* b = keep(body, seen);
  add_clause(h, b, (int)seen.size(), front);
}

// ---- unification and order
inline std::vector<Term*>& trail() { static std::vector<Term*> t; return t; }
inline void bind(Term* v, Term* to) { v->ref = to; trail().push_back(v); }
inline bool unify(Term* a, Term* b) {
  for (int step = 0;; ++step) {
    if (step > 10000000) die("unification does not end (a cyclic term?)");
    a = deref(a), b = deref(b);
    if (a == b) return true;
    if (a->tag == REF) return bind(a, b), true;
    if (b->tag == REF) return bind(b, a), true;
    if (a->tag != b->tag) return false;
    if (a->tag == INT) return a->i == b->i;
    if (a->tag == FLT) return a->f == b->f;
    if (a->tag == ATM || a->tag == STR) return a->name == b->name;
    if (a->name != b->name || a->n != b->n) return false;
    for (int k = 0; k + 1 < a->n; ++k)
      if (!unify(a->args[k], b->args[k])) return false;
    Term* x = a->args[a->n - 1];
    b = b->args[b->n - 1], a = x;
  }
}
// standard order: Var < Number < String < Atom < Compound
inline int compare(Term* a, Term* b) {
  a = deref(a), b = deref(b);
  if (a == b) return 0;
  auto rank = [](Term* t) { return t->tag == REF ? 0 : t->tag == INT || t->tag == FLT ? 1 : t->tag == STR ? 2 : t->tag == ATM ? 3 : 4; };
  if (rank(a) != rank(b)) return rank(a) < rank(b) ? -1 : 1;
  if (rank(a) == 0) return a < b ? -1 : 1;
  if (rank(a) == 1) {
    double x = a->tag == INT ? (double)a->i : a->f, y = b->tag == INT ? (double)b->i : b->f;
    if (a->tag == INT && b->tag == INT) return a->i < b->i ? -1 : a->i > b->i;
    if (x != y) return x < y ? -1 : 1;
    return a->tag == b->tag ? 0 : a->tag == FLT ? -1 : 1;
  }
  if (rank(a) == 2 || rank(a) == 3) { int c = names()[a->name].compare(names()[b->name]); return c < 0 ? -1 : c > 0; }
  if (a->n != b->n) return a->n < b->n ? -1 : 1;
  if (a->name != b->name) return names()[a->name] < names()[b->name] ? -1 : 1;
  for (int k = 0; k < a->n; ++k)
    if (int c = compare(a->args[k], b->args[k])) return c;
  return 0;
}

// ---- arithmetic
struct Num { bool real; long long i; double f; double d() const { return real ? f : (double)i; } };
inline Num whole(long long i) { return {false, i, 0}; }
inline Num real(double f) {
  if (std::isnan(f) || std::isinf(f)) raise(mk("evaluation_error", {atom("float_overflow")}));
  return {true, 0, f};
}
inline long long need_int(Num n) { if (n.real) type_error("integer", flo(n.f)); return n.i; }
inline Num overflow() { die("integer overflow (no big integers)"); }
inline Num eval(Term* t, int depth = 0) {
  if (depth > 10000) die("an arithmetic expression is too deep");
  t = deref(t);
  if (t->tag == INT) return whole(t->i);
  if (t->tag == FLT) return {true, 0, t->f};
  if (t->tag == REF) instantiation();
  if (t->tag == STR && names()[t->name].size() == 1) return whole((unsigned char)names()[t->name][0]);
  const std::string& f = names()[t->name];
  if (t->tag == ATM) {
    if (f == "pi") return real(3.14159265358979323846);
    if (f == "e") return real(2.71828182845904523536);
    if (f == "inf" || f == "max_tagged_integer") die("arithmetic constant " + f + " is not supported");
    type_error("evaluable", t);
  }
  if (t->n == 1) {
    if (f == "[|]") die("evaluating a list is not supported");
    Num a = eval(t->args[0], depth + 1);
    long long r;
    if (f == "-") return a.real ? real(-a.f) : __builtin_sub_overflow(0ll, a.i, &r) ? overflow() : whole(r);
    if (f == "+") return a;
    if (f == "abs") return a.real ? real(std::fabs(a.f)) : a.i >= 0 ? a : __builtin_sub_overflow(0ll, a.i, &r) ? overflow() : whole(r);
    if (f == "sign") return a.real ? real(a.f > 0 ? 1.0 : a.f < 0 ? -1.0 : 0.0) : whole(a.i > 0 ? 1 : a.i < 0 ? -1 : 0);
    if (f == "float") return real(a.d());
    if (f == "sqrt") return a.d() < 0 ? (raise(mk("evaluation_error", {atom("undefined")})), a) : real(std::sqrt(a.d()));
    if (f == "sin") return real(std::sin(a.d()));
    if (f == "cos") return real(std::cos(a.d()));
    if (f == "atan") return real(std::atan(a.d()));
    if (f == "exp") return real(std::exp(a.d()));
    if (f == "log") return a.d() <= 0 ? (raise(mk("evaluation_error", {atom("undefined")})), a) : real(std::log(a.d()));
    if (f == "integer" || f == "truncate" || f == "floor" || f == "ceiling" || f == "round") {
      if (!a.real) return a;
      double x = f == "truncate" ? std::trunc(a.f) : f == "floor" ? std::floor(a.f) : f == "ceiling" ? std::ceil(a.f) : std::round(a.f);
      if (x >= 9.2e18 || x <= -9.2e18) return overflow();
      return whole((long long)x);
    }
    if (f == "\\") return whole(~need_int(a));
    type_error("evaluable", mk("/", {atom(f), num(1)}));
  }
  if (t->n == 2) {
    Num a = eval(t->args[0], depth + 1), b = eval(t->args[1], depth + 1);
    long long r;
    bool ints = !a.real && !b.real;
    auto zero = [] { raise(mk("evaluation_error", {atom("zero_divisor")})); };
    if (f == "+") return !ints ? real(a.d() + b.d()) : __builtin_add_overflow(a.i, b.i, &r) ? overflow() : whole(r);
    if (f == "-") return !ints ? real(a.d() - b.d()) : __builtin_sub_overflow(a.i, b.i, &r) ? overflow() : whole(r);
    if (f == "*") return !ints ? real(a.d() * b.d()) : __builtin_mul_overflow(a.i, b.i, &r) ? overflow() : whole(r);
    if (f == "/") {
      if (b.d() == 0) zero();
      if (ints && b.i == -1) return __builtin_sub_overflow(0ll, a.i, &r) ? overflow() : whole(r);
      if (ints && a.i % b.i == 0) return whole(a.i / b.i);
      return real(a.d() / b.d());
    }
    if (f == "//" || f == "mod" || f == "rem" || f == "div") {
      long long x = need_int(a), y = need_int(b);
      if (!y) zero();
      if (y == -1) return f == "//" || f == "div" ? (__builtin_sub_overflow(0ll, x, &r) ? overflow() : whole(r)) : whole(0);
      long long q = x / y, m = x % y;
      if (f == "//") return whole(q);
      if (f == "rem") return whole(m);
      if (m != 0 && ((m < 0) != (y < 0))) m += y, --q;
      return whole(f == "mod" ? m : q);
    }
    if (f == "min" || f == "max") {
      bool first = f == "min" ? a.d() < b.d() : a.d() > b.d();
      return first ? a : b;
    }
    if (f == "**" || f == "^") {
      if (ints) {
        if (b.i < 0) { if (a.i == 1) return whole(1); if (a.i == -1) return whole(b.i % 2 ? -1 : 1); if (!a.i) zero(); type_error("float", num(a.i)); }
        long long x = a.i, n = b.i, out = 1;
        while (n) {
          if (n & 1 && __builtin_mul_overflow(out, x, &out)) return overflow();
          if ((n >>= 1) && __builtin_mul_overflow(x, x, &x)) return overflow();
        }
        return whole(out);
      }
      return real(std::pow(a.d(), b.d()));
    }
    if (f == "atan2" || f == "atan") return real(std::atan2(a.d(), b.d()));
    if (f == ">>") return whole(need_int(a) >> (need_int(b) & 63));
    if (f == "<<") return need_int(b) >= 63 ? overflow() : whole((long long)((unsigned long long)need_int(a) << (need_int(b) & 63)));
    if (f == "/\\") return whole(need_int(a) & need_int(b));
    if (f == "\\/") return whole(need_int(a) | need_int(b));
    if (f == "xor") return whole(need_int(a) ^ need_int(b));
  }
  type_error("evaluable", mk("/", {atom(f), num(t->n)}));
}
inline Term* to_term(Num n) { return n.real ? flo(n.f) : num(n.i); }
inline int arith_compare(Term* a, Term* b) {
  Num x = eval(a), y = eval(b);
  if (!x.real && !y.real) return x.i < y.i ? -1 : x.i > y.i;
  return x.d() < y.d() ? -1 : x.d() > y.d();
}

// ---- lists and text
inline std::vector<Term*> to_vector(Term* l) {
  std::vector<Term*> v;
  for (l = deref(l); is_comp(l, "[|]", 2); l = deref(l->args[1])) {
    v.push_back(l->args[0]);
    if (v.size() > 2000000) die("a list is too long (or cyclic)");
  }
  if (l->tag == REF) instantiation();
  if (!is_atom(l, "[]")) type_error("list", l);
  return v;
}
inline Term* to_list(const std::vector<Term*>& v, Term* tail = nullptr) {
  if (!tail) tail = atom("[]");
  int dot = intern("[|]");
  for (unsigned long k = v.size(); k-- > 0;) {
    Term* c = comp(dot, 2);
    c->args[0] = v[k], c->args[1] = tail;
    tail = c;
  }
  return tail;
}
inline std::string chars_of(Term* t) {
  t = deref(t);
  if (t->tag == ATM || t->tag == STR) return names()[t->name];
  if (t->tag == INT) return std::to_string(t->i);
  if (t->tag == FLT) return show_float(t->f);
  if (t->tag == REF) instantiation();
  type_error("atomic", t);
}
inline bool number_from(const std::string& s, Term*& out) {
  if (s.empty()) return false;
  unsigned long k = s[0] == '-' ? 1 : 0;
  if (k >= s.size() || s[k] < '0' || s[k] > '9') return false;
  bool isfloat = false;
  for (unsigned long j = k; j < s.size(); ++j)
    if (s[j] == '.' || s[j] == 'e') isfloat = true;
    else if ((s[j] < '0' || s[j] > '9') && !(isfloat && (s[j] == '+' || s[j] == '-'))) return false;
  char* end = nullptr;
  if (isfloat) out = flo(std::strtod(s.c_str(), &end));
  else out = num(std::strtoll(s.c_str(), &end, 10));
  return end == s.c_str() + s.size();
}
// a text argument of format/2: an atom, a string, or a list of codes or characters
inline std::string format_text(Term* t) {
  t = deref(t);
  if (!is_comp(t, "[|]", 2)) return chars_of(t);
  std::string s;
  for (Term* c : to_vector(t)) {
    c = deref(c);
    if (c->tag == INT) s += (char)c->i;
    else s += chars_of(c);
  }
  return s;
}
inline void format(const std::string& f, Term* list) {
  list = deref(list);
  std::vector<Term*> a = is_atom(list, "[]") || is_comp(list, "[|]", 2) ? to_vector(list) : std::vector<Term*>{list};
  unsigned long next = 0;
  auto take = [&]() -> Term* {
    if (next >= a.size()) raise(mk("format", {str("not enough arguments")}));
    return a[next++];
  };
  std::string out;
  for (unsigned long k = 0; k < f.size(); ++k) {
    if (f[k] != '~') { out += f[k]; continue; }
    int n = -1;
    for (++k; k < f.size() && f[k] >= '0' && f[k] <= '9'; ++k) n = (n < 0 ? 0 : n * 10) + (f[k] - '0');
    if (k < f.size() && f[k] == '*') { n = (int)need_int(eval(take())); ++k; }
    char c = k < f.size() ? f[k] : 0;
    if (c == 'n') out.append(n < 0 ? 1 : n, '\n');
    else if (c == '~') out += '~';
    else if (c == 'w' || c == 'p') show(out, take(), false, 1200, 0);
    else if (c == 'q') show(out, take(), true, 1200, 0);
    else if (c == 'a') out += chars_of(take());
    else if (c == 's') out += format_text(take());
    else if (c == 'd') {
      Num v = eval(take());
      long long i = need_int(v);
      std::string d = std::to_string(i < 0 ? -(unsigned long long)i : (unsigned long long)i);
      if (n > 0) {
        while ((int)d.size() <= n) d = "0" + d;
        d.insert(d.size() - n, ".");
      }
      out += (i < 0 ? "-" : "") + d;
    } else if (c == 'f' || c == 'e') {
      Num v = eval(take());
      char b[400];
      std::snprintf(b, sizeof b, c == 'f' ? "%.*f" : "%.*e", n < 0 ? 6 : n > 60 ? 60 : n, v.d());
      out += b;
    } else {
      die(std::string("format directive ~") + c + " is not supported");
    }
  }
  if (next < a.size()) raise(mk("format", {str("too many arguments")}));
  std::fputs(out.c_str(), stdout);
}

// ---- the solver
struct Goals { Term* goal; Goals* next; unsigned long cut; };
enum Kind { ALT, CLAUSES, CATCH, REACTIVATE, BARRIER };
struct Choice {
  Kind kind;
  Goals* goals;
  unsigned long trail, block, used, cut;
  Term* call = nullptr;
  std::shared_ptr<std::vector<Clause*>> clauses;
  unsigned long index = 0;
  Term* catcher = nullptr;
  Term* recovery = nullptr;
  bool live = true;
};

struct Engine {
  std::vector<Choice> stack;
  std::vector<std::vector<std::pair<Term*, unsigned long>>> found;
  Goals* go = nullptr;

  Goals* then(Term* g, Goals* next, unsigned long cut) { return new (arena().get(sizeof(Goals))) Goals{g, next, cut}; }
  // goals only the solver may run are marked: no program term has i set on an atom or compound
  static Term* own(Term* t) { t->i = 1; return t; }
  Choice& push(Kind k, Goals* goals, unsigned long cut) {
    if (stack.size() > 3000000) die("too many choice points");
    stack.push_back({k, goals, trail().size(), arena().block, arena().used, cut});
    return stack.back();
  }
  void restore(const Choice& c) {
    while (trail().size() > c.trail) { trail().back()->ref = trail().back(); trail().pop_back(); }
    arena().block = c.block, arena().used = c.used;
  }
  void cut_to(unsigned long n) { while (stack.size() > n) stack.pop_back(); }

  // can the clause head match, judging by the first argument alone
  static bool maybe(Clause* c, Term* call) {
    if (!call->n) return true;
    Term* a = deref(call->args[0]);
    Term* b = c->head->args[0];
    if (a->tag == REF || b->tag == ARG) return true;
    if (a->tag != b->tag) return false;
    if (a->tag == INT) return a->i == b->i;
    if (a->tag == FLT) return a->f == b->f;
    return a->name == b->name && a->n == b->n;
  }
  // try the clauses of `call` from index i; a choice point stays only while another one could match
  bool resolve(Term* call, std::shared_ptr<std::vector<Clause*>> clauses, unsigned long i, Goals* next) {
    unsigned long n = clauses->size();
    while (i < n && !maybe((*clauses)[i], call)) ++i;
    while (i < n) {
      Clause* c = (*clauses)[i];
      unsigned long j = i + 1;
      while (j < n && !maybe((*clauses)[j], call)) ++j;
      unsigned long height = stack.size();
      if (j < n) {
        Choice& ch = push(CLAUSES, next, 0);
        ch.call = call, ch.clauses = clauses, ch.index = j;
      }
      std::vector<Term*> vars(c->vars, nullptr);
      unsigned long mark = trail().size();
      bool ok = true;
      for (int k = 0; ok && k < c->head->n; ++k) ok = unify(rename(c->head->args[k], vars.data()), call->args[k]);
      if (ok) {
        go = c->body->tag == ATM && is_atom(c->body, "true") ? next : then(rename(c->body, vars.data()), next, height);
        return true;
      }
      while (trail().size() > mark) { trail().back()->ref = trail().back(); trail().pop_back(); }
      if (j < n) stack.pop_back();
      i = j;
    }
    return false;
  }

  bool backtrack() {
    while (!stack.empty()) {
      Choice c = stack.back();
      stack.pop_back();
      restore(c);
      if (c.kind == BARRIER) { stack.push_back(c); return false; }
      if (c.kind == ALT) { go = c.goals; return true; }
      if (c.kind == REACTIVATE) { stack[c.index].live = true; continue; }
      if (c.kind == CLAUSES && resolve(c.call, c.clauses, c.index, c.goals)) return true;
    }
    return false;
  }

  void handle(Term* ball, unsigned long base) {
    std::vector<Term*> seen;
    Term* kept = keep(ball, seen);
    while (stack.size() > base + 1) {
      Choice c = stack.back();
      stack.pop_back();
      restore(c);
      if (c.kind != CATCH || !c.live) continue;
      std::vector<Term*> vars(seen.size(), nullptr);
      Term* b = rename(kept, vars.data());
      unsigned long mark = trail().size();
      if (unify(c.catcher, b)) { go = then(c.recovery, c.goals, c.cut); return; }
      while (trail().size() > mark) { trail().back()->ref = trail().back(); trail().pop_back(); }
    }
    std::vector<Term*> vars(seen.size(), nullptr);
    die("uncaught: " + text_of(rename(kept, vars.data()), true));
  }

  bool step(Term* g, Goals* next, unsigned long cut);

  // runs the goal to its first solution; false if it has none
  bool solve(Term* goal) {
    unsigned long base = stack.size();
    push(BARRIER, nullptr, 0);
    go = then(goal, nullptr, base + 1);
    for (;;) {
      if (!go) { cut_to(base); return true; }
      Goals* current = go;
      go = current->next;
      bool ok;
      try {
        ok = step(current->goal, current->next, current->cut);
      } catch (Thrown& t) {
        handle(t.ball, base);
        continue;
      }
      if (!ok && !backtrack()) { cut_to(base); return false; }
    }
  }
};

inline Term* extend(Term* g, Term** extra, int n) {
  g = deref(g);
  if (g->tag == REF) instantiation();
  if (g->tag != ATM && g->tag != CMP) type_error("callable", g);
  if (!n) return g;
  Term* c = comp(g->name, g->n + n);
  for (int k = 0; k < g->n; ++k) c->args[k] = g->args[k];
  for (int k = 0; k < n; ++k) c->args[g->n + k] = extra[k];
  return c;
}

inline bool Engine::step(Term* g, Goals* next, unsigned long cut) {
  g = deref(g);
  if (g->tag == REF) instantiation();
  if (g->tag != ATM && g->tag != CMP) type_error("callable", g);
  auto user = database().find({g->name, g->n});
  if (user != database().end()) return resolve(g, user->second.clauses, 0, next);
  const std::string f = names()[g->name];
  int n = g->n;
  Term** a = g->args;
  unsigned long height = stack.size();
  if (n == 0) {
    if (f == "true") return true;
    if (f == "fail" || f == "false") return false;
    if (f == "!") { cut_to(cut); return true; }
    if (f == "nl") { std::putchar('\n'); return true; }
    if (f == "halt") { std::fflush(stdout); std::exit(0); }
    if (f == "$popcatch" && g->i == 1) {
      for (unsigned long k = stack.size(); k-- > 0;)
        if (stack[k].kind == CATCH && stack[k].live) {
          if (k + 1 == stack.size()) stack.pop_back();
          else { stack[k].live = false; push(REACTIVATE, nullptr, 0).index = k; }
          break;
        }
      return true;
    }
  }
  if (f == "," && n == 2) { go = then(a[0], then(a[1], next, cut), cut); return true; }
  if (f == ";" && n == 2) {
    Term* l = deref(a[0]);
    if (is_comp(l, "->", 2)) {
      push(ALT, then(a[1], next, cut), 0);
      go = then(l->args[0], then(atom("!"), then(l->args[1], next, cut), height), height + 1);
    } else {
      push(ALT, then(a[1], next, cut), 0);
      go = then(a[0], next, cut);
    }
    return true;
  }
  if (f == "->" && n == 2) {
    go = then(a[0], then(atom("!"), then(a[1], next, cut), height), height);
    return true;
  }
  if (f == "\\+" && n == 1) {
    push(ALT, next, 0);
    go = then(a[0], then(atom("!"), then(atom("fail"), nullptr, 0), height), height + 1);
    return true;
  }
  if (f == "call") {
    Term* goal = extend(a[0], a + 1, n - 1);
    go = then(goal, next, height);
    return true;
  }
  if (f == "catch" && n == 3) {
    Choice& c = push(CATCH, next, cut);
    c.catcher = a[1], c.recovery = a[2];
    go = then(a[0], then(own(atom("$popcatch")), next, cut), height + 1);
    return true;
  }
  if (f == "throw" && n == 1) {
    if (deref(a[0])->tag == REF) instantiation();
    throw Thrown{a[0]};
  }
  if (f == "findall" && n == 3) {
    found.emplace_back();
    Term* index = num((long long)found.size() - 1);
    push(ALT, then(own(mk("$found", {index, a[2]})), next, cut), 0);
    go = then(a[1], then(own(mk("$collect", {index, a[0]})), then(atom("fail"), nullptr, 0), height + 1), height + 1);
    return true;
  }
  if (f == "$collect" && g->i == 1) {
    std::vector<Term*> seen;
    Term* k = keep(a[1], seen);
    found[deref(a[0])->i].push_back({k, seen.size()});
    return true;
  }
  if (f == "$found" && g->i == 1) {
    auto kept = std::move(found[deref(a[0])->i]);
    found.resize(deref(a[0])->i);
    std::vector<Term*> out;
    for (auto& k : kept) {
      std::vector<Term*> vars(k.second, nullptr);
      out.push_back(rename(k.first, vars.data()));
    }
    return unify(a[1], to_list(out));
  }
  if (n == 1) {
    Term* x = deref(a[0]);
    if (f == "var") return x->tag == REF;
    if (f == "nonvar") return x->tag != REF;
    if (f == "atom") return x->tag == ATM;
    if (f == "number") return x->tag == INT || x->tag == FLT;
    if (f == "integer") return x->tag == INT;
    if (f == "float") return x->tag == FLT;
    if (f == "string") return x->tag == STR;
    if (f == "atomic") return x->tag != REF && x->tag != CMP;
    if (f == "compound") return x->tag == CMP;
    if (f == "callable") return x->tag == ATM || x->tag == CMP;
    if (f == "is_list") {
      int k = 0;
      while (is_comp(x, "[|]", 2) && ++k < 2000000) x = deref(x->args[1]);
      return is_atom(x, "[]");
    }
    if (f == "write" || f == "print") { std::fputs(text_of(x, f == "print").c_str(), stdout); return true; }
    if (f == "writeq") { std::fputs(text_of(x, true).c_str(), stdout); return true; }
    if (f == "writeln") { std::fputs(text_of(x).c_str(), stdout); std::putchar('\n'); return true; }
    if (f == "tab") { for (long long k = need_int(eval(x)); k > 0; --k) std::putchar(' '); return true; }
    if (f == "halt") { std::fflush(stdout); std::exit((int)need_int(eval(x))); }
    if (f == "assert" || f == "assertz") { assert_term(x, false); return true; }
    if (f == "asserta") { assert_term(x, true); return true; }
    if (f == "retract" || f == "retractall") {
      Term* head = x;
      Term* body = f == "retract" ? atom("true") : var();
      if (is_comp(x, ":-", 2)) head = deref(x->args[0]), body = x->args[1];
      if (head->tag != ATM && head->tag != CMP) instantiation();
      auto it = database().find({head->name, head->n});
      if (it == database().end()) {
        if (f == "retractall") { database()[{head->name, head->n}]; return true; }
        return false;
      }
      auto& list = it->second.clauses;
      if (list.use_count() > 1) list = std::make_shared<std::vector<Clause*>>(*list);
      for (unsigned long k = 0; k < list->size();) {
        Clause* c = (*list)[k];
        std::vector<Term*> vars(c->vars, nullptr);
        unsigned long mark = trail().size();
        bool ok = unify(rename(c->head, vars.data()), head) && (f == "retractall" || unify(rename(c->body, vars.data()), body));
        if (!ok) { while (trail().size() > mark) { trail().back()->ref = trail().back(); trail().pop_back(); } ++k; continue; }
        list->erase(list->begin() + k);
        if (f == "retract") return true;
        while (trail().size() > mark) { trail().back()->ref = trail().back(); trail().pop_back(); }
      }
      return f == "retractall";
    }
  }
  if (n == 2) {
    if (f == "=") return unify(a[0], a[1]);
    if (f == "\\=") {
      unsigned long mark = trail().size();
      bool ok = unify(a[0], a[1]);
      while (trail().size() > mark) { trail().back()->ref = trail().back(); trail().pop_back(); }
      return !ok;
    }
    if (f == "==") return compare(a[0], a[1]) == 0;
    if (f == "\\==") return compare(a[0], a[1]) != 0;
    if (f == "@<") return compare(a[0], a[1]) < 0;
    if (f == "@>") return compare(a[0], a[1]) > 0;
    if (f == "@=<") return compare(a[0], a[1]) <= 0;
    if (f == "@>=") return compare(a[0], a[1]) >= 0;
    if (f == "is") return unify(a[0], to_term(eval(a[1])));
    if (f == "=:=") return arith_compare(a[0], a[1]) == 0;
    if (f == "=\\=") return arith_compare(a[0], a[1]) != 0;
    if (f == "<") return arith_compare(a[0], a[1]) < 0;
    if (f == ">") return arith_compare(a[0], a[1]) > 0;
    if (f == "=<") return arith_compare(a[0], a[1]) <= 0;
    if (f == ">=") return arith_compare(a[0], a[1]) >= 0;
    if (f == "=..") {
      Term* t = deref(a[0]);
      if (t->tag == CMP) {
        std::vector<Term*> v{atom(names()[t->name])};
        for (int k = 0; k < t->n; ++k) v.push_back(t->args[k]);
        return unify(a[1], to_list(v));
      }
      if (t->tag != REF) return unify(a[1], to_list({t}));
      std::vector<Term*> v = to_vector(a[1]);
      if (v.empty()) type_error("non_empty_list", atom("[]"));
      Term* head = deref(v[0]);
      if (v.size() == 1) return unify(t, head);
      if (head->tag != ATM) type_error("atom", head);
      Term* c = comp(head->name, (int)v.size() - 1);
      for (unsigned long k = 1; k < v.size(); ++k) c->args[k - 1] = v[k];
      return unify(t, c);
    }
    if (f == "copy_term") {
      std::vector<Term*> seen;
      Term* k = keep(a[0], seen);
      std::vector<Term*> vars(seen.size(), nullptr);
      return unify(a[1], rename(k, vars.data()));
    }
    if (f == "atom_codes" || f == "atom_chars" || f == "string_codes" || f == "string_chars" || f == "number_codes") {
      Term* t = deref(a[0]);
      bool codes = f.back() == 's' && f[f.size() - 2] == 'e';
      if (t->tag != REF) {
        std::vector<Term*> v;
        for (unsigned char c : chars_of(t)) v.push_back(codes ? num(c) : atom(std::string(1, c)));
        return unify(a[1], to_list(v));
      }
      std::string s = format_text(a[1]);
      if (is_atom(deref(a[1]), "[]")) s = "";
      Term* made;
      if (f == "number_codes") {
        if (!number_from(s, made)) raise(mk("syntax_error", {atom("illegal_number")}));
        return unify(t, made);
      }
      if (f[0] == 's') return unify(t, str(s));
      return unify(t, atom(s));
    }
    if (f == "atom_length" || f == "string_length") return unify(a[1], num((long long)chars_of(a[0]).size()));
    if (f == "char_code") {
      Term* t = deref(a[0]);
      if (t->tag != REF) return unify(a[1], num((unsigned char)chars_of(t)[0]));
      return unify(t, atom(std::string(1, (char)need_int(eval(a[1])))));
    }
    if (f == "atom_number") {
      Term* made;
      if (deref(a[0])->tag == REF) return unify(a[0], atom(chars_of(a[1])));
      return number_from(chars_of(a[0]), made) && unify(a[1], made);
    }
    if (f == "atom_string") {
      if (deref(a[0])->tag == REF) return unify(a[0], atom(chars_of(a[1])));
      return unify(a[1], str(chars_of(a[0])));
    }
    if (f == "upcase_atom") {
      std::string s = chars_of(a[0]);
      for (char& c : s) if (c >= 'a' && c <= 'z') c -= 32;
      return unify(a[1], atom(s));
    }
    if (f == "format") { __pl::format(format_text(a[0]), a[1]); return true; }
    if (f == "msort" || f == "sort" || f == "predsort") {
      std::vector<Term*> v = to_vector(a[0]);
      std::stable_sort(v.begin(), v.end(), [](Term* x, Term* y) { return compare(x, y) < 0; });
      if (f == "sort") v.erase(std::unique(v.begin(), v.end(), [](Term* x, Term* y) { return compare(x, y) == 0; }), v.end());
      return unify(a[1], to_list(v));
    }
  }
  if (n == 3) {
    if (f == "compare") {
      int c = compare(a[1], a[2]);
      return unify(a[0], atom(c < 0 ? "<" : c > 0 ? ">" : "="));
    }
    if (f == "functor") {
      Term* t = deref(a[0]);
      if (t->tag == CMP) return unify(a[1], atom(names()[t->name])) && unify(a[2], num(t->n));
      if (t->tag != REF) return unify(a[1], t) && unify(a[2], num(0));
      Term* name = deref(a[1]);
      long long arity = need_int(eval(a[2]));
      if (!arity) return unify(t, name);
      if (name->tag != ATM) type_error("atomic", name);
      if (arity < 0 || arity > 1000) die("functor/3: arity out of range");
      Term* c = comp(name->name, (int)arity);
      for (int k = 0; k < arity; ++k) c->args[k] = var();
      return unify(t, c);
    }
    if (f == "arg") {
      long long k = need_int(eval(a[0]));
      Term* t = deref(a[1]);
      if (t->tag != CMP) type_error("compound", t);
      return k >= 1 && k <= t->n && unify(a[2], t->args[k - 1]);
    }
    if (f == "format") {
      if (!is_atom(deref(a[0]), "user_output")) die("format/3 writes to user_output only");
      __pl::format(format_text(a[1]), a[2]);
      return true;
    }
  }
  raise(mk("existence_error", {atom("procedure"), mk("/", {atom(f), num(n)})}));
}

inline Engine& engine() { static Engine e; return e; }
// a directive: variables are fresh, and failure is only a warning, as in SWI-Prolog
inline void directive(Term* goal, int vars) {
  std::vector<Term*> v(vars, nullptr);
  Engine& e = engine();
  unsigned long block = arena().block, used = arena().used, mark = trail().size();
  if (!e.solve(rename(goal, v.data()))) std::fprintf(stderr, "prolog warning: directive failed\n");
  trail().resize(mark);
  arena().block = block, arena().used = used;
}
// For C++: every solution of name(args...), after x_main() has loaded the clauses. nullptr marks an unknown;
// each row holds all the arguments of one solution as text.
inline std::vector<std::vector<std::string>> query(const std::string& name, std::vector<Term*> args = {}) {
  Engine& e = engine();
  unsigned long block = arena().block, used = arena().used, mark = trail().size();
  for (Term*& a : args)
    if (!a) a = var();
  Term* goal = args.empty() ? atom(name) : mk(name, args);
  Term* rows = var();
  Term* row = args.empty() ? atom("row") : mk("row", args);
  std::vector<std::vector<std::string>> out;
  if (e.solve(mk("findall", {row, goal, rows})))
    for (Term* r : to_vector(rows)) {
      r = deref(r);
      out.emplace_back();
      for (int k = 0; r->tag == CMP && k < r->n; ++k) out.back().push_back(text_of(r->args[k]));
    }
  while (trail().size() > mark) { trail().back()->ref = trail().back(); trail().pop_back(); }
  arena().block = block, arena().used = used;
  return out;
}
inline Term* arg(long long i) { Term* a = node(ARG, true); a->i = i; return a; }
}
)ftlc";

}
