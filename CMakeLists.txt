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

# OpenGL
find_package(OpenGL REQUIRED)

# External libs
add_subdirectory(ext)

                                         



#  ██████  ███████ ██   ██     ██      ██ ██████  
# ██       ██       ██ ██      ██      ██ ██   ██ 
# ██   ███ █████     ███       ██      ██ ██████  
# ██    ██ ██       ██ ██      ██      ██ ██   ██ 
#  ██████  ██      ██   ██     ███████ ██ ██████  

# ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ ▄▄▄ 

# Cross-platform Graphics Library
add_library(gfx INTERFACE 
	${CMAKE_SOURCE_DIR}/include/gfx/gfx.h
)
target_include_directories(gfx INTERFACE 
	${CMAKE_SOURCE_DIR}/include/gfx
)
target_link_libraries(gfx INTERFACE
	OpenGL::GL
	vecmath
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
add_executable(glfw_ex_basic_app
    ${GLFW_EXAMPLES_PATH}/basic_app.c
)
target_link_libraries(glfw_ex_basic_app
  PRIVATE glfw
  PRIVATE glad
)



#  ▄████  ██████ ██  ██   ██     ██ █████▄ 
# ██  ▄▄▄ ██▄▄    ████    ██     ██ ██▄▄██ 
#  ▀███▀  ██     ██  ██   ██████ ██ ██▄▄█▀ 

# Hello Triangle Example
add_executable(gfx_ex_hello-triangle
  ${GFX_EXAMPLES_PATH}/hello-triangle.c
)
target_link_libraries(gfx_ex_hello-triangle
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
)

# Post Processing Example
add_executable(gfx_ex_post-processing
  ${GFX_EXAMPLES_PATH}/post-processing.c
)
target_link_libraries(gfx_ex_post-processing
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
)

# Compute Particles Example
add_executable(gfx_ex_compute-particles
  ${GFX_EXAMPLES_PATH}/compute-particles.c
)
target_link_libraries(gfx_ex_compute-particles
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
)

# Basic 3D-environment Example
add_executable(gfx_ex_basic-3d-environment
  ${GFX_EXAMPLES_PATH}/basic-3d-environment.c
)
target_link_libraries(gfx_ex_basic-3d-environment
  PRIVATE gfx
  PRIVATE glfw
  PRIVATE glad
  PRIVATE assimp 
  PRIVATE stb_image 
)
