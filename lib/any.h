#pragma once

#include <memory>
#include <remove_const.h>
#include <remove_ref.h>

class any {
private:

    class IStorage {
    public:
        virtual ~IStorage() = default;
        virtual std::unique_ptr<IStorage> GetCopy() const = 0;
    };

    template <typename T>
    class Storage : public IStorage {
    public:
        Storage(const T& value) : value(value) {};
        Storage(T&& value) : value(std::move(value)) {};

        std::unique_ptr<IStorage> GetCopy() const override {
            return std::make_unique<Storage<T>>(value);
        }

        T value;
    };

    std::unique_ptr<IStorage> ptr_;

    template <typename T>
    friend T any_cast(any& operand);

    template <typename T>
    friend T any_cast(const any& operand);

    template <typename T>
    friend T any_cast(any&& operand);

public:
    template<typename T>
    any(const T& value) : ptr_(std::make_unique<Storage<T>>(value)) {};
    
    any(const any& other) : ptr_(other.ptr_ ? other.ptr_->GetCopy() : nullptr) {};

    any(any&& other) noexcept = default;

    any& operator=(const any& other) {
        if (this != &other) {
            ptr_ = other.ptr_ ? other.ptr_->GetCopy() : nullptr;
        }
        return *this;
    }

    any& operator=(any&& other) noexcept = default;

    ~any() = default;
    
};

template <typename T>
T any_cast(any& operand) {
    using clear_value_type = remove_const_t<remove_ref_t<T>>;
    if (!operand.ptr_) {
        throw;
    }
    auto* ptr = dynamic_cast<any::Storage<clear_value_type>*>(operand.ptr_.get());
    if (!ptr) {
        throw;
    }
    return static_cast<T>(ptr->value);
}

template <typename T>
T any_cast(const any& operand) {
    using clear_value_type = remove_const_t<remove_ref_t<T>>;
    if (!operand.ptr_) {
        throw std::bad_cast();;
    }
    auto* ptr = dynamic_cast<any::Storage<clear_value_type>*>(operand.ptr_.get());
    if (!ptr) {
        throw std::bad_cast();;
    }
    return static_cast<T>(ptr->value);
}

template <typename T>
T any_cast(any&& operand) {
    using clear_value_type = remove_const_t<remove_ref_t<T>>;
    if (!operand.ptr_) {
        throw std::bad_cast();
    }
    auto* ptr = dynamic_cast<any::Storage<clear_value_type>*>(operand.ptr_.get());
    if (!ptr) {
        throw std::bad_cast();
    }
    return static_cast<T>(ptr->value);
}


