#include "vfs_subsystem.hpp"

namespace piru::subsystems {
    vfs::vfs(heap_allocator &) {
    }

    Result vfs::Initialize() {
        return Result::SUCCESS;
    }

    bool vfs::RunTests() {
        return true;
    }
}