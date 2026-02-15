# GLFW
option(GLFW_BUILD_EXAMPLES  "" OFF)
option(GLFW_BUILD_TESTS 	"" OFF)
option(GLFW_BUILD_DOCS 		"" OFF)
option(GLFW_INSTALL 		"" OFF)

add_subdirectory(glfw-3.4)
set_target_properties(glfw update_mappings PROPERTIES FOLDER "ext/glfw-3.4")

# Glad
add_subdirectory(glad_opengl_46_core)

# Vecmath
add_subdirectory(vecmath)

# Assimp
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE) 
set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(assimp_6.0.4)

# Stbi Image
add_subdirectory(stb_image)
