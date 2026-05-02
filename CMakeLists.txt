# ██████  ██████   ██████       ██ ███████  ██████ ████████
# ██   ██ ██   ██ ██    ██      ██ ██      ██         ██
# ██████  ██████  ██    ██      ██ █████   ██         ██
# ██      ██   ██ ██    ██ ██   ██ ██      ██         ██
# ██      ██   ██  ██████   █████  ███████  ██████    ██

# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄

cmake_minimum_required(VERSION 3.21...3.28)

project(graphics_library C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)

# With CMake 3.21+ we can use the built-in PROJECT_IS_TOP_LEVEL variable.
option(GFX_BUILD_EXAMPLES "Build gfx example programs" ${PROJECT_IS_TOP_LEVEL})

# External libs
find_package(OpenGL REQUIRED)
find_package(Vulkan REQUIRED)
add_subdirectory(ext)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")




#  █████  ███████ ███████ ███████ ████████ ███████
# ██   ██ ██      ██      ██         ██    ██
# ███████ ███████ ███████ █████      ██    ███████
# ██   ██      ██      ██ ██         ██         ██
# ██   ██ ███████ ███████ ███████    ██    ███████

# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄


set(ASSET_SOURCE_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/assets")
set(ASSET_BUILD_DIR   "${CMAKE_CURRENT_BINARY_DIR}/assets")
set(ASSET_COPY_STAMP  "${CMAKE_CURRENT_BINARY_DIR}/assets_copy.stamp")

if (WIN32)

  # /E   - copy subdirectories (including empty)
  # /XO  - exclude older files (only copy changed/new)
  # /FFT - safer timestamp comparison on Windows
  # /R:0 - no retries
  # /W:0 - no wait
  add_custom_command(
        OUTPUT ${ASSET_COPY_STAMP}
        COMMAND ${CMAKE_COMMAND} -E make_directory "${ASSET_BUILD_DIR}"
        COMMAND robocopy "${ASSET_SOURCE_DIR}" "${ASSET_BUILD_DIR}" /E /XO /FFT /R:0 /W:0
                || IF %ERRORLEVEL% LSS 8 (EXIT /B 0) ELSE (EXIT /B %ERRORLEVEL%)
        COMMAND ${CMAKE_COMMAND} -E touch "${ASSET_COPY_STAMP}"
        COMMENT "Syncing assets -> build directory (Windows)"
        VERBATIM
    )

  add_custom_target(copy_assets ALL
        DEPENDS ${ASSET_COPY_STAMP}
    )

else()

  # No-op target on non-Windows platforms
  add_custom_target(copy_assets ALL)

endif()





#  ██████  ███████ ██   ██     ██      ██ ██████
# ██       ██       ██ ██      ██      ██ ██   ██
# ██   ███ █████     ███       ██      ██ ██████
# ██    ██ ██       ██ ██      ██      ██ ██   ██
#  ██████  ██      ██   ██     ███████ ██ ██████

# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄

# Cross-platform Graphics Library
add_library(gfx
  # HEADERS

  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/app/gfx_app.h

  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/platform/gfx_events.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/platform/gfx_keys.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/platform/gfx_platform.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/platform/gfx_glfw.h

  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/rendering/gfx_rendering.h

  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/gfx.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/gfx_common.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/gfx_logging.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/gfx_memory.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/gfx_time.h

  # SOURCES
  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/app/gfx_app.c

  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/platform/gfx_events.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/platform/gfx_platform.c

  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/rendering/gfx_rendering.c
  # ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/rendering/gfx_opengl.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/rendering/gfx_vulkan.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/rendering/gfx_vma_impl.cpp

  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/gfx_logging.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/gfx_memory.c
  ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx/gfx_time.c

)
target_include_directories(gfx PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx
  ${CMAKE_CURRENT_SOURCE_DIR}/ext/vma
)
target_link_libraries(gfx PUBLIC
    # TODO: only include backend specifics based on user selected backend
    OpenGL::GL
    Vulkan::Vulkan
    vecmath
    glfw
    glad
)
target_compile_definitions(gfx PUBLIC
    $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:GFX_DEBUG>
)
# GPUOpen::VulkanMemoryAllocator is C++, so gfx_vulkan.h gets wrongly compiled as a C++ header
set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx/rendering/gfx_vulkan.h
    PROPERTIES LANGUAGE C
)


# GFX Shader Compiler — always built with release-level optimization,
# regardless of the parent project's CMAKE_BUILD_TYPE.
add_executable(gfx_sc
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx_sc/gfx_sc_main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx_sc/gfx_sc_parser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx_sc/gfx_sc_compiler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gfx_sc/gfx_sc_generator.cpp
)
target_include_directories(gfx_sc PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include/gfx_sc
)

target_link_libraries(gfx_sc PRIVATE
  glslang
  SPIRV
  glslang-default-resource-limits
  SPIRV-Tools-opt
  spirv-cross-core
  spirv-cross-glsl
  spirv-cross-hlsl
  spirv-cross-msl
)

# Copy binary to gfx's own tools/ directory after build.
# When consumed as a subdirectory, this resolves to <consumer>/ext/gfx/tools/.
set(GFX_TOOLS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tools" CACHE PATH "gfx tools directory")
add_custom_command(TARGET gfx_sc POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "${GFX_TOOLS_DIR}"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          $<TARGET_FILE:gfx_sc>
          "${GFX_TOOLS_DIR}/$<TARGET_FILE_NAME:gfx_sc>"
  COMMENT "Copying gfx_sc to tools/"
)

# Make gfx (and therefore every consumer that links gfx) depend on gfx_sc.
add_dependencies(gfx gfx_sc)

# Include the gfx_compile_shaders() helper function
# This makes it available to any project that does add_subdirectory(ext/gfx)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/gfx.cmake)

# ███████ ██   ██  █████  ███    ███ ██████  ██      ███████ ███████
# ██       ██ ██  ██   ██ ████  ████ ██   ██ ██      ██      ██
# █████     ███   ███████ ██ ████ ██ ██████  ██      █████   ███████
# ██       ██ ██  ██   ██ ██  ██  ██ ██      ██      ██           ██
# ███████ ██   ██ ██   ██ ██      ██ ██      ███████ ███████ ███████

# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄

if(GFX_BUILD_EXAMPLES)
  set(GFX_EXAMPLES_PATH ${CMAKE_CURRENT_SOURCE_DIR}/src/examples)
  set(GFX_EXAMPLE_SHADERS_SRC_PATH ${CMAKE_CURRENT_SOURCE_DIR}/shaders/examples)
  set(GFX_EXAMPLE_SHADERS_OUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/include/examples/generated/shaders)


  #  ▄████  ██████ ██  ██   ██     ██ █████▄
  # ██  ▄▄▄ ██▄▄    ████    ██     ██ ██▄▄██
  #  ▀███▀  ██     ██  ██   ██████ ██ ██▄▄█▀

  set(GFX_PLATFORM GLFW   CACHE STRING "Platform backend")
  set(GFX_RENDERER VULKAN CACHE STRING "Renderer backend")
  gfx_set_backend(gfx
      PLATFORM ${GFX_PLATFORM}
      RENDERER ${GFX_RENDERER}
  )

  # Hello Triangle Example
  add_executable(hello-triangle
      ${GFX_EXAMPLES_PATH}/hello-triangle.c
  )
  target_link_libraries(hello-triangle
      PRIVATE gfx
      PRIVATE glfw
      PRIVATE glad
  )
  target_include_directories(hello-triangle PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/include/examples
  )
  gfx_set_backend(hello-triangle
      PLATFORM ${GFX_PLATFORM}
      RENDERER ${GFX_RENDERER}
  )
  gfx_compile_shaders(hello-triangle
      SHADERS
          ${GFX_EXAMPLE_SHADERS_SRC_PATH}/hello-triangle/triangle.glsl
      OUTPUT_DIR
          ${GFX_EXAMPLE_SHADERS_OUT_PATH}/hello-triangle
  )

  # Post Processing Example
  add_executable(post-processing
      ${GFX_EXAMPLES_PATH}/post-processing.c
  )
  target_link_libraries(post-processing
      PRIVATE gfx
      PRIVATE glfw
      PRIVATE glad
  )
  target_include_directories(post-processing PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/include/examples
  )
  gfx_set_backend(post-processing
      PLATFORM ${GFX_PLATFORM}
      RENDERER ${GFX_RENDERER}
  )
  gfx_compile_shaders(post-processing
      SHADERS
          ${GFX_EXAMPLE_SHADERS_SRC_PATH}/post-processing/geometry.glsl
          ${GFX_EXAMPLE_SHADERS_SRC_PATH}/post-processing/postprocess.glsl
      OUTPUT_DIR
          ${GFX_EXAMPLE_SHADERS_OUT_PATH}/post-processing
  )


  # # Compute Particles Example
  # add_executable(compute-particles
  #     ${GFX_EXAMPLES_PATH}/compute-particles.c
  # )
  # target_link_libraries(compute-particles
  #     PRIVATE gfx
  #     PRIVATE glfw
  #     PRIVATE glad
  # )
  #
  # # Basic 3D-environment Example
  # add_executable(basic-3d-environment
  #     ${GFX_EXAMPLES_PATH}/basic-3d-environment.c
  # )
  # target_link_libraries(basic-3d-environment
  #     PRIVATE gfx
  #     PRIVATE glfw
  #     PRIVATE glad
  #     PRIVATE assimp
  #     PRIVATE stb_image
  # )
  # add_dependencies(basic-3d-environment copy_assets)
  #
  # # BVH Example
  # add_executable(bvh
  #     ${GFX_EXAMPLES_PATH}/bvh.c
  # )
  # target_link_libraries(bvh
  #     PRIVATE gfx
  #     PRIVATE glfw
  #     PRIVATE glad
  #     PRIVATE assimp
  #     PRIVATE stb_image
  # )
  # add_dependencies(bvh copy_assets)
  #
  # # Global Illumination Path Tracing Example
  # add_executable(gi_path_tracing
  #     ${GFX_EXAMPLES_PATH}/gi_path_tracing.c
  # )
  # target_link_libraries(gi_path_tracing
  #     PRIVATE gfx
  #     PRIVATE glfw
  #     PRIVATE glad
  #     PRIVATE assimp
  #     PRIVATE stb_image
  # )
  # add_dependencies(gi_path_tracing copy_assets)

endif() # GFX_BUILD_EXAMPLES
