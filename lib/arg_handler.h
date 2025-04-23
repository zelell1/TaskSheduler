#pragma once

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
    template<class OHead, class... OTail>
    arg_handler(OHead&& head, OTail&&... tail) : head_(std::forward<OHead>(head)), tail_(std::forward<OTail>(tail)...) {};

    arg_handler(arg_handler const&) = default;
    arg_handler(arg_handler&&) noexcept = default;
    arg_handler& operator=(arg_handler const&) = default;
    arg_handler& operator=(arg_handler&&) noexcept = default;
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

