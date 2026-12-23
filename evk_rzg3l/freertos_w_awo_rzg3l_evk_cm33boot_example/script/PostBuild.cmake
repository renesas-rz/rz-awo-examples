if(DEFINED CMAKE_OBJCOPY AND EXISTS "${CMAKE_OBJCOPY}")
    set(GENERATE_BINARY_TOOL "${CMAKE_OBJCOPY}")
else()
    message(FATAL_ERROR "GENERATE_BINARY_TOOL not found")
endif()

add_custom_command(
    TARGET ${PROJECT_NAME}.elf
    POST_BUILD

    COMMAND ${CMAKE_COMMAND} -E echo "PostBuild.cmake started"

    COMMAND
        sh
        "${CMAKE_CURRENT_SOURCE_DIR}/script/postbuild.sh"
        "$<TARGET_FILE:${PROJECT_NAME}.elf>"
        "${GENERATE_BINARY_TOOL}"

    COMMAND ${CMAKE_COMMAND} -E echo "PostBuild.cmake complete"
)