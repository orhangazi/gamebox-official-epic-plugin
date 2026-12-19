function(epic_package package helper)
    set(src "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    add_executable(EpicStorePlugin "${src}/main.cpp")
    target_link_libraries(EpicStorePlugin PRIVATE Qt6::Core Qt6::Network)
    target_compile_features(EpicStorePlugin PRIVATE cxx_std_17)
    set_target_properties(EpicStorePlugin PROPERTIES OUTPUT_NAME plugin RUNTIME_OUTPUT_DIRECTORY "${package}")
    add_custom_target(EpicPackage ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory "${package}/dependencies"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${helper}" "${package}/dependencies/legendary.exe"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${src}/manifest.json" "${package}/manifest.json"
        DEPENDS EpicStorePlugin VERBATIM)
endfunction()

function(epic_distribution package destination)
    set(src "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
    set(files ${LEGENDARY_FILES} "${src}/NOTICE.md" "${src}/LEGENDARY-LICENSE")
    add_custom_command(TARGET EpicPackage POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${files} "${package}/dependencies" VERBATIM)
    install(TARGETS EpicStorePlugin RUNTIME DESTINATION "${destination}")
    install(FILES "${src}/manifest.json" DESTINATION "${destination}")
    install(FILES ${files} DESTINATION "${destination}/dependencies")
endfunction()
