#ifndef PIRU_HASH_HPP
#define PIRU_HASH_HPP

#include <concepts>
#include <cstdint>
#include <cstddef>

namespace piru {
    template<typename T>
    struct hash_provider {
        size_t Hash(const T& value) = delete; // By default, hashing is not supported for any type. Specialize this template for types that you want to be able to hash, such as String.
    };

    template<typename T>
    requires(std::is_integral_v<T>)
    struct hash_provider<T> {
        size_t Hash(const T& value) {
            return (size_t)value;
        }
    };
}

#endif //PIRU_HASH_HPP
