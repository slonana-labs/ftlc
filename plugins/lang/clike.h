// MIT License, see LICENSE
// Tokens and token rewriting shared by the language plugins.
#pragma once
#include "plugin/plugin.h"

namespace Ftl::Plugins::Lang {
using Ftl::Plugin::FileIn;
using Ftl::Plugin::Out;

enum class K : u8 { Ident, Number, Str, Char, Punct, End };
struct Tk {
    K kind;
    String text;
    u32 at;
    bool is(StringView s) const { return (kind == K::Punct || kind == K::Ident) && StringView(text) == s; }
};
using Toks = Vec<Tk>;

inline bool id_start(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
inline bool id_char(char c) { return id_start(c) || (c >= '0' && c <= '9'); }

// a string literal for C++ from raw bytes
inline String quoted(StringView raw) {
    String s = "\"";
    for (char c : raw) {
        if (c == '"' || c == '\\') s += '\\', s += c;
        else if (c == '\n') s += "\\n";
        else s += c;
    }
    return s += '"';
}

// lookahead of a few tokens past the last one must stay inside the vector
inline void pad(Toks& t, u32 at) {
    for (int k = 0; k < 4; ++k) t.push_back({K::End, String(), at});
}

// d: D's nesting /+ +/ comments, `raw` and r"raw" strings and 1_000 numbers
inline bool lex(const FileIn& in, Toks& t, bool d) {
    StringView s = in.bytes;
    u32 i = 0, n = u32(s.size());
    static constexpr StringView puncts[] = {">>>=", "<<=", ">>=", ">>>", "^^=", "...", "..", "==", "!=", "<=", ">=",
        "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "~=", "<<", ">>", "->", "::", "=>", "^^"};
    while (i < n) {
        char c = s[i];
        u32 b = i;
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { ++i; continue; }
        if (c == '/' && i + 1 < n && s[i + 1] == '/') {
            while (i < n && s[i] != '\n') ++i;
            continue;
        }
        if (c == '/' && i + 1 < n && (s[i + 1] == '*' || (d && s[i + 1] == '+'))) {
            char m = s[i + 1];
            u32 depth = 1;
            for (i += 2; i + 1 < n && depth;) {
                if (s[i] == m && s[i + 1] == '/') --depth, i += 2;
                else if (m == '+' && s[i] == '/' && s[i + 1] == '+') ++depth, i += 2;
                else ++i;
            }
            if (depth) return in.error(b, "unterminated comment"), false;
            continue;
        }
        if (d && (c == '`' || (c == 'r' && i + 1 < n && s[i + 1] == '"'))) {
            char q = c == '`' ? '`' : '"';
            u32 from = i += c == '`' ? 1 : 2;
            while (i < n && s[i] != q) ++i;
            if (i == n) return in.error(b, "unterminated string"), false;
            t.push_back({K::Str, quoted(s.substr(from, i - from)), b});
            ++i;
            continue;
        }
        if (c == '"' || c == '\'') {
            for (++i; i < n && s[i] != c && s[i] != '\n'; ++i)
                if (s[i] == '\\') ++i;
            if (i >= n || s[i] != c) return in.error(b, "unterminated string"), false;
            ++i;
            t.push_back({c == '"' ? K::Str : K::Char, String(s.substr(b, i - b)), b});
            continue;
        }
        if (id_start(c)) {
            while (i < n && id_char(s[i])) ++i;
            t.push_back({K::Ident, String(s.substr(b, i - b)), b});
            continue;
        }
        if (c >= '0' && c <= '9') {
            while (i < n && (id_char(s[i]) || (s[i] == '.' && i + 1 < n && s[i + 1] >= '0' && s[i + 1] <= '9')
                             || ((s[i] == '+' || s[i] == '-') && (s[i - 1] == 'e' || s[i - 1] == 'E') && s[b + 1] != 'x')))
                ++i;
            String num;
            for (u32 k = b; k < i; ++k)
                if (!d || s[k] != '_') num += s[k];
            t.push_back({K::Number, num, b});
            continue;
        }
        String p(1, c);
        for (StringView q : puncts)
            if (s.substr(i, q.size()) == q) { p = String(q); break; }
        i += u32(p.size());
        t.push_back({K::Punct, p, b});
    }
    Vec<usize> open;
    for (usize k = 0; k < t.size(); ++k) {
        const String& p = t[k].text;
        if (t[k].kind != K::Punct) continue;
        if (p == "(" || p == "[" || p == "{") open.push_back(k);
        else if (p == ")" || p == "]" || p == "}") {
            if (open.empty() || t[open.back()].text[0] != (p == ")" ? '(' : p == "]" ? '[' : '{'))
                return in.error(t[k].at, "unmatched " + p), false;
            open.pop_back();
        }
    }
    if (!open.empty()) return in.error(t[open.back()].at, "unmatched " + t[open.back()].text), false;
    pad(t, n);
    return true;
}

// the index of the bracket that closes t[i], or the End token
inline usize match(const Toks& t, usize i) {
    int depth = 0;
    for (; t[i].kind != K::End; ++i) {
        if (t[i].is("(") || t[i].is("[") || t[i].is("{")) ++depth;
        else if ((t[i].is(")") || t[i].is("]") || t[i].is("}")) && !--depth) return i;
    }
    return i;
}
// the index of the bracket that opens the one closing at i
inline usize open_of(const Toks& t, usize i) {
    int depth = 0;
    for (;; --i) {
        if (t[i].is(")") || t[i].is("]") || t[i].is("}")) ++depth;
        else if ((t[i].is("(") || t[i].is("[") || t[i].is("{")) && !--depth) return i;
        if (!i) return 0;
    }
}

inline Toks slice(const Toks& t, usize b, usize e) { return Toks(t.begin() + b, t.begin() + e); }
inline void append(Toks& to, const Toks& from) { to.insert(to.end(), from.begin(), from.end()); }
// replace t[b, e) by r
inline void splice(Toks& t, usize b, usize e, const Toks& r) {
    t.erase(t.begin() + b, t.begin() + e);
    t.insert(t.begin() + b, r.begin(), r.end());
}
inline Tk word(StringView s, u32 at) { return {K::Ident, String(s), at}; }
inline Tk punct(StringView s, u32 at) { return {K::Punct, String(s), at}; }

// one top-level declaration or statement: ends at `;`, or at the `}` of a body
struct Item {
    usize b, e;
};
inline Vec<Item> items(const Toks& t) {
    Vec<Item> v;
    for (usize i = 0; t[i].kind != K::End;) {
        usize b = i;
        bool assigned = false;
        for (;; ++i) {
            if (t[i].kind == K::End) break;
            if (t[i].is("(") || t[i].is("[")) i = match(t, i);
            else if (t[i].is("=")) assigned = true;
            else if (t[i].is("{")) {
                i = match(t, i);
                if (!assigned && !t[i + 1].is("else")) { ++i; break; }
            } else if (t[i].is(";")) { ++i; break; }
        }
        if (t[i].is(";") && i && t[i - 1].is("}")) ++i;
        v.push_back({b, i});
    }
    return v;
}

inline void emit(Out& out, const Toks& t) {
    for (const Tk& k : t)
        if (k.kind != K::End) out.code(k.text, k.at);
}

// the file's name without directory or extension, as part of an identifier
inline String stem(StringView path) {
    usize s = path.rfind('/');
    path = path.substr(s == StringView::npos ? 0 : s + 1);
    String r;
    for (char c : path.substr(0, path.rfind('.'))) r += id_char(c) ? c : '_';
    if (r.empty() || (r[0] >= '0' && r[0] <= '9')) r.insert(0, "_");
    return r;
}

}
