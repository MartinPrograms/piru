function(piru_add_driver TARGET_NAME SOURCES)
    # Include against piru-kernel.api
    #        $<$<COMPILE_LANGUAGE:CXX>:${COMPILE_FLAGS_CXX} -fno-threadsafe-statics -freflection>
    #        $<$<COMPILE_LANGUAGE:C>:${COMPILE_FLAGS_C}>

    # target_link_options(piru-kernel.elf PRIVATE
    #        -g
    #        -T ${CMAKE_SOURCE_DIR}/limine-config/linker.ld
    #        -nostdlib
    #        -fvisibility=default
    #        -ggdb
    #        -nostartfiles
    #        ${LINKER_OPTIONS}
    #)
    add_executable(${TARGET_NAME} ${SOURCES})
    target_link_libraries(${TARGET_NAME} piru-kernel.api)
    target_compile_options(${TARGET_NAME} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:${COMPILE_FLAGS_CXX} -fno-threadsafe-statics -freflection>
            $<$<COMPILE_LANGUAGE:C>:${COMPILE_FLAGS_C}>
    )

    target_link_options(${TARGET_NAME} PRIVATE
            -g
            -nostdlib
            -fvisibility=default
            -ggdb
            -nostartfiles
            ${LINKER_OPTIONS}
    )

    set_property(GLOBAL APPEND PROPERTY PIRU_DRIVER_TARGETS ${TARGET_NAME})
endfunction()

function(piru_define_driver NAME VERSION OUTPUT_TARGET)

endfunction()