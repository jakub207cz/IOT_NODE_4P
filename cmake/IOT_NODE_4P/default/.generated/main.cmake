include("${CMAKE_CURRENT_LIST_DIR}/rule.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/file.cmake")

set(IOT_NODE_4P_default_library_list )

# Handle files with suffix s, for group default-XC32
if(IOT_NODE_4P_default_default_XC32_FILE_TYPE_assemble)
add_library(IOT_NODE_4P_default_default_XC32_assemble OBJECT ${IOT_NODE_4P_default_default_XC32_FILE_TYPE_assemble})
    IOT_NODE_4P_default_default_XC32_assemble_rule(IOT_NODE_4P_default_default_XC32_assemble)
    list(APPEND IOT_NODE_4P_default_library_list "$<TARGET_OBJECTS:IOT_NODE_4P_default_default_XC32_assemble>")

endif()

# Handle files with suffix S, for group default-XC32
if(IOT_NODE_4P_default_default_XC32_FILE_TYPE_assembleWithPreprocess)
add_library(IOT_NODE_4P_default_default_XC32_assembleWithPreprocess OBJECT ${IOT_NODE_4P_default_default_XC32_FILE_TYPE_assembleWithPreprocess})
    IOT_NODE_4P_default_default_XC32_assembleWithPreprocess_rule(IOT_NODE_4P_default_default_XC32_assembleWithPreprocess)
    list(APPEND IOT_NODE_4P_default_library_list "$<TARGET_OBJECTS:IOT_NODE_4P_default_default_XC32_assembleWithPreprocess>")

endif()

# Handle files with suffix [cC], for group default-XC32
if(IOT_NODE_4P_default_default_XC32_FILE_TYPE_compile)
add_library(IOT_NODE_4P_default_default_XC32_compile OBJECT ${IOT_NODE_4P_default_default_XC32_FILE_TYPE_compile})
    IOT_NODE_4P_default_default_XC32_compile_rule(IOT_NODE_4P_default_default_XC32_compile)
    list(APPEND IOT_NODE_4P_default_library_list "$<TARGET_OBJECTS:IOT_NODE_4P_default_default_XC32_compile>")

endif()

# Handle files with suffix cpp, for group default-XC32
if(IOT_NODE_4P_default_default_XC32_FILE_TYPE_compile_cpp)
add_library(IOT_NODE_4P_default_default_XC32_compile_cpp OBJECT ${IOT_NODE_4P_default_default_XC32_FILE_TYPE_compile_cpp})
    IOT_NODE_4P_default_default_XC32_compile_cpp_rule(IOT_NODE_4P_default_default_XC32_compile_cpp)
    list(APPEND IOT_NODE_4P_default_library_list "$<TARGET_OBJECTS:IOT_NODE_4P_default_default_XC32_compile_cpp>")

endif()

# Handle files with suffix [cC], for group default-XC32
if(IOT_NODE_4P_default_default_XC32_FILE_TYPE_dependentObject)
add_library(IOT_NODE_4P_default_default_XC32_dependentObject OBJECT ${IOT_NODE_4P_default_default_XC32_FILE_TYPE_dependentObject})
    IOT_NODE_4P_default_default_XC32_dependentObject_rule(IOT_NODE_4P_default_default_XC32_dependentObject)
    list(APPEND IOT_NODE_4P_default_library_list "$<TARGET_OBJECTS:IOT_NODE_4P_default_default_XC32_dependentObject>")

endif()


# Main target for this project
add_executable(IOT_NODE_4P_default_image_oiyBbdY2 ${IOT_NODE_4P_default_library_list})

set_target_properties(IOT_NODE_4P_default_image_oiyBbdY2 PROPERTIES
    OUTPUT_NAME "default"
    SUFFIX ".elf"
    RUNTIME_OUTPUT_DIRECTORY "${IOT_NODE_4P_default_output_dir}")
target_link_libraries(IOT_NODE_4P_default_image_oiyBbdY2 PRIVATE ${IOT_NODE_4P_default_default_XC32_FILE_TYPE_link})
# Add the link options from the rule file.
IOT_NODE_4P_default_link_rule( IOT_NODE_4P_default_image_oiyBbdY2)

# Add bin2hex target for converting built file to a .hex file.
string(REGEX REPLACE [.]elf$ .hex IOT_NODE_4P_default_image_name_hex ${IOT_NODE_4P_default_image_name})
add_custom_target(IOT_NODE_4P_default_Bin2Hex ALL
    COMMAND ${MP_BIN2HEX} \"${IOT_NODE_4P_default_output_dir}/${IOT_NODE_4P_default_image_name}\"
    BYPRODUCTS ${IOT_NODE_4P_default_output_dir}/${IOT_NODE_4P_default_image_name_hex}
    COMMENT "Convert built file to .hex")
add_dependencies(IOT_NODE_4P_default_Bin2Hex IOT_NODE_4P_default_image_oiyBbdY2)




