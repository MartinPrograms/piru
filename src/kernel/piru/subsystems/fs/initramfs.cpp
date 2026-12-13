#include "initramfs.hpp"
#include <boot/limine_definitions.hpp>

#include "logging.hpp"

namespace {
    static size_t field_len(const char* f, size_t max) {
        size_t n = 0;
        while (n < max && f[n] != '\0') n++;
        return n;
    }

    static size_t oct2bin(unsigned char *str, int size) {
        size_t n = 0;
        unsigned char *c = str;
        while (size-- > 0) {
            if (*c < '0' || *c > '7') return n;
            n *= 8;
            n += *c - '0';
            c++;
        }
        return n;
    }

    static bool valid_header(const uint8_t* current) {
        if (memcmp(current + 257, "ustar", 5) != 0) {
            return false;
        }

        return true;
    }

    static const uint8_t* next_header(const uint8_t* current) {
        if (*current == 0)
            return nullptr;

        size_t size = oct2bin((unsigned char *)(current + 124), 11);
        return current + ((size + 511) & ~511ull) + 512;
    }

    static bool is_directory(const uint8_t* header) {
        return header[156] == '5';
    }

    static bool is_file(const uint8_t* header) {
        return header[156] == '0';
    }

    static piru::string_view get_name(const uint8_t* current, char scratch[]) {
        const char* namePtr = (const char*)current;
        const char* prefixPtr = (const char*)current + 345;

        size_t nameLen = field_len(namePtr, 100);
        size_t prefixLen = field_len(prefixPtr, 155);

        if (nameLen > 0 && namePtr[nameLen - 1] == '/')
            nameLen -= 1;

        if (prefixLen == 0)
            return {namePtr, nameLen};

        memcpy(scratch, prefixPtr, prefixLen);
        scratch[prefixLen] = '/';

        memcpy(scratch + prefixLen + 1, namePtr, nameLen);

        return {scratch, prefixLen + 1 + nameLen};
    }
}

namespace piru::subsystems {
    struct initramfs::ustarfs : vfs::fs {
        const uint8_t* find_entry(string_view path) const {
            char scratch[256];
            const uint8_t* end = _memory.mem + _memory.count;
            for (auto cur = (const uint8_t*)_memory.mem; cur && cur + 512 <= end; cur = next_header(cur)) {
                if (!valid_header(cur)) return nullptr;
                if (!is_directory(cur) && !is_file(cur)) continue;
                if (get_name(cur, scratch) == path) return cur;
            }
            return nullptr;
        }

        ustarfs (span<uint8_t> memory) : _memory(memory) { }

        vfs::fs_result Open(string_view path, uint32_t flags, vfs::fs_handle& out) override {
            out = nullptr;

            if (auto found = find_entry(path)) {
                if (is_file(found)) {
                    out = (void*)found;
                    return vfs::fs_result::SUCCESS;
                }

                return vfs::fs_result::NOT_A_FILE;
            }

            return vfs::fs_result::MISSING_ENTRY;
        }

        vfs::fs_result Read(vfs::fs_handle h, size_t offset, span<unsigned char> buf, size_t &done) override {
            done = 0;

            if (!h)
                return vfs::fs_result::MISSING_ENTRY;

            if (h < _memory.mem || h >= _memory.mem + _memory.count)
                return vfs::fs_result::MISSING_ENTRY;

            size_t filesize = oct2bin((unsigned char *)((const uint8_t*)h + 124), 11);
            if (offset > filesize)
                return vfs::fs_result::SUCCESS;

            if (filesize == 0)
                return vfs::fs_result::SUCCESS;

            size_t toCopy = math::Min(filesize - offset, buf.count);
            auto src = (const uint8_t*)h + 512 + offset;
            if (src > _memory.mem + _memory.count)
                return vfs::fs_result::SUCCESS;

            if (src + toCopy > _memory.mem + _memory.count)
                toCopy = (_memory.mem + _memory.count) - src;

            memcpy(buf.mem, src, toCopy);
            done = toCopy;

            return vfs::fs_result::SUCCESS;
        }

        vfs::fs_result Stat(string_view path, vfs::entry_info &info_out) override {
            if (path == "") {
                memset(&info_out, 0, sizeof(vfs::entry_info));
                info_out.mode.bits.group_r = 1;
                info_out.mode.bits.user_r = 1;
                info_out.mode.bits.other_r = 1;
                info_out.mode.bits.type = true;

                return vfs::fs_result::SUCCESS;
            }

            char scratch[256];
            if (auto found = find_entry(path)) {
                string_view toCopy = get_name(found, scratch);
                if (toCopy.LastIndexOf("/") != string_view::npos)
                    toCopy = toCopy.Substring(toCopy.LastIndexOf("/") + 1);

                memset(info_out.name, '\0', sizeof(info_out.name));
                memcpy(info_out.name, toCopy.Data(), toCopy.Size());

                info_out.size = oct2bin((unsigned char *)(found + 124), 11);
                info_out.mode.raw = 0;
                info_out.mode.raw = oct2bin((unsigned char *)(found + 100), 7) & 0555;
                info_out.mode.bits.group_r = 1;
                info_out.mode.bits.user_r = 1;
                info_out.mode.bits.other_r = 1;
                info_out.mode.bits.type = (uint16_t)(is_directory(found) ? vfs::file_type::DIRECTORY : vfs::file_type::FILE);

                return vfs::fs_result::SUCCESS;
            }

            return vfs::fs_result::MISSING_ENTRY;
        }

        vfs::fs_result ReadDir(string_view path, size_t index, vfs::entry_info &info_out) override {
            if (path.Size() >= 256)
                return vfs::fs_result::INVALID_PATH;

            if (path != "") {
                auto check = find_entry(path);
                if (!check)
                    return vfs::fs_result::MISSING_ENTRY;

                if (is_file(check))
                    return vfs::fs_result::NOT_A_DIRECTORY;
            }

            char buff[256];
            memcpy(buff, path.Data(), path.Size());
            buff[path.Size()] = '/';
            auto dirpath = string_view(buff, path.Size() + 1);
            bool root = dirpath == "/";

            char scratch[256];
            const uint8_t* end = _memory.mem + _memory.count;
            size_t counter = index;
            for (auto cur = (const uint8_t*)_memory.mem; cur && cur + 512 <= end; cur = next_header(cur)) {
                if (!valid_header(cur))
                    break;

                if (!is_directory(cur) && !is_file(cur)) continue;

                auto fullpath = get_name(cur, scratch);
                if (!root && !fullpath.StartsWith(dirpath))
                    continue;

                if (!root) {
                    auto halfpath = fullpath.Substring(dirpath.Size(), fullpath.Size() - dirpath.Size());
                    if (halfpath.IndexOf("/") != string_view::npos)
                        continue;
                } else {
                    if (fullpath.CountOf("/") > 0)
                        continue;
                }

                if (counter == 0) {
                    return Stat(fullpath, info_out);
                }

                counter--;
            }

            return vfs::fs_result::END_OF_DIRECTORY;
        }

        void Close(vfs::fs_handle h) override {
            // stub
        }

        span<unsigned char> _memory;
    };

    initramfs::initramfs(heap_allocator &, vfs &fs) : _vfs(fs), _memory(), _fs(nullptr) {

    }

    Result initramfs::Initialize() {
        if (boot::limine::module_request.response == nullptr)
            return Result::FAILURE;

        auto &modules = *boot::limine::module_request.response;
        if (modules.module_count == 0)
            return Result::FAILURE;

        limine_file *tar = nullptr;
        for (size_t i = 0; i < modules.module_count; i++) {
            if ((string_view)modules.modules[i]->path == PATH) {
                tar = modules.modules[i];
                break;
            }
        }

        if (tar == nullptr)
            return Result::FAILURE;

        _memory = {(uint8_t*)tar->address, tar->size};
        _fs = new ustarfs(_memory);

        return Result::SUCCESS;
    }

    bool initramfs::RunTests() {
        vfs::fs_handle out;
        if (_fs->Open("drivers/testing_driver", 0, out) != vfs::fs_result::SUCCESS) {
            PANIC("Awh");
        }

        vfs::entry_info out_info;
        if (_fs->Stat("drivers/testing_driver", out_info) != vfs::fs_result::SUCCESS) {
            PANIC("Awh3");
        }

        LOG_DEBUG("{}", out_info);

        size_t read = 0;
        unsigned char b[4] = {0, 1, 2, 4};
        span<uint8_t> output = span((uint8_t*)b, 4);
        if (_fs->Read(out, 0, output, read) == vfs::fs_result::SUCCESS) {
            LOG_DEBUG("{}", fmt::quoted(string_view((char*)b, 4))); // should be ELF
        } else {
            PANIC("Awh2");
        }

        // ls root and drivers
        size_t directoryIdx = 0;
        while (_fs->ReadDir("", directoryIdx, out_info) == vfs::fs_result::SUCCESS) {
            LOG_DEBUG("Found entry in root directory: {}", out_info);
            directoryIdx++;
        }
        directoryIdx = 0;

        while (_fs->ReadDir("drivers", directoryIdx, out_info) == vfs::fs_result::SUCCESS) {
            LOG_DEBUG("Found entry in drivers directory: {}", out_info);
            directoryIdx++;
        }
        directoryIdx = 0;

        return true;
    }
}
