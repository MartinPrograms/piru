#ifndef PCI_SUBSYSTEM_HPP
#define PCI_SUBSYSTEM_HPP

#include "subsystem.hpp"
#include "heap_allocator.hpp"
#include <cpp/list.hpp>

#include "cpp/fmt.hpp"

namespace piru::subsystems {
    struct pci {
        struct bdf {
            uint8_t bus; // 256
            uint8_t device; // 32
            uint8_t function; // 8

            bool operator==(const bdf& other) const {
                if (other.bus != this->bus ||
                    other.device != this->device ||
                    other.function != this->function)
                    return false;

                return true;
            }

            bool operator!=(const bdf& other) const {
                return !(*this == other);
            }

            [[nodiscard]] uint16_t Pack() const {
                uint16_t result = (bus & 0xFF);
                result = (result << 5) | (device & 0x1F);
                result = (result << 3) | (function & 0x07);
                return result;
            }

            static bdf Unpack(uint16_t packed) {
                auto function = (uint8_t)(packed & 0x07);
                auto device = (uint8_t)((packed >> 3) & 0x1F);
                auto bus = (uint8_t)((packed >> 8) & 0xFF);

                return {
                    bus,
                    device,
                    function
                };
            }

            void Hex(fmt::out_stream out) const {
                // PCI convention: bb:dd.f, zero padded
                if (bus < 16)
                    fmt::format(out, "0");
                fmt::format(out, "{}:", fmt::hex(bus));
                if (device < 16)
                    fmt::format(out, "0");
                fmt::format(out, "{}.", fmt::hex(device));
                fmt::format(out, "{}", fmt::hex(function));
            }
        };

        struct common_header {
            uint16_t vendorID;
            uint16_t deviceID;
            uint16_t command;
            uint16_t status;
            uint8_t revisionID;
            uint8_t progIF;
            uint8_t subclass;
            uint8_t classCode;
            uint8_t cacheLineSize;
            uint8_t latencyTimer;
            uint8_t headerType;
            uint8_t BIST;
        } PACKED;

        struct pci_function {
            bdf identity;
            common_header header;
        };

        using ForEachCB = bool(*)(const pci_function* function, void* userData);

        constexpr static const char* SUBSYSTEM_NAME = "pci";
        constexpr static bool IS_REQUIRED = true;
        constexpr static bool TEST_SUBSYSTEM = true;

        [[=subsystem_constructor_tag]] pci(heap_allocator& heap);
        Result Initialize();
        bool RunTests();

        [[nodiscard]] size_t Count() const;
        void ForEach(ForEachCB callback, void *data) const; // On callback true, stop iterating
        [[nodiscard]] const pci_function* Find(const bdf& identity) const;
        [[nodiscard]] const pci_function* Get(size_t index) const;

    private:
        heap_allocator& _heap; // unused, but list needs it
        threading::spinlock _lock;

        list<pci_function> _functions; // not added to after Initialize

        uint32_t ReadConfigLocked(const bdf &identity, uint8_t offset);
        uint32_t ReadConfig(const bdf &identity, uint8_t offset);

        common_header GetHeader(const bdf& identity);
        bool GetFunction(const bdf& identity, pci_function& out);
    };
}

namespace piru {
    template<>
    struct Formatter<subsystems::pci::bdf> {
        static void Format(fmt::out_stream out, const subsystems::pci::bdf& value) {
            value.Hex(out);
        }
    };

    template<>
    struct Formatter<subsystems::pci::pci_function> {
        static void Format(fmt::out_stream out, const subsystems::pci::pci_function& value) {
            fmt::format(out, "{} vendor={} device={}",
                        value.identity,
                        fmt::hex(value.header.vendorID),
                        fmt::hex(value.header.deviceID));
        }
    };
}

#endif // PCI_SUBSYSTEM_HPP