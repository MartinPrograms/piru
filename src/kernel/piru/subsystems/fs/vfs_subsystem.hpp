#ifndef PIRU_VFS_SUBSYSTEM_HPP
#define PIRU_VFS_SUBSYSTEM_HPP

#include "../subsystem.hpp"
#include <cpp/string_view.hpp>
#include <cpp/span.hpp>

#include "cpp/map.hpp"
#include "subsystems/heap_allocator.hpp"

namespace piru::subsystems {
    struct vfs {
        enum class fs_result : uint32_t {
            SUCCESS = 0,
            WRITE_PERMISSION,
            READ_PERMISSION,
            MISSING_MOUNT,
            MISSING_ENTRY,
            EXEC_PERMISSION,
            OUT_OF_MOUNT,
            NOT_A_DIRECTORY,
            ALREADY_EXISTS,
            INVALID_PATH,
            UNSUPPORTED,
            INVALID_DESCRIPTOR,
            NOT_A_FILE,
            END_OF_DIRECTORY
        };

        enum class fs_options : uint32_t {
            NONE = 0,
            READONLY = 1 << 0,
            NOEXEC = 1 << 1,
            SYNC = 1 << 2
        };

        enum class file_type : uint16_t {
            FILE = 0,
            DIRECTORY = 1,
        };

        union mode_bits {
            uint16_t raw;
            struct {
                uint16_t other_x : 1;
                uint16_t other_w : 1;
                uint16_t other_r : 1;

                uint16_t group_x : 1;
                uint16_t group_w : 1;
                uint16_t group_r : 1;

                uint16_t user_x : 1;
                uint16_t user_w : 1;
                uint16_t user_r : 1;

                uint16_t sticky : 1;
                uint16_t sgid : 1;
                uint16_t suid : 1;

                uint16_t type : 4;
            } bits;
        };

        struct entry_info {
            char name[256];
            size_t size;
            mode_bits mode;
        };

        using fs_handle = void*;

        struct fs {
            virtual ~fs() = default;

            virtual fs_result Open(string_view path, uint32_t flags, fs_handle& out) = 0;
            virtual fs_result Read(fs_handle h, size_t offset, span<uint8_t> buf, size_t& done) = 0;
            virtual fs_result Write(fs_handle h, size_t offset, span<const uint8_t> buf, size_t& done) { return fs_result::UNSUPPORTED; }
            virtual fs_result Stat(string_view path, entry_info &info_out) = 0;
            virtual fs_result ReadDir(string_view path, size_t index, entry_info& info_out) = 0;
            virtual fs_result Create(string_view path) { return fs_result::UNSUPPORTED; }
            virtual fs_result Move(string_view old_path, string_view new_path) { return fs_result::UNSUPPORTED; }
            virtual fs_result Remove(string_view file) { return fs_result::UNSUPPORTED; }
            virtual void Close(fs_handle h) = 0;
        };

        constexpr static const char* SUBSYSTEM_NAME = "vfs";
        constexpr static bool IS_REQUIRED = true;
        constexpr static bool TEST_SUBSYSTEM = true;

        [[=subsystem_constructor_tag]] vfs(heap_allocator& heap);

        Result Initialize();
        bool RunTests();

        bool Mount(string_view prefix, fs* filesystem, fs_options options);
        bool Unmount(string_view prefix);

        // Must be fully qualified path, with prefix
        fs_result Open(string_view path, uint32_t flags, fs_handle& out);
        fs_result Read(fs_handle h, size_t offset, span<uint8_t> buf, size_t& done);
        fs_result Write(fs_handle h, size_t offset, span<const uint8_t> buf, size_t& done);
        fs_result Stat(string_view path, entry_info &info_out);
        fs_result ReadDir(string_view path, size_t index, entry_info& info_out);
        fs_result Create(string_view path);
        fs_result Move(string_view old_path, string_view new_path);
        fs_result Remove(string_view file);
        void Close(fs_handle h);

    private:
        struct mount {
            char name[128];
            fs *filesystem;
            fs_options options;
        };

        struct handle {
            fs_handle inner;
            mount* owner;
            uint32_t flags;
        };

        map<string_view, mount>* _map;
    };
}

#endif //PIRU_VFS_SUBSYSTEM_HPP
