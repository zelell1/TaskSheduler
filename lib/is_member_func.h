#pragma once

template <typename T>
struct is_member_func {
    static constexpr bool value = false;
};

template <typename Type, typename Class, typename... Args>
struct is_member_func<Type (Class::*)(Args...)> {
    static constexpr bool value = true;
};

template <typename Type, typename Class, typename... Args>
struct is_member_func<Type (Class::*)(Args...) const> {
    static constexpr bool value = true;
};

template <typename T>
static constexpr bool is_member_func_t = is_member_func<T>::value;