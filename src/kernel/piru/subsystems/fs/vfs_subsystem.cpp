#include "vfs_subsystem.hpp"

#include "logging.hpp"

namespace piru::subsystems {
    vfs::vfs(heap_allocator &heap) {

    }

    Result vfs::Initialize() {
        _mounts = new list<mount*>(16);
        return Result::SUCCESS;
    }

    bool vfs::RunTests() {
        struct test_case {
            string_view input;
            fs_result result;
            string_view expected; // only checked when result == SUCCESS
        };

        const test_case cases[] = {
            {"initramfs:/drivers/testing_driver", fs_result::SUCCESS, "initramfs:/drivers/testing_driver"},
            {"root:/",                            fs_result::SUCCESS, "root:/"},
            {"root:/a",                           fs_result::SUCCESS, "root:/a"},
            {"ROOT:/A/b",                         fs_result::SUCCESS, "root:/A/b"},
            {"InitRamFS:/Drivers",                fs_result::SUCCESS, "initramfs:/Drivers"},
            {"root://some//file/",                fs_result::SUCCESS, "root:/some/file"},
            {"initramfs://///drivers/////testing_driver", fs_result::SUCCESS, "initramfs:/drivers/testing_driver"},
            {"root:////",                         fs_result::SUCCESS, "root:/"},
            {"root:/./a/./b/.",                   fs_result::SUCCESS, "root:/a/b"},
            {"root:/.",                           fs_result::SUCCESS, "root:/"},
            {"root:/a/b/../c",                    fs_result::SUCCESS, "root:/a/c"},
            {"root:/a/..",                        fs_result::SUCCESS, "root:/"},
            {"root:/abc/def/../..",               fs_result::SUCCESS, "root:/"},
            {"root:/a/../b/../c",                 fs_result::SUCCESS, "root:/c"},
            {"root:/a/b/c/../../d",               fs_result::SUCCESS, "root:/a/d"},
            {"root:/a/./../b",                    fs_result::SUCCESS, "root:/b"},
            {"root:/...",                         fs_result::SUCCESS, "root:/..."},
            {"root:/..a/.b/a..",                  fs_result::SUCCESS, "root:/..a/.b/a.."},
            {"root:/a:/b",                        fs_result::SUCCESS, "root:/a:/b"}, // only the first ":/" splits
            {"root:/..",                          fs_result::OUT_OF_MOUNT, ""},
            {"root:/../a",                        fs_result::OUT_OF_MOUNT, ""},
            {"root:/a/../../b",                   fs_result::OUT_OF_MOUNT, ""},
            {"root:/a/../..",                     fs_result::OUT_OF_MOUNT, ""},
            {":/a",                               fs_result::INVALID_PATH, ""},
            {"ro-ot:/a",                          fs_result::INVALID_PATH, ""},
            {"a/b:/c",                            fs_result::INVALID_PATH, ""},
            {"ro ot:/a",                          fs_result::INVALID_PATH, ""},
            {"noprefix",                          fs_result::INVALID_PATH, ""},
            {"root:",                             fs_result::INVALID_PATH, ""},
            {"",                                  fs_result::INVALID_PATH, ""},
        };

        bool ok = true;
        char buf[256];

        auto check = [&](string_view input, fs_result want, string_view expected) {
            size_t len = 0;
            auto got = Normalise(input, {buf, sizeof(buf)}, len);

            if (got != want) {
                LOG_ERROR("normalise(\"{}\"): expected result {}, got {}", input, want, got);
                ok = false;
                return;
            }

            if (want == fs_result::SUCCESS && string_view(buf, len) != expected) {
                LOG_ERROR("normalise(\"{}\"): expected \"{}\", got \"{}\"", input, expected, string_view(buf, len));
                ok = false;
            }
        };

        for (auto& c : cases)
            check(c.input, c.result, c.expected);

        char longPath[140];
        for (size_t i = 0; i < 128; i++) longPath[i] = 'a';
        longPath[128] = ':'; longPath[129] = '/'; longPath[130] = 'x';
        check({longPath, 131}, fs_result::SUCCESS, {longPath, 131});

        longPath[128] = 'a'; longPath[129] = ':'; longPath[130] = '/'; longPath[131] = 'x';
        check({longPath, 132}, fs_result::INVALID_PATH, "");

        {
            size_t len = 0;
            char small[3];
            if (Normalise("root:/a", {small, sizeof(small)}, len) != fs_result::INVALID_PATH) {
                LOG_ERROR("normalise accepted a too-small buffer");
                ok = false;
            }
            if (Normalise("root:/a", {nullptr, 0}, len) != fs_result::INVALID_PATH) {
                LOG_ERROR("normalise accepted a null buffer");
                ok = false;
            }
        }

        if (ok)
            LOG_INFO("[vfs normalise tests] ALL PASSED");

        return ok;
    }

    bool vfs::Mount(string_view prefix, fs *filesystem, fs_options options) {
        return false;
    }

    bool vfs::Unmount(string_view prefix) {
        return false;
    }

    vfs::fs_result vfs::fs::Open(string_view path, uint32_t flags, fs_handle&out) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::fs::Read(fs_handle h, size_t offset, span<uint8_t> buf, size_t &done) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::fs::Stat(string_view path, entry_info &info_out) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::fs::ReadDir(string_view path, size_t index, entry_info &info_out) {
        return fs_result::UNSUPPORTED;
    }

    void vfs::fs::Close(fs_handle h) {
    }

    vfs::fs_result vfs::Open(string_view path, uint32_t flags, handle&out) {

    }

    vfs::fs_result vfs::Read(handle h, size_t offset, span<uint8_t> buf, size_t &done) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::Write(handle h, size_t offset, span<const uint8_t> buf, size_t &done) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::Stat(string_view path, entry_info &info_out) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::ReadDir(string_view path, size_t index, entry_info &info_out) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::Create(string_view path) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::Move(string_view old_path, string_view new_path) {
        return fs_result::UNSUPPORTED;
    }

    vfs::fs_result vfs::Remove(string_view file) {
        return fs_result::UNSUPPORTED;
    }

    void vfs::Close(handle h) {

    }

    bool vfs::Lower(string_view in, span<char> out) {
        if (in.Size() != out.count)
            return false;

        for (size_t i = 0; i < in.Size(); i++) {
            auto c = in.Data()[i];
            if (c >= 'A' && c <= 'Z')
                c += 32;

            out.mem[i] = c;
        }

        return true;
    }

    bool vfs::HasSpecials(string_view in) {
        if (in.Any([](char c) {
            if (c >= 'a' && c <= 'z')
                return false;
            if (c >= 'A' && c <= 'Z')
                return false;
            if (c >= '0' && c <= '9')
                return false;
            if (c == '_' || c == '.' || c == ':')
                return false;
            return true;
        })) {
            return true;
        }

        return false;
    }

    // returns the length of the string, and if out is not null, writes to it.
    vfs::fs_result vfs::Normalise(string_view path, span<char> out, size_t& len) {
        size_t count = 0;

        auto append = [&](char c) {
            if (out.mem)
                out.mem[count] = c;
            count++;
        };

        auto appendstr = [&](string_view str) {
            for (size_t i = 0; i < str.Size(); i++) {
                append(str.Data()[i]);
            }
        };

        if (!out.mem || out.count < path.Size())
            return fs_result::INVALID_PATH;

        if (path.CountOf(":/") == 0)
            return fs_result::INVALID_PATH;

        auto pfx = Prefix(path);
        if (pfx.Size() > 128 || pfx == "")
            return fs_result::INVALID_PATH;

        char lowerPfx[pfx.Size()];
        Lower(pfx, {lowerPfx, pfx.Size()});

        if (HasSpecials(string_view(lowerPfx, pfx.Size())))
            return fs_result::INVALID_PATH;

        appendstr(string_view(lowerPfx, pfx.Size()));

        appendstr(":/");
        auto root = count;

        auto post = Postfix(path);
        auto currentPos = 0;

        size_t i = 0;
        while (i < post.Size()) {
            size_t end = i;
            while (end < post.Size() && post.Data()[end] != '/')
                end++;

            string_view seg = post.Substring(i, end - i);

            if (seg.Size() == 0 || seg == ".") {
                i = end + 1;
                continue;
            }

            if (seg == "..") {
                if (count == root) return fs_result::OUT_OF_MOUNT;
                while (count > root && out.mem[count - 1] != '/') count--;
                if (count > root) count--;
                i = end + 1;
                continue;
            }

            if (HasSpecials(seg))
                return fs_result::INVALID_PATH;

            if (count > root) {
                appendstr("/");
            }

            appendstr(seg);

            i = end + 1;
        }

        len = count;
        return fs_result::SUCCESS;
    }

    // Expects a :/ in the path, or panic.
    string_view vfs::Prefix(string_view path) {
        if (path.CountOf(":/") == 0)
            PANIC("No \":/\" found in path: \"{}\"", path);

        return path.Substring(0, path.IndexOf(":/"));
    }

    string_view vfs::Postfix(string_view path) {
        if (path.CountOf(":/") == 0)
            PANIC("No \":/\" found in path: \"{}\"", path);

        return path.Substring(path.IndexOf(":/") + 2);
    }
}
