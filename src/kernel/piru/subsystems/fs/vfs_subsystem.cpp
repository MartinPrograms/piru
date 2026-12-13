#include "vfs_subsystem.hpp"

namespace piru::subsystems {
    vfs::vfs(heap_allocator &heap) {

    }

    Result vfs::Initialize() {
        _map = new map<string_view, mount>(16);
        return Result::SUCCESS;
    }

    bool vfs::RunTests() {
        return true;
    }
}