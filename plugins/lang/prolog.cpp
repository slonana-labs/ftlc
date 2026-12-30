// MIT License, see LICENSE
// __import("x.pl"): a subset of Prolog. Directives run when x_main() is called.
#include "lang/clike.h"
#include "lang/prolog_runtime.h"

namespace Ftl::Plugins::Prolog {
using namespace Ftl::Plugins::Lang;

enum class Kind : u8 { Var, Atom, Int, Float, Str, Comp };
struct P {
    Kind kind;
    String name;
    u32 at;
    Vec<P> args;
    bool is(StringView s, usize n) const {
        return (kind == Kind::Atom || kind == Kind::Comp) && StringView(name) == s && args.size() == n;
    }
};

enum class Tok : u8 { Name, Var, Int, Float, Str, Punct, End, Eof };
struct T {
    Tok kind;
    String text;
    u32 at;
    bool call = false;  // `(` follows with no space
    bool quoted = false;
};

static bool symbolic(char c) {
    for (char s : StringView("+-*/\\^<>=~:.?@#&$"))
        if (c == s) return true;
    return false;
}

static bool lexer(const FileIn& in, StringView s, Vec<T>& out) {
    u32 i = 0, n = u32(s.size());
    auto escape = [&](u32& k, String& to) {
        char c = s[++k];
        if (c == 'n') to += '\n';
        else if (c == 't') to += '\t';
        else if (c == '\\' || c == '\'' || c == '"') to += c;
        else return false;
        return true;
    };
    while (i < n) {
        char c = s[i];
        u32 b = i;
        if (c == ' ' || c == '\n' || c == '\t' || c == '\r') { ++i; continue; }
        if (c == '%') {
            while (i < n && s[i] != '\n') ++i;
            continue;
        }
        if (c == '/' && i + 1 < n && s[i + 1] == '*') {
            for (i += 2; i + 1 < n && !(s[i] == '*' && s[i + 1] == '/'); ++i) {}
            if (i + 1 >= n) return in.error(b, "Prolog: unterminated comment"), false;
            i += 2;
            continue;
        }
        T t{Tok::Name, String(), b};
        if (c >= '0' && c <= '9') {
            t.kind = Tok::Int;
            if (c == '0' && i + 2 < n && s[i + 1] == '\'') {
                i32 code = (unsigned char)s[i + 2];
                i += 3;
                if (code == '\\') {
                    String e;
                    --i;
                    if (!escape(i, e)) return in.error(b, "Prolog: unsupported character escape"), false;
                    code = e[0], ++i;
                }
                t.text = std::to_string(code);
            } else {
                while (i < n && s[i] >= '0' && s[i] <= '9') t.text += s[i++];
                if (i + 1 < n && s[i] == '.' && s[i + 1] >= '0' && s[i + 1] <= '9') {
                    t.kind = Tok::Float;
                    t.text += s[i++];
                    while (i < n && s[i] >= '0' && s[i] <= '9') t.text += s[i++];
                    if (i + 1 < n && (s[i] == 'e' || s[i] == 'E')) {
                        t.text += s[i++];
                        if (s[i] == '+' || s[i] == '-') t.text += s[i++];
                        while (i < n && s[i] >= '0' && s[i] <= '9') t.text += s[i++];
                    }
                } else if (i < n && id_char(s[i])) {
                    return in.error(b, "Prolog: this number syntax is not supported"), false;
                }
                if (t.kind == Tok::Int) {
                    if (t.text.size() > 18) return in.error(b, "Prolog: big integers are not supported"), false;
                    while (t.text.size() > 1 && t.text[0] == '0') t.text.erase(0, 1);
                }
            }
        } else if (id_start(c)) {
            t.kind = c == '_' || (c >= 'A' && c <= 'Z') ? Tok::Var : Tok::Name;
            while (i < n && id_char(s[i])) t.text += s[i++];
        } else if (c == '\'' || c == '"') {
            t.kind = c == '"' ? Tok::Str : Tok::Name;
            t.quoted = true;
            for (++i;; ++i) {
                if (i >= n) return in.error(b, "Prolog: unterminated quote"), false;
                if (s[i] == c) {
                    if (i + 1 < n && s[i + 1] == c) { t.text += c, ++i; continue; }
                    break;
                }
                if (s[i] == '\\' && i + 1 < n) {
                    if (!escape(i, t.text)) return in.error(i, "Prolog: unsupported escape"), false;
                } else {
                    t.text += s[i];
                }
            }
            ++i;
        } else if (c == '(' || c == ')' || c == '[' || c == ']' || c == '{' || c == '}' || c == ',' || c == '|') {
            t.kind = Tok::Punct;
            t.text = String(1, c), ++i;
            if (c == '|' && i < n && s[i] == '|') return in.error(b, "Prolog: `||` is not supported"), false;
        } else if (c == '!' || c == ';') {
            t.text = String(1, c), ++i;
        } else if (c == '.' && (i + 1 >= n || s[i + 1] == ' ' || s[i + 1] == '\n' || s[i + 1] == '\t' || s[i + 1] == '\r'
                                || s[i + 1] == '%')) {
            t.kind = Tok::End, ++i;
        } else if (symbolic(c)) {
            while (i < n && symbolic(s[i])) t.text += s[i++];
        } else {
            return in.error(b, "Prolog: unexpected character"), false;
        }
        t.call = i < n && s[i] == '(';
        out.push_back(t);
    }
    out.push_back({Tok::Eof, String(), n});
    out.push_back({Tok::Eof, String(), n});
    return true;
}

struct Op {
    StringView name;
    int prec;
    StringView type;
};
static constexpr Op ops[] = {{":-", 1200, "xfx"}, {"-->", 1200, "xfx"}, {":-", 1200, "fx"}, {"?-", 1200, "fx"}, {"dynamic", 1150, "fx"},
    {";", 1100, "xfy"}, {"|", 1100, "xfy"}, {"->", 1050, "xfy"}, {",", 1000, "xfy"}, {"\\+", 900, "fy"}, {"=", 700, "xfx"},
    {"\\=", 700, "xfx"}, {"==", 700, "xfx"}, {"\\==", 700, "xfx"}, {"@<", 700, "xfx"}, {"@>", 700, "xfx"}, {"@=<", 700, "xfx"},
    {"@>=", 700, "xfx"}, {"=..", 700, "xfx"}, {"is", 700, "xfx"}, {"=:=", 700, "xfx"}, {"=\\=", 700, "xfx"}, {"<", 700, "xfx"},
    {">", 700, "xfx"}, {"=<", 700, "xfx"}, {">=", 700, "xfx"}, {"+", 500, "yfx"}, {"-", 500, "yfx"}, {"/\\", 500, "yfx"},
    {"\\/", 500, "yfx"}, {"xor", 500, "yfx"}, {"*", 400, "yfx"}, {"/", 400, "yfx"}, {"//", 400, "yfx"}, {"mod", 400, "yfx"},
    {"rem", 400, "yfx"}, {"div", 400, "yfx"}, {"<<", 400, "yfx"}, {">>", 400, "yfx"}, {"**", 200, "xfx"}, {"^", 200, "xfy"},
    {"-", 200, "fy"}, {"+", 200, "fy"}, {"\\", 200, "fy"}};

struct Parser {
    const FileIn& in;
    const Vec<T>& t;
    usize i = 0;
    int depth = 0;
    bool failed = false;
    Vec<String> vars;

    P fail(const String& why) {
        if (!failed) in.error(t[i].at, "Prolog: " + why);
        failed = true;
        return {Kind::Atom, "fail", t[i].at, {}};
    }
    static const Op* op(const T& k, bool prefix) {
        if (k.quoted || (k.kind != Tok::Name && !(k.kind == Tok::Punct && (k.text == "," || k.text == "|")))) return nullptr;
        for (const Op& o : ops)
            if (StringView(k.text) == o.name && (o.type.size() == 2) == prefix) return &o;
        return nullptr;
    }
    bool starts_term() const {
        const T& k = t[i];
        if (k.kind == Tok::End || k.kind == Tok::Eof) return false;
        if (k.kind == Tok::Punct) return k.text == "(" || k.text == "[" || k.text == "{";
        // an infix operator cannot begin an operand
        return !(op(k, false) && !op(k, true) && !k.call);
    }
    bool expect(StringView s) {
        if (t[i].kind == Tok::Punct && StringView(t[i].text) == s) return ++i, true;
        return fail("expected `" + String(s) + "`"), false;
    }
    bool punct_is(StringView s) const { return t[i].kind == Tok::Punct && StringView(t[i].text) == s; }

    P term(int max) {
        if (++depth > 400) return fail("a term nests too deeply");
        int prec = 0;
        P left = primary(max, prec);
        while (!failed) {
            const Op* o = op(t[i], false);
            if (!o || o->prec > max) break;
            int lmax = o->type[0] == 'y' ? o->prec : o->prec - 1, rmax = o->type[2] == 'y' ? o->prec : o->prec - 1;
            if (prec > lmax) break;
            u32 at = t[i++].at;
            String name(o->name == "|" ? StringView(";") : o->name);
            P right = term(rmax);
            left = {Kind::Comp, name, at, {left, right}};
            prec = o->prec;
        }
        --depth;
        return left;
    }

    P primary(int max, int& prec) {
        const T& k = t[i];
        u32 at = k.at;
        if (k.kind == Tok::Int) return ++i, P{Kind::Int, k.text, at, {}};
        if (k.kind == Tok::Float) return ++i, P{Kind::Float, k.text, at, {}};
        if (k.kind == Tok::Str) return ++i, P{Kind::Str, k.text, at, {}};
        if (k.kind == Tok::Var) {
            ++i;
            usize v = 0;
            while (v < vars.size() && !(vars[v] == k.text && k.text != "_")) ++v;
            if (v == vars.size()) vars.push_back(k.text);
            return {Kind::Var, std::to_string(v), at, {}};
        }
        if (k.kind == Tok::End || k.kind == Tok::Eof) return fail("unexpected end of clause");
        if (k.kind == Tok::Punct) {
            if (k.text == "(") {
                ++i;
                P r = term(1200);
                expect(")");
                return r;
            }
            if (k.text == "{") {
                ++i;
                if (punct_is("}")) return ++i, P{Kind::Atom, "{}", at, {}};
                P r = term(1200);
                expect("}");
                return {Kind::Comp, "{}", at, {r}};
            }
            if (k.text == "[") {
                ++i;
                if (punct_is("]")) return ++i, P{Kind::Atom, "[]", at, {}};
                Vec<P> items;
                items.push_back(term(999));
                while (!failed && punct_is(",")) ++i, items.push_back(term(999));
                P tail{Kind::Atom, "[]", at, {}};
                if (punct_is("|")) ++i, tail = term(999);
                expect("]");
                if (items.size() > 2000) return fail("this list literal is too long");
                for (usize e = items.size(); e-- > 0;) tail = {Kind::Comp, "[|]", at, {items[e], tail}};
                return tail;
            }
            return fail("unexpected `" + k.text + "`");
        }
        // a name: compound, negative number, prefix operator or atom
        ++i;
        if (k.call) {
            ++i;
            P r{Kind::Comp, k.text, at, {}};
            r.args.push_back(term(999));
            while (!failed && punct_is(",")) ++i, r.args.push_back(term(999));
            expect(")");
            return r;
        }
        if (!k.quoted && k.text == "-" && (t[i].kind == Tok::Int || t[i].kind == Tok::Float) && t[i].at == at + 1) {
            const T& num = t[i++];
            return {num.kind == Tok::Int ? Kind::Int : Kind::Float, "-" + num.text, at, {}};
        }
        if (const Op* o = op(k, true); o && starts_term()) {
            int p = o->prec > max ? 999 : o->prec;
            int amax = o->type[1] == 'y' ? p : p - 1;
            P arg = term(amax);
            prec = p;
            return {Kind::Comp, k.text, at, {arg}};
        }
        if (op(k, false) || op(k, true)) prec = max >= 1200 ? 1200 : max;
        if (prec > 999) prec = 999;
        return {Kind::Atom, k.text, at, {}};
    }
};

// the library, itself in Prolog; a predicate the program defines replaces the one here
static constexpr StringView library = R"pl(
append([], L, L).
append([H|T], L, [H|R]) :- append(T, L, R).
member(X, [Y|Ys]) :- '$member'(Ys, X, Y).
'$member'(_, X, X).
'$member'([Y|Ys], X, _) :- '$member'(Ys, X, Y).
memberchk(X, L) :- member(X, L), !.
length(L, N) :- integer(N), !, '$make'(N, L).
length(L, N) :- '$length'(L, 0, N).
'$make'(0, L) :- !, L = [].
'$make'(N, [_|T]) :- N > 0, M is N - 1, '$make'(M, T).
'$length'([], N, N).
'$length'([_|T], A, N) :- B is A + 1, '$length'(T, B, N).
reverse(L, R) :- '$reverse'(L, [], R).
'$reverse'([], A, A).
'$reverse'([H|T], A, R) :- '$reverse'(T, [H|A], R).
nth0(I, L, E) :- '$nth'(L, 0, I, E).
nth1(I, L, E) :- '$nth'(L, 1, I, E).
'$nth'(L, B, I, E) :- integer(I), !, I >= B, K is I - B, '$at'(K, L, E).
'$nth'([H|T], B, I, E) :- '$find'(T, H, B, I, E).
'$at'(0, [H|_], H) :- !.
'$at'(K, [_|T], E) :- J is K - 1, '$at'(J, T, E).
'$find'(_, E, B, B, E).
'$find'([H|T], _, B, I, E) :- C is B + 1, '$find'(T, H, C, I, E).
last([X], X) :- !.
last([_|T], X) :- last(T, X).
sum_list(L, S) :- '$sum'(L, 0, S).
sumlist(L, S) :- '$sum'(L, 0, S).
'$sum'([], S, S).
'$sum'([H|T], A, S) :- B is A + H, '$sum'(T, B, S).
max_list([H|T], M) :- foldl('$max', T, H, M).
min_list([H|T], M) :- foldl('$min', T, H, M).
'$max'(X, A, M) :- M is max(A, X).
'$min'(X, A, M) :- M is min(A, X).
numlist(L, H, []) :- L > H, !.
numlist(L, H, [L|T]) :- M is L + 1, numlist(M, H, T).
between(L, H, X) :- integer(X), !, X >= L, X =< H.
between(L, H, X) :- '$between'(L, H, X).
'$between'(L, H, L) :- L =< H.
'$between'(L, H, X) :- L < H, M is L + 1, '$between'(M, H, X).
succ(A, B) :- integer(A), !, B is A + 1.
succ(A, B) :- B > 0, A is B - 1.
plus(A, B, C) :- integer(A), integer(B), !, C is A + B.
plus(A, B, C) :- integer(A), !, B is C - A.
plus(A, B, C) :- A is C - B.
select(X, [H|T], R) :- '$select'(T, H, X, R).
'$select'(T, X, X, T).
'$select'([H|T], Y, X, [Y|R]) :- '$select'(T, H, X, R).
selectchk(X, L, R) :- select(X, L, R), !.
permutation([], []).
permutation(L, [H|P]) :- select(H, L, R), permutation(R, P).
delete([], _, []).
delete([H|T], X, R) :- \+ H \= X, !, delete(T, X, R).
delete([H|T], X, [H|R]) :- delete(T, X, R).
maplist(P, A) :- '$map1'(A, P).
maplist(P, A, B) :- '$map2'(A, B, P).
maplist(P, A, B, C) :- '$map3'(A, B, C, P).
'$map1'([], _).
'$map1'([A|As], P) :- call(P, A), '$map1'(As, P).
'$map2'([], [], _).
'$map2'([A|As], [B|Bs], P) :- call(P, A, B), '$map2'(As, Bs, P).
'$map3'([], [], [], _).
'$map3'([A|As], [B|Bs], [C|Cs], P) :- call(P, A, B, C), '$map3'(As, Bs, Cs, P).
include(P, L, R) :- '$include'(L, P, R).
'$include'([], _, []).
'$include'([H|T], P, R) :- ( call(P, H) -> R = [H|S] ; R = S ), '$include'(T, P, S).
exclude(P, L, R) :- '$exclude'(L, P, R).
'$exclude'([], _, []).
'$exclude'([H|T], P, R) :- ( call(P, H) -> R = S ; R = [H|S] ), '$exclude'(T, P, S).
foldl(P, L, V0, V) :- '$fold'(L, P, V0, V).
'$fold'([], _, V, V).
'$fold'([H|T], P, V0, V) :- call(P, H, V0, V1), '$fold'(T, P, V1, V).
forall(C, A) :- \+ (C, \+ A).
once(G) :- call(G), !.
ignore(G) :- (call(G) -> true ; true).
atom_concat(A, B, C) :- nonvar(A), nonvar(B), !, atom_codes(A, X), atom_codes(B, Y), append(X, Y, Z), atom_codes(C, Z).
atom_concat(A, B, C) :- atom_codes(C, Z), append(X, Y, Z), atom_codes(A, X), atom_codes(B, Y).
atomic_list_concat(L, R) :- atomic_list_concat(L, '', R).
atomic_list_concat([], _, '') :- !.
atomic_list_concat([H|T], S, R) :- atom_codes(H, C), atom_codes(S, SC), '$join'(T, SC, C, All), atom_codes(R, All).
'$join'([], _, C, C).
'$join'([H|T], S, C, All) :- atom_codes(H, HC), append(C, S, C1), append(C1, HC, C2), '$join'(T, S, C2, All).
)pl";

struct Sig {
    StringView name;
    u32 n;
};
static constexpr Sig builtins[] = {{"true", 0}, {"fail", 0}, {"false", 0}, {"!", 0}, {"nl", 0}, {"halt", 0}, {"halt", 1}, {",", 2},
    {";", 2}, {"->", 2}, {"\\+", 1}, {"catch", 3}, {"throw", 1}, {"findall", 3}, {"var", 1}, {"nonvar", 1}, {"atom", 1},
    {"number", 1}, {"integer", 1}, {"float", 1}, {"string", 1}, {"atomic", 1}, {"compound", 1}, {"callable", 1}, {"is_list", 1},
    {"write", 1}, {"print", 1}, {"writeq", 1}, {"writeln", 1}, {"tab", 1}, {"assert", 1}, {"asserta", 1}, {"assertz", 1},
    {"retract", 1}, {"retractall", 1}, {"=", 2}, {"\\=", 2}, {"==", 2}, {"\\==", 2}, {"@<", 2}, {"@>", 2}, {"@=<", 2},
    {"@>=", 2}, {"is", 2}, {"=:=", 2}, {"=\\=", 2}, {"<", 2}, {">", 2}, {"=<", 2}, {">=", 2}, {"=..", 2}, {"copy_term", 2},
    {"atom_codes", 2}, {"atom_chars", 2}, {"string_codes", 2}, {"string_chars", 2}, {"number_codes", 2}, {"atom_length", 2},
    {"string_length", 2}, {"char_code", 2}, {"atom_number", 2}, {"atom_string", 2}, {"upcase_atom", 2}, {"format", 2},
    {"format", 3}, {"msort", 2}, {"sort", 2}, {"compare", 3}, {"functor", 3}, {"arg", 3}};

struct Unit {
    const FileIn& in;
    bool failed = false;
    Vec<String> defined;

    static String key(StringView name, usize n) { return String(name) + "/" + std::to_string(n); }
    static bool builtin(StringView name, usize n) {
        if (name == "call" && n >= 1) return true;
        for (const Sig& s : builtins)
            if (s.name == name && s.n == n) return true;
        return false;
    }
    bool known(const String& k) const {
        for (const String& d : defined)
            if (d == k) return true;
        return false;
    }
    void define(const P& head) {
        if (head.kind != Kind::Atom && head.kind != Kind::Comp) return;
        String k = key(head.name, head.args.size());
        if (!known(k)) defined.push_back(k);
    }
    // names the program will assert are known
    // `name/arity` of a dynamic declaration: a plain name and a small number, or -1
    static int arity_of(const P& d) {
        if (!d.is("/", 2) || d.args[0].kind != Kind::Atom || d.args[1].kind != Kind::Int || d.args[1].name.size() > 4) return -1;
        int n = std::atoi(d.args[1].name.c_str());
        return n >= 0 && n <= 1000 ? n : -1;
    }
    void asserted(const P& g) {
        if ((g.is("assert", 1) || g.is("asserta", 1) || g.is("assertz", 1) || g.is("retract", 1) || g.is("retractall", 1))) {
            const P& c = g.args[0];
            define(c.is(":-", 2) ? c.args[0] : c);
        }
        for (const P& a : g.args) asserted(a);
    }
    void fail(u32 at, const String& why) {
        if (!failed) in.error(at, "Prolog: " + why);
        failed = true;
    }
    // every goal written in a body must name something that exists
    void check(const P& g, usize extra = 0) {
        if (g.kind == Kind::Var) return;
        if (g.kind != Kind::Atom && g.kind != Kind::Comp) return fail(g.at, "this is not a goal");
        usize n = g.args.size() + extra;
        if (!extra && (g.is(",", 2) || g.is(";", 2) || g.is("->", 2))) return check(g.args[0]), check(g.args[1]);
        if (!extra && g.is("\\+", 1)) return check(g.args[0]);
        if (!builtin(g.name, n) && !known(key(g.name, n))) return fail(g.at, "unknown predicate " + key(g.name, n));
        if (extra) return;
        if (g.name == "call" || g.name == "maplist") check(g.args[0], g.args.size() - 1);
        if (g.is("findall", 3)) check(g.args[1]);
        if (g.is("forall", 2)) check(g.args[0]), check(g.args[1]);
        if (g.is("catch", 3)) check(g.args[0]), check(g.args[2]);
        if (g.is("once", 1) || g.is("ignore", 1)) check(g.args[0]);
        if (g.is("include", 3) || g.is("exclude", 3)) check(g.args[0], 1);
        if (g.is("foldl", 4)) check(g.args[0], 3);
    }
};

static String code(const P& p) {
    switch (p.kind) {
    case Kind::Var: return "__pl::arg(" + p.name + ")";
    case Kind::Atom: return "__pl::atom(" + quoted(p.name) + ", true)";
    case Kind::Int: return "__pl::num(" + p.name + "LL, true)";
    case Kind::Float: return "__pl::flo(" + p.name + ", true)";
    case Kind::Str: return "__pl::str(" + quoted(p.name) + ", true)";
    case Kind::Comp: break;
    }
    String r = "__pl::mk(" + quoted(p.name) + ", {";
    for (const P& a : p.args) r += code(a) + ",";
    return r + "}, true)";
}

struct Clauses {
    P term;
    usize vars;
};

static bool read_all(const FileIn& in, StringView text, Vec<Clauses>& out) {
    Vec<T> toks;
    if (!lexer(in, text, toks)) return false;
    Parser p{in, toks};
    while (p.t[p.i].kind != Tok::Eof) {
        p.vars.clear();
        P term = p.term(1200);
        if (!p.failed && p.t[p.i].kind != Tok::End) p.fail("expected `.` or an operator");
        if (p.failed) return false;
        ++p.i;
        out.push_back({term, p.vars.size()});
    }
    return true;
}

void provide(const FileIn& in, Out& out) {
    Vec<Clauses> program, lib;
    if (!read_all(in, in.bytes, program) || !read_all(in, library, lib)) return;
    Unit u{in};
    Vec<String> own;
    for (const Clauses& c : program) {
        const P& t = c.term;
        if (t.is(":-", 1)) {
            const P& d = t.args[0];
            if (d.is("dynamic", 1) && Unit::arity_of(d.args[0]) >= 0)
                u.define({Kind::Comp, d.args[0].args[0].name, d.at, Vec<P>(usize(Unit::arity_of(d.args[0])), P{Kind::Atom, "_", d.at, {}})});
            u.asserted(d);
            continue;
        }
        if (t.is("-->", 2)) return u.fail(t.at, "grammar rules (-->) are not supported");
        const P& head = t.is(":-", 2) ? t.args[0] : t;
        if (head.kind != Kind::Atom && head.kind != Kind::Comp) return u.fail(head.at, "bad clause head");
        if (Unit::builtin(head.name, head.args.size()))
            return u.fail(head.at, "cannot redefine the built-in " + Unit::key(head.name, head.args.size()));
        u.define(head), own.push_back(Unit::key(head.name, head.args.size()));
        if (t.is(":-", 2)) u.asserted(t.args[1]);
    }
    auto replaced = [&](const String& k) {
        for (const String& o : own)
            if (o == k) return true;
        return false;
    };
    String load;
    for (const Clauses& c : lib) {
        const P& head = c.term.is(":-", 2) ? c.term.args[0] : c.term;
        String k = Unit::key(head.name, head.args.size());
        if (replaced(k)) continue;
        u.define(head);
        load += "__pl::add_clause(" + code(head) + ", " + (c.term.is(":-", 2) ? code(c.term.args[1]) : "__pl::atom(\"true\", true)") + ", "
                + std::to_string(c.vars) + ", false);\n";
    }
    String run, last;
    for (const Clauses& c : program) {
        const P& t = c.term;
        String n = std::to_string(c.vars);
        if (t.is(":-", 1)) {
            const P& d = t.args[0];
            if (d.is("dynamic", 1)) {
                if (Unit::arity_of(d.args[0]) < 0) return u.fail(d.at, "write one `:- dynamic name/arity.` at a time");
                run += "__pl::database()[{__pl::intern(" + quoted(d.args[0].args[0].name) + "), " + std::to_string(Unit::arity_of(d.args[0])) + "}];\n";
            } else if (d.is("initialization", 1) || d.is("initialization", 2)) {
                u.check(d.args[0]);
                last += "__pl::directive(" + code(d.args[0]) + ", " + n + ");\n";
            } else {
                for (StringView bad : {"use_module", "module", "op", "set_prolog_flag", "include"})
                    if (d.name == bad) return u.fail(d.at, "the directive " + d.name + " is not supported");
                u.check(d);
                run += "__pl::directive(" + code(d) + ", " + n + ");\n";
            }
        } else {
            bool rule = t.is(":-", 2);
            if (rule) u.check(t.args[1]);
            run += "__pl::add_clause(" + code(rule ? t.args[0] : t) + ", " + (rule ? code(t.args[1]) : "__pl::atom(\"true\", true)") + ", " + n
                   + ", false);\n";
        }
        if (u.failed) return;
    }
    String name = stem(in.path);
    out.code("inline void " + name + "_load_library() {\n" + load + "}", 0);
    out.code("inline void " + name + "_main() {\n" + name + "_load_library();\n" + run + last + "std::fflush(stdout);}",
             u32(in.bytes.size()));
}

}

FTLC_PLUGIN({.name = "prolog", .providers = {".pl"}, .provide = Ftl::Plugins::Prolog::provide,
             .support = Ftl::Plugins::Prolog::support,
             .support_headers = {"algorithm", "cmath", "cstdio", "cstdlib", "map", "memory", "string", "vector"}});
