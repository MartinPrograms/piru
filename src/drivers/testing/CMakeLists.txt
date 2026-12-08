project(testing_driver LANGUAGES C CXX ASM)

include(../Driver.cmake)

piru_add_driver(testing_driver src/main.cpp)

piru_define_driver(testing_driver "1.0.0" testing_driver)