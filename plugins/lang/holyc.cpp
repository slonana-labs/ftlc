// MIT License, see LICENSE
// __import("x.hc"): a subset of HolyC. Top-level statements become x_main().
#include "lang/clike.h"

namespace Ftl::Plugins::Holyc {
using namespace Ftl::Plugins::Lang;

struct Names {
    StringView from, to;
};
static constexpr Names types[] = {{"U0", "void"}, {"I8", "signed char"}, {"U8", "unsigned char"}, {"I16", "short"},
    {"U16", "unsigned short"}, {"I32", "int"}, {"U32", "unsigned"}, {"I64", "long long"}, {"U64", "unsigned long long"},
    {"F64", "double"}, {"Bool", "bool"}};

static bool has(const Vec<String>& v, const String& s) {
    for (const String& x : v)
        if (x == s) return true;
    return false;
}

struct Unit {
    Vec<String> classes, funcs;
    bool type(const Tk& k) const {
        for (const Names& n : types)
            if (k.is(n.from)) return true;
        return k.kind == K::Ident && has(classes, k.text);
    }
};

// 'AB' packs its first character into the low byte, unlike C++
static String packed(const String& lit) {
    unsigned long long v = 0;
    u32 n = 0;
    for (usize i = 1; i + 1 < lit.size(); ++i, ++n) {
        char c = lit[i];
        if (c == '\\') {
            c = lit[++i];
            if (c == 'x') {
                u32 x = 0;
                for (usize k = 0; k < 2 && i + 2 < lit.size(); ++k) {
                    char h = lit[i + 1] | 0x20;
                    if (h >= '0' && h <= '9') x = x * 16 + (h - '0'), ++i;
                    else if (h >= 'a' && h <= 'f') x = x * 16 + (h - 'a' + 10), ++i;
                    else break;
                }
                c = char(x);
            } else {
                c = c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == '0' ? '\0' : c;
            }
        }
        if (n < 8) v |= (unsigned long long)u8(c) << (8 * n);
    }
    return n > 1 ? std::to_string(v) + "ULL" : lit;
}

// statements: printing, calls without parentheses, `x(I64)` casts
static void statements(const Unit& u, Toks& t) {
    for (usize i = 0; i < t.size() && t[i].kind != K::End; ++i) {
        // a `:` ends a case label when `case` or `default` starts its statement
        auto label = [&] {
            if (!i || !t[i - 1].is(":")) return false;
            for (usize k = i - 1; k-- > 0;) {
                if (t[k].is("case") || t[k].is("default")) return true;
                if (t[k].is(";") || t[k].is("{") || t[k].is("?")) break;
            }
            return false;
        };
        bool first = !i || t[i - 1].is(";") || t[i - 1].is("{") || t[i - 1].is("}") || t[i - 1].is("else")
                     || t[i - 1].is("do") || label()
                     || (t[i - 1].is(")") && [&] {
                            usize o = open_of(t, i - 1);
                            return o && (t[o - 1].is("if") || t[o - 1].is("while") || t[o - 1].is("for"));
                        }());
        if (first && (t[i].kind == K::Str || t[i].kind == K::Char)) {
            usize e = i;
            while (t[e].kind != K::End && !t[e].is(";"))
                e = (t[e].is("(") || t[e].is("[")) ? match(t, e) + 1 : e + 1;
            splice(t, e, e, {punct(")", t[i].at)});
            splice(t, i, i, {word(t[i].kind == K::Str ? "__hc_print" : "__hc_putc", t[i].at), punct("(", t[i].at)});
            continue;
        }
        // a string is a U8* in HolyC, except as a print format or an array initializer
        if (t[i].kind == K::Str && !(i >= 2 && t[i - 1].is("(") && t[i - 2].is("__hc_print"))
            && !(i >= 2 && t[i - 1].is("=") && t[i - 2].is("]"))) {
            u32 at = t[i].at;
            splice(t, i, i, {punct("(", at), word("U8", at), punct("*", at), punct(")", at)});
            i += 4;
            continue;
        }
        // a function's name alone is a call anywhere; `&name` is its address, `a & name` is not
        bool address = i && t[i - 1].is("&")
                       && !(i >= 2 && (t[i - 2].kind == K::Number || t[i - 2].kind == K::Char || t[i - 2].is(")") || t[i - 2].is("]")
                                       || (t[i - 2].kind == K::Ident && !u.type(t[i - 2]) && !t[i - 2].is("return"))));
        if (t[i].kind == K::Ident && has(u.funcs, t[i].text) && !t[i + 1].is("(") && !address
            && !(i && (t[i - 1].is(".") || t[i - 1].is("->") || u.type(t[i - 1])))) {
            splice(t, i + 1, i + 1, {punct("(", t[i].at), punct(")", t[i].at)});
            continue;
        }
        if (t[i].is("(") && i && u.type(t[i + 1]) && (t[i - 1].is(")") || t[i - 1].is("]")
                                                       || (t[i - 1].kind == K::Ident && !u.type(t[i - 1])))) {
            usize e = i + 2;
            while (t[e].is("*")) ++e;
            if (!t[e].is(")")) continue;
            usize b = i - 1;
            for (;;) {
                if (t[b].is(")") || t[b].is("]")) {
                    b = open_of(t, b);
                    if (b && (t[b - 1].kind == K::Ident || t[b - 1].is(")") || t[b - 1].is("]"))) { --b; continue; }
                } else if (b >= 2 && (t[b - 1].is(".") || t[b - 1].is("->"))) {
                    b -= 2;
                    continue;
                }
                break;
            }
            if (t[b].is("if") || t[b].is("while") || t[b].is("for") || t[b].is("switch") || t[b].is("sizeof")
                || t[b].is("return"))
                continue;
            u32 at = t[i].at;
            Toks cast{punct("(", at), punct("(", at)};
            append(cast, slice(t, i + 1, e));
            cast.push_back(punct(")", at)), cast.push_back(punct("(", at));
            append(cast, slice(t, b, i));
            cast.push_back(punct(")", at)), cast.push_back(punct(")", at));
            usize len = cast.size();
            splice(t, b, e + 1, cast);
            i = b + len - 1;
        }
    }
}

static void names(Toks& t) {
    for (Tk& k : t)
        for (const Names& n : types)
            if (k.is(n.from)) k.text = String(n.to);
}

void provide(const FileIn& in, Out& out) {
    Toks t;
    if (!lex(in, t, false)) return;
    Unit u;
    for (usize i = 0; t[i].kind != K::End; ++i) {
        for (StringView bad : {"asm", "try", "catch", "lock", "lastclass", "reg", "noreg", "intern", "extern", "import"})
            if (t[i].is(bad)) return in.error(t[i].at, "HolyC '" + String(bad) + "' is not supported", u32(bad.size()));
        if (t[i].is("`")) return in.error(t[i].at, "the HolyC power operator ` is not supported");
        if (t[i].is("Print")) t[i].text = "__hc_print";
        if (t[i].is("TRUE") || t[i].is("FALSE")) t[i].text = t[i].is("TRUE") ? "true" : "false";
        if (t[i].is("#")) return in.error(t[i].at, "HolyC preprocessor lines are not supported");
        if (t[i].kind == K::Char) t[i].text = packed(t[i].text);
        if (t[i].is("class") || t[i].is("union")) u.classes.push_back(t[i + 1].text);
    }
    for (Item it : items(t)) {
        usize n = it.b;
        while (t[n].is("static") || t[n].is("public")) ++n;
        if (!u.type(t[n])) continue;
        for (++n; t[n].is("*"); ++n) {}
        if (t[n].kind == K::Ident && t[n + 1].is("(")) u.funcs.push_back(t[n].text);
    }
    // a bare name is a call, so a variable cannot share one with a function
    for (usize i = 0; t[i].kind != K::End; ++i) {
        if (!u.type(t[i])) continue;
        usize n = i + 1;
        while (t[n].is("*")) ++n;
        for (int depth = 0; t[n].kind == K::Ident && !t[n + 1].is("(");) {
            if (has(u.funcs, t[n].text)) return in.error(t[n].at, "a variable with the name of a function is not supported");
            // the next name in `I64 a, b;`
            for (++n; t[n].kind != K::End && (depth || (!t[n].is(",") && !t[n].is(";") && !t[n].is(")"))); ++n)
                if (t[n].is("(") || t[n].is("[") || t[n].is("{")) ++depth;
                else if (t[n].is(")") || t[n].is("]") || t[n].is("}")) --depth;
            if (!t[n].is(",") || u.type(t[n + 1])) break;
            for (++n; t[n].is("*"); ++n) {}
        }
    }
    // HolyC reads 5<i<10 as a range test, and binds shifts and then & ^ | tighter than C does:
    // refuse what C++ would read differently. Brackets start an expression of their own.
    struct Seen {
        bool relational, compare, shift, mul, add, bits;
    };
    Vec<Seen> stack;
    Seen seen{};
    for (usize i = 0; t[i].kind != K::End; ++i) {
        const String& s = t[i].text;
        bool binary = i && (t[i - 1].kind == K::Number || t[i - 1].kind == K::Char || t[i - 1].is(")") || t[i - 1].is("]")
                            || (t[i - 1].kind == K::Ident && !u.type(t[i - 1]) && !t[i - 1].is("return")
                                && !t[i - 1].is("else") && !t[i - 1].is("do")));
        if (s == "(" || s == "[") {
            stack.push_back(seen), seen = {};
        } else if (s == ")" || s == "]") {
            if (!stack.empty()) seen = stack.back(), stack.pop_back();
        } else if (s == "{" || s == "}" || s == ";" || s == "," || s == "&&" || s == "||" || s == "=" || s == "?"
                   || s == ":" || s == "+=" || s == "-=") {
            seen = {};
        } else if (s == "<" || s == ">" || s == "<=" || s == ">=") {
            if (seen.relational) return in.error(t[i].at, "HolyC chained comparisons are not supported: write a && b");
            seen.relational = seen.compare = true;
        } else if (s == "==" || s == "!=") {
            seen.compare = true;
        } else if (s == "<<" || s == ">>") {
            seen.shift = true;
        } else if (binary && (s == "*" || s == "/" || s == "%")) {
            seen.mul = true;
        } else if (binary && (s == "+" || s == "-")) {
            seen.add = true;
        } else if (binary && (s == "&" || s == "|" || s == "^")) {
            seen.bits = true;
        }
        if ((seen.shift && (seen.mul || seen.add)) || (seen.bits && (seen.add || seen.compare)))
            return in.error(t[i].at, "HolyC orders these operators differently from C: add parentheses");
    }
    Toks decls, body;
    for (Item it : items(t)) {
        usize n = it.b;
        while (t[n].is("static") || t[n].is("public")) ++n;
        Toks part = slice(t, t[it.b].is("public") ? it.b + 1 : it.b, it.e);
        u32 at = t[it.b].at;
        if (t[n].is("class") || t[n].is("union")) {
            if (t[n].is("class")) part[n - it.b].text = "struct";
            if (part.back().is("}")) part.push_back(punct(";", at));
            append(decls, part);
            continue;
        }
        usize name = n + 1;
        while (t[name].is("*")) ++name;
        if (u.type(t[n]) && t[name].kind == K::Ident) {
            if (t[name + 1].is("(")) {
                part.push_back({K::End, String(), at});
                statements(u, part);
                part.pop_back();
                append(decls, part);
                continue;
            }
            // a global stays global; its initializer runs where it stands, in the order written
            Toks decl = slice(t, it.b, name);
            usize i = name;
            while (i < it.e) {
                Tk id = t[i];
                append(decl, {id});
                usize j = i + 1;
                while (t[j].is("[")) {
                    usize c = match(t, j);
                    append(decl, slice(t, j, c + 1)), j = c + 1;
                }
                if (t[j].is("=")) {
                    usize v = j + 1;
                    while (v < it.e && !t[v].is(",") && !t[v].is(";"))
                        v = (t[v].is("(") || t[v].is("[") || t[v].is("{")) ? match(t, v) + 1 : v + 1;
                    if (t[j + 1].is("{")) append(decl, slice(t, j, v));
                    else {
                        decl.push_back(punct("{", at)), decl.push_back(punct("}", at));
                        append(body, {id});
                        append(body, slice(t, j, v));
                        body.push_back(punct(";", at));
                    }
                    j = v;
                }
                append(decl, {t[j]});
                if (!t[j].is(",")) break;
                for (i = j + 1; t[i].is("*"); ++i) decl.push_back(t[i]);
            }
            append(decls, decl);
            continue;
        }
        append(body, part);
    }
    body.push_back({K::End, String(), u32(in.bytes.size())});
    statements(u, body);
    names(decls), names(body);
    emit(out, decls);
    out.code("inline void " + stem(in.path) + "_main() {", 0);
    emit(out, body);
    out.code("}", u32(in.bytes.size()));
}

inline constexpr const char* support = R"ftlc(
#include <cstdio>
#include <cstdlib>
// HolyC's Print: every integer prints at full width, whatever the format says
inline void __hc_putc(unsigned long long c) {
  for (; c; c >>= 8) std::putchar((int)(c & 0xff));
}
template <class T> void __hc_one(const char*& f) { (void)f; }
inline void __hc_print(const char* f) {
  for (; *f; ++f) {
    if (*f == '%' && f[1] == '%') ++f;
    std::putchar(*f);
  }
}
template <class T, class... R> void __hc_print(const char* f, T v, R... rest) {
  for (; *f; ++f) {
    if (*f != '%') { std::putchar(*f); continue; }
    if (f[1] == '%') { std::putchar('%'); ++f; continue; }
    char spec[32] = {'%'};
    int n = 1;
    for (++f; *f && n < 24 && (*f == '-' || *f == '+' || *f == '.' || (*f >= '0' && *f <= '9')); ++f) spec[n++] = *f;
    char c = *f ? *f++ : 's';
    const char* allowed = __is_integral(T) || __is_enum(T) ? "diuxXoc" : __is_floating_point(T) ? "eEfFgGaA" : "sp";
    bool fits = false;
    for (; *allowed; ++allowed) fits |= *allowed == c;
    if (!fits) { std::fprintf(stderr, "Print: %%%c does not fit its argument\n", c); std::exit(1); }
    if constexpr (__is_integral(T) || __is_enum(T)) {
      if (c == 'c') __hc_putc((unsigned long long)v);
      else {
        spec[n] = 'l', spec[n + 1] = 'l', spec[n + 2] = c;
        std::printf(spec, (long long)v);
      }
    } else if constexpr (__is_floating_point(T)) {
      spec[n] = c;
      std::printf(spec, (double)v);
    } else {
      // only a byte pointer is a string
      bool text = false;
      if constexpr (requires { *v; }) text = sizeof(*v) == 1;
      spec[n] = c == 's' && text ? 's' : 'p';
      std::printf(spec, v);
    }
    __hc_print(f, rest...);
    return;
  }
}
)ftlc";

}

FTLC_PLUGIN({.name = "holyc", .providers = {".hc"}, .provide = Ftl::Plugins::Holyc::provide,
             .support = Ftl::Plugins::Holyc::support, .support_headers = {"cstdio", "cstdlib"}});
