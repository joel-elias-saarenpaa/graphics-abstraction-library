set(GLAD_LIB_NAME glad)
set(EXT_GLAD_DIR ${CMAKE_SOURCE_DIR}/ext/glad_opengl_46_core)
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
target_compile_definitions(${GLAD_LIB_NAME} PUBLIC GLAD_OPENGL_46_CORE)
