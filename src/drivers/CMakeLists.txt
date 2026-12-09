project(piru-drivers)

function(piru_add_driver FOLDER)
    # Add a driver
    message(STATUS "Adding ${FOLDER} as a driver...")
    add_subdirectory(${FOLDER})
endfunction()

file(GLOB DRIVER_FOLDERS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/*)
foreach(DRIVER ${DRIVER_FOLDERS})
    if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${DRIVER})
        piru_add_driver(${DRIVER})
    endif()
endforeach()

get_property(_drivers GLOBAL PROPERTY PIRU_DRIVER_TARGETS)
add_custom_target(piru-drivers DEPENDS ${_drivers})
