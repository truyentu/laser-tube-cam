#pragma once

#include <variant>
#include <utility>

namespace ltc {

template<typename T, typename E>
class Result {
    std::variant<T, E> data_;

    explicit Result(std::variant<T, E> d) : data_(std::move(d)) {}

public:
    static Result ok(T value) {
        return Result{std::variant<T, E>{std::in_place_index<0>, std::move(value)}};
    }

    static Result err(E error) {
        return Result{std::variant<T, E>{std::in_place_index<1>, std::move(error)}};
    }

    bool isOk() const { return data_.index() == 0; }
    bool isErr() const { return data_.index() == 1; }

    const T& value() const { return std::get<0>(data_); }
    const E& error() const { return std::get<1>(data_); }

    T&& takeValue() { return std::get<0>(std::move(data_)); }
    E&& takeError() { return std::get<1>(std::move(data_)); }
};

} // namespace ltc
