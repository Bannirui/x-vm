add_executable(vmc vmc.c)
target_link_libraries(vmc PRIVATE vmlib)
target_compile_options(vmc PRIVATE -Wall -Wextra -Wswitch-enum -g)

add_executable(deasm deasm.c)
target_link_libraries(deasm PRIVATE vmlib)
target_compile_options(deasm PRIVATE -Wall -Wextra -Wswitch-enum -g)

add_executable(vme vme.c)
target_link_libraries(vme PRIVATE vmlib)
target_compile_options(vme PRIVATE -Wall -Wextra -Wswitch-enum -g)

# examples目录下asm代码编译成vm机器码
file(GLOB EXAMPLE_ASM_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/examples/*.asm")
set(EXAMPLE_VM_FILES)
foreach(asm_file ${EXAMPLE_ASM_FILES})
    get_filename_component(asm_file_name "${asm_file}" NAME_WE)
    set(vm_file "${CMAKE_SOURCE_DIR}/examples/${asm_file_name}.vm")
    add_custom_command(
        OUTPUT "${vm_file}"
        COMMAND $<TARGET_FILE:vmc> "${asm_file}" "${vm_file}"
        DEPENDS vmc "${asm_file}"
        COMMENT "Assembling examples/${asm_file_name}.asm"
        VERBATIM
    )
    list(APPEND EXAMPLE_VM_FILES "${vm_file}")
endforeach()

# cmake --build build
# cmake --build build --target examples
add_custom_target(examples ALL DEPENDS ${EXAMPLE_VM_FILES})
