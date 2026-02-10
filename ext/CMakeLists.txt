# GLFW
option(GLFW_BUILD_EXAMPLES  "" OFF)
option(GLFW_BUILD_TESTS 	"" OFF)
option(GLFW_BUILD_DOCS 		"" OFF)
option(GLFW_INSTALL 		"" OFF)

add_subdirectory(glfw-3.4)
set_target_properties(glfw update_mappings PROPERTIES FOLDER "ext/glfw-3.4")

# Glad (GLFW)
# set(EXT_GLFW_DIR ${CMAKE_CURRENT_SOURCE_DIR}/glfw-3.4)
# add_library(glad "${EXT_GLFW_DIR}/deps/glad/src/glad.c")
# target_include_directories(glad PUBLIC 
	# "${EXT_GLFW_DIR}/deps/glad/include"
	# "${EXT_GLFW_DIR}/deps/glfw/deps"
# )

# Glad
add_subdirectory(glad_opengl_46_core)

# Vecmath
add_subdirectory(vecmath)
