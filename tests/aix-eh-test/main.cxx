// Each test runs in a child process, so that a crash or terminate() does not hide the rest.
#include "common.hxx"
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cxxabi.h>
#include <dlfcn.h>
#include <stdexcept>
#include <sys/mman.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#ifdef _AIX
#include <sys/ldr.h>
#endif

static char const* g_lib;
static int g_mode = RTLD_LAZY | RTLD_LOCAL;

template <class F> static F* sym(char const* name)
{
    static void* h = nullptr;
    if (!h)
        h = dlopen(g_lib, g_mode);
    if (!h)
    {
        printf("    dlopen: %s\n", dlerror());
        exit(3);
    }
    void* p = dlsym(h, name);
    if (!p)
    {
        printf("    dlsym: %s\n", dlerror());
        exit(3);
    }
    return reinterpret_cast<F*>(p);
}

#define CHECK(x)                                                                                   \
    do                                                                                             \
    {                                                                                              \
        if (!(x))                                                                                  \
        {                                                                                          \
            printf("    line %d: %s\n", __LINE__, #x);                                             \
            return false;                                                                          \
        }                                                                                          \
    } while (0)

static void cb_throw(void* p) { throw uno::RuntimeException("from main", *static_cast<int*>(p)); }

static bool t_linked_exact()
{
    try { a_throw_runtime(7); }
    catch (uno::RuntimeException const& e) { CHECK(e.Code == 7 && e.Message == "from liba"); return true; }
    catch (...) { CHECK(!"caught only by ..."); }
    return false;
}
static bool t_linked_base()
{
    try { a_throw_runtime(7); }
    catch (uno::Exception const& e) { CHECK(e.Message == "from liba"); return true; }
    catch (...) { CHECK(!"caught only by ..."); }
    return false;
}
static bool t_linked_keyed()
{
    try { a_throw_keyed(5); }
    catch (std::exception const& e) { CHECK(!strcmp(e.what(), "KeyedError")); return true; }
    catch (...) { CHECK(!"caught only by ..."); }
    return false;
}
static bool t_linked_second_base()
{
    try { a_throw_both(); }
    catch (Right const& e) { CHECK(e.r == 22); return true; }
    catch (...) { CHECK(!"caught only by ..."); }
    return false;
}
static bool t_dlopen_exact()
{
    auto* f = sym<b_throw_runtime_t>("b_throw_runtime");
    try { f(9); }
    catch (uno::RuntimeException const& e) { CHECK(e.Code == 9 && e.Message == "from libb"); return true; }
    catch (...) { CHECK(!"caught only by ..."); }
    return false;
}
static bool t_dlopen_base()
{
    auto* f = sym<b_throw_runtime_t>("b_throw_runtime");
    try { f(9); }
    catch (uno::Exception const& e) { CHECK(e.Message == "from libb"); return true; }
    catch (...) { CHECK(!"caught only by ..."); }
    return false;
}
static bool t_dlopen_std()
{
    auto* f = sym<b_throw_std_t>("b_throw_std");
    try { f(); }
    catch (std::logic_error const& e) { CHECK(!strcmp(e.what(), "from libb")); return true; }
    catch (...) { CHECK(!"caught only by ..."); }
    return false;
}
static bool t_main_to_libs()
{
    int code = 21;
    CHECK(a_catch_runtime(cb_throw, &code) == 21);
    CHECK(sym<b_catch_runtime_t>("b_catch_runtime")(cb_throw, &code) == 21);
    return true;
}
static bool t_unwind_through()
{
    int code = 5, guards = 0;
    auto* f = sym<b_call_t>("b_call");
    try { f(cb_throw, &code, &guards); }
    catch (uno::RuntimeException const& e) { CHECK(e.Code == 5); CHECK(guards == 3); return true; }
    return false;
}
static bool t_rethrow_nested()
{
    auto* f = sym<b_throw_runtime_t>("b_throw_runtime");
    try
    {
        try { f(1); }
        catch (uno::Exception&)
        {
            try { a_throw_keyed(2); }
            catch (KeyedError const& e) { CHECK(e.value == 2); }
            throw;
        }
    }
    catch (uno::RuntimeException const& e) { CHECK(e.Code == 1); return true; }
    return false;
}
static bool t_exception_ptr_thread()
{
    auto* f = sym<b_throw_runtime_t>("b_throw_runtime");
    std::exception_ptr p;
    std::thread t([&] { try { f(4); } catch (...) { p = std::current_exception(); } });
    t.join();
    CHECK(p);
    try { std::rethrow_exception(p); }
    catch (uno::RuntimeException const& e) { CHECK(e.Code == 4); return true; }
    return false;
}
static bool t_many()
{
    auto* f = sym<b_throw_runtime_t>("b_throw_runtime");
    int n = 0;
    std::thread t[4];
    int part[4] = {};
    for (int k = 0; k < 4; ++k)
        t[k] = std::thread([&, k] {
            for (int i = 0; i < 5000; ++i)
                try { f(i); } catch (uno::RuntimeException const& e) { part[k] += e.Code == i; }
        });
    for (int k = 0; k < 4; ++k) { t[k].join(); n += part[k]; }
    CHECK(n == 20000);
    return true;
}
static bool t_dynamic_cast()
{
    XInterface* a = a_create();
    XInterface* b = sym<b_create_t>("b_create")();
    CHECK(a->id() == 1 && b->id() == 2);
    auto* xa = dynamic_cast<XExtra*>(a);
    auto* xb = dynamic_cast<XExtra*>(b);
    CHECK(xa && xa->extra() == 101);
    CHECK(xb && xb->extra() == 202);
    delete a;
    delete b;
    return true;
}
static bool t_typeid()
{
    auto const& m = typeid(uno::RuntimeException);
    auto const& a = a_typeid_runtime();
    auto const& b = *sym<b_typeid_runtime_t>("b_typeid_runtime")();
    printf("    type_info addresses: main %p, liba %p, libb %p\n", (void*)&m, (void*)&a, (void*)&b);
    CHECK(m == a && m == b && a == b);
    CHECK(m.hash_code() == a.hash_code() && m.hash_code() == b.hash_code());
    return true;
}
static bool t_bridge_throw()
{
    auto* f = sym<b_throw_synthetic_t>("b_throw_synthetic");
    try { f(77); }
    catch (uno::RuntimeException const& e) { CHECK(e.Code == 77 && e.Message == "synthetic"); }
    try { f(78); }
    catch (uno::Exception const& e) { CHECK(e.Message == "synthetic"); return true; }
    return false;
}
static bool t_bridge_catch()
{
    auto* f = sym<b_throw_runtime_t>("b_throw_runtime");
    auto* adjusted = sym<b_adjusted_ptr_t>("b_adjusted_ptr");
    try { f(88); }
    catch (...)
    {
        auto* e = static_cast<uno::RuntimeException*>(adjusted());
        CHECK(e != nullptr);
        CHECK(!strcmp(__cxxabiv1::__cxa_current_exception_type()->name(),
                      "N3com3sun4star3uno16RuntimeExceptionE"));
        CHECK(e->Code == 88 && e->Message == "from libb");
        return true;
    }
    return false;
}

#if defined _AIX && defined __64BIT__
// On AIX a function pointer points to a descriptor {code, TOC, environment}. The bridge can
// then build its vtable slots as plain data, without executable memory.
extern "C" int descriptor_target(int a, int b) { return a * 100 + b; }
static bool t_descriptor()
{
    void* p = mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    CHECK(p != MAP_FAILED);
    int (*volatile real)(int, int) = descriptor_target;
    memcpy(p, reinterpret_cast<void*>(real), 24);
    auto copy = reinterpret_cast<int (*volatile)(int, int)>(p);
    CHECK(copy(12, 34) == 1234);
    return true;
}
#endif

struct Test { char const* name; bool (*fn)(); };
static Test const tests[] = {
    { "linked: catch by exact type", t_linked_exact },
    { "linked: catch by base type", t_linked_base },
    { "linked: class with key function", t_linked_keyed },
    { "linked: catch by second base", t_linked_second_base },
    { "dlopen: catch by exact type", t_dlopen_exact },
    { "dlopen: catch by base type", t_dlopen_base },
    { "dlopen: standard exception", t_dlopen_std },
    { "thrown in main, caught in libraries", t_main_to_libs },
    { "unwind through two libraries", t_unwind_through },
    { "nested and rethrown", t_rethrow_nested },
    { "exception_ptr across threads", t_exception_ptr_thread },
    { "20000 throws in 4 threads", t_many },
    { "dynamic_cast across libraries", t_dynamic_cast },
    { "typeid across libraries", t_typeid },
#if !defined _LIBCPP_TYPEINFO_COMPARISON_IMPLEMENTATION                                            \
    || _LIBCPP_TYPEINFO_COMPARISON_IMPLEMENTATION != 1
    // Cannot work where libc++ compares type info by address (Linux). On AIX it compares names.
    { "bridge: throw with generated type info", t_bridge_throw },
#endif
    { "bridge: read the caught exception", t_bridge_catch },
#if defined _AIX && defined __64BIT__
    { "bridge: function descriptor as data", t_descriptor },
#endif
};

// Facts LibreOffice depends on. These are reported, not judged.
static void facts()
{
    struct ShortDouble { short s; double d; };
    struct ShortHyper { short s; long long h; };
    struct DoubleInt { double d; int i; };
    printf("FACT  offsetof double after short: %d (UNO expects the same as long long: %d)\n",
           (int)offsetof(ShortDouble, d), (int)offsetof(ShortHyper, h));
    printf("FACT  sizeof {double,int}: %d, alignof double: %d\n", (int)sizeof(DoubleInt),
           (int)alignof(double));
    volatile double inf = HUGE_VAL, half = 0.5, m = -1.5;
    printf("FACT  pow(-inf,0.5)=%g (C99: inf), pow(-inf,-1.5)=%g (C99: 0)\n", std::pow(-inf, half),
           std::pow(-inf, m));
    void* volatile z = malloc(0);
    printf("FACT  malloc(0) returns %s\n", z ? "non-null" : "null");
    // The UNO bridge first looks for the compiler's own type info by symbol name.
    void* self = dlopen(nullptr, RTLD_LAZY);
    char const* zti = "_ZTIN3com3sun4star3uno16RuntimeExceptionE";
    printf("FACT  type info symbol found through dlopen(0): %s, through libb: %s\n",
           self && dlsym(self, zti) ? "yes" : "no",
           dlsym(dlopen(g_lib, g_mode), zti) ? "yes" : "no");
    printf("FACT  wchar_t %d bytes, char is %s, long double %d bytes\n", (int)sizeof(wchar_t),
           (char)-1 < 0 ? "signed" : "unsigned", (int)sizeof(long double));
#ifdef _AIX
    // LibreOffice locates its own libraries this way (sal/osl/unx/module.cxx in 7.0).
    sym<b_throw_std_t>("b_throw_std");
    static char buf[1 << 20];
    if (loadquery(L_GETINFO, buf, sizeof buf) == -1)
        perror("loadquery");
    else
        for (auto* p = reinterpret_cast<ld_info*>(buf);;
             p = reinterpret_cast<ld_info*>(reinterpret_cast<char*>(p) + p->ldinfo_next))
        {
            char const* n = p->ldinfo_filename;
            printf("FACT  loaded: %s(%s)\n", n, n + strlen(n) + 1);
            if (!p->ldinfo_next)
                break;
        }
#endif
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: %s /path/to/libb.so [global]\n", argv[0]);
        return 2;
    }
    g_lib = argv[1];
    if (argc > 2 && !strcmp(argv[2], "global"))
        g_mode = RTLD_LAZY | RTLD_GLOBAL;
    setvbuf(stdout, nullptr, _IONBF, 0);
    int failed = 0;
    for (auto const& t : tests)
    {
        pid_t pid = fork();
        if (pid == 0)
        {
            alarm(30);
            _exit(t.fn() ? 0 : 1);
        }
        int st = -1;
        if (pid < 0 || waitpid(pid, &st, 0) != pid)
        {
            perror("fork/waitpid");
            return 2;
        }
        bool ok = WIFEXITED(st) && WEXITSTATUS(st) == 0;
        failed += !ok;
        printf("%s  %s", ok ? "PASS" : "FAIL", t.name);
        if (WIFSIGNALED(st))
            printf(" (signal %d)", WTERMSIG(st));
        printf("\n");
    }
    facts();
    printf("RESULT %d of %d failed\n", failed, (int)(sizeof tests / sizeof tests[0]));
    return failed != 0;
}
