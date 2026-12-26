#include "common.hxx"

char const* KeyedError::what() const noexcept { return "KeyedError"; }

void a_throw_runtime(int code) { throw uno::RuntimeException("from liba", code); }
void a_throw_keyed(int v) { throw KeyedError(v); }
void a_throw_both() { throw Both(); }

void a_call(Callback cb, void* arg, int* guards)
{
    Guard g1(guards);
    Guard g2(guards);
    cb(arg);
}

int a_catch_runtime(Callback cb, void* arg)
{
    try { cb(arg); }
    catch (uno::RuntimeException const& e) { return e.Code; }
    catch (...) { return -2; }
    return -1;
}

namespace
{
struct Impl : XInterface, XExtra
{
    int id() override { return 1; }
    int extra() override { return 101; }
};
}
XInterface* a_create() { return new Impl; }
std::type_info const& a_typeid_runtime() { return typeid(uno::RuntimeException); }
