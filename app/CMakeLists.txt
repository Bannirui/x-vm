add_executable(vmc vmc.c)
target_link_libraries(vmc PRIVATE vmlib)
target_compile_options(vmc PRIVATE -Wall -Wextra -Wswitch-enum -g)

add_executable(vmi vmi.c)
target_link_libraries(vmi PRIVATE vmlib)
target_compile_options(vmi PRIVATE -Wall -Wextra -Wswitch-enum -g)
