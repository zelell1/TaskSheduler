#pragma once

#include "arg_handler.h"
#include "is_member_func.h"

template <typename Type, typename Class, typename Obj, typename... Args>
decltype(auto) my_invoke(Type Class::*func, Obj&& obj, Args&&... args) requires is_member_func_t<decltype(func)> {
    return (std::forward<Obj>(obj).*func)(std::forward<Args>(args)...);
}

template <typename Type, typename Class, typename Obj, typename... Args>
decltype(auto) my_invoke(Type Class::*func, Obj* obj, Args&&... args) requires is_member_func_t<decltype(func)> {
    return (obj->*func)(std::forward<Args>(args)...);
}

template <typename Type, typename Class, typename Obj>
decltype(auto) my_invoke(Type Class::*func, Obj&& obj) requires (!is_member_func_t<decltype(func)>) {
    return std::forward<Obj>(obj).*func;
}

template <typename Type, typename Class, typename Obj>
decltype(auto) my_invoke(Type Class::*func, Obj* obj) requires (!is_member_func_t<decltype(func)>) {
    return obj->*func;
}

template <typename Func, typename... Args>
decltype(auto) my_invoke(Func&& func, Args&&... args) {
    return std::forward<Func>(func)(std::forward<Args>(args)...);
}
template <typename Func>
decltype(auto) my_invoke(Func&& func) {
    return std::forward<Func>(func)();
}

template <typename Func, typename... Args, size_t... Ind>
decltype(auto) expand_tuple(Func&& func, arg_handler<Args...>& args, index_sequence<Ind...>) {
    return my_invoke(std::forward<Func>(func), get<Ind>(args)...);
}

template <typename Func, typename... Args>
decltype(auto) call(Func&& func, arg_handler<Args...>& args) {
    return expand_tuple(std::forward<Func>(func), args, make_index_sequence<sizeof...(Args)>{});
};

