// MIT License, see LICENSE
// __import("x.d"): a subset of D. main becomes x_main().
#include "lang/clike.h"
#include "lang/d_runtime.h"

namespace Ftl::Plugins::Dlang {
using namespace Ftl::Plugins::Lang;

struct Names {
    StringView from, to;
};
static constexpr Names builtin[] = {{"void", "void"}, {"bool", "bool"}, {"char", "char"}, {"byte", "signed char"},
    {"ubyte", "unsigned char"}, {"short", "short"}, {"ushort", "unsigned short"}, {"int", "int"}, {"uint", "unsigned"},
    {"long", "long long"}, {"ulong", "unsigned long long"}, {"size_t", "unsigned long"}, {"float", "float"},
    {"double", "double"}, {"real", "long double"}, {"string", "__d::string"}, {"auto", "auto"}};

struct Unit {
    const FileIn& in;
    Vec<String> types, enums, lengths, funcs;
    bool failed = false;
    bool has(const Vec<String>& v, const String& s) const {
        for (const String& x : v)
            if (x == s) return true;
        return false;
    }
    bool type(const Tk& k) const { return k.kind == K::Ident && has(types, k.text); }
    void no(const Tk& k, StringView what) {
        if (!failed) in.error(k.at, "D " + String(what) + " is not supported", u32(k.text.size()));
        failed = true;
    }
};

// whether the token ends an expression, so `~` after it joins and `[` after it indexes
static bool ends_value(const Unit& u, const Tk& k) {
    if (k.kind == K::Str || k.kind == K::Number || k.kind == K::Char || k.is(")") || k.is("]")) return true;
    if (k.text == "__d::Lit" || k.text == "__d::take") return false;
    return k.kind == K::Ident && !u.type(k) && !k.is("return") && !k.is("case") && !k.is("in") && !k.is("else");
}
// the first token of the postfix expression that ends just before i
static usize primary(const Toks& t, usize i) {
    usize b = i - 1;
    for (;;) {
        if (t[b].is(")") || t[b].is("]")) {
            b = open_of(t, b);
            if (b && (t[b - 1].kind == K::Ident || t[b - 1].is(")") || t[b - 1].is("]")) && !t[b - 1].is("if")
                && !t[b - 1].is("while") && !t[b - 1].is("return") && !t[b - 1].is("__cast")) { --b; continue; }
        } else if (b >= 2 && (t[b - 1].is(".") || t[b - 1].is("->") || t[b - 1].is("::"))) {
            b -= 2;
            continue;
        }
        return b;
    }
}

static String join(const Toks& t, usize b, usize e) {
    String s;
    for (usize i = b; i < e; ++i) s += (i > b ? " " : "") + t[i].text;
    return s;
}

static void declarations(Unit& u, Toks& t) {
    for (const Names& n : builtin) u.types.push_back(String(n.from));
    for (usize i = 0; t[i].kind != K::End; ++i) {
        if (t[i].is("struct") || t[i].is("enum") || t[i].is("alias")) {
            if (t[i + 1].kind != K::Ident || (t[i].is("enum") && !t[i + 2].is("{") && !t[i + 2].is(":"))) continue;
            u.types.push_back(t[i + 1].text);
            if (t[i].is("enum")) u.enums.push_back(t[i + 1].text);
        }
        // type parameters: name(T, U)(...) and struct name(T)
        if (t[i].is("(") && i && t[i - 1].kind == K::Ident) {
            usize m = match(t, i);
            if (t[m + 1].is("(") || (i >= 2 && t[i - 2].is("struct")))
                for (usize k = i + 1; k < m; ++k)
                    if (t[k].kind == K::Ident && (t[k - 1].is("(") || t[k - 1].is(","))) u.types.push_back(t[k].text);
        }
        if (t[i].is("length") && i && u.type(t[i - 1]) && !t[i + 1].is("(")) u.lengths.push_back(t[i].text);
        if (i && t[i].kind == K::Ident && t[i + 1].is("(") && u.type(t[i - 1])) u.funcs.push_back(t[i].text);
    }
}

// removals and one-token changes
static void simple(Unit& u, Toks& t, const String& own_struct) {
    Toks r;
    for (usize i = 0; t[i].kind != K::End; ++i) {
        Tk k = t[i];
        for (StringView bad : {"class", "interface", "mixin", "template", "version", "scope", "delegate", "function",
                               "lazy", "synchronized", "shared", "asm", "with", "debug", "throw", "try", "catch", "is",
                               "typeof", "invariant", "override", "abstract", "package", "export"})
            if (k.is(bad)) return u.no(k, "'" + String(bad) + "'");
        if (k.is("^^") || k.is("^^=")) return u.no(k, "the ^^ operator");
        if (k.is(">>>") || k.is(">>>=")) return u.no(k, "the >>> operator");
        if (k.is("in") && i && ends_value(u, t[i - 1])) return u.no(k, "the 'in' operator");
        if ((k.is("module") || k.is("import")) && (!i || t[i - 1].is(";") || t[i - 1].is("}") || t[i - 1].is("{"))) {
            while (t[i].kind != K::End && !t[i].is(";")) ++i;
            continue;
        }
        if (k.is("unittest")) {
            if (t[i + 1].is("{")) i = match(t, i + 1);
            continue;
        }
        if (k.is("@")) {
            ++i;
            if (t[i + 1].is("(")) i = match(t, i + 1);
            continue;
        }
        if (k.is("pure") || k.is("nothrow")) continue;
        if (k.is("final") && t[i + 1].is("switch")) continue;
        if (k.is("null")) k.text = "nullptr";
        if (k.is("this")) {
            if (t[i + 1].is("(")) k = word(own_struct, k.at);
            else if (t[i + 1].is(".")) {
                r.push_back(k), r.push_back(punct("->", k.at)), ++i;
                continue;
            }
        }
        // kept until expressions(): `~` after a cast is a complement, not a join
        if (k.is("cast") && t[i + 1].is("(")) k.text = "__cast";
        if (k.kind == K::Number && k.text.size() > 1 && k.text[0] == '0' && k.text[1] >= '0' && k.text[1] <= '9')
            return u.no(k, "a number with a leading zero");
        r.push_back(k);
    }
    pad(r, u32(u.in.bytes.size()));
    t = r;
}

static void types(Unit& u, Toks& t) {
    for (usize i = 0; i < t.size() && t[i].kind != K::End; ++i)
        for (const Names& n : builtin)
            if (t[i].is(n.from) && (!i || !t[i - 1].is("."))) {
                t[i].text = String(n.to);
                if (!u.has(u.types, t[i].text)) u.types.push_back(t[i].text);
                break;
            }
    // int.max, ulong.min
    for (usize i = 0; t[i].kind != K::End; ++i)
        for (const Names& n : builtin)
            if (t[i].is(n.to) && t[i + 1].is(".") && (t[i + 2].is("max") || t[i + 2].is("min"))) {
                if (t[i].text == "float" || t[i].text == "double" || t[i].text == "long double") return u.no(t[i + 2], "a floating type's .max and .min");
                if (t[i].text == "char") return u.no(t[i + 2], "char.max and char.min");
                Tk k = word((t[i + 2].is("max") ? "__d::max_of<" : "__d::min_of<") + t[i].text + ">", t[i].at);
                splice(t, i, i + 3, {k});
                break;
            }
    // const(T) and immutable(T)
    for (usize i = 0; t[i].kind != K::End; ++i) {
        if (t[i].is("immutable")) t[i].text = "const";
        if (t[i].is("const") && t[i + 1].is("(") && i && !t[i - 1].is(")")) {
            usize m = match(t, i + 1);
            Tk k = word(join(t, i + 2, m), t[i].at);
            u.types.push_back(k.text);
            splice(t, i + 1, m + 1, {k});
        }
    }
    for (usize i = 0; t[i].kind != K::End; ++i) {
        if (!u.type(t[i]) || !t[i + 1].is("[") || t[i].is("auto")) continue;
        usize m = match(t, i + 1);
        bool made = i && t[i - 1].is("new");
        String s;
        if (m == i + 2) s = "__d::Array<" + t[i].text + ">";
        else if (made) {
            Toks r{word("__d::Array<" + t[i].text + ">", t[i].at), punct("(", t[i].at)};
            append(r, slice(t, i + 2, m));
            r.push_back(punct(")", t[i].at));
            splice(t, i - 1, m + 1, r);
            continue;
        } else if (m == i + 3 && u.type(t[i + 2])) s = "__d::AA<" + t[i + 2].text + ", " + t[i].text + ">";
        else if (t[m + 1].kind == K::Ident || t[m + 1].is("["))
            s = "__d::Static<" + t[i].text + ", " + join(t, i + 2, m) + ">";
        else continue;
        u.types.push_back(s);
        splice(t, i, m + 1, {word(s, t[i].at)});
        --i;
    }
    for (usize i = 0; t[i].kind != K::End; ++i)
        if (t[i].is("new")) {
            if (t[i + 1].text.starts_with("__d::Array")) splice(t, i, i + 1, {});
            else return u.no(t[i], "'new' of anything but an array");
        }
}

static void expressions(Unit& u, Toks& t) {
    // name!(T) and name!T
    for (usize i = 1; t[i].kind != K::End; ++i) {
        if (!t[i].is("!") || t[i - 1].kind != K::Ident || !(t[i + 1].is("(") || t[i + 1].kind == K::Ident)) continue;
        u32 at = t[i].at;
        if (t[i + 1].is("(")) {
            usize m = match(t, i + 1);
            t[m] = punct(">", t[m].at);
            splice(t, i, i + 2, {punct("<", at)});
        } else {
            splice(t, i, i + 2, {punct("<", at), t[i + 1], punct(">", at)});
        }
    }
    for (usize i = 1; t[i].kind != K::End; ++i) {
        if (t[i].is("~=")) t[i].text = "+=";
        else if (t[i].is("~") && ends_value(u, t[i - 1])
                 && !(t[i - 1].is(")") && open_of(t, i - 1) && t[open_of(t, i - 1) - 1].is("__cast"))) {
            t[i].text = "+";
            // two literals cannot be added in C++
            if (t[i - 1].kind == K::Str) {
                u32 at = t[i - 1].at;
                splice(t, i - 1, i, {word("__d::string", at), punct("(", at), t[i - 1], punct(")", at)});
                i += 3;
            }
        }
    }
    // brackets: array literals, indexing with $, slices
    for (usize i = 0; t[i].kind != K::End; ++i) {
        if (!t[i].is("[")) continue;
        usize m = match(t, i);
        u32 at = t[i].at;
        if (i && t[i - 1].is("auto")) continue;
        if (!i || !ends_value(u, t[i - 1])) {
            for (usize k = i + 1; k < m; ++k)
                if (t[k].is("(") || t[k].is("[") || t[k].is("{")) k = match(t, k);
                else if (t[k].is(":")) return u.no(t[k], "associative array literal");
            if (m == i + 1) splice(t, i, m + 1, {punct("{", at), punct("}", at)});
            else {
                // a braced list, so the elements are evaluated left to right
                t[m] = punct("}", t[m].at);
                splice(t, m + 1, m + 1, {punct(")", at)});
                splice(t, i, i + 1, {word("__d::take", at), punct("(", at), word("__d::Lit", at), punct("{", at)});
            }
            continue;
        }
        usize b = primary(t, i), dots = 0;
        bool dollar_lo = false, dollar_hi = false;
        int parens = 0;
        for (usize k = i + 1; k < m; ++k) {
            if (t[k].is("[")) k = match(t, k);  // its `$` is its own, taken when the loop reaches it
            else if (t[k].is("(")) ++parens;
            else if (t[k].is(")")) --parens;
            else if (t[k].is("..") && !parens) dots = k;
            else if (t[k].is("$")) (dots ? dollar_hi : dollar_lo) = true, t[k] = word("__n", t[k].at);
        }
        // `$` becomes the parameter of a lambda, so the array is evaluated once
        auto wrap = [&](usize from, usize to) {
            splice(t, to, to, {word("); }", at)});
            splice(t, from, from, {word("[&](unsigned long __n) { return (", at)});
            m += 2;
        };
        if (dollar_hi) wrap(dots + 1, m);
        if (dollar_lo) wrap(i + 1, dots ? dots : m), dots += dots ? 2 : 0;
        if (dots || m == i + 1) {
            const String& after = t[m + 1].text;
            if (after == "=" || after == "+=" || after == "-=" || after == "*=" || after == "/=")
                return u.no(t[m + 1], "assignment to a slice");
            if (dots) t[dots] = punct(",", t[dots].at);
            t[m] = punct(")", t[m].at);
            splice(t, i, i + 1, dots ? Toks{punct(",", at)} : Toks{});
            splice(t, b, b, {word("__d::slice", at), punct("(", at)});
        } else {
            t[m] = punct(")", t[m].at);
            splice(t, i, i + 1, {punct(",", at)});
            splice(t, b, b, {word("__d::at", at), punct("(", at)});
        }
    }
    for (usize i = 1; t[i].kind != K::End; ++i) {
        if (t[i - 1].is(".") && !t[i + 1].is("(") && (t[i].is("length") || t[i].is("dup") || t[i].is("idup"))
            && !u.has(u.lengths, t[i].text)) {
            if (t[i].is("idup")) t[i].text = "dup";
            splice(t, i + 1, i + 1, {punct("(", t[i].at), punct(")", t[i].at)});
        }
        if (t[i].is(".") && u.has(u.enums, t[i - 1].text)) t[i] = punct("::", t[i].at);
    }
    for (usize i = 0; t[i].kind != K::End; ++i) {
        if (i && (t[i - 1].is(".") || t[i - 1].is("::") || u.type(t[i - 1]))) continue;
        for (StringView f : {"writeln", "write", "writefln", "writef", "format", "to", "max", "min"})
            if (t[i].is(f) && !u.has(u.funcs, t[i].text) && (t[i + 1].is("(") || t[i + 1].is("<"))) t[i].text = "__d::" + String(f);
        if (t[i].is("assert") && t[i + 1].is("(")) t[i].text = "__d::check";
        if (t[i].text.starts_with("__d::write") && t[i + 1].is("(")) {
            usize m = match(t, i + 1);
            t[i + 1].text = "{", t[m].text = "}";
        }
    }
    for (usize i = 0; t[i].kind != K::End; ++i)
        if (t[i].is("__cast")) splice(t, i, i + 1, {});
}

static void loops(Unit& u, Toks& t) {
    for (usize i = 0; t[i].kind != K::End; ++i) {
        bool back = t[i].is("foreach_reverse");
        if (!t[i].is("foreach") && !back) continue;
        usize m = match(t, i + 1), semi = 0, dots = 0;
        for (usize k = i + 2; k < m; ++k)
            if (t[k].is("(") || t[k].is("[")) k = match(t, k);
            else if (t[k].is(";") && !semi) semi = k;
            else if (t[k].is("..")) dots = k;
        if (!semi) return u.no(t[i], "this foreach form");
        u32 at = t[i].at;
        Vec<Toks> vars(1);
        bool ref = false;
        for (usize k = i + 2; k < semi; ++k)
            if (t[k].is(",")) vars.emplace_back();
            else if (t[k].is("ref")) ref = true;
            else vars.back().push_back(t[k]);
        Toks r{word("for", at), punct("(", at)};
        auto type_of = [&](const Toks& v) {
            if (v.size() == 1) r.push_back(word("auto", at));
            else append(r, slice(v, 0, v.size() - 1));
        };
        for (const Toks& v : vars)
            if (v.empty()) return u.no(t[i], "foreach without a variable");
        if (dots) {
            if (vars.size() != 1 || ref) return u.no(t[i], "this foreach over a range");
            // the bounds are read once and the variable is a copy, as in D
            type_of(vars[0]);
            r.push_back(vars[0].back()), r.push_back(punct(":", at));
            r.push_back(word(back ? "__d::rrange" : "__d::range", at)), r.push_back(punct("(", at));
            append(r, slice(t, semi + 1, dots));
            r.push_back(punct(",", at));
            append(r, slice(t, dots + 1, m));
            r.push_back(punct(")", at));
        } else {
            if (back) return u.no(t[i], "foreach_reverse over an array");
            Toks agg = slice(t, semi + 1, m);
            if (vars.size() == 1) {
                type_of(vars[0]);
                if (ref) r.push_back(punct("&", at));
                r.push_back(vars[0].back()), r.push_back(punct(":", at));
                r.push_back(word("__d::each", at)), r.push_back(punct("(", at));
            } else if (vars.size() == 2 && !ref) {
                for (const char* s : {"auto", "[", "", ",", "", "]", ":"}) {
                    if (!*s) r.push_back(vars[r.back().is("[") ? 0 : 1].back());
                    else r.push_back(punct(s, at));
                }
                r.push_back(word("__d::pairs", at)), r.push_back(punct("(", at));
            } else {
                return u.no(t[i], "ref with two foreach variables");
            }
            append(r, agg);
            r.push_back(punct(")", at));
        }
        r.push_back(punct(")", at));
        splice(t, i, m + 1, r);
    }
}

// `ref T x`, `out T x` and `in T x` in parameter lists
static void parameters(Toks& t) {
    for (usize i = 1; t[i].kind != K::End; ++i) {
        bool ref = t[i].is("ref") || t[i].is("out"), in = t[i].is("in");
        if (!(ref || in) || !(t[i - 1].is("(") || t[i - 1].is(","))) continue;
        usize e = i + 1;
        while (t[e].kind != K::End && !t[e].is(",") && !t[e].is(")") && !t[e].is("="))
            e = t[e].is("(") || t[e].is("[") ? match(t, e) + 1 : e + 1;
        // an `out` parameter starts from its default value
        if (t[i].is("out")) {
            usize body = e;
            for (int depth = 0; t[body].kind != K::End; ++body)
                if (t[body].is("(")) ++depth;
                else if (t[body].is(")") && !depth--) break;
            while (t[body].kind != K::End && !t[body].is("{") && !t[body].is(";")) ++body;
            if (t[body].is("{")) {
                Tk name = t[e - 1];
                splice(t, body + 1, body + 1, {name, punct("=", name.at), word("__d::init_of", name.at), punct("(", name.at), name,
                                            punct(")", name.at), punct(";", name.at)});
            }
        }
        if (ref) splice(t, e - 1, e - 1, {punct("&", t[i].at)});
        if (in) t[i] = word("const", t[i].at);
        else splice(t, i, i + 1, {});
    }
}

static void constants(Unit& u, Toks& t) {
    for (usize i = 0; t[i].kind != K::End; ++i) {
        if (t[i].is("alias") && t[i + 2].is("=")) t[i].text = "using";
        bool manifest = t[i].is("enum") && !t[i + 1].is("{") && !(t[i + 1].kind == K::Ident && (t[i + 2].is("{") || t[i + 2].is(":")));
        if (manifest) t[i].text = "constexpr";
        if ((manifest || t[i].is("const")) && t[i + 1].kind == K::Ident && !u.type(t[i + 1]) && t[i + 2].is("="))
            splice(t, i + 1, i + 1, {word("auto", t[i].at)});
        // `auto s = "x"` is a D string, not a C pointer
        if (t[i].is("auto") && (!i || (!t[i - 1].is("const") && !t[i - 1].is("constexpr"))) && t[i + 1].kind == K::Ident
            && t[i + 2].is("=") && t[i + 3].kind == K::Str && t[i + 4].is(";"))
            t[i].text = "__d::string";
    }
}

// `template<...>` for the parameter list t[b, e]
static Toks templ(const Unit&, const Toks& t, usize b, usize e) {
    u32 at = t[b].at;
    Toks r{word("template", at), punct("<", at)};
    for (usize k = b + 1; k < e; ++k) {
        usize s = k;
        while (k < e && !t[k].is(",")) ++k;
        if (k - s == 1) r.push_back(word("class", at)), r.push_back(t[s]);
        else if (t[s + 1].is("...")) r.push_back(word("class", at)), r.push_back(t[s + 1]), r.push_back(t[s]);
        else append(r, slice(t, s, k));
        if (k < e) r.push_back(punct(",", at));
    }
    r.push_back(punct(">", at));
    return r;
}

// D zero-initializes: `T a, b;` becomes `T a{}, b{};`
static void initialize(Unit& u, Toks& t) {
    for (usize i = 0; t[i].kind != K::End; ++i) {
        if (i && !(t[i - 1].is(";") || t[i - 1].is("{") || t[i - 1].is("}"))) continue;
        usize k = i;
        while (t[k].is("const") || t[k].is("static")) ++k;
        if (!u.type(t[k]) || t[k].is("auto")) continue;
        for (++k; t[k].is("!") || t[k].is("*");)
            if (t[k].is("!")) k = t[k + 1].is("(") ? match(t, k + 1) + 1 : k + 2;
            else ++k;
        while (t[k].kind == K::Ident) {
            usize sep = k + 1;
            if (t[sep].is(";") || t[sep].is(",")) {
                splice(t, sep, sep, {punct("{", t[k].at), punct("}", t[k].at)});
                sep += 2;
            } else if (t[sep].is("=")) {
                while (t[sep].kind != K::End && !t[sep].is(",") && !t[sep].is(";"))
                    sep = t[sep].is("(") || t[sep].is("[") || t[sep].is("{") ? match(t, sep) + 1 : sep + 1;
            }
            if (!t[sep].is(",")) break;
            for (k = sep + 1; t[k].is("*"); ++k) {}
        }
    }
}

// writeln of an enum prints the member's name
static String names_of(const Toks& part) {
    const String& name = part[1].text;
    usize b = 2;
    while (b < part.size() && !part[b].is("{")) ++b;
    String r = "inline __d::string str(" + name + " v) {";
    for (usize k = b + 1; k + 1 < part.size() && !part[k].is("}"); ++k) {
        if (part[k].kind == K::Ident && (part[k - 1].is("{") || part[k - 1].is(",")))
            r += "if (v == " + name + "::" + part[k].text + ") return \"" + part[k].text + "\";";
        else if (part[k].is("(")) k = match(part, k);
    }
    r += "return __d::str((long long)v);}";
    usize m = b + 1;
    while (m < part.size() && part[m].kind != K::Ident) ++m;
    if (m < part.size()) r += "inline " + name + " first_of(" + name + ") { return " + name + "::" + part[m].text + "; }";
    return r;
}

void provide(const FileIn& in, Out& out) {
    Toks t;
    if (!lex(in, t, true)) return;
    Unit u{in, {}, {}, {}, {}};
    declarations(u, t);
    // `this(...)` takes the name of the struct around it
    for (usize i = 0; t[i].kind != K::End; ++i)
        if (t[i].is("struct") && t[i + 1].kind == K::Ident) {
            usize b = i;
            while (t[b].kind != K::End && !t[b].is("{")) ++b;
            usize e = match(t, b);
            for (usize k = b; k < e; ++k)
                if (t[k].is("this") && t[k + 1].is("(")) t[k] = word(t[i + 1].text, t[k].at);
        }
    simple(u, t, "");
    if (!u.failed) types(u, t);
    if (!u.failed) loops(u, t);
    if (!u.failed) parameters(t), constants(u, t), initialize(u, t), expressions(u, t);
    if (u.failed) return;

    // types and constants, then prototypes, then struct bodies: a method may call any function
    Toks decls, protos, structs, rest;
    String printers;
    String entry = stem(in.path) + "_main";
    Vec<String> late;  // names defined after the types: functions, and constants that use them
    for (Item it : items(t)) {
        usize p = it.b;
        while (p < it.e && !t[p].is("(") && !t[p].is("=") && !t[p].is("{")) ++p;
        if (p > it.b && p < it.e && t[p].is("(") && t[p - 1].kind == K::Ident && !t[it.b].is("struct")) late.push_back(t[p - 1].text);
    }
    for (Item it : items(t)) {
        u32 at = t[it.b].at;
        Toks part = slice(t, it.b, it.e);
        if (part[0].is("struct") || part[0].is("enum") || part[0].is("using")) {
            usize p = 0;
            while (p < part.size() && !part[p].is("(") && !part[p].is("{")) ++p;
            bool generic = part[0].is("struct") && p < part.size() && part[p].is("(");
            if (generic) {
                part.push_back({K::End, String(), at});
                usize m = match(part, p);
                Toks head = templ(u, part, p, m);
                part.pop_back();
                splice(part, p, m + 1, {});
                append(decls, head);
            }
            if (part.back().is("}")) part.push_back(punct(";", at));
            if (part[0].is("enum")) printers += names_of(part);
            if (part[0].is("struct") && !generic && part.size() > 1) {
                append(decls, {part[0], part[1], punct(";", at)});
                append(structs, part);
            } else {
                append(decls, part);
            }
            continue;
        }
        bool literal = part[0].is("constexpr");
        for (usize k = 1; literal && k < part.size(); ++k)
            if (part[k].kind == K::Ident && u.has(late, part[k].text)) literal = false;
        if (!literal && part[0].is("constexpr") && part.size() > 2)
            for (usize k = 1; k + 1 < part.size(); ++k)
                if (part[k + 1].is("=")) late.push_back(part[k].text);
        if (literal) {
            append(decls, part);
            continue;
        }
        usize p = 0;
        while (p < part.size() && !part[p].is("(") && !part[p].is("=") && !part[p].is("{") && !part[p].is(";")) ++p;
        if (p < 2 || p >= part.size() || !part[p].is("(") || !part.back().is("}") || part[p - 1].kind != K::Ident) {
            append(rest, part);
            continue;
        }
        if (part[p - 1].is("main")) {
            if (!part[p + 1].is(")")) return (void)in.error(part[p].at, "D main with arguments is not supported");
            part[p - 1].text = entry;
            for (usize k = 0; k + 1 < p; ++k)
                if (part[k].is("int")) return (void)in.error(part[k].at, "D int main is not supported: use void main");
        }
        part.push_back({K::End, String(), at});
        usize m = match(part, p);
        Toks head;
        if (part[m + 1].is("(")) {
            head = templ(u, part, p, m);
            splice(part, p, m + 1, {});
            m = match(part, p);
        }
        usize body = m + 1;
        while (!part[body].is("{")) ++body;
        bool deduced = false;
        for (usize k = 0; k + 1 < p; ++k) deduced |= part[k].is("auto");
        Toks proto = head;
        append(proto, slice(part, 0, body));
        proto.push_back(punct(";", at));
        // defaults belong to the declaration only
        if (!deduced)
            for (usize k = p + 1; k < m; ++k)
                if (part[k].is("=")) {
                    usize e = k;
                    while (e < m && !part[e].is(","))
                        e = part[e].is("(") || part[e].is("{") || part[e].is("[") ? match(part, e) + 1 : e + 1;
                    splice(part, k, e, {});
                    m -= e - k;
                }
        part.pop_back();
        if (deduced) append(rest, head);
        else append(protos, proto), append(rest, head);
        append(rest, part);
    }
    emit(out, decls);
    if (!printers.empty()) out.code(printers, 0);
    emit(out, protos), emit(out, structs), emit(out, rest);
}

}

FTLC_PLUGIN({.name = "dlang", .providers = {".d"}, .provide = Ftl::Plugins::Dlang::provide,
             .support = Ftl::Plugins::Dlang::support,
             .support_headers = {"cerrno", "cstdio", "cstdlib", "map", "memory", "string", "type_traits", "utility"}});
