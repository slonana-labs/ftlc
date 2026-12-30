// MIT License, see LICENSE
// __import("x.lisp"): a subset of Common Lisp. Top-level forms become x_main().
#include "lang/clike.h"
#include "lang/lisp_runtime.h"

namespace Ftl::Plugins::Lisp {
using namespace Ftl::Plugins::Lang;

enum class F : u8 { List, Symbol, Int, Float, Str };
struct Form {
    F kind;
    String text;
    u32 at;
    Vec<Form> list;
    bool is(StringView s) const { return kind == F::Symbol && StringView(text) == s; }
};

struct Builtin {
    StringView lisp, cpp;
};
static constexpr Builtin builtins[] = {{"+", "add"}, {"-", "sub"}, {"*", "mul"}, {"/", "div"}, {"=", "num_eq"},
    {"/=", "num_ne"}, {"<", "lt"}, {">", "gt"}, {"<=", "le"}, {">=", "ge"}, {"1+", "inc"}, {"1-", "dec"},
    {"floor", "floor_"}, {"truncate", "truncate_"}, {"mod", "mod"}, {"rem", "rem"}, {"abs", "abs_"}, {"max", "max_"},
    {"min", "min_"}, {"sqrt", "sqrt_"}, {"expt", "expt"}, {"evenp", "evenp"}, {"oddp", "oddp"}, {"zerop", "zerop"},
    {"plusp", "plusp"}, {"minusp", "minusp"}, {"eq", "eql"}, {"eql", "eql"}, {"equal", "equal"}, {"not", "not_"},
    {"null", "not_"}, {"consp", "consp"}, {"atom", "atom"}, {"listp", "listp"}, {"numberp", "numberp"},
    {"stringp", "stringp"}, {"symbolp", "symbolp"}, {"cons", "cons_"}, {"car", "car_"}, {"cdr", "cdr_"},
    {"first", "car_"}, {"rest", "cdr_"}, {"second", "second"}, {"cadr", "second"}, {"third", "third"}, {"list", "list"},
    {"list*", "list_star"}, {"append", "append"}, {"reverse", "reverse"}, {"length", "length"}, {"nth", "nth"},
    {"nthcdr", "nthcdr"}, {"last", "last"}, {"member", "member"}, {"assoc", "assoc"}, {"funcall", "funcall"},
    {"apply", "apply"}, {"mapcar", "mapcar"}, {"mapc", "mapc"}, {"reduce", "reduce_"}, {"find", "find_"}, {"position", "position"},
    {"count", "count"}, {"every", "every"}, {"some", "some"}, {"string", "string_"}, {"string=", "string_eq"},
    {"subseq", "subseq"}, {"make-array", "make_array"}, {"aref", "aref"}, {"remove-if", "remove_if"},
    {"remove-if-not", "remove_if_not"}, {"find-if", "find_if"}, {"sort", "sort"},
    {"make-hash-table", "make_hash_table"}, {"gethash", "gethash"}, {"remhash", "remhash"},
    {"hash-table-count", "hash_table_count"}, {"concatenate", "concatenate"}, {"string-upcase", "string_upcase"},
    {"print", "print"}, {"princ", "princ"}, {"prin1", "prin1"}, {"terpri", "terpri"}, {"write-line", "write_line"},
    {"write-string", "write_string"}, {"format", "format"}};

static bool has(const Vec<String>& v, const String& s) {
    for (const String& x : v)
        if (x == s) return true;
    return false;
}

struct Compiler {
    const FileIn& in;
    u32 i = 0;
    int depth = 0;
    bool failed = false;
    Vec<String> globals, funcs;
    struct Block {
        String name;
        int tag;
        bool used;
        bool function = false;
    };
    Vec<Block> blocks;
    int next_tag = 0, next_temp = 0;

    String fail(u32 at, const String& why) {
        if (!failed) in.error(at, "Lisp: " + why);
        failed = true;
        return "__cl::nil()";
    }

    void space() {
        StringView s = in.bytes;
        while (i < s.size()) {
            if (s[i] == ';') {
                while (i < s.size() && s[i] != '\n') ++i;
            } else if (s[i] == '#' && i + 1 < s.size() && s[i + 1] == '|') {
                for (i += 2; i + 1 < s.size() && !(s[i] == '|' && s[i + 1] == '#'); ++i) {}
                i += 2;
            } else if (s[i] == ' ' || s[i] == '\n' || s[i] == '\t' || s[i] == '\r') {
                ++i;
            } else {
                return;
            }
        }
    }

    bool read(Form& f) {
        space();
        StringView s = in.bytes;
        if (i >= s.size()) return fail(i, "unexpected end of file"), false;
        u32 b = i;
        f.at = b;
        if (s[i] == '(') {
            if (++depth > 200) return fail(b, "forms nest too deeply"), false;
            f.kind = F::List;
            ++i;
            for (;;) {
                space();
                if (i >= s.size()) return fail(b, "unmatched ("), false;
                if (s[i] == ')') break;
                f.list.emplace_back();
                if (!read(f.list.back())) return false;
            }
            ++i, --depth;
            return true;
        }
        if (s[i] == ')') return fail(b, "unmatched )"), false;
        if (s[i] == '\'' || (s[i] == '#' && i + 1 < s.size() && s[i + 1] == '\'')) {
            StringView head = s[i] == '\'' ? "quote" : "function";
            i += s[i] == '\'' ? 1 : 2;
            if (++depth > 200) return fail(b, "forms nest too deeply"), false;
            f.kind = F::List;
            f.list.push_back({F::Symbol, String(head), b, {}});
            f.list.emplace_back();
            bool ok = read(f.list.back());
            --depth;
            return ok;
        }
        if (s[i] == '"') {
            f.kind = F::Str;
            for (++i; i < s.size() && s[i] != '"'; ++i) {
                if (s[i] == '\\') ++i;
                if (i < s.size()) f.text += s[i];
            }
            if (i >= s.size()) return fail(b, "unterminated string"), false;
            ++i;
            return true;
        }
        if (s[i] == '`' || s[i] == ',' || s[i] == '#' || s[i] == '|')
            return fail(b, "backquote, # syntax and |symbols| are not supported"), false;
        while (i < s.size() && !(s[i] == ' ' || s[i] == '\n' || s[i] == '\t' || s[i] == '\r' || s[i] == '('
                                 || s[i] == ')' || s[i] == ';' || s[i] == '"'))
            f.text += s[i] >= 'A' && s[i] <= 'Z' ? char(s[i] + 32) : s[i], ++i;
        u32 k = f.text[0] == '-' || f.text[0] == '+' ? 1 : 0, digits = 0, dots = 0, other = 0;
        for (; k < f.text.size(); ++k)
            if (f.text[k] >= '0' && f.text[k] <= '9') ++digits;
            else if (f.text[k] == '.') ++dots;
            else ++other;
        f.kind = digits && !other && !dots ? F::Int : digits && !other && dots == 1 ? F::Float : F::Symbol;
        if (f.kind == F::Float && f.text.back() == '.') f.kind = F::Int, f.text.pop_back(), dots = 0;
        if (f.kind == F::Symbol && exponent(f.text)) f.kind = F::Float;
        if (f.kind == F::Int && digits > 18) return fail(b, "bignums are not supported"), false;
        // Lisp numbers are decimal; a leading zero would make C++ read them as octal
        if (f.kind == F::Int) {
            usize z = f.text[0] == '-' || f.text[0] == '+' ? 1 : 0;
            while (f.text.size() > z + 1 && f.text[z] == '0') f.text.erase(z, 1);
        }
        return true;
    }
    // 1e5, -1.5e-3
    static bool exponent(const String& s) {
        usize k = s[0] == '-' || s[0] == '+' ? 1 : 0, digits = 0, e = 0;
        for (; k < s.size() && ((s[k] >= '0' && s[k] <= '9') || s[k] == '.'); ++k) digits += s[k] != '.';
        if (!digits || k == s.size() || s[k] != 'e') return false;
        ++k;
        if (k < s.size() && (s[k] == '-' || s[k] == '+')) ++k;
        for (; k < s.size() && s[k] >= '0' && s[k] <= '9'; ++k) ++e;
        return e && k == s.size();
    }

    static String mangle(const String& s, const char* prefix) {
        static constexpr char hex[] = "0123456789abcdef";
        String r = prefix;
        for (char c : s)
            if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) r += c;
            else r += '_', r += hex[u8(c) >> 4], r += hex[u8(c) & 15];
        return r;
    }
    static String upcase(String s) {
        for (char& c : s)
            if (c >= 'a' && c <= 'z') c -= 32;
        return s;
    }

    String datum(const Form& f) {
        switch (f.kind) {
        case F::Int: return "__cl::num(" + f.text + "LL)";
        case F::Float: return "__cl::flo(" + f.text + ")";
        case F::Str: return "__cl::str(" + quoted(f.text) + ")";
        case F::Symbol:
            if (f.text == "nil") return "__cl::nil()";
            if (f.text == "t") return "__cl::tee()";
            return "__cl::sym(" + quoted(upcase(f.text)) + ")";
        case F::List: break;
        }
        usize n = f.list.size(), tail = 0;
        if (n >= 3 && f.list[n - 2].is(".")) tail = 2;
        String r = "__cl::list_of({";
        for (usize k = 0; k < n - tail; ++k) r += datum(f.list[k]) + ",";
        return r + "}" + (tail ? ", " + datum(f.list[n - 1]) : String()) + ")";
    }

    // the value of the last form, after the others
    String body(const Vec<Form>& v, usize from, const Vec<String>& scope) {
        if (from >= v.size()) return "__cl::nil()";
        if (from + 1 == v.size()) return expr(v[from], scope);
        String r = "([&]() -> __cl::V {";
        for (usize k = from; k + 1 < v.size(); ++k) r += "(void)" + expr(v[k], scope) + ";";
        return r + "return " + expr(v.back(), scope) + ";}())";
    }

    String args(const Vec<Form>& v, usize from, const Vec<String>& scope) {
        String r = "__cl::Args{";
        for (usize k = from; k < v.size(); ++k) r += expr(v[k], scope) + ",";
        return r + "}";
    }

    String variable(const Form& f, const Vec<String>& scope) {
        if (f.kind != F::Symbol) return fail(f.at, "expected a variable name"), "l_";
        if (!has(scope, f.text) && !has(globals, f.text)) return fail(f.at, "unknown variable " + f.text), "l_";
        return mangle(f.text, "l_");
    }

    // (lambda-list body...) as a __cl::Fn expression; `name` is the block return-from leaves
    String lambda(const Form& params, const Vec<Form>& v, usize from, const Vec<String>& scope, const String& name) {
        if (params.kind != F::List) return fail(params.at, "expected a parameter list");
        Vec<String> inner = scope;
        String r = "[=](const __cl::Args& a) -> __cl::V {";
        usize n = 0;
        bool rest = false, optional = false;
        usize most = 0;
        for (usize k = 0; k < params.list.size(); ++k) {
            const Form& p = params.list[k];
            if (p.is("&optional")) {
                optional = true;
                continue;
            }
            if (optional && !p.is("&rest")) {
                bool full = p.kind == F::List && !p.list.empty();
                const Form& q = full ? p.list[0] : p;
                if (q.kind != F::Symbol || has(globals, q.text)) return fail(p.at, "bad &optional parameter");
                String other = full && p.list.size() > 1 ? expr(p.list[1], inner) : "__cl::nil()";
                usize k0 = n + most++;
                r += "__cl::Var " + mangle(q.text, "l_") + " = __cl::var(a.size() > " + std::to_string(k0) + " ? a[" + std::to_string(k0)
                     + "] : __cl::V(" + other + "));";
                inner.push_back(q.text);
                continue;
            }
            if (p.is("&rest")) {
                if (k + 2 != params.list.size()) return fail(p.at, "&rest takes one last variable");
                const Form& q = params.list[++k];
                if (q.kind != F::Symbol || has(globals, q.text)) return fail(q.at, "bad &rest parameter");
                r +="__cl::Var " + mangle(q.text, "l_") + " = __cl::var(__cl::rest_of(a, " + std::to_string(n + most) + "));";
                inner.push_back(q.text), rest = true;
                continue;
            }
            if (p.kind != F::Symbol || p.text[0] == '&') return fail(p.at, "only plain and &rest parameters");
            if (has(globals, p.text)) return fail(p.at, "rebinding the special variable " + p.text + " is not supported");
            r += "__cl::Var " + mangle(p.text, "l_") + " = __cl::var(__cl::arg(a, " + std::to_string(n++) + "));";
            inner.push_back(p.text);
        }
        r += "__cl::arity(a, " + std::to_string(n) + ", " + (rest ? String("~0ul") : std::to_string(n + most)) + ");";
        return r + block(name, body_of(v, from), inner) + "}";
    }

    // statements that return the block's value
    struct Body {
        const Vec<Form>& v;
        usize from;
    };
    static Body body_of(const Vec<Form>& v, usize from) { return {v, from}; }
    String block(const String& name, Body b, const Vec<String>& scope) {
        int id = next_tag++;
        blocks.push_back({name, id, false, true});
        String code = "return " + body(b.v, b.from, scope) + ";";
        Block done = blocks.back();
        blocks.pop_back();
        if (!done.used) return code;
        String tag = "tag" + std::to_string(id);
        return "const long long " + tag + " = ++__cl::tags; try {" + code + "} catch (__cl::Return& r) { if (r.tag != " + tag
               + ") throw; return r.value; }";
    }
    String leave(u32 at, const String& name, const String& value) {
        for (usize k = blocks.size(); k-- > 0;)
            if (blocks[k].name == name) {
                blocks[k].used = true;
                // nil blocks are loops; their tags are negative so they never meet a function's
                String tag = blocks[k].function ? "tag" + std::to_string(blocks[k].tag) : std::to_string(-1 - blocks[k].tag);
                return "([&]() -> __cl::V { throw __cl::Return{" + tag + ", " + value + "}; }())";
            }
        return fail(at, "no enclosing block named " + name);
    }

    String let(const Form& f, const Vec<String>& scope, bool sequential) {
        if (f.list.size() < 2 || f.list[1].kind != F::List) return fail(f.at, "let needs a binding list");
        Vec<String> inner = scope;
        String r = "([&]() -> __cl::V {", names, close;
        for (const Form& b : f.list[1].list) {
            const Form& name = b.kind == F::List && !b.list.empty() ? b.list[0] : b;
            if (name.kind != F::Symbol) return fail(b.at, "bad binding");
            if (has(globals, name.text)) return fail(b.at, "rebinding the special variable " + name.text + " is not supported");
            String init = b.kind == F::List && b.list.size() > 1 ? expr(b.list[1], sequential ? inner : scope) : "__cl::nil()";
            if (sequential) {
                // a scope per binding, so let* may bind a name twice
                r += "__cl::V t" + std::to_string(next_temp) + " = " + init + ";";
                r += "{ __cl::Var " + mangle(name.text, "l_") + " = __cl::var(t" + std::to_string(next_temp++) + ");";
                close += "}";
            } else {
                r += "__cl::V t" + std::to_string(next_temp) + " = " + init + ";";
                names += "__cl::Var " + mangle(name.text, "l_") + " = __cl::var(t" + std::to_string(next_temp++) + ");";
            }
            inner.push_back(name.text);
        }
        return r + names + "return " + body(f.list, 2, inner) + ";" + close + "}())";
    }

    String setf_one(const Form& place, const String& value, const Vec<String>& scope) {
        if (place.kind == F::Symbol) return "(*" + variable(place, scope) + " = " + value + ")";
        if (place.kind == F::List && place.list.size() >= 2) {
            const Form& h = place.list[0];
            if (h.is("car") || h.is("first") || h.is("cdr") || h.is("rest"))
                return "([&]() -> __cl::V { __cl::V c = " + expr(place.list[1], scope) + "; __cl::V x = " + value
                       + "; if (!__cl::is(c, __cl::T::Cons)) __cl::die(\"setf of a non-cons\"); c.p->"
                       + (h.is("car") || h.is("first") ? "car" : "cdr") + " = x; return x; }())";
            if (h.is("aref") && place.list.size() == 3)
                return "([&]() -> __cl::V { __cl::Args k = " + args(place.list, 1, scope) + "; __cl::V x = " + value
                       + "; __cl::element(k[0], k[1]) = x; return x; }())";
            if (h.is("gethash") && (place.list.size() == 3 || place.list.size() == 4))
                return "([&]() -> __cl::V { __cl::Args k = " + args(place.list, 1, scope)
                       + "; return __cl::puthash(k[0], k[1], " + value + "); }())";
        }
        return fail(place.at, "setf of this place is not supported");
    }

    // incf, decf, push and pop read and write one place: its subforms are evaluated once
    template <class Make> String once(const Form& place, const Vec<String>& scope, Make make, String binds = String()) {
        Form p = place;
        Vec<String> inner = scope;
        if (p.kind == F::List)
            for (usize k = 1; k < p.list.size(); ++k) {
                if (p.list[k].kind != F::List) continue;
                String name = "%t" + std::to_string(next_temp++);
                binds += "__cl::Var " + mangle(name, "l_") + " = __cl::var(" + expr(p.list[k], inner) + ");";
                p.list[k] = {F::Symbol, name, p.list[k].at, {}};
                inner.push_back(name);
            }
        return "([&]() -> __cl::V {" + binds + "return " + make(p, inner) + ";}())";
    }

    // (do ((var init step)...) (end-test result...) body...)
    String iterate(const Form& f, const Vec<String>& scope, bool sequential) {
        const Vec<Form>& v = f.list;
        if (v.size() < 3 || v[1].kind != F::List || v[2].kind != F::List || v[2].list.empty())
            return fail(f.at, "do needs bindings and an end test");
        Vec<String> inner = scope;
        String r, names;
        for (const Form& b : v[1].list) {
            if (b.kind != F::List || b.list.empty() || b.list[0].kind != F::Symbol) return fail(b.at, "bad do binding");
            const String& name = b.list[0].text;
            if (has(globals, name)) return fail(b.at, "rebinding the special variable " + name + " is not supported");
            String init = b.list.size() > 1 ? expr(b.list[1], sequential ? inner : scope) : "__cl::nil()";
            String t = "t" + std::to_string(next_temp++), decl = "__cl::Var " + mangle(name, "l_") + " = __cl::var(" + t + ");";
            r += "__cl::V " + t + " = " + init + ";";
            if (sequential) r += decl;
            else names += decl;
            inner.push_back(name);
        }
        r += names;
        blocks.push_back({"nil", next_tag++, false});
        String loop = "while (!__cl::truth(" + expr(v[2].list[0], inner) + ")) {";
        for (usize k = 3; k < v.size(); ++k) loop += "(void)" + expr(v[k], inner) + ";";
        // do steps all variables at once, do* one after another
        String later;
        for (const Form& b : v[1].list) {
            if (b.list.size() < 3) continue;
            String var = mangle(b.list[0].text, "l_"), t = "t" + std::to_string(next_temp++);
            if (sequential) loop += "*" + var + " = " + expr(b.list[2], inner) + ";";
            else loop += "__cl::V " + t + " = " + expr(b.list[2], inner) + ";", later += "*" + var + " = " + t + ";";
        }
        loop += later + "}";
        String result = "return " + body(v[2].list, 1, inner) + ";";
        Block done = blocks.back();
        blocks.pop_back();
        if (done.used)
            return "([&]() -> __cl::V { try {" + r + loop + result + "} catch (__cl::Return& x) { if (x.tag != "
                   + std::to_string(-1 - done.tag) + ") throw; return x.value; }}())";
        return "([&]() -> __cl::V {" + r + loop + result + "}())";
    }

    String loop(const Form& f, const Vec<String>& scope) {
        const Vec<Form>& v = f.list;
        if (v.size() < 2 || !v[1].is("for")) {
            // (loop body...) runs until (return)
            String inner = "for (;;) {";
            blocks.push_back({"nil", next_tag++, false});
            for (usize k = 1; k < v.size(); ++k) inner += "(void)" + expr(v[k], scope) + ";";
            inner += "}";
            Block done = blocks.back();
            blocks.pop_back();
            if (!done.used) return "([&]() -> __cl::V {" + inner + "}())";
            return "([&]() -> __cl::V { try {" + inner + "} catch (__cl::Return& r) { if (r.tag != "
                   + std::to_string(-1 - done.tag) + ") throw; return r.value; } }())";
        }
        if (v.size() < 5 || v[2].kind != F::Symbol) return fail(f.at, "unsupported loop form");
        if (has(globals, v[2].text)) return fail(v[2].at, "rebinding the special variable " + v[2].text + " is not supported");
        Vec<String> inner = scope;
        inner.push_back(v[2].text);
        String var = mangle(v[2].text, "l_"), head;
        // every loop is a nil block, so (return) leaves this one
        blocks.push_back({"nil", next_tag++, false});
        usize k = 3;
        if (v[k].is("in")) {
            head = "for (const __cl::V& x : __cl::items(" + expr(v[k + 1], scope) + ")) { __cl::Var " + var
                   + " = __cl::var(x);";
            k += 2;
        } else if (v[k].is("from") && k + 3 < v.size() && (v[k + 2].is("to") || v[k + 2].is("below"))) {
            head = "for (long long n = __cl::integer(" + expr(v[k + 1], scope) + "), e = __cl::integer("
                   + expr(v[k + 3], scope) + "); n " + (v[k + 2].is("to") ? "<=" : "<") + " e; ++n) { __cl::Var " + var
                   + " = __cl::var(__cl::num(n));";
            k += 4;
        } else {
            return fail(v[k].at, "loop supports: for x in list, for x from a to|below b");
        }
        String when;
        if (k + 1 < v.size() && v[k].is("when")) when = "if (__cl::truth(" + expr(v[k + 1], inner) + "))", k += 2;
        if (k + 2 != v.size()) return fail(f.at, "loop takes one do, collect, sum or count clause");
        String e = expr(v[k + 1], inner), before, step, result = "__cl::nil()";
        if (v[k].is("do")) step = "(void)" + e + ";";
        else if (v[k].is("collect")) before = "__cl::Args acc;", step = "acc.push_back(" + e + ");", result = "__cl::list_of(acc)";
        else if (v[k].is("sum")) before = "__cl::V acc = __cl::num(0);", step = "acc = __cl::add({acc, " + e + "});", result = "acc";
        else if (v[k].is("count"))
            before = "long long acc = 0;", step = "if (__cl::truth(" + e + ")) ++acc;", result = "__cl::num(acc)";
        else return fail(v[k].at, "loop supports do, collect, sum and count");
        Block done = blocks.back();
        blocks.pop_back();
        String code = before + head + when + "{" + step + "}} return " + result + ";";
        if (!done.used) return "([&]() -> __cl::V {" + code + "}())";
        return "([&]() -> __cl::V { try {" + code + "} catch (__cl::Return& r) { if (r.tag != " + std::to_string(-1 - done.tag)
               + ") throw; return r.value; } }())";
    }

    String expr(const Form& f, const Vec<String>& scope) {
        if (failed) return "__cl::nil()";
        if (f.kind == F::Int || f.kind == F::Float || f.kind == F::Str) return datum(f);
        if (f.kind == F::Symbol) {
            if (f.text == "nil" || f.text == "t" || f.text[0] == ':') return datum(f);
            return "__cl::V(*" + variable(f, scope) + ")";
        }
        if (f.list.empty()) return "__cl::nil()";
        const Form& h = f.list[0];
        const Vec<Form>& v = f.list;
        auto at_least = [&](usize n) { return v.size() >= n ? true : (fail(f.at, "too few parts in " + h.text), false); };
        if (h.kind == F::List) {
            if (!h.list.empty() && h.list[0].is("lambda"))
                return "__cl::call(" + expr(h, scope) + ", " + args(v, 1, scope) + ")";
            return fail(h.at, "expected a function name");
        }
        if (h.kind != F::Symbol) return fail(h.at, "expected a function name");
        auto test = [&](const Form& x) { return "__cl::truth(" + expr(x, scope) + ")"; };
        if (h.is("quote")) return at_least(2) ? datum(v[1]) : "";
        if (h.is("function")) {
            if (!at_least(2)) return "";
            if (v[1].kind == F::List) return expr(v[1], scope);
            if (has(funcs, v[1].text)) return "__cl::fun(" + mangle(v[1].text, "f_") + ")";
            for (const Builtin& b : builtins)
                if (v[1].is(b.lisp)) return "__cl::fun(__cl::" + String(b.cpp) + ")";
            return fail(v[1].at, "unknown function " + v[1].text);
        }
        if (h.is("lambda")) return at_least(2) ? "__cl::fun(" + lambda(v[1], v, 2, scope, "%lambda") + ")" : "";
        if (h.is("if"))
            return at_least(3) ? "(" + test(v[1]) + " ? __cl::V(" + expr(v[2], scope) + ") : __cl::V("
                                     + (v.size() > 3 ? expr(v[3], scope) : "__cl::nil()") + "))"
                               : "";
        if (h.is("when") || h.is("unless"))
            return at_least(2) ? "((" + String(h.is("when") ? "" : "!") + test(v[1]) + ") ? __cl::V(" + body(v, 2, scope)
                                     + ") : __cl::nil())"
                               : "";
        if (h.is("cond")) {
            String r = "([&]() -> __cl::V {";
            for (usize k = 1; k < v.size(); ++k) {
                if (v[k].kind != F::List || v[k].list.empty()) return fail(v[k].at, "bad cond clause");
                r += "{ __cl::V c = " + expr(v[k].list[0], scope) + "; if (__cl::truth(c)) return "
                     + (v[k].list.size() == 1 ? String("c") : body(v[k].list, 1, scope)) + "; }";
            }
            return r + "return __cl::nil();}())";
        }
        if (h.is("and") || h.is("or")) {
            bool all = h.is("and");
            if (v.size() == 1) return all ? "__cl::tee()" : "__cl::nil()";
            String r = "([&]() -> __cl::V { __cl::V x;";
            for (usize k = 1; k < v.size(); ++k) {
                r += "x = " + expr(v[k], scope) + ";";
                if (k + 1 < v.size()) r += String("if (") + (all ? "!" : "") + "__cl::truth(x)) return x;";
            }
            return r + "return x;}())";
        }
        if (h.is("progn")) return body(v, 1, scope);
        if (h.is("let") || h.is("let*")) return let(f, scope, h.is("let*"));
        if (h.is("setf") || h.is("setq")) {
            if (v.size() < 3 || !(v.size() & 1)) return fail(f.at, "setf needs place value pairs");
            Vec<Form> parts{h};
            String r = "([&]() -> __cl::V { __cl::V last;";
            for (usize k = 1; k < v.size(); k += 2) r += "last = " + setf_one(v[k], expr(v[k + 1], scope), scope) + ";";
            return r + "return last;}())";
        }
        if (h.is("incf") || h.is("decf")) {
            if (!at_least(2)) return "";
            return once(v[1], scope, [&](const Form& p, const Vec<String>& s) {
                String by = v.size() > 2 ? expr(v[2], s) : "__cl::num(1)";
                return setf_one(p, String("__cl::") + (h.is("incf") ? "add" : "sub") + "({" + expr(p, s) + ", " + by + "})", s);
            });
        }
        if (h.is("push")) {
            if (!at_least(3)) return "";
            String item = "%t" + std::to_string(next_temp++), first = "__cl::Var " + mangle(item, "l_") + " = __cl::var(" + expr(v[1], scope) + ");";
            Vec<String> with = scope;
            with.push_back(item);
            return once(v[2], with, [&](const Form& p, const Vec<String>& s) {
                return setf_one(p, "__cl::cons_({" + expr({F::Symbol, item, p.at, {}}, s) + ", " + expr(p, s) + "})", s);
            }, first);
        }
        if (h.is("pop")) {
            if (!at_least(2)) return "";
            return once(v[1], scope, [&](const Form& p, const Vec<String>& s) {
                return "([&]() -> __cl::V { __cl::V l = " + expr(p, s) + "; (void)" + setf_one(p, "__cl::cdr(l)", s)
                       + "; return __cl::car(l);}())";
            });
        }
        if (h.is("return-from"))
            return at_least(2) ? leave(f.at, v[1].text, v.size() > 2 ? expr(v[2], scope) : "__cl::nil()") : "";
        if (h.is("return")) return leave(f.at, "nil", v.size() > 1 ? expr(v[1], scope) : "__cl::nil()");
        if (h.is("dotimes") || h.is("dolist")) {
            if (!at_least(2) || v[1].kind != F::List || v[1].list.size() < 2 || v[1].list[0].kind != F::Symbol)
                return fail(f.at, "bad " + h.text);
            Vec<String> inner = scope;
            const String& name = v[1].list[0].text;
            if (has(globals, name)) return fail(f.at, "rebinding the special variable " + name + " is not supported");
            inner.push_back(name);
            String var = mangle(name, "l_"), head, count;
            if (h.is("dotimes"))
                head = "for (long long n = 0; n < e; ++n) { __cl::Var " + var + " = __cl::var(__cl::num(n));",
                count = "const long long e = __cl::integer(" + expr(v[1].list[1], scope) + ");";
            else
                head = "for (const __cl::V& x : __cl::items(" + expr(v[1].list[1], scope) + ")) { __cl::Var " + var
                       + " = __cl::var(x);";
            blocks.push_back({"nil", next_tag++, false});
            for (usize k = 2; k < v.size(); ++k) head += "(void)" + expr(v[k], inner) + ";";
            head += "}";
            Block done = blocks.back();
            blocks.pop_back();
            String result = "__cl::nil()";
            if (v[1].list.size() > 2) {
                String at_end = h.is("dotimes") ? "__cl::num(e > 0 ? e : 0)" : "__cl::nil()";
                String r = "([&]() -> __cl::V { __cl::Var " + var + " = __cl::var(" + at_end + ");";
                result = r + "return " + expr(v[1].list[2], inner) + ";}())";
            }
            if (!done.used) return "([&]() -> __cl::V {" + count + head + "return " + result + ";}())";
            return "([&]() -> __cl::V {" + count + "try {" + head + "} catch (__cl::Return& r) { if (r.tag != "
                   + std::to_string(-1 - done.tag) + ") throw; return r.value; } return " + result + ";}())";
        }
        if (h.is("case")) {
            if (!at_least(2)) return "";
            String r = "([&]() -> __cl::V { __cl::V k = " + expr(v[1], scope) + ";";
            for (usize k = 2; k < v.size(); ++k) {
                if (v[k].kind != F::List || v[k].list.empty()) return fail(v[k].at, "bad case clause");
                const Form& keys = v[k].list[0];
                String test;
                if (keys.is("t") || keys.is("otherwise")) test = "true";
                else if (keys.is("nil")) test = "false";  // an empty list of keys
                else if (keys.kind == F::List) {
                    test = "false";
                    for (const Form& one : keys.list) test += " || __cl::eql_(k, " + datum(one) + ")";
                } else {
                    test = "__cl::eql_(k, " + datum(keys) + ")";
                }
                r += "if (" + test + ") return " + body(v[k].list, 1, scope) + ";";
            }
            return r + "return __cl::nil();}())";
        }
        if (h.is("do") || h.is("do*")) return iterate(f, scope, h.is("do*"));
        if (h.is("loop")) return loop(f, scope);
        for (StringView bad : {"defun", "defvar", "defparameter", "defconstant"})
            if (h.is(bad)) return fail(f.at, h.text + " is only supported at top level");
        if (has(funcs, h.text)) return mangle(h.text, "f_") + "(" + args(v, 1, scope) + ")";
        for (const Builtin& b : builtins)
            if (h.is(b.lisp)) return "__cl::" + String(b.cpp) + "(" + args(v, 1, scope) + ")";
        return fail(h.at, "unknown operator " + h.text);
    }
};

void provide(const FileIn& file, Out& out) {
    Compiler c{file};
    Vec<Form> top;
    for (c.space(); c.i < file.bytes.size(); c.space()) {
        top.emplace_back();
        if (!c.read(top.back())) return;
    }
    // names first, so a function may call one defined later
    for (const Form& f : top) {
        if (f.kind != F::List || f.list.size() < 2 || f.list[1].kind != F::Symbol) continue;
        if (f.list[0].is("defun")) c.funcs.push_back(f.list[1].text);
        if (f.list[0].is("defvar") || f.list[0].is("defparameter") || f.list[0].is("defconstant"))
            c.globals.push_back(f.list[1].text);
    }
    for (const String& g : c.globals)
        out.code("inline __cl::Var " + Compiler::mangle(g, "l_") + " = __cl::var(__cl::nil());", 0);
    for (const String& n : c.funcs) out.code("inline __cl::V " + Compiler::mangle(n, "f_") + "(const __cl::Args&);", 0);
    String main = "inline void " + stem(file.path) + "_main() {";
    for (const Form& f : top) {
        const Form* h = f.kind == F::List && !f.list.empty() ? &f.list[0] : nullptr;
        if (h && h->is("defun")) {
            if (f.list.size() < 3 || f.list[1].kind != F::Symbol) return (void)c.fail(f.at, "bad defun");
            const String& name = f.list[1].text;
            String fn = c.lambda(f.list[2], f.list, 3, {}, name);
            out.code("inline __cl::V " + Compiler::mangle(name, "f_") + "(const __cl::Args& a0) { return __cl::Fn(" + fn
                         + ")(a0); }", f.at);
        } else if (h && (h->is("defvar") || h->is("defparameter") || h->is("defconstant"))) {
            if (f.list.size() < 2 || f.list[1].kind != F::Symbol) return (void)c.fail(f.at, "bad " + h->text);
            if (f.list.size() > 2) main += "*" + Compiler::mangle(f.list[1].text, "l_") + " = " + c.expr(f.list[2], {}) + ";";
        } else {
            main += "(void)" + c.expr(f, {}) + ";";
        }
        if (c.failed) return;
    }
    out.code(main + "}", u32(file.bytes.size()));
}

}

FTLC_PLUGIN({.name = "lisp", .providers = {".lisp"}, .provide = Ftl::Plugins::Lisp::provide,
             .support = Ftl::Plugins::Lisp::support,
             .support_headers = {"algorithm", "cmath", "cstdio", "cstdlib", "functional", "map", "memory", "string"}});
