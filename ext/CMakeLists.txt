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
set(GLAD_LIB_NAME glad)
set(EXT_GLAD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/glad_opengl_33_core)
add_library(${GLAD_LIB_NAME} STATIC 
	${EXT_GLAD_DIR}/src/glad.c
)
set_target_properties(${GLAD_LIB_NAME}  PROPERTIES FOLDER ext/${GLAD_LIB_NAME})
target_include_directories(${GLAD_LIB_NAME} INTERFACE 
	$<BUILD_INTERFACE:${EXT_GLAD_DIR}/include>
	$<INSTALL_INTERFACE:include>
)
target_include_directories(${GLAD_LIB_NAME} PUBLIC 
	${EXT_GLAD_DIR}/include
)
target_compile_definitions(${GLAD_LIB_NAME} PUBLIC GLAD_OPENGL_33_CORE)

