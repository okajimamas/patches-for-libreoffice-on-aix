// LibreOffice on AIX, stage 1: C++ exceptions, RTTI and dlopen across shared libraries.
#pragma once
#include <exception>
#include <string>
#include <typeinfo>

// Same scheme as LibreOffice (include/sal/types.h): exported, or exported type info.
#define DLLPUBLIC __attribute__((visibility("default")))

// Like UNO exceptions (cppumaker output): everything inline, no key function, so every
// library gets its own copy of the type info.
namespace com::sun::star::uno
{
struct DLLPUBLIC Exception
{
    std::string Message;
    void* Context = nullptr;
    Exception() = default;
    explicit Exception(std::string m) : Message(std::move(m)) {}
    Exception(Exception const&) = default;
    ~Exception() {}
};
struct DLLPUBLIC RuntimeException : Exception
{
    int Code = 0;
    RuntimeException() = default;
    RuntimeException(std::string m, int c) : Exception(std::move(m)), Code(c) {}
    ~RuntimeException() {}
};
}
namespace uno = com::sun::star::uno;

// Has a key function (what()), defined only in liba.
struct DLLPUBLIC KeyedError : std::exception
{
    int value;
    explicit KeyedError(int v) : value(v) {}
    char const* what() const noexcept override;
};

// Second base at a non-zero offset: the catch must adjust the pointer.
struct DLLPUBLIC Left { virtual ~Left() {} long l = 11; };
struct DLLPUBLIC Right { virtual ~Right() {} long r = 22; };
struct DLLPUBLIC Both : Left, Right { long b = 33; };

// Interfaces implemented in one library and queried in another (dynamic_cast).
struct DLLPUBLIC XInterface { virtual ~XInterface() {} virtual int id() = 0; };
struct DLLPUBLIC XExtra { virtual ~XExtra() {} virtual int extra() = 0; };

// Counts destructor runs during unwinding; the counter belongs to the caller.
struct Guard
{
    int* n;
    explicit Guard(int* p) : n(p) {}
    ~Guard() { ++*n; }
};

using Callback = void (*)(void*);

// liba: linked at build time
DLLPUBLIC void a_throw_runtime(int code);
DLLPUBLIC void a_throw_keyed(int v);
DLLPUBLIC void a_throw_both();
DLLPUBLIC void a_call(Callback cb, void* arg, int* guards);
DLLPUBLIC int a_catch_runtime(Callback cb, void* arg);
DLLPUBLIC XInterface* a_create();
DLLPUBLIC std::type_info const& a_typeid_runtime();

// libb: loaded with dlopen, reached only through these C names
extern "C" {
typedef void b_throw_runtime_t(int);
typedef void b_throw_std_t();
typedef void b_call_t(Callback, void*, int*);
typedef int b_catch_runtime_t(Callback, void*);
typedef XInterface* b_create_t();
typedef std::type_info const* b_typeid_runtime_t();
typedef void b_throw_synthetic_t(int);
typedef void* b_adjusted_ptr_t();
}
