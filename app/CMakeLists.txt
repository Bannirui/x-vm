foreach(app_name vmc deasm vme)
    add_executable(${app_name} ${app_name}.c)
    target_link_libraries(${app_name} PRIVATE vmlib)
endforeach()

# examples目录下asm代码编译成vm机器码 输出到构建目录 不污染源码树
set(EXAMPLE_OUTPUT_DIR "${CMAKE_BINARY_DIR}/examples")
file(MAKE_DIRECTORY "${EXAMPLE_OUTPUT_DIR}")
file(GLOB EXAMPLE_ASM_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/examples/*.asm")
set(EXAMPLE_VM_FILES)
foreach(asm_file ${EXAMPLE_ASM_FILES})
    get_filename_component(asm_file_name "${asm_file}" NAME_WE)
    set(vm_file "${EXAMPLE_OUTPUT_DIR}/${asm_file_name}.vm")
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
