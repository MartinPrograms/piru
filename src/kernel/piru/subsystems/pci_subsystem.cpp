#include "pci_subsystem.hpp"

#include "logging.hpp"
#include "io/port.hpp"

namespace piru::subsystems {    
    pci::pci(heap_allocator & heap) : _heap(heap)
    {
    }

    Result pci::Initialize()
    {
        auto scanDevice = [&](uint8_t bus, uint8_t device) {
            for (size_t i = 0; i < 8; i++) {
                pci_function func{};
                if (GetFunction({bus, device, (uint8_t)i}, func)) {
                    _functions.Add(func);

                    if (i == 0 && ((func.header.headerType & 0x80) == 0))
                        break; // skip if not multi function
                }
            }
        };

        auto scanBus = [&](uint8_t bus) {
            for (size_t i = 0; i < 32; i++) {
                scanDevice(bus, (uint8_t)i);
            }
        };

        for (size_t i = 0; i < 256; i++) {
            scanBus((uint8_t)i);
        }

        LOG_DEBUG("Found {} functions", _functions.Count());
        for (const auto& fn : _functions) {
            LOG_DEBUG("{}", fn);
        }

        return Result::SUCCESS;
    }
    
    bool pci::RunTests()
    {
        if (Count() == 0)
            return false;

        if (Get(Count() - 1) == nullptr)
            return false;

        for (const auto& fn : _functions) {
            if (fn.header.vendorID == 0xFFFF)
                return false;
        }

        return true;
    }

    size_t pci::Count() const {
        return _functions.Count();
    }

    void pci::ForEach(ForEachCB callback, void *data) const {
        for (const auto& fn : _functions) {
            if (callback(&fn, data))
                break;
        }
    }

    const pci::pci_function * pci::Find(const bdf &identity) const {
        auto result = _functions.Find([](const pci_function& f, void* d){
            const bdf* identity = (const bdf*)d;
            if (f.identity == *identity) {
                return true;
            }

            return false;
        }, (void*) &identity);

        return result;
    }

    const pci::pci_function * pci::Get(size_t index) const {
        if (index >= _functions.Count())
            return nullptr;

        return &_functions[index];
    }

    uint32_t pci::ReadConfigLocked(const bdf &identity, uint8_t offset) {
        auto address = (uint32_t)(0x80000000u | ((uint32_t)identity.bus << 16) |
            ((uint32_t)identity.device << 11) | ((uint32_t)identity.function << 8) | (offset & 0xFC));

        io::port::outl(0xCF8, address);
        return io::port::inl(0xCFC);
    }

    uint32_t pci::ReadConfig(const bdf &identity, uint8_t offset)
    {
        threading::spinlock::scoped_lock lock(_lock, false);
        return ReadConfigLocked(identity, offset);
    }

    pci::common_header pci::GetHeader(const bdf &identity)
    {
        threading::spinlock::scoped_lock lock(_lock, false);

        uint32_t off00 = ReadConfigLocked(identity, 0x00);
        auto vendor = (uint16_t)off00;
        if (vendor == 0xFFFF)
        {
            common_header absent{};
            absent.vendorID = 0xFFFF;
            return absent;
        }

        uint32_t off04 = ReadConfigLocked(identity, 0x04);
        uint32_t off08 = ReadConfigLocked(identity, 0x08);
        uint32_t off0C = ReadConfigLocked(identity, 0x0C);

        common_header header {
            .vendorID = vendor,
            .deviceID = (uint16_t)(off00 >> 16),
            .command = (uint16_t)off04,
            .status = (uint16_t)(off04 >> 16),
            .revisionID = (uint8_t)off08,
            .progIF = (uint8_t)(off08 >> 8),
            .subclass = (uint8_t)(off08 >> 16),
            .classCode = (uint8_t)(off08 >> 24),
            .cacheLineSize = (uint8_t)off0C,
            .latencyTimer = (uint8_t)(off0C >> 8),
            .headerType = (uint8_t)(off0C >> 16),
            .BIST = (uint8_t)(off0C >> 24),
        };

        return header;
    }

    bool pci::GetFunction(const bdf &identity, pci_function &out)
    {
        auto header = GetHeader(identity);
        if (header.vendorID == 0xFFFF)
            return false;

        out = {
            .identity = identity,
            .header = header
        };

        return true;
    }
}