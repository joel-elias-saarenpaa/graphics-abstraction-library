set(VECMATH_LIB_NAME vecmath)
set(EXT_VECMATH_DIR ${CMAKE_SOURCE_DIR}/ext/vecmath)
add_library(${VECMATH_LIB_NAME} INTERFACE 
	${EXT_VECMATH_DIR}/include/vecmath/vecmath.h
)
target_include_directories(${VECMATH_LIB_NAME} INTERFACE 
	${EXT_VECMATH_DIR}/include/vecmath
)
set_target_properties(${VECMATH_LIB_NAME} PROPERTIES FOLDER ext/${VECMATH_LIB_NAME})
