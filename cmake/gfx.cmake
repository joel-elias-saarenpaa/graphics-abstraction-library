# Usage:
#   gfx_set_backend(<target>
#       PLATFORM <GLFW>
#       RENDERER <VULKAN|OPENGL|D3D11|METAL>
#   )
function(gfx_set_backend TARGET)
    cmake_parse_arguments(ARG "" "PLATFORM;RENDERER" "" ${ARGN})

    if(NOT ARG_PLATFORM)
        message(FATAL_ERROR "gfx_set_backend(${TARGET}): PLATFORM is required (e.g. GLFW)")
    endif()
    if(NOT ARG_RENDERER)
        message(FATAL_ERROR "gfx_set_backend(${TARGET}): RENDERER is required (e.g. VULKAN, OPENGL, D3D11, METAL)")
    endif()

    # Validate platform
    set(_valid_platforms GLFW)
    if(NOT ARG_PLATFORM IN_LIST _valid_platforms)
        message(FATAL_ERROR
            "gfx_set_backend(${TARGET}): invalid PLATFORM '${ARG_PLATFORM}'. "
            "Must be one of: ${_valid_platforms}")
    endif()

    # Validate renderer
    set(_valid_renderers VULKAN OPENGL D3D11 METAL)
    if(NOT ARG_RENDERER IN_LIST _valid_renderers)
        message(FATAL_ERROR
            "gfx_set_backend(${TARGET}): invalid RENDERER '${ARG_RENDERER}'. "
            "Must be one of: ${_valid_renderers}")
    endif()

    target_compile_definitions(${TARGET} PRIVATE
        GFX_${ARG_PLATFORM}
        GFX_${ARG_RENDERER}
    )
endfunction()

function(gfx_compile_shaders TARGET)
    cmake_parse_arguments(
        ARG
        ""
        "OUTPUT_DIR"
        "SHADERS"
        ${ARGN}
    )

    if(NOT ARG_SHADERS)
        message(FATAL_ERROR "gfx_compile_shaders: no SHADERS specified")
    endif()
    if(NOT ARG_OUTPUT_DIR)
        message(FATAL_ERROR "gfx_compile_shaders: no OUTPUT_DIR specified")
    endif()

    # Get the gfx_sc executable path
    set(GFX_SC_EXE "${CMAKE_SOURCE_DIR}/tools/gfx_sc${CMAKE_EXECUTABLE_SUFFIX}")

    # Get backend from target's compile definitions
    get_target_property(DEFS ${TARGET} COMPILE_DEFINITIONS)

    set(GFX_SC_LANG "")
    if("GFX_VULKAN" IN_LIST DEFS)
        set(GFX_SC_LANG "spirv")
    elseif("GFX_D3D11" IN_LIST DEFS)
        set(GFX_SC_LANG "hlsl5")
    elseif("GFX_METAL" IN_LIST DEFS)
        set(GFX_SC_LANG "msl")
    elseif("GFX_OPENGL" IN_LIST DEFS)
        set(GFX_SC_LANG "glsl430")
    else()
        message(FATAL_ERROR
            "gfx_compile_shaders(${TARGET}): No graphics backend specified.\n"
            "\n"
            "You must add exactly ONE backend flag to your target before calling gfx_compile_shaders().\n"
            "\n"
            "Available backends:\n"
            "  • GFX_VULKAN   - Vulkan (Windows, Linux, macOS)\n"
            "  • GFX_D3D11    - Direct3D 11 (Windows)\n"
            "  • GFX_METAL    - Metal (macOS, iOS)\n"
            "  • GFX_OPENGL   - OpenGL (Windows, Linux, macOS)\n"
            "\n"
            "Add this to your CMakeLists.txt BEFORE calling gfx_compile_shaders():\n"
            "\n"
            "  add_executable(${TARGET} ...)\n"
            "  target_compile_definitions(${TARGET} PRIVATE\n"
            "      GFX_VULKAN\n"
            "  )\n"
            "  target_link_libraries(${TARGET} PRIVATE gfx)\n"
            "  gfx_compile_shaders(${TARGET} SHADERS ... OUTPUT_DIR ...)\n"
            "\n"
            "Example for Vulkan on Linux:\n"
            "\n"
            "  add_executable(my_game src/main.c)\n"
            "  target_compile_definitions(my_game PRIVATE\n"
            "      GFX_GLFW\n"
            "      GFX_VULKAN\n"
            "  )\n"
            "  target_link_libraries(my_game PRIVATE gfx)\n"
            "  gfx_compile_shaders(my_game\n"
            "      SHADERS\n"
            "          shaders/triangle.glsl\n"
            "      OUTPUT_DIR\n"
            "          ${CMAKE_BINARY_DIR}/generated/shaders\n"
            "  )\n"
        )
    endif()

    file(MAKE_DIRECTORY ${ARG_OUTPUT_DIR})

    foreach(SHADER_PATH ${ARG_SHADERS})
        if(NOT IS_ABSOLUTE ${SHADER_PATH})
            set(SHADER_PATH ${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_PATH})
        endif()

        get_filename_component(SHADER_NAME ${SHADER_PATH} NAME_WE)
        set(OUT_HEADER "${ARG_OUTPUT_DIR}/${SHADER_NAME}.glsl.h")

        add_custom_command(
            OUTPUT  ${OUT_HEADER}
            COMMAND ${GFX_SC_EXE}
                    --input  ${SHADER_PATH}
                    --output ${OUT_HEADER}
                    --lang   ${GFX_SC_LANG}
            DEPENDS
                    ${SHADER_PATH}
                    gfx_sc
            COMMENT "gfx_sc: compiling ${SHADER_NAME}.glsl [${GFX_SC_LANG}]"
            VERBATIM
        )

        set_source_files_properties(${OUT_HEADER} PROPERTIES GENERATED TRUE)
        target_sources(${TARGET} PRIVATE ${OUT_HEADER})
    endforeach()

    target_include_directories(${TARGET} PRIVATE ${ARG_OUTPUT_DIR})
endfunction()
