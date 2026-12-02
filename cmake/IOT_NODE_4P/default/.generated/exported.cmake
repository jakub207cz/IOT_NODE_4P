set(DEPENDENT_MP_BIN2HEXIOT_NODE_4P_default_oiyBbdY2 "c:/Program Files/Microchip/xc32/v5.10/bin/xc32-bin2hex.exe")
set(DEPENDENT_DEPENDENT_TARGET_ELFIOT_NODE_4P_default_oiyBbdY2 ${CMAKE_CURRENT_LIST_DIR}/../../../../out/IOT_NODE_4P/default.elf)
set(DEPENDENT_TARGET_DIRIOT_NODE_4P_default_oiyBbdY2 ${CMAKE_CURRENT_LIST_DIR}/../../../../out/IOT_NODE_4P)
set(DEPENDENT_BYPRODUCTSIOT_NODE_4P_default_oiyBbdY2 ${DEPENDENT_TARGET_DIRIOT_NODE_4P_default_oiyBbdY2}/${sourceFileNameIOT_NODE_4P_default_oiyBbdY2}.c)
add_custom_command(
    OUTPUT ${DEPENDENT_TARGET_DIRIOT_NODE_4P_default_oiyBbdY2}/${sourceFileNameIOT_NODE_4P_default_oiyBbdY2}.c
    COMMAND ${DEPENDENT_MP_BIN2HEXIOT_NODE_4P_default_oiyBbdY2} --image ${DEPENDENT_DEPENDENT_TARGET_ELFIOT_NODE_4P_default_oiyBbdY2} --image-generated-c ${sourceFileNameIOT_NODE_4P_default_oiyBbdY2}.c --image-generated-h ${sourceFileNameIOT_NODE_4P_default_oiyBbdY2}.h --image-copy-mode ${modeIOT_NODE_4P_default_oiyBbdY2} --image-offset ${addressIOT_NODE_4P_default_oiyBbdY2} 
    WORKING_DIRECTORY ${DEPENDENT_TARGET_DIRIOT_NODE_4P_default_oiyBbdY2}
    DEPENDS ${DEPENDENT_DEPENDENT_TARGET_ELFIOT_NODE_4P_default_oiyBbdY2})
add_custom_target(
    dependent_produced_source_artifactIOT_NODE_4P_default_oiyBbdY2 
    DEPENDS ${DEPENDENT_TARGET_DIRIOT_NODE_4P_default_oiyBbdY2}/${sourceFileNameIOT_NODE_4P_default_oiyBbdY2}.c
    )
