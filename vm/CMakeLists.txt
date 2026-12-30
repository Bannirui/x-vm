file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
file(GLOB HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_library(vmlib STATIC ${SOURCES} ${HEADERS})

target_include_directories(vmlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(vmlib PRIVATE -Wall -Wextra -Wswitch-enum -g)
