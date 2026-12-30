// A C++ service asks Prolog rules for its access decisions.
#include <cstdio>
__import("access.pl");

struct Member { const char* user; const char* role; };
struct Request { const char* user; const char* action; };

int main() {
    access_main();                                           // load the rules

    const Member members[] = {{"ann", "admin"}, {"ben", "operator"}, {"cho", "viewer"}, {"dee", "admin"}};
    for (const Member& m : members)
        __pl::query("assertz", {__pl::mk("member_of", {__pl::atom(m.user), __pl::atom(m.role)})});
    __pl::query("assertz", {__pl::mk("suspended", {__pl::atom("dee")})});

    const Request requests[] = {{"ann", "deploy"}, {"ben", "deploy"}, {"ben", "read"}, {"cho", "restart"}, {"dee", "read"}};
    for (const Request& r : requests) {
        bool ok = !__pl::query("allowed", {__pl::atom(r.user), __pl::atom(r.action)}).empty();
        auto why = __pl::query("reason", {__pl::atom(r.user), __pl::atom(r.action), nullptr});
        std::printf("%-4s %-8s %-5s %s\n", r.user, r.action, ok ? "allow" : "deny", why[0][2].c_str());
    }

    std::printf("may restart:");                             // run the rule backwards: who?
    for (auto& row : __pl::query("allowed", {nullptr, __pl::atom("restart")})) std::printf(" %s", row[0].c_str());
    std::printf("\n");
}
