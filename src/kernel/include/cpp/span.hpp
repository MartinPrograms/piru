#ifndef PIRU_SPAN_HPP
#define PIRU_SPAN_HPP

#include <cstdint>
#include <cstddef>

namespace piru {
    template<typename T>
    struct span {
        T* mem;
        size_t count;
    };
}

#endif //PIRU_SPAN_HPP
