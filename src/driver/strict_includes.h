#pragma once
// -fstrict-std: the headers after which g++ 13 -std=c++20 accepts each name, one compile per pair
namespace {
struct CoreName { StringView name; bool global; InitList<StringView> from; };
void check_core_includes(StringView src, const TextScan& scan) {
    static constexpr StringView known[] = {
        "...", "//", "__", "algorithm", "alias", "aligned", "alloc_align", "alloc_size", "always_inline", "any",
        "arpa/inet.h", "array", "artificial", "__asm__", "assert", "assume", "assume_aligned", "atomic",
        "__attribute", "__attribute__", "barrier", "bit", "bitset", "__bool_true_false_are_defined", "__builtin_",
        "__builtin_aarch64_", "__builtin_align_down", "__builtin_align_up", "__builtin_allow_runtime_check",
        "__builtin_altivec_", "__builtin_amdgcn_", "__builtin_arm_", "__builtin_assume_separate_storage",
        "__builtin_bitreverse", "__builtin_char_memchr", "__builtin_common_type", "__builtin_convertvector",
        "__builtin_counted_by_ref", "__builtin_debugtrap", "__builtin_dump_struct", "__builtin_elementwise_",
        "__builtin_flt_rounds", "__builtin_function_start", "__builtin_get_vtable_pointer", "__builtin_hexagon_",
        "__builtin_ia32_", "__builtin_invoke", "__builtin_is_aligned", "__builtin_is_cpp_trivially_relocatable",
        "__builtin_is_implicit_lifetime", "__builtin_is_replaceable", "__builtin_is_virtual_base_of",
        "__builtin_is_within_lifetime", "__builtin_lasx_", "__builtin_loongarch_", "__builtin_lsx_",
        "__builtin_masked_", "__builtin_matrix_", "__builtin_mips_", "__builtin_mma_", "__builtin_msa_",
        "__builtin_neon_", "__builtin_nondeterministic_value", "__builtin_nvvm_", "__builtin_operator_delete",
        "__builtin_operator_new", "__builtin_ppc_", "__builtin_preserve_access_index", "__builtin_ptx_",
        "__builtin_readcyclecounter", "__builtin_reduce_", "__builtin_riscv_", "__builtin_s390_",
        "__builtin_set_flt_rounds", "__builtin_shufflevector", "__builtin_structured_binding_size", "__builtin_sve_",
        "__builtin_trivially_relocate", "__builtin_vectorelements", "__builtin_verbose_trap", "__builtin_vsx_",
        "__builtin_wasm_", "c_alignas", "c_alignof", "carries_dependency", "cassert", "c_atomic", "ccomplex",
        "cctype", "cerrno", "cfenv", "cfloat", "c_generic_selections", "charconv", "chrono", "cinttypes", "ciso646",
        "clang", "cleanup", "climits", "clocale", "cmath", "co_await", "codecvt", "cold", "compare", "__complex",
        "complex", "complex.h", "concepts", "condition_variable", "__const", "__const__", "const", "constructor",
        "co_return", "coroutine", "co_yield", "__cplusplus", "__cpp_aggregate_bases", "__cpp_aggregate_nsdmi",
        "__cpp_alias_templates", "__cpp_binary_literals", "__cpp_capture_star_this", "__cpp_constexpr",
        "__cpp_contracts", "__cpp_decltype", "__cpp_decltype_auto", "__cpp_deduction_guides",
        "__cpp_delegating_constructors", "__cpp_digit_separators", "__cpp_exceptions", "__cpp_fold_expressions",
        "__cpp_generic_lambdas", "__cpp_guaranteed_copy_elision", "__cpp_hex_float", "__cpp_if_constexpr",
        "__cpp_inheriting_constructors", "__cpp_init_captures", "__cpp_initializer_lists", "__cpp_inline_variables",
        "__cpp_lambdas", "__cpp_lib_constrained_equality", "__cpp_lib_contracts", "__cpp_lib_ranges",
        "__cpp_lib_replaceable_contract_violation_handler", "__cpp_lib_saturation_arithmetic",
        "__cpp_lib_tuple_like", "__cpp_nested_namespace_definitions", "__cpp_raw_strings",
        "__cpp_return_type_deduction", "__cpp_rvalue_references", "__cpp_size_t_suffix", "__cpp_static_assert",
        "__cpp_structured_bindings", "__cpp_unicode_characters", "__cpp_unicode_literals",
        "__cpp_user_defined_literals", "__cpp_variable_templates", "__cpp_variadic_templates", "csetjmp", "csignal",
        "c_static_assert", "cstdalign", "cstdarg", "cstdbool", "cstddef", "cstdint", "cstdio", "cstdlib", "cstring",
        "ctgmath", "c_thread_local", "ctime", "cuchar", "cwchar", "cwctype", "cxx_access_control_sfinae",
        "cxx_aggregate_nsdmi", "cxx_alias_templates", "cxx_alignas", "cxx_alignof", "cxx_attributes",
        "cxx_auto_type", "cxx_binary_literals", "cxx_constexpr", "cxx_contextual_conversions", "cxx_decltype",
        "cxx_decltype_auto", "cxx_defaulted_functions", "cxx_default_function_template_args",
        "cxx_delegating_constructors", "cxx_deleted_functions", "cxx_exceptions", "cxx_explicit_conversions",
        "cxx_generalized_initializers", "cxx_generic_lambdas", "cxx_inheriting_constructors", "cxx_init_captures",
        "cxx_inline_namespaces", "cxx_lambdas", "cxx_local_type_template_args", "cxx_noexcept",
        "cxx_nonstatic_member_init", "cxx_nullptr", "cxx_override_control", "cxx_range_for",
        "cxx_raw_string_literals", "cxx_reference_qualified_functions", "cxx_relaxed_constexpr",
        "cxx_return_type_deduction", "cxx_rtti", "cxx_rvalue_references", "cxx_static_assert", "cxx_strong_enums",
        "cxx_thread_local", "cxx_trailing_return", "cxx_unicode_literals", "cxx_unrestricted_unions",
        "cxx_user_literals", "cxx_variable_templates", "cxx_variadic_templates", "def", "define", "deprecated",
        "deque", "destructor", "diagnostic", "elif", "elifdef", "elifndef", "else", "embed", "endif", "error",
        "exception", "execution", "expected", "__extension__", "externally_visible", "f", "f128", "f16",
        "fallthrough", "filesystem", "finite", "flat_map", "flat_set", "flatten", "float.h", "format", "format_arg",
        "forward_list", "fpclassify", "fstream", "__ftl_assert_off", "__ftl_support", "__ftl_tu_end", "functional",
        "future", "generator", "gnu", "gnu_inline", "__has_attribute", "__has_builtin", "__has_c_attribute",
        "__has_cpp_attribute", "__has_embed", "__has_extension", "__has_feature", "__has_ftlc_plugin",
        "__has_include", "__has_include_next", "hot", "ident", "if", "ifdef", "if_empty", "ifndef", "__imag",
        "include", "include_next", "initializer_list", "init_priority", "__inline", "__inline__", "inplace_vector",
        "input.c", "inttypes.h", "iomanip", "ios", "iosfwd", "iostream", "isfinite", "isinf", "isinf_sign", "isnan",
        "isnormal", "iso646.h", "issignaling", "issubnormal", "istream", "iszero", "iterator", "l", "latch", "leaf",
        "likely", "limit", "limits", "line", "list", "__load", "__load_lax", "locale", "malloc", "map", "math.h",
        "may_alias", "maybe_unused", "mdspan", "memory", "memory_resource", "message", "mode", "mutex", "naked",
        "netdb.h", "netinet/in.h", "new", "_next", "noclone", "nocommon", "nodiscard", "noinline",
        "no_instrument_function", "nonnull", "noreturn", "no_stack_protector", "nothrow", "no_unique_address",
        "numbers", "numeric", "once", "optional", "ostream", "pack", "packed", "poison", "pop_macro", "pragma",
        "prefix", "print", "pthread.h", "pure", "push_macro", "queue", "random", "ranges", "ratio", "rb", "__real",
        "regex", "reproducible", "__restrict", "__restrict__", "restrict", "returns_nonnull", "s", "sccs",
        "scoped_allocator", "section", "semaphore", "sentinel", "set", "shared_mutex", "signal.h", "signbit",
        "__signed", "__signed__", "source_location", "span", "spanstream", "sstream", "stack", "stacktrace",
        "stdalign.h", "stdatomic.h", "stdbit.h", "stdbool.h", "stdckdint.h", "stdexcept", "stdfloat", "stdint.h",
        "stdnoreturn.h", "stop_token", "streambuf", "string", "string.h", "string_view", "strstream", "suffix",
        "syncstream", "system_error", "target", "tgmath.h", "thread", "threads.h", "tls_model", "tuple", "typeindex",
        "typeinfo", "type_traits", "u", "u8", "undef", "__underlying_type", "unlikely", "unordered_map",
        "unordered_set", "unroll", "unsequenced", "unused", "used", "/usr/", "utility", "valarray", "variant",
        "vector", "vector_size", "version", "visibility", "__volatile", "__volatile__", "warning",
        "warn_unused_result", "weak",
    };
    static constexpr StringView by_string[] = {
        "barrier", "bitset", "ccomplex", "chrono", "codecvt", "complex", "complex.h", "condition_variable",
        "ctgmath", "execution", "filesystem", "format", "fstream", "future", "iomanip", "ios", "iostream", "istream",
        "iterator", "locale", "memory", "ostream", "random", "ranges", "regex", "sstream", "stdexcept", "stop_token",
        "streambuf", "string", "strstream", "syncstream", "system_error", "tgmath.h", "thread",
    };
    static constexpr StringView by_vector[] = {
        "chrono", "execution", "functional", "memory_resource", "queue", "random", "regex", "vector",
    };
    static constexpr StringView by_function[] = {
        "execution", "functional", "future", "regex",
    };
    static constexpr StringView by_size_t[] = {
        "algorithm", "any", "array", "atomic", "barrier", "bit", "bitset", "cassert", "ccomplex", "cctype", "cerrno",
        "cfenv", "cfloat", "charconv", "chrono", "cinttypes", "ciso646", "climits", "clocale", "cmath", "codecvt",
        "compare", "complex", "complex.h", "concepts", "condition_variable", "coroutine", "csetjmp", "csignal",
        "cstdalign", "cstdarg", "cstdbool", "cstddef", "cstdint", "cstdio", "cstdlib", "cstring", "ctgmath", "ctime",
        "cuchar", "cwchar", "cwctype", "deque", "exception", "execution", "filesystem", "format", "forward_list",
        "fstream", "functional", "future", "initializer_list", "iomanip", "ios", "iosfwd", "iostream", "istream",
        "iterator", "latch", "limits", "list", "locale", "map", "math.h", "memory", "memory_resource", "mutex",
        "new", "numbers", "numeric", "optional", "ostream", "queue", "random", "ranges", "ratio", "regex",
        "scoped_allocator", "semaphore", "set", "shared_mutex", "source_location", "span", "spanstream", "sstream",
        "stack", "stacktrace", "stdexcept", "stop_token", "streambuf", "string", "string_view", "strstream",
        "syncstream", "system_error", "tgmath.h", "thread", "tuple", "typeindex", "typeinfo", "type_traits",
        "unordered_map", "unordered_set", "utility", "valarray", "variant", "vector", "version",
    };
    static constexpr StringView by_uint32_t[] = {
        "atomic", "barrier", "chrono", "cinttypes", "condition_variable", "cstdint", "execution", "filesystem",
        "future", "latch", "memory", "memory_resource", "mutex", "random", "ratio", "semaphore", "shared_mutex",
        "stop_token", "thread",
    };
    static constexpr StringView by_u32[] = {
        "arpa/inet.h", "atomic", "barrier", "chrono", "cinttypes", "condition_variable", "cstdint", "execution",
        "filesystem", "future", "inttypes.h", "latch", "memory", "memory_resource", "mutex", "netdb.h",
        "netinet/in.h", "random", "ratio", "regex", "semaphore", "shared_mutex", "stdbit.h", "stdint.h",
        "stop_token", "thread",
    };
    static constexpr StringView by_usize[] = {
        "algorithm", "arpa/inet.h", "atomic", "barrier", "bitset", "ccomplex", "chrono", "cmath", "codecvt",
        "complex", "complex.h", "condition_variable", "csignal", "cstddef", "cstdio", "cstdlib", "cstring",
        "ctgmath", "ctime", "cuchar", "cwchar", "deque", "exception", "execution", "filesystem", "format",
        "forward_list", "fstream", "functional", "future", "iomanip", "ios", "iosfwd", "iostream", "istream",
        "iterator", "latch", "list", "locale", "map", "math.h", "memory", "memory_resource", "mutex", "netdb.h",
        "netinet/in.h", "optional", "ostream", "pthread.h", "queue", "random", "ranges", "regex", "semaphore", "set",
        "shared_mutex", "signal.h", "span", "sstream", "stack", "stdbit.h", "stdexcept", "stop_token", "streambuf",
        "string", "string.h", "string_view", "strstream", "syncstream", "system_error", "tgmath.h", "thread",
        "threads.h", "unordered_map", "unordered_set", "valarray", "vector",
    };
    struct { StringView name; bool qualified; Span<const StringView> from; bool have = false; } names[] = {
        {"string", true, by_string}, {"vector", true, by_vector}, {"function", true, by_function},
        {"size_t", true, by_size_t}, {"uint8_t", true, by_uint32_t}, {"uint16_t", true, by_uint32_t},
        {"uint32_t", true, by_uint32_t}, {"uint64_t", true, by_uint32_t}, {"size_t", false, by_usize},
        {"uint8_t", false, by_u32}, {"uint16_t", false, by_u32}, {"uint32_t", false, by_u32}, {"uint64_t", false, by_u32}};
    usize a = 0;
    for (usize i : scan.includes) {
        a = name_open(src, i + 8, a);
        if (a == StringView::npos) break;
        if (src[a] == '\n') continue;
        usize b = src.find_first_of(">\"\n", a + 1);
        if (b == StringView::npos) break;
        StringView h = src.substr(a + 1, b - a - 1);
        // a header outside the list may bring in anything: say nothing rather than reject good code
        if (std::ranges::find(known, h) == std::end(known)) return;
        for (auto& n : names) n.have |= std::ranges::find(n.from, h) != n.from.end();
    }
    auto ident = [](char c) { return Ftl::is_ident_char(c); };
    u32 line = 1, cond = 0, off = 0;  // names under a conditional may not be compiled at all
    StringView guard;
    auto blank_before = [&](usize i) {
        while (i && (src[i - 1] == ' ' || src[i - 1] == '\t')) --i;
        return !i || src[i - 1] == '\n';
    };
    bool typedefs = src.find("typedef") != StringView::npos;  // such a program may declare the global names itself
    StringView last, before;
    for (usize i = 0; i < src.size(); ++i) {
        char c = src[i];
        if (c == '\n') { ++line; continue; }
        if (c == ' ' || c == '\t' || c == '\r') continue;
        if (c == '#' && blank_before(i)) {  // directives name macros, not the library
            usize at = i + 1;
            while (i + 1 < src.size() && (src[i + 1] != '\n' || src[i] == '\\')) line += src[++i] == '\n';
            auto word = [&] {
                while (at < src.size() && (src[at] == ' ' || src[at] == '\t')) ++at;
                usize b = at;
                while (at < src.size() && ident(src[at])) ++at;
                return src.substr(b, at - b);
            };
            StringView d = word();
            if (d == "if" || d == "ifdef" || d == "ifndef") {
                ++cond;
                StringView arg = word();
                guard = d == "ifndef" && cond == 1 ? arg : StringView();
                if (!off && d == "if" && arg == "0") off = cond;
            }
            else if ((d == "else" || d == "elif") && off == cond) off = 0;
            else if (d == "endif" && cond) { if (off == cond) off = 0; --cond; }
            else if (d == "define")
                for (StringView name = word(); auto& n : names) n.have |= !off && !n.qualified && n.name == name;
            usize rest = src.find_first_not_of(" \t\r", at);
            if (d == "define" && cond == 1 && !guard.empty() && src.substr(0, at).ends_with(guard)
                && (rest == StringView::npos || src[rest] == '\n'))
                cond = 0;  // an include guard: valueless define right after its ifndef
            continue;
        }
        if (c == '/' && i + 1 < src.size() && src[i + 1] == '/') {
            while (i + 1 < src.size() && src[i + 1] != '\n') ++i;
            continue;
        }
        if (c == '/' && i + 1 < src.size() && src[i + 1] == '*') {
            for (i += 2; i + 1 < src.size() && !(src[i] == '*' && src[i + 1] == '/'); ++i) line += src[i] == '\n';
            ++i;
            continue;
        }
        if (c == '"' && last == "R") {  // raw string
            usize open = src.find('(', i);
            if (open == StringView::npos) return;
            String close = ")";
            close += src.substr(i + 1, open - i - 1), close += '"';
            usize end = src.find(close, open);
            if (end == StringView::npos) return;
            for (; i < end + close.size() - 1; ++i) line += src[i] == '\n';
            last = before = {};
            continue;
        }
        if (c == '"' || (c == '\'' && !(i && ident(src[i - 1])))) {
            for (++i; i < src.size() && src[i] != c && src[i] != '\n'; ++i) i += src[i] == '\\';
            last = before = {};
            continue;
        }
        usize e = i + 1;
        if (ident(c))
            while (e < src.size() && ident(src[e])) ++e;
        else if (c == ':' && e < src.size() && src[e] == ':') ++e;
        StringView t = src.substr(i, e - i);
        i = e - 1;
        if (ident(c)) {
            bool std_colons = last == "::" && before == "std";
            bool member = last == "." || (last == ">" && before == "-") || (last == "::" && !std_colons);
            for (auto& n : names) {
                if (n.name != t || n.have || member || cond || n.qualified != std_colons) continue;
                if (!n.qualified && (n.have = last == "using" || typedefs)) continue;  // declared by this file
                Ftl::fatal(Ftl::SrcLoc{line, 1}, "-fstrict-std: '{}{}' needs a #include that provides it (GCC rejects this)",
                           StringView(n.qualified ? "std::" : ""), t);
            }
        }
        before = last, last = t;
    }
}
}
