#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <string>
#include <vector>
#include <stdexcept>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
using namespace std;
using Obj = void*;
struct V2 {
    float x, y;
};
struct V3 {
    float x, y, z;
};
static FILE* logFile;
template <class... A> void trace(const char* format, A... args) {
    if (!logFile)
        return;
    fprintf(logFile, "%9llu ", GetTickCount64());
    fprintf(logFile, format, args...);
    fputc('\n', logFile);
    fflush(logFile);
}
// clang-format off
#define EXPORTS(X) \
    X(Obj,domain_get,()) \
    X(Obj,thread_current,()) \
    X(Obj,domain_assembly_open,(Obj,const char*)) \
    X(Obj,assembly_get_image,(Obj)) \
    X(Obj,class_from_name,(Obj,const char*,const char*)) \
    X(Obj,class_get_type,(Obj)) \
    X(Obj,type_get_object,(Obj)) \
    X(Obj,object_get_class,(Obj)) \
    X(const char*,class_get_name,(Obj)) \
    X(Obj,class_get_field_from_name,(Obj,const char*)) \
    X(void,field_get_value,(Obj,Obj,void*)) \
    X(Obj,class_get_method_from_name,(Obj,const char*,int)) \
    X(Obj,class_get_methods,(Obj,Obj*)) \
    X(bool,method_is_generic,(Obj)) \
    X(int,method_get_param_count,(Obj)) \
    X(const char*,method_get_name,(Obj)) \
    X(Obj,method_get_param,(Obj,int)) \
    X(Obj,class_from_type,(Obj)) \
    X(Obj,runtime_invoke,(Obj,Obj,Obj*,Obj*)) \
    X(Obj,object_unbox,(Obj)) \
    X(Obj,string_new,(const char*)) \
    X(wchar_t*,string_chars,(Obj)) \
    X(int,string_length,(Obj)) \
    X(uintptr_t,array_length,(Obj))
// clang-format on
#define DECLARE(r, n, a) static r(*n) a;
EXPORTS(DECLARE)
void bindAPI(HMODULE dll) {
#define BIND(r, n, a)                                                                                      \
    n = reinterpret_cast<decltype(n)>(GetProcAddress(dll, "il2cpp_" #n));                                  \
    if (!n)                                                                                                \
        throw runtime_error(#n);
    EXPORTS(BIND)
}
Obj need(Obj ptr, const char* name) {
    if (!ptr)
        throw runtime_error(name);
    return ptr;
}
Obj cls(const char* name, const char* module = "Assembly-CSharp") {
    Obj ass = need(domain_assembly_open(domain_get(), module), module);
    return need(class_from_name(assembly_get_image(ass), module[0] == 'U' ? "UnityEngine" : "", name),
                name);
}
Obj core(const char* name) {
    return cls(name, "UnityEngine.CoreModule");
}
const char* typeName(Obj o) {
    return o ? class_get_name(object_get_class(o)) : "null";
}
string str(Obj o) {
    if (!o)
        return {};
    auto p = string_chars(o);
    return string(p, p + string_length(o));
}
template <class T = Obj> T field(Obj o, const char* name) {
    Obj f = need(class_get_field_from_name(object_get_class(need(o, name)), name), name);
    T data{};
    field_get_value(o, f, &data);
    return data;
}
// Select by argument type where Unity has several overloads of the same arity.
Obj method(Obj c, const char* n, int count, const char* first = nullptr) {
    Obj m = class_get_method_from_name(c, n, count);
    if (first || (m && method_is_generic(m))) {
        Obj it = nullptr;
        while ((m = class_get_methods(c, &it))) {
            if (method_get_param_count(m) != count || strcmp(method_get_name(m), n) || method_is_generic(m))
                continue;
            if (!first || !strcmp(class_get_name(class_from_type(method_get_param(m, 0))), first))
                break;
        }
    }
    return need(m, n);
}
using Args = initializer_list<Obj>;
Obj invoke(Obj c, Obj o, const char* n, Args args = {}, const char* first = nullptr) {
    Obj m = method(c, n, (int)args.size(), first), exc = nullptr;
    Obj out = runtime_invoke(m, o, const_cast<Obj*>(args.begin()), &exc);
    if (exc)
        throw runtime_error(string(n) + " " + typeName(exc));
    return out;
}
Obj call(Obj o, const char* n, Args a = {}) {
    return invoke(object_get_class(need(o, n)), o, n, a);
}
template <class T> T unbox(Obj value) {
    T out;
    memcpy(&out, object_unbox(need(value, "null result")), sizeof(T));
    return out;
}
template <class T = bool> T get(Obj o, const char* name, Args a = {}) {
    return unbox<T>(call(o, name, a));
}
Obj findObject(const char* name) {
    Obj t = type_get_object(class_get_type(cls(name)));
    return invoke(core("Object"), nullptr, "FindObjectOfType", {t}, "Type");
}
Obj manager() {
    return findObject("ManagerContainer");
}
V3 position(Obj component) {
    return get<V3>(call(component, "get_transform"), "get_position");
}
string unityName(Obj o) {
    return o ? str(call(o, "get_name")) : "-";
}
