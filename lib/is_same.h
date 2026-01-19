#pragma once

template <class T, class U>
struct is_same
{
    static constexpr bool value = false; 
};

template <class T>
struct is_same<T, T>
{
    static constexpr bool value = true; 
};

template<class T, class U>
constexpr bool is_same_v = is_same<T, U>::value;