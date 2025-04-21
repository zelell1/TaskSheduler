#pragma once

#include <memory>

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
        T value;
        Storage(const T& value) : value(value) {};
        Storage(T&& value) : value(std::move(value)) {};

        std::unique_ptr<IStorage> GetCopy() const override {
            return std::make_unique<Storage<T>>(value);
        }
    };

    std::unique_ptr<IStorage> ptr_;

    template <typename T>
    friend T any_cast(any& operand);

public:
    template<typename T>
    any(const T& value) : ptr_(std::make_unique<Storage<T>>(value)) {};
    
    any(const any& other) : ptr_(other.ptr_->GetCopy()) {};

    ~any() = default;
    
};

template <typename T>
T any_cast(any& operand) {
    if (!operand.ptr_) {
        throw;
    }
    auto* ptr = dynamic_cast<any::Storage<T>*>(operand.ptr_.get());
    if (!ptr) {
        throw;
    }
    return ptr->value;
}