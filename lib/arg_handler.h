#pragma once

#include <cstddef>

template <size_t... Ind>
struct index_sequence {};

template <size_t N, size_t... Ind>
struct make_index_sequence_helper {
    using type = typename make_index_sequence_helper<N - 1, N - 1, Ind...>::type;
};

template <size_t... Ind>
struct make_index_sequence_helper<0, Ind...> {
    using type = index_sequence<Ind...>;
};

template <size_t N>
using make_index_sequence = typename make_index_sequence_helper<N>::type;

template <typename... Tail>
struct arg_handler;

template <typename Head, typename... Tail>
class arg_handler<Head, Tail...> {
private:
    Head head_;
    arg_handler<Tail...> tail_;

    template <size_t N,  typename... Types>
    friend decltype(auto) get(arg_handler<Types...>&);

public:
    arg_handler(const Head& head, const Tail&... tail) : head_(head), tail_(tail...) {}

    arg_handler(Head&& head, Tail&&... tail) : head_(std::forward<Head>(head)), tail_(std::forward<Tail>(tail)...) {}
};

template <>
struct arg_handler<> {
    arg_handler() = default;
};

template <size_t N,  typename... Types>
decltype(auto) get(arg_handler<Types...>& tup) {
    if constexpr (N == 0) {
        return tup.head_;
    } else {
        return get<N-1>(tup.tail_);
    }
}

