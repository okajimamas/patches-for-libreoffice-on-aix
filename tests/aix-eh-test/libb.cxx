/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 * The declarations of exceptions and type information follow share.hxx in the UNO bridges of
 * LibreOffice.
 *
 * This file incorporates work covered by the following license notice:
 *
 *   Licensed to the Apache Software Foundation (ASF) under one or more
 *   contributor license agreements. See the NOTICE file distributed
 *   with this work for additional information regarding copyright
 *   ownership. The ASF licenses this file to you under the Apache
 *   License, Version 2.0 (the "License"); you may not use this file
 *   except in compliance with the License. You may obtain a copy of
 *   the License at http://www.apache.org/licenses/LICENSE-2.0 .
 */

#include "common.hxx"
#include <cxxabi.h>
#include <new>
#include <stdexcept>
#include <unwind.h>

#ifdef _LIBCPPABI_VERSION
// cxxabi.h does not define any of this; LibreOffice declares it by itself in the same way.
// Layout of libc++abi's __cxa_exception (64 bit, LLVM 10 and later), as the UNO bridge has to
// know it.
struct CxaException
{
    void* reserve;
    std::size_t referenceCount;
    std::type_info* exceptionType;
    void (*exceptionDestructor)(void*);
    void (*unexpectedHandler)();
    std::terminate_handler terminateHandler;
    CxaException* nextException;
    int handlerCount;
    int handlerSwitchValue;
    unsigned char const* actionRecord;
    unsigned char const* languageSpecificData;
    void* catchTemp;
    void* adjustedPtr;
    _Unwind_Exception unwindHeader;
};
namespace __cxxabiv1
{
class DLLPUBLIC __class_type_info : public std::type_info
{
public:
    explicit __class_type_info(char const* n) : type_info(n) {}
    ~__class_type_info() override;
};
class DLLPUBLIC __si_class_type_info : public __class_type_info
{
public:
    __class_type_info const* __base_type;
    __si_class_type_info(char const* n, __class_type_info const* b)
        : __class_type_info(n), __base_type(b) {}
    ~__si_class_type_info() override;
};
extern "C" void* __cxa_get_globals() noexcept;
}
#else // libstdc++, only so that the test itself can be tried on Linux
struct CxaException
{
    std::type_info* exceptionType;
    void (*exceptionDestructor)(void*);
    void (*unexpectedHandler)();
    std::terminate_handler terminateHandler;
    CxaException* nextException;
    int handlerCount;
    int handlerSwitchValue;
    unsigned char const* actionRecord;
    unsigned char const* languageSpecificData;
    void* catchTemp;
    void* adjustedPtr;
    _Unwind_Exception unwindHeader;
};
#endif

namespace
{
struct Impl : XInterface, XExtra
{
    int id() override { return 2; }
    int extra() override { return 202; }
};
void destroy(void* p) { static_cast<uno::RuntimeException*>(p)->~RuntimeException(); }
}

extern "C" {
DLLPUBLIC void b_throw_runtime(int code) { throw uno::RuntimeException("from libb", code); }
DLLPUBLIC void b_throw_std() { throw std::out_of_range("from libb"); }
DLLPUBLIC void b_call(Callback cb, void* arg, int* guards)
{
    Guard g1(guards);
    a_call(cb, arg, guards); // main -> libb -> liba -> main
}
DLLPUBLIC int b_catch_runtime(Callback cb, void* arg)
{
    try { cb(arg); }
    catch (uno::RuntimeException const& e) { return e.Code; }
    catch (...) { return -2; }
    return -1;
}
DLLPUBLIC XInterface* b_create() { return new Impl; }
DLLPUBLIC std::type_info const* b_typeid_runtime() { return &typeid(uno::RuntimeException); }

// What the UNO bridge does in raiseException(): type info made at run time, thrown by hand.
DLLPUBLIC void b_throw_synthetic(int code)
{
    static auto* base = new __cxxabiv1::__class_type_info("N3com3sun4star3uno9ExceptionE");
    static auto* rtti = new __cxxabiv1::__si_class_type_info(
        "N3com3sun4star3uno16RuntimeExceptionE", base);
    void* mem = __cxxabiv1::__cxa_allocate_exception(sizeof(uno::RuntimeException));
    new (mem) uno::RuntimeException("synthetic", code);
    __cxxabiv1::__cxa_throw(mem, rtti, destroy);
}

// What the bridge does in fillUnoException(): called inside a catch block.
DLLPUBLIC void* b_adjusted_ptr()
{
    auto* head = *reinterpret_cast<CxaException**>(__cxxabiv1::__cxa_get_globals());
    return head ? head->adjustedPtr : nullptr;
}
}
