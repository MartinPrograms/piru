project(piru-drivers)

set(OUTPUT_TARGETS "")

function(piru_add_driver FOLDER)
    # Add a driver
    add_subdirectory(${FOLDER})
    message(STATUS "Adding ${FOLDER} as a driver...")
endfunction()

file(GLOB DRIVER_FOLDERS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/)
foreach(DRIVER ${DRIVER_FOLDERS})
    if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${DRIVER})
        piru_add_driver(${DRIVER})
    endif()
endforeach()