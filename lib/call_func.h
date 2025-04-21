#pragma once
#include "arg_handler.h"


template <typename Func>
decltype(auto) invoke(Func&& func) {
    return func();
}

template <typename Func, typename... Args>
decltype(auto) invoke(Func&& func, Args&&... args) {
    return std::forward<Func>(func)(std::forward<Args>(args)...);
}

template <typename Type, typename Class , typename... Args, typename Obj>
decltype(auto) invoke(Type (Class::*func)(Args...), Obj&& obj, Args&&... args) {
    return (std::forward<Obj>(obj).*func)(std::forward<Args>(args)...);
}

template <typename Type, typename Class , typename... Args, typename Obj>
decltype(auto) invoke(Type (Class::*func)(Args...) const, Obj&& obj, Args&&... args) {
    return (std::forward<Obj>(obj).*func)(std::forward<Args>(args)...);
}

template <typename Func, typename... Args, size_t... Ind>
decltype(auto) expand_tuple(Func&& func, arg_handler<Args...>& args, index_sequence<Ind...>) {
    return invoke(std::forward<Func>(func), get<Ind>(args)...);
}

template <typename Func, typename... Args>
decltype(auto) call(Func&& func, arg_handler<Args...>& args) {
    return expand_tuple(std::forward<Func>(func), args, make_index_sequence<sizeof...(Args)>{});
};

