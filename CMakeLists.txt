# ██████  ██████   ██████       ██ ███████  ██████ ████████ 
# ██   ██ ██   ██ ██    ██      ██ ██      ██         ██    
# ██████  ██████  ██    ██      ██ █████   ██         ██    
# ██      ██   ██ ██    ██ ██   ██ ██      ██         ██    
# ██      ██   ██  ██████   █████  ███████  ██████    ██    

# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ 
                                                         
cmake_minimum_required(VERSION 3.5...3.10)

project(graphics_library C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# External libs
find_package(OpenGL REQUIRED)
find_package(Vulkan REQUIRED)
add_subdirectory(ext)





#  █████  ███████ ███████ ███████ ████████ ███████ 
# ██   ██ ██      ██      ██         ██    ██      
# ███████ ███████ ███████ █████      ██    ███████ 
# ██   ██      ██      ██ ██         ██         ██ 
# ██   ██ ███████ ███████ ███████    ██    ███████ 
                                                 
# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ 

                                         
set(ASSET_SOURCE_DIR  "${CMAKE_SOURCE_DIR}/assets")
set(ASSET_BUILD_DIR   "${CMAKE_BINARY_DIR}/assets")
set(ASSET_COPY_STAMP  "${CMAKE_BINARY_DIR}/assets_copy.stamp")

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
add_library(gfx INTERFACE 
	${CMAKE_SOURCE_DIR}/include/gfx/gfx.h
	${CMAKE_SOURCE_DIR}/include/gfx/gfx_glfw.h
)
target_include_directories(gfx INTERFACE 
	${CMAKE_SOURCE_DIR}/include/gfx
)
target_link_libraries(gfx INTERFACE
	OpenGL::GL
  Vulkan::Vulkan
	vecmath
)

target_compile_options(gfx INTERFACE -fsanitize=address)
target_link_options(gfx INTERFACE -fsanitize=address)




# ██████  ██       █████  ████████ ███████  ██████  ██████  ███    ███ 
# ██   ██ ██      ██   ██    ██    ██      ██    ██ ██   ██ ████  ████ 
# ██████  ██      ███████    ██    █████   ██    ██ ██████  ██ ████ ██ 
# ██      ██      ██   ██    ██    ██      ██    ██ ██   ██ ██  ██  ██ 
# ██      ███████ ██   ██    ██    ██       ██████  ██   ██ ██      ██ 

# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ 

add_library(platform INTERFACE 
	${CMAKE_SOURCE_DIR}/include/platform/platform.h
)
target_include_directories(platform INTERFACE 
	${CMAKE_SOURCE_DIR}/include/platform
)
target_link_libraries(platform INTERFACE
  glfw
  glad
)





# ███████ ██   ██  █████  ███    ███ ██████  ██      ███████ ███████ 
# ██       ██ ██  ██   ██ ████  ████ ██   ██ ██      ██      ██      
# █████     ███   ███████ ██ ████ ██ ██████  ██      █████   ███████ 
# ██       ██ ██  ██   ██ ██  ██  ██ ██      ██      ██           ██ 
# ███████ ██   ██ ██   ██ ██      ██ ██      ███████ ███████ ███████ 
                                                                   
# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ 

set(GLFW_EXAMPLES_PATH ${CMAKE_SOURCE_DIR}/src/examples/glfw)
set(GFX_EXAMPLES_PATH ${CMAKE_SOURCE_DIR}/src/examples/gfxlib)


#  ▄████  ██     ██████ ██     ██                       
# ██  ▄▄▄ ██     ██▄▄   ██ ▄█▄ ██                       
#  ▀███▀  ██████ ██      ▀██▀██▀                        

# Basic GLFW Window App
add_executable(glfw_basic_app
    ${GLFW_EXAMPLES_PATH}/basic_app.c
)
target_link_libraries(glfw_basic_app
  PRIVATE glfw
  PRIVATE glad
)



#  ▄████  ██████ ██  ██   ██     ██ █████▄ 
# ██  ▄▄▄ ██▄▄    ████    ██     ██ ██▄▄██ 
#  ▀███▀  ██     ██  ██   ██████ ██ ██▄▄█▀ 

# Hello Triangle Example
add_executable(hello-triangle
  ${GFX_EXAMPLES_PATH}/hello-triangle.c
)
target_link_libraries(hello-triangle
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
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

# Compute Particles Example
add_executable(compute-particles
  ${GFX_EXAMPLES_PATH}/compute-particles.c
)
target_link_libraries(compute-particles
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
)

# Basic 3D-environment Example
add_executable(basic-3d-environment
  ${GFX_EXAMPLES_PATH}/basic-3d-environment.c
)
target_link_libraries(basic-3d-environment
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
  PRIVATE assimp 
  PRIVATE stb_image 
)
add_dependencies(basic-3d-environment copy_assets)



# BVH Example
add_executable(bvh
  ${GFX_EXAMPLES_PATH}/bvh.c
)
target_link_libraries(bvh
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
  PRIVATE assimp 
  PRIVATE stb_image 
)
add_dependencies(bvh copy_assets)

# Global Illumination Path Tracing Example
add_executable(gi_path_tracing
  ${GFX_EXAMPLES_PATH}/gi_path_tracing.c
)
target_link_libraries(gi_path_tracing
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
  PRIVATE assimp 
  PRIVATE stb_image 
)
add_dependencies(gi_path_tracing copy_assets)
