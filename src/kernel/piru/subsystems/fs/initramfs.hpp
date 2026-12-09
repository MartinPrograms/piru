#ifndef PIRU_INITRAMFS_HPP
#define PIRU_INITRAMFS_HPP

#include "../subsystem.hpp"
#include <cpp/string_view.hpp>
#include <cpp/span.hpp>
#include "subsystems/heap_allocator.hpp"
#include "vfs_subsystem.hpp"

namespace piru::subsystems {
    struct initramfs {
        constexpr static const char* SUBSYSTEM_NAME = "initramfs";
        constexpr static bool IS_REQUIRED = true;
        constexpr static bool TEST_SUBSYSTEM = true;
        constexpr static fixed_string PATH = "/boot/initramfs.tar";

        [[=subsystem_constructor_tag]] initramfs(heap_allocator&, vfs&);

        Result Initialize();
        bool RunTests();

    private:
        struct ustarfs;

        vfs& _vfs;
        span<uint8_t> _memory;
        ustarfs* _fs;
    };
}

#endif //PIRU_INITRAMFS_HPP
