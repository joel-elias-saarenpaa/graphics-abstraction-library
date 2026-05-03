# Built from source (fast, header-only or tiny)
add_subdirectory(glad_opengl_46_core)
add_subdirectory(vecmath)
add_subdirectory(stb_image)

# Fix Unity build conflict with Windows SDK
set_target_properties(glad PROPERTIES
    UNITY_BUILD OFF
)
