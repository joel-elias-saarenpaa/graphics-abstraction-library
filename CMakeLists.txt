cmake_minimum_required(VERSION 3.5...3.10)

project(graphics_library C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# OpenGL
find_package(OpenGL REQUIRED)

# External libs
# - glfw
# - glad
add_subdirectory(ext)

# Cross-platform Graphics Library
set(GFX_LIB_NAME gfx)
add_library(${GFX_LIB_NAME} INTERFACE 
	${CMAKE_SOURCE_DIR}/include/gfx/gfx.h
)
target_include_directories(${GFX_LIB_NAME} INTERFACE 
	${CMAKE_SOURCE_DIR}/include/gfx
)
target_link_libraries(${GFX_LIB_NAME} INTERFACE
	OpenGL::GL
	vecmath
)

# # Engine's Renderer Library
# set(RENDERER_LIB_NAME engine_renderer_lib)
# add_library(${RENDERER_LIB_NAME} INTERFACE 
# 	${CMAKE_SOURCE_DIR}/include/engine/renderer/renderer.h
# )
# target_include_directories(${RENDERER_LIB_NAME} INTERFACE 
# 	${CMAKE_SOURCE_DIR}/include/engine/renderer
# )
# target_link_libraries(${RENDERER_LIB_NAME} INTERFACE 
#   ${GFX_LIB_NAME}
# )

# GLFW Example
set(EXAMPLE_GLFW_APP_NAME example_glfw_app)
add_executable(${EXAMPLE_GLFW_APP_NAME}
    ${CMAKE_SOURCE_DIR}/src/examples/example_app_glfw.c
)
target_link_libraries(${EXAMPLE_GLFW_APP_NAME}
  PRIVATE glfw
  PRIVATE glad
)

# Hello Triangle Example
set(EXAMPLE_GFXLIB_HELLOTRIANGLE_NAME example_gfxlib_hellotriangle)
add_executable(${EXAMPLE_GFXLIB_HELLOTRIANGLE_NAME}
    ${CMAKE_SOURCE_DIR}/src/examples/example_gfxlib_hellotriangle.c
)
target_link_libraries(${EXAMPLE_GFXLIB_HELLOTRIANGLE_NAME}
  PRIVATE ${GFX_LIB_NAME}
  PRIVATE glfw
  PRIVATE glad
)

# Post Processing Example
set(EXAMPLE_GFXLIB_POSTPROCESSING_NAME example_gfxlib_postprocessing)
add_executable(${EXAMPLE_GFXLIB_POSTPROCESSING_NAME}
    ${CMAKE_SOURCE_DIR}/src/examples/example_gfxlib_postprocessing.c
)
target_link_libraries(${EXAMPLE_GFXLIB_POSTPROCESSING_NAME}
  PRIVATE ${GFX_LIB_NAME}
  PRIVATE glfw
  PRIVATE glad
)

# Compute Particles Example
set(EXAMPLE_GFXLIB_COMPUTEPARTICLES_NAME example_gfxlib_computeparticles)
add_executable(${EXAMPLE_GFXLIB_COMPUTEPARTICLES_NAME}
    ${CMAKE_SOURCE_DIR}/src/examples/example_gfxlib_computeparticles.c
)
target_link_libraries(${EXAMPLE_GFXLIB_COMPUTEPARTICLES_NAME}
  PRIVATE ${GFX_LIB_NAME}
  PRIVATE glfw
  PRIVATE glad
)

