#ifndef PIRU_STRING_VIEW_HPP
#define PIRU_STRING_VIEW_HPP

#include <cstddef>
#include <cstdint>
#include "hash.hpp"
#include "math.hpp"

namespace piru {
    class string_view {
    private:
        const char *_data{};
        size_t _size{};

        static constexpr size_t StringLength(const char* str) {
            size_t len = 0;
            while (str[len] != '\0') {
                len++;
            }
            return len;
        }

        static constexpr int StringCompare(const char *a, const char *b, size_t count) {
            for (size_t i = 0; i < count; ++i) {
                if (a[i] < b[i]) {
                    return -1;
                }
                if (a[i] > b[i]) {
                    return 1;
                }
            }

            return 0;
        }

    public:
        static constexpr size_t npos = static_cast<size_t>(-1);

        constexpr string_view() noexcept : _data(""), _size(0) {}
        constexpr string_view(const char* str) : _data(str), _size(str ? StringLength(str) : 0) {}
        constexpr string_view(const char* str, size_t size) : _data(str), _size(size) {}

        [[nodiscard]] constexpr const char *Data() const noexcept {
            return _data;
        }

        [[nodiscard]] constexpr size_t Size() const noexcept {
            return _size;
        }

        constexpr bool operator==(const string_view &other) const noexcept {
            if (_size != other._size) {
                return false;
            }

            return StringCompare(_data, other._data, _size) == 0;
        }

        constexpr bool operator!=(const string_view &other) const noexcept {
            return !(*this == other);
        }

        [[nodiscard]] constexpr int Compare(const string_view& other) const noexcept {
            return StringCompare(_data, other._data, piru::math::Min(_size, other._size));
        }

        [[nodiscard]] constexpr string_view Substring(size_t start, size_t length) const noexcept {
            if (start >= _size)
                return {_data + _size, 0};

            return {_data + start, piru::math::Min(length, _size - start)};
        }

        [[nodiscard]] constexpr string_view Substring(size_t start) const noexcept {
            return Substring(start, _size - start);
        }

        [[nodiscard]] constexpr size_t CountOf(const string_view& needle) const noexcept {
            if (needle._size > _size)
                return 0;

            size_t count = 0;
            for (size_t i = 0; i <= _size - needle._size; ++i) {
                if (Substring(i, needle._size) == needle) {
                    count++;
                }
            }
            return count;
        }

        [[nodiscard]] constexpr size_t IndexOf(const string_view& needle) const noexcept {
            if (needle._size > _size)
                return 0;

            for (size_t i = 0; i <= _size - needle._size; ++i) {
                if (Substring(i, needle._size) == needle) {
                    return i;
                }
            }

            return npos;
        }

        [[nodiscard]] constexpr size_t LastIndexOf(const string_view& needle) const noexcept {
            if (needle._size > _size)
                return 0;

            for (int64_t i = _size - needle._size; i >= 0; i--) {
                if (Substring(i, needle._size) == needle) {
                    return i;
                }
            }

            return npos;
        }

        [[nodiscard]] constexpr bool StartsWith(string_view needle) const noexcept {
            if (needle._size > _size)
                return false;
            if (this->Substring(0, needle._size) != needle)
                return false;
            return true;
        }

        [[nodiscard]] constexpr bool EndsWith(string_view needle) const noexcept {
            if (needle._size > _size)
                return false;

            if (this->Substring(_size - needle._size, needle._size) != needle)
                return false;

            return true;
        }

        [[nodiscard]] constexpr bool Any(bool(*predicate)(char c)) {
            for (size_t i = 0; i < _size; i++) {
                if (predicate(_data[i]))
                    return true;
            }

            return false;
        }
    };

    template<size_t N>
    struct fixed_string {
        char data[N]{};

        consteval fixed_string(const char (&s)[N]) {
            for (size_t i = 0; i < N; ++i) data[i] = s[i];
        }

        constexpr operator piru::string_view() const {
            return {data, N - 1};
        }
    };

    template<>
    struct hash_provider<string_view> {
        size_t Hash(const string_view& str) const {
            size_t hash = 2166136261u;
            for (size_t i = 0; i < str.Size(); i++) {
                hash ^= static_cast<size_t>(str.Data()[i]);
                hash *= 16777619u;
            }
            return hash;
        }
    };
}
#endif //PIRU_STRING_VIEW_HPP
