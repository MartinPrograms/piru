#ifndef PIRU_OPTIONAL_HPP
#define PIRU_OPTIONAL_HPP

#include <utility>

namespace piru {
    template<typename T>
    class optional {
    public:
        optional() : _hasValue(false) {}
        optional(const T& value) : _hasValue(true), _value(value) {}
        optional(T&& value) : _hasValue(true), _value(std::move(value)) {}

        [[nodiscard]] bool HasValue() const {
            return _hasValue;
        }

        [[nodiscard]] const T* Value() {
            if (_hasValue)
                return &_value;

            return nullptr;
        }

        [[nodiscard]] T& ValueOr(T initializer) {
            if (_hasValue) {
                return _value;
            }
            _value = initializer;
            _hasValue = true;
            return _value;
        }

        void Reset() {
            _hasValue = false;
            _value = T(); // Reset the value to its default state
        }

    private:
        bool _hasValue;
        T _value;
    };
}

#endif //PIRU_OPTIONAL_HPP
