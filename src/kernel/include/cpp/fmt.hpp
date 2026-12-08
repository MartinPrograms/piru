#ifndef PIRU_FMT_HPP
#define PIRU_FMT_HPP

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include "reflection.hpp"
#include <freestanding_reflection/fs_meta.h>

#include "stream.hpp"

namespace piru {
    template<typename T>
    struct Formatter;

    namespace detail {
        template <typename T, template <typename...> class Template>
        struct is_specialization_of : std::false_type {};

        template <template <typename...> class Template, typename... Args>
        struct is_specialization_of<Template<Args...>, Template> : std::true_type {};

        template <typename T, template <typename...> class Template>
        concept SpecializationOf = /* value is not a fmt:: wrapper */
            is_specialization_of<std::remove_cvref_t<T>, Template>::value;

        template <typename E>
        concept Bitmask = /* Enum passed in is NOT a bitmask, make sure each bit in this enum is unique */
             reflection::EnumeratorPowersOfTwo<E>();
    }

    class fmt {
    public:
        using out_stream = stream::ostream<char>;

    private:
        static void writeString(out_stream out, string_view value);
        static void writeChar(out_stream out, char value);
        static void writeBool(out_stream out, bool value);
        static void writeInt(out_stream out, uint64_t value, uint64_t base, bool capitals);
        static void writePointer(out_stream out, const void* value);
        static void writeDouble(out_stream out, double value);

        template<std::meta::info Info>
        constexpr static void writeNamespaceImpl(out_stream out) {
            if constexpr (std::meta::has_identifier(Info)){
                if constexpr (std::meta::has_parent(Info)) {
                    constexpr auto parent = std::meta::parent_of(Info);

                    // Stop recursion at the global namespace
                    if constexpr (std::meta::has_identifier(parent)) {
                        writeNamespaceImpl<parent>(out);
                        writeString(out, "::");
                    }
                }

                constexpr auto name = std::meta::identifier_of(Info);
                writeString(out, string_view(name.data(), name.size()));
            }
        }

        template<typename T>
        constexpr static void writeNamespace(out_stream out) {
            if constexpr (std::meta::has_parent(^^T) && std::meta::has_identifier(std::meta::parent_of(^^T))) {
                writeNamespaceImpl<std::meta::parent_of(^^T)>(out);
                writeString(out, "::");
            }
        }

        template<typename T>
        static void writeAggregate(out_stream out, const T& value) {
            writeString(out, reflection::NameOf<T>());
            writeString(out, " { ");
            [[maybe_unused]] bool first = true;
            template for (constexpr auto member : std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()))) {
                if (!first) writeString(out, ", ");
                first = false;
                constexpr auto name = std::meta::identifier_of(member);
                writeString(out, string_view(name.data(), name.size()));
                writeString(out, ": ");
                writeArg(out, value.[:member:]);
            }
            writeString(out, " }");
        }

        template<typename T>
        static void writeClassMembers(out_stream out, const T& value, bool& first) {
            template for (constexpr auto base : std::define_static_array(std::meta::bases_of(^^T, std::meta::access_context::unchecked()))) {
                using BaseType = [:std::meta::type_of(base):];
                writeClassMembers<BaseType>(out, value, first);
            }

            template for (constexpr auto member : std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::unchecked()))) {
                if (!first) writeString(out, ", ");
                first = false;

                constexpr auto name = std::meta::identifier_of(member);
                writeString(out, string_view(name.data(), name.size()));
                writeString(out, ": ");
                writeArg(out, value.[:member:]);
            }
        }

        template<typename T>
        static void writeClass(out_stream out, const T& value) {
            writeString(out, reflection::NameOf<T>());
            writeString(out, " { ");
            [[maybe_unused]] bool first = true;
            writeClassMembers<T>(out, value, first);
            writeString(out, " }");
        }

        // Fallback for non primitives
        template<typename T>
        static void writeType(out_stream out, const T& value) {
            writeNamespace<T>(out);
            if constexpr (std::is_aggregate_v<T>) {
                writeAggregate(out, value);
            } else if constexpr (std::is_class_v<T>) {
                writeClass(out, value);
            } else if constexpr (std::is_enum_v<T> && !std::is_aggregate_v<T>) {
                writeString(out, reflection::NameOf<T>());
                writeString(out, "::");
                writeString(out, reflection::EnumeratorName(value));
            }  else {
                writeString(out, reflection::NameOf<T>());
            }
        }

        template <typename T>
        static void writeArg(out_stream out, T&& value) {
            using U = std::remove_cvref_t<T>;

            if constexpr (requires { Formatter<U>::Format(out, value); }) {
                Formatter<U>::Format(out, value);
            } else {
                writeType(out, value);
            }
        }

        template<typename T, typename... Rest>
        static void formatImpl(out_stream out, string_view fmt, T&& first, Rest&&... rest) {
            size_t i = 0;
            while (i < fmt.Size()) {
                if (fmt.Data()[i] == '{' && i + 1 < fmt.Size() && fmt.Data()[i + 1] == '}') {
                    writeArg(out, std::forward<T>(first));
                    formatImpl(out, string_view(fmt.Data() + i + 2, fmt.Size() - i - 2), std::forward<Rest>(rest)...);
                    return;
                }

                // Check for {{}}
                if (fmt.Data()[i] == '{' && i + 1 < fmt.Size() && fmt.Data()[i + 1] == '{') {
                    writeChar(out, '{');
                    i += 2;
                    continue;
                }

                if (fmt.Data()[i] == '}' && i + 1 < fmt.Size() && fmt.Data()[i + 1] == '}') {
                    writeChar(out, '}');
                    i += 2;
                    continue;
                }

                out(&fmt.Data()[i], 1);
                ++i;
            }
        }

        static void formatImpl(out_stream out, string_view fmt) {
            size_t i = 0;
            while (i < fmt.Size()) {
                if (fmt.Data()[i] == '{' && i + 1 < fmt.Size() && fmt.Data()[i + 1] == '{') {
                    writeChar(out, '{');
                    i += 2;
                    continue;
                }

                if (fmt.Data()[i] == '}' && i + 1 < fmt.Size() && fmt.Data()[i + 1] == '}') {
                    writeChar(out, '}');
                    i += 2;
                    continue;
                }

                out(&fmt.Data()[i], 1);
                ++i;
            }
        }

        template<typename T>
        friend struct Formatter; // wanted to have Formatter<T> in this class, but thats not legal, so i have to friend it for write* access.

    public:
        template<typename... Args>
        static constexpr bool verifyFormatString(string_view fmt, Args&&... args) {
            size_t count = 0;

            for (size_t i = 0; i < fmt.Size(); ++i) {
                if (fmt.Data()[i] == '{') {
                    if (i + 1 >= fmt.Size()) return false;
                    if (fmt.Data()[i + 1] == '{') { ++i; continue; }
                    if (fmt.Data()[i + 1] != '}') return false;
                    ++count;
                    ++i;
                } else if (fmt.Data()[i] == '}') {
                    if (i + 1 >= fmt.Size() || fmt.Data()[i + 1] != '}') return false;
                    ++i;
                }
            }

            return count == sizeof...(Args);
        }

        template<typename... Args>
        static void format(out_stream out, string_view fmt, Args&&... args) {
            if (verifyFormatString(fmt, std::forward<Args>(args)...))
                formatImpl(out, fmt, std::forward<Args>(args)...);
            else
                writeString(out, "<INVALID FORMAT SPECIFIER>");
        }

        // format specifiers
        template<typename T>
        requires(std::is_integral_v<T>)
        struct hex {
            T value;
            bool capitals = false;
            using value_type = T;
        };

        template<typename T>
        struct hexdump {
            T* values;
            size_t count; // N * T, not N bytes
            bool capitals = false;
            using value_type = T;
        };

        template<typename T>
        requires(std::is_integral_v<T>)
        struct binary {
            T value;
        };

        template<typename T>
        requires(std::is_integral_v<T>)
        struct octal {
            T value;
        };

        struct quoted {
            string_view value;
            bool include_quotes = true;
        };

        template<typename T>
        requires(std::is_integral_v<T>)
        struct size {
            T value;
        };

        template<detail::Bitmask T>
        struct flags {
            T value;
            using value_type = T;
        };
    };



    // basic types

    template<>
    struct Formatter<bool> {
        static void Format(fmt::out_stream out, const bool& value) {
            fmt::writeBool(out, value);
        }
    };

    template<>
    struct Formatter<char> {
        static void Format(fmt::out_stream out, const char& value) {
            fmt::writeChar(out, value);
        }
    };

    template<>
    struct Formatter<string_view> {
        static void Format(fmt::out_stream out, const string_view& value) {
            fmt::writeString(out, value);
        }
    };

    template<typename T>
    requires (std::is_array_v<std::remove_cvref_t<T>> && std::is_same_v<std::remove_cv_t<std::remove_extent_t<std::remove_reference_t<T>>>, char>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& value) {
            constexpr size_t extent = sizeof(value);
            size_t len = 0;
            while (len < extent && value[len] != '\0') ++len;
            fmt::writeString(out, {value, len});
        }
    };

    template<typename T>
    requires(std::is_integral_v<T> && !std::is_signed_v<T>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& value) {
            fmt::writeInt(out, value, 10, false);
        }
    };

    template<typename T>
    requires(std::is_integral_v<T> && std::is_signed_v<T>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& value) {
            if (value < 0) {
                fmt::writeChar(out, '-');
                fmt::writeInt(out, (uint64_t)(-(uint64_t)value), 10, false);
            } else {
                fmt::writeInt(out, (uint64_t)value, 10, false);
            }
        }
    };

    template<typename T>
    requires(std::is_floating_point_v<T>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& value) {
            fmt::writeDouble(out, static_cast<double>(value));
        }
    };

    template<typename T>
    requires(std::is_pointer_v<T>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& value) {
            fmt::writePointer(out, value);
        }
    };

    template<typename T>
    requires (detail::SpecializationOf<T, fmt::hex> && std::is_unsigned_v<typename T::value_type>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& hex) {
            fmt::writeInt(out, hex.value, 16, hex.capitals);
        }
    };

    template<typename T>
    requires (detail::SpecializationOf<T, fmt::hex> && std::is_signed_v<typename T::value_type>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& hex) {
            if (hex.value < 0) {
                fmt::writeChar(out, '-');
                fmt::writeInt(out, (uint64_t)(-(uint64_t)hex.value), 16, hex.capitals);
            } else {
                fmt::writeInt(out, (uint64_t)hex.value, 16, hex.capitals);
            }
        }
    };

    template<typename T>
    requires(detail::SpecializationOf<T, fmt::hexdump>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& hexdump) {
            using U = T::value_type;

            const uint8_t* src = (uint8_t*)(void*)hexdump.values;
            size_t bytes = sizeof(U) * hexdump.count;

            for (size_t i = 0; i < bytes; i++) {
                if (i != 0)
                    fmt::writeChar(out, ' ');
                if (*(src + i) < 16)
                    fmt::writeChar(out, '0');
                fmt::writeInt(out, (uint64_t)*(src + i), 16, hexdump.capitals);
            }
        }
    };

    template<typename T>
    requires (detail::SpecializationOf<T, fmt::binary>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& binary) {
            fmt::writeInt(out, (uint64_t)binary.value, 2, false);
        }
    };

    template<typename T>
    requires (detail::SpecializationOf<T, fmt::octal>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& octal) {
            fmt::writeInt(out, (uint64_t)octal.value, 8, false);
        }
    };

    template<>
    struct Formatter<fmt::quoted> {
        static void Format(fmt::out_stream out, const fmt::quoted& quoted) {
            if (quoted.include_quotes)
                fmt::writeChar(out, '\"');

            for (size_t i = 0; i < quoted.value.Size(); i++) {
                unsigned char c = quoted.value.Data()[i];
                if (c >= 32 && c < 128 && c != '\\' && c != '\"')
                    fmt::writeChar(out, c);
                else if (c == '\0')
                    fmt::writeString(out, "\\0");
                else if (c == '\n')
                    fmt::writeString(out, "\\n");
                else if (c == '\r')
                    fmt::writeString(out, "\\r");
                else if (c == '\\')
                    fmt::writeString(out, "\\\\");
                else if (c == '\t')
                    fmt::writeString(out, "\\t");
                else if (c == '\"')
                    fmt::writeString(out, "\\\"");
                else {
                    fmt::writeString(out, "\\x");
                    fmt::writeChar(out, "0123456789abcdef"[c >> 4]);
                    fmt::writeChar(out, "0123456789abcdef"[c & 15]);
                }
            }

            if (quoted.include_quotes)
                fmt::writeChar(out, '\"');
        }
    };

    template<typename T>
    requires(detail::SpecializationOf<T, fmt::size>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& size) {
            auto val = (uint64_t)size.value;
            if (size.value < 0) {
                val = -(uint64_t)size.value;
                fmt::writeChar(out, '-');
            }

            static const char* units[] = {"B", "KiB", "MiB", "GiB", "TiB"};

            uint64_t v = val;
            size_t cls = 0;
            uint64_t rem = 0;
            while (v >= 1024 && cls < 4) { rem = v % 1024; v /= 1024; ++cls; }

            if (val < 1024) {
                fmt::writeInt(out, val, 10, false);
                fmt::writeChar(out, ' ');
                fmt::writeChar(out, 'B');
            } else {
                auto sv = (string_view)units[cls];
                fmt::writeInt(out, v, 10, false);
                fmt::writeChar(out, '.');
                fmt::writeInt(out, (rem % 1024) * 10 / 1024, 10, false);
                fmt::writeChar(out, ' ');
                fmt::writeString(out, sv);
            }
        }
    };

    template<typename T>
    requires(detail::SpecializationOf<T, fmt::flags>)
    struct Formatter<T> {
        static void Format(fmt::out_stream out, const T& flags) {
            using U = T::value_type;

            bool first = true;
            uint64_t raw = (uint64_t)flags.value;
            uint64_t left = raw;
            for (auto& e : reflection::Entries<U>()) {
                uint64_t bit = (uint64_t)e.val;
                if (bit && (raw & bit) == bit) {
                    if (!first)
                        fmt::writeString(out, " | ");
                    fmt::writeString(out, e.name);
                    first = false;
                    left &= ~bit;
                }
            }

            if (left) {
                if (!first) {
                    fmt::writeString(out, " | ");
                }

                fmt::writeString(out, "<0x");
                fmt::writeInt(out, left, 16, false);
                fmt::writeChar(out, '>');
                first = false;
            }

            if (first && !raw)
                fmt::writeString(out, "<none>");
        }
    };
}

#endif //PIRU_FMT_HPP
