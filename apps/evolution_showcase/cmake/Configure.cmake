foreach(module IN ITEMS plot keyboard serial)
    if(TARGET eui::module_${module})
        target_link_libraries(${app_name} PRIVATE eui::module_${module})
        string(TOUPPER "${module}" module_define)
        target_compile_definitions(${app_name} PRIVATE "SHOWCASE_HAS_${module_define}=1")
    endif()
endforeach()

if(EUI_RESOLVED_RENDER_BACKEND STREQUAL "vulkan")
    eui_compile_shadertoy(${app_name}
        SOURCE "${app_dir}/assets/shaders/evolution/ribbons.frag"
        OUTPUT "${EUI_APP_RUNTIME_DIR}/assets/shaders/evolution/ribbons.frag.spv"
        UNIFORMS "uTone:float")
endif()
