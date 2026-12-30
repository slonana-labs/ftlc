// MIT License, see LICENSE
// __import("x.st"): a subset of GNU Smalltalk. Top-level statements run when x_main() is called.
#include "lang/clike.h"
#include "lang/smalltalk_runtime.h"

namespace Ftl::Plugins::Smalltalk {
using namespace Ftl::Plugins::Lang;

enum class S : u8 { Name, Keyword, Param, Int, Float, Str, Symbol, Char, Binary, Punct, End };
struct T {
    S kind;
    String text;
    u32 at;
};

static bool binary_char(char c) {
    for (char b : StringView("+-*/\\<>=~@%,|&?"))
        if (c == b) return true;
    return false;
}

static bool lexer(const FileIn& in, Vec<T>& out) {
    StringView s = in.bytes;
    u32 i = 0, n = u32(s.size());
    while (i < n) {
        char c = s[i];
        u32 b = i;
        if (c == ' ' || c == '\n' || c == '\t' || c == '\r') { ++i; continue; }
        if (c == '"') {
            for (++i; i < n && s[i] != '"'; ++i) {}
            if (i >= n) return in.error(b, "Smalltalk: unterminated comment"), false;
            ++i;
            continue;
        }
        T t{S::Punct, String(), b};
        auto quoted_text = [&] {
            for (++i;; ++i) {
                if (i >= n) return false;
                if (s[i] == '\'') {
                    if (i + 1 < n && s[i + 1] == '\'') { t.text += '\'', ++i; continue; }
                    ++i;
                    return true;
                }
                t.text += s[i];
            }
        };
        if (id_start(c)) {
            while (i < n && id_char(s[i])) t.text += s[i++];
            t.kind = S::Name;
            if (i < n && s[i] == ':' && !(i + 1 < n && s[i + 1] == '=')) t.kind = S::Keyword, t.text += s[i++];
        } else if (c >= '0' && c <= '9') {
            t.kind = S::Int;
            while (i < n && s[i] >= '0' && s[i] <= '9') t.text += s[i++];
            if (i + 1 < n && s[i] == '.' && s[i + 1] >= '0' && s[i + 1] <= '9') {
                t.kind = S::Float;
                t.text += s[i++];
                while (i < n && s[i] >= '0' && s[i] <= '9') t.text += s[i++];
            }
            if (t.kind == S::Float && i + 1 < n && s[i] == 'e') {
                t.text += s[i++];
                if (s[i] == '-') t.text += s[i++];
                while (i < n && s[i] >= '0' && s[i] <= '9') t.text += s[i++];
            } else if (i < n && id_char(s[i])) {
                return in.error(b, "Smalltalk: this number syntax is not supported"), false;
            }
            if (t.kind == S::Int) {
                if (t.text.size() > 18) return in.error(b, "Smalltalk: large integers are not supported"), false;
                while (t.text.size() > 1 && t.text[0] == '0') t.text.erase(0, 1);
            }
        } else if (c == '\'') {
            t.kind = S::Str;
            if (!quoted_text()) return in.error(b, "Smalltalk: unterminated string"), false;
        } else if (c == '$' && i + 1 < n) {
            t.kind = S::Char, t.text = String(1, s[i + 1]), i += 2;
        } else if (c == '#' && i + 1 < n && s[i + 1] == '\'') {
            t.kind = S::Symbol, ++i;
            if (!quoted_text()) return in.error(b, "Smalltalk: unterminated symbol"), false;
        } else if (c == '#' && i + 1 < n && id_start(s[i + 1])) {
            t.kind = S::Symbol;
            for (++i; i < n && (id_char(s[i]) || s[i] == ':');) t.text += s[i++];
        } else if (c == '#' && i + 1 < n && s[i + 1] == '(') {
            t.text = "#(", i += 2;
        } else if (c == ':' && i + 1 < n && s[i + 1] == '=') {
            t.text = ":=", i += 2;
        } else if (c == ':' && i + 1 < n && id_start(s[i + 1])) {
            t.kind = S::Param;
            for (++i; i < n && id_char(s[i]);) t.text += s[i++];
        } else if (c == '>' && i + 1 < n && s[i + 1] == '>') {
            t.text = ">>", i += 2;
        } else if (c == '^' || c == '.' || c == ';' || c == '[' || c == ']' || c == '(' || c == ')' || c == '{' || c == '}') {
            t.text = String(1, c), ++i;
        } else if (binary_char(c)) {
            t.kind = S::Binary;
            t.text = String(1, c), ++i;
            // `|` stands alone, so that `||` closes one list of temporaries and opens another
            if (c != '|' && i < n && binary_char(s[i]) && s[i] != '|' && !(s[i] == '-' && i + 1 < n && s[i + 1] >= '0' && s[i + 1] <= '9'))
                t.text += s[i++];
        } else {
            return in.error(b, "Smalltalk: unexpected character"), false;
        }
        out.push_back(t);
    }
    for (int k = 0; k < 3; ++k) out.push_back({S::End, String(), n});
    return true;
}

enum class N : u8 { Name, Literal, Send, Block, Assign, Return, Cascade, Array };
struct Node {
    N kind;
    String text;  // a name, a selector, or the C++ of a literal
    u32 at;
    Vec<Node> kids;  // Send: receiver then arguments; Block: statements
    Vec<String> params, temps;
};

struct MethodDef {
    String selector;
    Vec<String> params;
    Node body;
    bool meta;
};
struct ClassDef {
    String name, super;
    u32 at;
    Vec<String> vars;
    Vec<MethodDef> methods;
};

struct Parser {
    const FileIn& in;
    const Vec<T>& t;
    usize i = 0;
    int depth = 0;
    bool failed = false;

    Node fail(const String& why) {
        if (!failed) in.error(t[i].at, "Smalltalk: " + why);
        failed = true;
        return {N::Literal, "__st::nil()", t[i].at, {}, {}, {}};
    }
    bool is(StringView s) const { return (t[i].kind == S::Punct || t[i].kind == S::Binary) && StringView(t[i].text) == s; }
    bool accept(StringView s) { return is(s) ? (++i, true) : false; }
    void expect(StringView s) {
        if (!accept(s)) fail("expected `" + String(s) + "`");
    }

    void temporaries(Vec<String>& to) {
        if (!accept("|")) return;
        while (t[i].kind == S::Name) to.push_back(t[i++].text);
        expect("|");
    }

    Node statements(StringView close) {
        Node b{N::Block, String(), t[i].at, {}, {}, {}};
        temporaries(b.temps);
        while (!failed && t[i].kind != S::End && !is(close)) {
            u32 at = t[i].at;
            if (accept("^")) b.kids.push_back({N::Return, String(), at, {expression()}, {}, {}});
            else b.kids.push_back(expression());
            if (!accept(".")) break;
        }
        if (!failed) expect(close);
        return b;
    }

    Node expression() {
        if (++depth > 300) return fail("expressions nest too deeply");
        Node r;
        if (t[i].kind == S::Name && t[i + 1].kind == S::Punct && t[i + 1].text == ":=") {
            String name = t[i].text;
            u32 at = t[i].at;
            i += 2;
            r = {N::Assign, name, at, {expression()}, {}, {}};
        } else {
            r = keyword();
            if (is(";")) {
                if (r.kind != N::Send) return fail("a cascade needs a message before `;`");
                Node c{N::Cascade, String(), r.at, {r.kids[0]}, {}, {}};
                Node first = r;
                first.kids[0] = {N::Name, "%c", r.at, {}, {}, {}};
                c.kids.push_back(first);
                while (!failed && accept(";")) {
                    Node m = message({N::Name, "%c", t[i].at, {}, {}, {}});
                    c.kids.push_back(m);
                }
                r = c;
            }
        }
        --depth;
        return r;
    }

    // one message of a cascade
    Node message(Node receiver) {
        u32 at = t[i].at;
        if (t[i].kind == S::Name) return Node{N::Send, t[i++].text, at, {receiver}, {}, {}};
        if (t[i].kind == S::Binary) {
            String op = t[i++].text;
            return {N::Send, op, at, {receiver, unary()}, {}, {}};
        }
        if (t[i].kind != S::Keyword) return fail("expected a message");
        Node m{N::Send, String(), at, {receiver}, {}, {}};
        while (!failed && t[i].kind == S::Keyword) m.text += t[i++].text, m.kids.push_back(binary());
        return m;
    }

    Node keyword() {
        Node r = binary();
        if (t[i].kind != S::Keyword) return r;
        return message(r);
    }
    Node binary() {
        Node r = unary();
        while (!failed && t[i].kind == S::Binary) r = message(r);
        return r;
    }
    Node unary() {
        Node r = primary();
        while (!failed && t[i].kind == S::Name) r = message(r);
        return r;
    }

    static Node literal(const String& code, u32 at) { return {N::Literal, code, at, {}, {}, {}}; }

    // an element of #( ... )
    String element() {
        const T& k = t[i];
        if (k.kind == S::Name && (k.text == "nil" || k.text == "true" || k.text == "false")) {
            ++i;
            return k.text == "nil" ? "__st::nil()" : "__st::boolean(" + k.text + ")";
        }
        if (k.kind == S::Name || k.kind == S::Keyword) return ++i, "__st::sym(" + quoted(k.text) + ")";
        if (is("#(") || is("(")) return ++i, literal_array();
        if (is("-") && (t[i + 1].kind == S::Int || t[i + 1].kind == S::Float)) return primary().text;
        if (k.kind == S::Int || k.kind == S::Float || k.kind == S::Str || k.kind == S::Char || k.kind == S::Symbol) return primary().text;
        fail("this cannot appear in a literal array");
        return "__st::nil()";
    }
    String literal_array() {
        if (++depth > 100) return fail("arrays nest too deeply").text;
        String r = "__st::array({";
        while (!failed && !is(")") && t[i].kind != S::End) r += element() + ",";
        expect(")");
        --depth;
        return r + "})";
    }

    Node primary() {
        const T& k = t[i];
        u32 at = k.at;
        if (k.kind == S::Name) return ++i, Node{N::Name, k.text, at, {}, {}, {}};
        if (k.kind == S::Int) return ++i, literal("__st::num(" + k.text + "LL)", at);
        if (k.kind == S::Float) return ++i, literal("__st::flo(" + k.text + ")", at);
        if (k.kind == S::Str) return ++i, literal("__st::str(" + quoted(k.text) + ")", at);
        if (k.kind == S::Symbol) return ++i, literal("__st::sym(" + quoted(k.text) + ")", at);
        if (k.kind == S::Char) return ++i, literal("__st::chr(" + std::to_string(int((unsigned char)k.text[0])) + ")", at);
        if (is("-") && (t[i + 1].kind == S::Int || t[i + 1].kind == S::Float) && t[i + 1].at == at + 1) {
            const T& num = t[i + 1];
            i += 2;
            return literal((num.kind == S::Int ? "__st::num(-" + num.text + "LL)" : "__st::flo(-" + num.text + ")"), at);
        }
        if (accept("#(")) return literal(literal_array(), at);
        if (accept("(")) {
            Node r = expression();
            expect(")");
            return r;
        }
        if (accept("{")) {
            Node a = statements("}");
            a.kind = N::Array;
            return a;
        }
        if (accept("[")) {
            if (++depth > 300) return fail("blocks nest too deeply");
            Vec<String> params;
            while (t[i].kind == S::Param) params.push_back(t[i++].text);
            if (!params.empty() && !is("]")) expect("|");
            Node b = statements("]");
            b.params = params;
            --depth;
            return b;
        }
        return fail("unexpected `" + k.text + "`");
    }

    // selector pattern of a method: unary, binary or keywords
    bool pattern(MethodDef& m) {
        if (t[i].kind == S::Name) return m.selector = t[i++].text, true;
        if (t[i].kind == S::Binary && t[i + 1].kind == S::Name) return m.selector = t[i].text, m.params.push_back(t[i + 1].text), i += 2, true;
        while (t[i].kind == S::Keyword && t[i + 1].kind == S::Name) m.selector += t[i].text, m.params.push_back(t[i + 1].text), i += 2;
        return !m.selector.empty();
    }

    void class_body(ClassDef& c) {
        expect("[");
        while (!failed && !accept("]")) {
            if (is("|")) {
                temporaries(c.vars);
                continue;
            }
            MethodDef m;
            m.meta = false;
            if (t[i].kind == S::Name && t[i + 1].kind == S::Name && t[i + 1].text == "class" && t[i + 2].text == ">>") {
                if (t[i].text != c.name) return (void)fail("a class method of another class");
                m.meta = true;
                i += 3;
            }
            if (!pattern(m)) return (void)fail("expected a method or `| variables |`");
            expect("[");
            m.body = statements("]");
            c.methods.push_back(m);
        }
    }
};

static constexpr StringView classes[] = {"Object", "Array", "OrderedCollection", "Dictionary", "Set", "Error", "ZeroDivide",
    "IndexOutOfRange", "NotFound", "EmptyCollection", "MessageNotUnderstood", "WrongClass", "Exception", "Integer", "SmallInteger",
    "Number", "Float", "FloatD", "String", "Symbol", "Boolean", "Character", "Interval"};

// everything the built-in classes answer
static constexpr StringView selectors = " printNl displayNl printString displayString == ~~ = ~= yourself isNil notNil ifNil: ifNotNil: "
    "ifNil:ifNotNil: class isKindOf: respondsTo: error: printOn: new new: with: with:with: with:with:with: name superclass printString: "
    "asString + - * / // \\\\ rem: < > <= >= max: min: gcd: raisedTo: bitAnd: bitOr: bitXor: to: to:by: between:and: abs negated "
    "squared sqrt even odd isZero positive negative sign asFloat truncated asInteger floor ceiling rounded factorial asCharacter "
    "not & | xor: and: or: ifTrue: ifFalse: ifTrue:ifFalse: ifFalse:ifTrue: value codePoint isVowel isDigit isLetter asUppercase "
    "asLowercase value: value:value: value:value:value: valueWithArguments: numArgs whileTrue: whileFalse: on:do: ensure: "
    "nextPutAll: << nextPut: print: display: nl contents show: showCr: cr tab space messageText return: size isEmpty notEmpty "
    "at:put: at: at:ifAbsent: at:ifAbsentPut: includesKey: removeKey: keys values keysAndValuesDo: do: collect: select: reject: "
    "detect: detect:ifNone: anySatisfy: allSatisfy: count: inject:into: includes: indexOf: do:separatedBy: doWithIndex: reverseDo: "
    "asArray asOrderedCollection asSet asSortedCollection asSortedCollection: first last , copyWith: reverse reversed copyFrom:to: "
    "asSymbol asNumber substrings: add: addLast: addFirst: addAll: removeFirst removeLast remove: remove:ifAbsent: timesRepeat: "
    "to:do: to:by:do: whileTrue whileFalse repeat init ";

static bool has(const Vec<String>& v, const String& s) {
    for (const String& x : v)
        if (x == s) return true;
    return false;
}

struct Compiler {
    const FileIn& in;
    Vec<ClassDef> defs;
    bool failed = false;
    int next = 0;
    // the method being compiled
    const ClassDef* self = nullptr;
    bool meta = false, nonlocal = false;

    String fail(u32 at, const String& why) {
        if (!failed) in.error(at, "Smalltalk: " + why);
        failed = true;
        return "__st::nil()";
    }
    const ClassDef* find(const String& n) const {
        for (const ClassDef& c : defs)
            if (c.name == n) return &c;
        return nullptr;
    }
    // instance variables, inherited ones first
    Vec<String> slots(const ClassDef* c) const {
        Vec<String> r;
        if (const ClassDef* s = find(c->super)) r = slots(s);
        r.insert(r.end(), c->vars.begin(), c->vars.end());
        return r;
    }
    bool understood(const String& sel) const {
        String k = " " + sel + " ";
        if (selectors.find(k) != StringView::npos) return true;
        for (const ClassDef& c : defs)
            for (const MethodDef& m : c.methods)
                if (m.selector == sel) return true;
        return false;
    }

    static String local(const String& n) { return n == "%c" ? String("c_recv") : "(*v_" + n + ")"; }

    String name(const Node& n, const Vec<String>& scope) {
        const String& s = n.text;
        if (s == "%c") return "c_recv";
        if (has(scope, s)) return "(*v_" + s + ")";
        if (s == "self" || s == "super") return self ? String("self") : fail(n.at, "self outside a method");
        if (s == "nil") return "__st::nil()";
        if (s == "true" || s == "false") return "__st::boolean(" + s + ")";
        if (self) {
            Vec<String> v = slots(self);
            for (usize k = 0; k < v.size(); ++k)
                if (v[k] == s) {
                    if (meta) return fail(n.at, "a class method cannot see instance variables");
                    return "self.p->items[" + std::to_string(k) + "]";
                }
        }
        if (s == "Transcript") return "__st::transcript()";
        if (find(s)) return "__st::class_value(__st::cls(" + quoted(s) + "))";
        for (StringView c : classes)
            if (StringView(s) == c) return "__st::class_value(__st::cls(" + quoted(s) + "))";
        return fail(n.at, "undeclared variable " + s);
    }

    String declare(const Vec<String>& names, Vec<String>& scope) {
        String r;
        for (const String& n : names) r += "__st::Var v_" + n + " = __st::var();", scope.push_back(n);
        return r;
    }

    // statements of a block body used as C++ code; `value` says where its result goes
    String body(const Node& b, const Vec<String>& outer, const String& value, bool in_block) {
        Vec<String> scope = outer;
        String r = declare(b.temps, scope);
        for (usize k = 0; k < b.kids.size(); ++k) {
            const Node& s = b.kids[k];
            bool last = k + 1 == b.kids.size();
            if (s.kind == N::Return) {
                String e = expr(s.kids[0], scope);
                if (in_block) nonlocal = true, r += "throw __st::Return{tag, " + e + "};";
                else r += "return " + e + ";";
                return r;
            }
            if (!last || value.empty()) r += statement(s, scope, in_block);
            else r += value + expr(s, scope) + ";";
        }
        if (b.kids.empty() && !value.empty()) r += value + "__st::nil();";
        return r;
    }

    static bool literal_block(const Node& n, usize params) { return n.kind == N::Block && n.params.size() == params; }

    // control flow written with literal blocks becomes C++ control flow
    String statement(const Node& s, const Vec<String>& scope, bool in_block) {
        if (s.kind == N::Send) {
            const String& m = s.text;
            const Vec<Node>& k = s.kids;
            if ((m == "ifTrue:" || m == "ifFalse:") && literal_block(k[1], 0))
                return String("if (") + (m == "ifTrue:" ? "" : "!") + "__st::truth(" + expr(k[0], scope) + ")) {" + body(k[1], scope, "", in_block) + "}";
            if ((m == "ifTrue:ifFalse:" || m == "ifFalse:ifTrue:") && literal_block(k[1], 0) && literal_block(k[2], 0))
                return String("if (") + (m == "ifTrue:ifFalse:" ? "" : "!") + "__st::truth(" + expr(k[0], scope) + ")) {"
                       + body(k[1], scope, "", in_block) + "} else {" + body(k[2], scope, "", in_block) + "}";
            if ((m == "whileTrue:" || m == "whileFalse:") && literal_block(k[0], 0) && literal_block(k[1], 0)) {
                Vec<String> inner = scope;
                String cond = "__st::Var w = __st::var();" + body(k[0], scope, "*w = ", in_block);
                return "for (;;) {" + cond + "if (__st::truth(*w) != " + (m == "whileTrue:" ? "true" : "false") + ") break;"
                       + body(k[1], scope, "", in_block) + "}";
            }
            if (m == "to:do:" && literal_block(k[2], 1) && !has(scope, k[2].params[0])) {
                Vec<String> inner = scope;
                const String& p = k[2].params[0];
                inner.push_back(p);
                String n = std::to_string(next++);
                // as in GNU Smalltalk, closures made in the loop share one variable, left one past the limit
                return "{ const long long from" + n + " = __st::integer(" + expr(k[0], scope) + "), to" + n + " = __st::integer("
                       + expr(k[1], scope) + "); long long n" + n + " = from" + n + "; __st::Var v_" + p + " = __st::var(); for (; n" + n
                       + " <= to" + n + "; ++n" + n + ") { *v_" + p + " = __st::num(n" + n + ");" + body(k[2], inner, "", in_block)
                       + "} *v_" + p + " = __st::num(n" + n + "); }";
            }
            if (m == "timesRepeat:" && literal_block(k[1], 0)) {
                String n = std::to_string(next++);
                return "for (long long n" + n + " = __st::integer(" + expr(k[0], scope) + "); n" + n + " > 0; --n" + n + ") {"
                       + body(k[1], scope, "", in_block) + "}";
            }
        }
        return "(void)" + expr(s, scope) + ";";
    }

    String block(const Node& b, const Vec<String>& outer) {
        Vec<String> scope = outer;
        String r = "__st::block(" + std::to_string(b.params.size()) + ", [=](__st::Args& a) -> __st::V {";
        for (usize k = 0; k < b.params.size(); ++k) {
            r += "__st::Var v_" + b.params[k] + " = __st::var(a[" + std::to_string(k) + "]);";
            scope.push_back(b.params[k]);
        }
        return r + body(b, scope, "return ", true) + "return __st::nil(); })";
    }

    String args(const Vec<Node>& k, usize from, const Vec<String>& scope) {
        String r = "{";
        for (usize j = from; j < k.size(); ++j) r += expr(k[j], scope) + ",";
        return r + "}";
    }

    String send(const Node& n, const Vec<String>& scope) {
        const String& m = n.text;
        const Vec<Node>& k = n.kids;
        // a statement-like message used for its value
        if ((m == "to:do:" || m == "to:by:do:" || m == "timesRepeat:" || m == "whileTrue" || m == "whileFalse" || m == "repeat")) {
            if (m == "to:do:" || m == "to:by:do:")
                return "([&]() -> __st::V { __st::V r = " + expr(k[0], scope) + "; (void)__st::send(__st::send(r, "
                       + (m == "to:do:" ? "\"to:\", {" + expr(k[1], scope) + "})" : "\"to:by:\", {" + expr(k[1], scope) + "," + expr(k[2], scope) + "})")
                       + ", \"do:\", {" + expr(k.back(), scope) + "}); return r; }())";
            if (m == "timesRepeat:")
                return "([&]() -> __st::V { long long n = __st::integer(" + expr(k[0], scope) + "); __st::V f = " + expr(k[1], scope)
                       + "; for (; n > 0; --n) (void)__st::value(f, {}); return __st::nil(); }())";
            return "([&]() -> __st::V { __st::V f = " + expr(k[0], scope) + "; "
                   + (m == "repeat" ? String("for (;;) (void)__st::value(f, {});")
                                    : "while (__st::truth(__st::value(f, {})) == " + String(m == "whileTrue" ? "true" : "false") + ") {}")
                   + " return __st::nil(); }())";
        }
        if (!understood(m)) return fail(n.at, "no object understands #" + m);
        if (k.size() == 2) {
            StringView fast = m == "+" ? "add" : m == "-" ? "sub" : m == "*" ? "mul" : m == "<" ? "lt" : m == ">" ? "gt" : m == "<=" ? "le"
                              : m == ">=" ? "ge" : "";
            if (!fast.empty() && !(k[0].kind == N::Name && k[0].text == "super"))
                return "__st::" + String(fast) + "(" + expr(k[0], scope) + ", " + expr(k[1], scope) + ")";
        }
        if (k[0].kind == N::Name && k[0].text == "super") {
            if (!self) return fail(n.at, "super outside a method");
            return "__st::send_super(self, __st::cls(" + quoted(self->name) + "), " + quoted(m) + ", " + args(k, 1, scope) + ", "
                   + (meta ? "true" : "false") + ")";
        }
        return "__st::send(" + expr(k[0], scope) + ", " + quoted(m) + ", " + args(k, 1, scope) + ")";
    }

    String expr(const Node& n, const Vec<String>& scope) {
        switch (n.kind) {
        case N::Literal: return n.text;
        case N::Name: return name(n, scope);
        case N::Send: return send(n, scope);
        case N::Block: return block(n, scope);
        case N::Array: {
            String r = "__st::array({";
            for (const Node& k : n.kids) r += expr(k, scope) + ",";
            return r + "})";
        }
        case N::Assign: {
            if (n.text == "self" || n.text == "super" || n.text == "nil" || n.text == "true" || n.text == "false")
                return fail(n.at, "cannot assign to " + n.text);
            String to = name({N::Name, n.text, n.at, {}, {}, {}}, scope);
            if (!has(scope, n.text) && !(self && has(slots(self), n.text))) return fail(n.at, "cannot assign to " + n.text);
            return "(" + to + " = " + expr(n.kids[0], scope) + ")";
        }
        case N::Cascade: {
            String r = "([&]() -> __st::V { __st::V c_recv = " + expr(n.kids[0], scope) + "; ";
            for (usize k = 1; k + 1 < n.kids.size(); ++k) r += "(void)" + expr(n.kids[k], scope) + ";";
            return r + "return " + expr(n.kids.back(), scope) + "; }())";
        }
        case N::Return: return fail(n.at, "^ is not expected here");
        }
        return fail(n.at, "unsupported");
    }
};

void provide(const FileIn& file, Out& out) {
    Vec<T> toks;
    if (!lexer(file, toks)) return;
    Parser p{file, toks};
    Compiler c{file};
    Node main{N::Block, String(), 0, {}, {}, {}};
    while (!p.failed && p.t[p.i].kind != S::End) {
        const T& k = p.t[p.i];
        if (k.kind == S::Name && p.t[p.i + 1].text == "subclass:" && p.t[p.i + 2].kind == S::Name && p.t[p.i + 3].text == "[") {
            ClassDef d;
            d.super = k.text, d.name = p.t[p.i + 2].text, d.at = k.at;
            if (d.super != "Object" && !c.find(d.super)) return (void)c.fail(d.at, "only Object and classes defined above can be subclassed");
            if (c.find(d.name)) return (void)c.fail(d.at, "class defined twice");
            for (StringView b : classes)
                if (StringView(d.name) == b) return (void)c.fail(d.at, "cannot redefine the class " + d.name);
            p.i += 3;
            p.class_body(d);
            c.defs.push_back(d);
            p.accept(".");
            continue;
        }
        if (p.is("|")) { p.temporaries(main.temps); continue; }
        u32 at = k.at;
        if (p.accept("^")) return (void)c.fail(at, "^ at the top level is not supported");
        main.kids.push_back(p.expression());
        if (!p.accept(".") && p.t[p.i].kind != S::End && !(p.t[p.i + 1].text == "subclass:")) p.fail("expected `.`");
    }
    if (p.failed) return;
    String setup;
    int methods = 0;
    String prefix = stem(file.path) + "_m";
    for (const ClassDef& d : c.defs) {
        String cls = "__st::cls(" + quoted(d.name) + ", __st::cls(" + quoted(d.super) + "))";
        setup += "{ __st::Class* k = " + cls + ";";
        setup += "k->slots = " + std::to_string(c.slots(&d).size()) + ";";
        for (const MethodDef& m : d.methods) {
            String fn = prefix + std::to_string(methods++);
            c.self = &d, c.meta = m.meta, c.nonlocal = false;
            Vec<String> scope;
            String code;
            for (usize k = 0; k < m.params.size(); ++k)
                code += "__st::Var v_" + m.params[k] + " = __st::var(a[" + std::to_string(k) + "]);", scope.push_back(m.params[k]);
            String inner = c.body(m.body, scope, "", false) + "return self;";
            if (c.nonlocal)
                inner = "const long long tag = ++__st::tags; try {" + inner + "} catch (__st::Return& r) { if (r.tag != tag) throw; return r.value; }";
            if (c.failed) return;
            out.code("inline __st::V " + fn + "(__st::V self, __st::Args& a) {" + code + inner + "}", m.body.at);
            setup += "k->" + String(m.meta ? "meta" : "methods") + "[" + quoted(m.selector) + "] = " + fn + ";";
        }
        setup += "}\n";
    }
    c.self = nullptr, c.meta = false, c.nonlocal = false;
    String run = c.body(main, {}, "", false);
    if (c.nonlocal) c.fail(0, "^ in a block outside a method is not supported");
    if (c.failed) return;
    out.code("inline void " + stem(file.path) + "_main() {\nchar here; __st::stack_base = &here; __st::cls(\"Object\");\n" + setup + "try {" + run
             + "} catch (__st::Error& e) { __st::report(e); }\nstd::fflush(stdout);}", u32(file.bytes.size()));
}

}

FTLC_PLUGIN({.name = "smalltalk", .providers = {".st"}, .provide = Ftl::Plugins::Smalltalk::provide,
             .support = Ftl::Plugins::Smalltalk::support,
             .support_headers = {"algorithm", "cmath", "cstdio", "cstdlib", "functional", "map", "memory", "string"}});
