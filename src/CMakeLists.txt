add_subdirectory(drivers)
add_subdirectory(kernel)
# add_subdirectory(userspace)

add_custom_target(CopyKernel ALL
        DEPENDS piru-kernel.elf
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:piru-kernel.elf> ${CMAKE_SOURCE_DIR}/limine-config/boot/piru-kernel.elf
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

get_property(_drivers GLOBAL PROPERTY PIRU_DRIVER_TARGETS)
message(STATUS "Drivers: ${_drivers}")

set(ROOT ${CMAKE_BINARY_DIR}/initramfs)

foreach(d ${_drivers})
    list(APPEND _copy COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${d}> ${ROOT}/drivers/)
endforeach()

add_custom_target(initramfs
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${ROOT}/drivers
        COMMAND ${CMAKE_COMMAND} -E make_directory ${ROOT}/drivers
        ${_copy}
        COMMAND tar --format=ustar -cf ${CMAKE_BINARY_DIR}/initramfs.tar
        --owner=0 --group=0 --numeric-owner --sort=name --mtime=@0
        -C ${ROOT} drivers
        DEPENDS piru-drivers
)

add_custom_target(CopyInitram ALL
        DEPENDS initramfs
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/initramfs.tar ${CMAKE_SOURCE_DIR}/limine-config/boot/initramfs.tar
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)