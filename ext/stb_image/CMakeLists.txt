set(STB_IMAGE_LIB_NAME stb_image)
set(EXT_STB_IMAGE_DIR ${CMAKE_SOURCE_DIR}/ext/stb_image)
add_library(${STB_IMAGE_LIB_NAME} INTERFACE 
	${EXT_STB_IMAGE_DIR}/include/stb/stb_image.h
)
target_include_directories(${STB_IMAGE_LIB_NAME} INTERFACE 
  ${EXT_STB_IMAGE_DIR}/include/stb
)
set_target_properties(${STB_IMAGE_LIB_NAME} PROPERTIES FOLDER ext/${STB_IMAGE_LIB_NAME})
