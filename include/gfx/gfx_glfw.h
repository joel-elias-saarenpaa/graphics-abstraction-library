#define GFX_GLFW_IMPL
#define GFX_DEBUG
#define GFX_OPENGL
// #define GFX_VULKAN

#ifndef GFX_GLUE_H_
#define GFX_GLUE_H_

#include "gfx.h"

#include <stdbool.h> // bool
#include <stdint.h>  // untXX_t

#ifndef GLAD
#define GLAD
#include <glad/glad.h>
#endif

#ifndef GLFW
#define GLFW

#if defined(GFX_OPENGL)
#define GLFW_INCLUDE_NONE
#elif defined(GFX_VULKAN)
#define GLFW_INCLUDE_VULKAN
#endif

#include <GLFW/glfw3.h>
#endif

typedef struct {
  GLFWwindow *window;
  int width;
  int height;
  gfx_pixel_format format;
} gfx_glfw_swapchain_desc;

GLFWwindow *gfx_glfw_create_window(const uint32_t w, const uint32_t h,
  const char *title, GLFWmonitor *monitor, GLFWwindow *share);
void gfx_glfw_destroy_window(GLFWwindow *window);

gfx_swapchain_desc gfx_glfw_swapchain(const gfx_glfw_swapchain_desc *desc);

void gfx_glfw_initialize(void);
void gfx_glfw_shut(void);

// IMPLEMENTATION

#ifdef GFX_GLFW_IMPL

#if defined(GFX_OPENGL)

static bool _GFX_GLFW_GL_INITIALIZED;

static void _gfx_glfw_gl_swap(void *user_data) {
  glfwSwapBuffers((GLFWwindow *)user_data);
}

static void _gfx_glfw_gl_createctx(void *user_data) {
  glfwMakeContextCurrent((GLFWwindow *)user_data);
}

#elif defined(GFX_VULKAN)

typedef struct {
  _gfx_mem_pool_t glfw_window_pool;
  _gfx_mem_pool_t vk_surface_pool;

  VkApplicationInfo app_info;
  VkInstanceCreateInfo create_info;
  VkInstance instance;
  VkSurfaceKHR surface;
} _gfx_glfw_vk_t;
static _gfx_glfw_vk_t *_GFX_GLFW_VK_STATE;
static bool _GFX_GLFW_VK_INITIALIZED;

#endif

GLFWwindow *gfx_glfw_create_window(const uint32_t w, const uint32_t h,
  const char *title, GLFWmonitor *monitor, GLFWwindow *share) {

#if defined(GFX_OPENGL)
  GFX_ASSERT(_GFX_GLFW_GL_INITIALIZED);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#elif defined(GFX_VULKAN)
  GFX_ASSERT(_GFX_GLFW_VK_INITIALIZED);

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

  // Because handling resized windows takes special care that we'll look into
  // later, disable it for now with another window hint call:
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
#endif

  GLFWwindow *window = glfwCreateWindow(w, h, title, monitor, share);
  GFX_ASSERT(window);

#if defined(GFX_OPENGL)
  glfwMakeContextCurrent(window);
  const int version = gladLoadGL();
  GFX_ASSERT(version != 0);

  glfwSwapInterval(1);
#elif defined(GFX_VULKAN)

#endif

  return window;
}

void gfx_glfw_destroy_window(GLFWwindow *window) {
  glfwDestroyWindow(window);
}

gfx_swapchain_desc gfx_glfw_swapchain(const gfx_glfw_swapchain_desc *desc) {
  GFX_UNUSED(desc);
  GFX_ASSERT(desc);

  gfx_swapchain_desc _desc = {0};
  _desc.width              = desc->width;
  _desc.height             = desc->height;
  _desc.format             = desc->format;

#if defined(GFX_OPENGL)
  _desc.opengl.user_data = desc->window;
  _desc.opengl.present   = _gfx_glfw_gl_swap;
  _desc.opengl.createctx = _gfx_glfw_gl_createctx;
#elif defined(GFX_VULKAN)
  GFX_ASSERT(_GFX_GLFW_VK_INITIALIZED);

  VkSurfaceKHR surface;
  VkResult result = glfwCreateWindowSurface(
    _GFX_GLFW_VK_STATE->instance, desc->window, NULL, &surface);
  GFX_ASSERT(result == VK_SUCCESS);

  _desc.vulkan.surface = surface;

#endif

  return _desc;
}

void gfx_glfw_init(void) {
  glfwInit();

#if defined(GFX_OPENGL)
  GFX_ASSERT(!_GFX_GLFW_GL_INITIALIZED);
  _GFX_GLFW_GL_INITIALIZED = true;
#elif defined(GFX_VULKAN)
  GFX_ASSERT(!_GFX_GLFW_VK_INITIALIZED);

  _GFX_GLFW_VK_STATE = GFX_ALLOC(sizeof(_gfx_glfw_vk_t));

  _gfx_mem_pool_init(
    &_GFX_GLFW_VK_STATE->glfw_window_pool, sizeof(GLFWwindow *), 64);

  // Optional app info
  _GFX_GLFW_VK_STATE->app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  // app_info.pApplicationName   = title;
  _GFX_GLFW_VK_STATE->app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  _GFX_GLFW_VK_STATE->app_info.pEngineName        = "No Engine";
  _GFX_GLFW_VK_STATE->app_info.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
  _GFX_GLFW_VK_STATE->app_info.apiVersion         = VK_API_VERSION_1_0;

  // Tells the Vulkan driver which extensions and validation layers to use (not
  // optional)
  _GFX_GLFW_VK_STATE->create_info.sType =
    VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  _GFX_GLFW_VK_STATE->create_info.pApplicationInfo =
    &_GFX_GLFW_VK_STATE->app_info;

  // Extensions
  uint32_t num_glfw_ext = 0;
  const char **glfw_extensions;
  glfw_extensions = glfwGetRequiredInstanceExtensions(&num_glfw_ext);
  _GFX_GLFW_VK_STATE->create_info.enabledExtensionCount   = num_glfw_ext;
  _GFX_GLFW_VK_STATE->create_info.ppEnabledExtensionNames = glfw_extensions;
  _GFX_GLFW_VK_STATE->create_info.enabledLayerCount =
    0; // Validation layers are disabled for now

  VkInstance instance;
  VkResult result =
    vkCreateInstance(&_GFX_GLFW_VK_STATE->create_info, NULL, &instance);
  switch (result) {
  case VK_SUCCESS:
    // Yay!
    break;
  case VK_ERROR_INCOMPATIBLE_DRIVER:
    // No Vulkan-compatible driver found
    GFX_ASSERT(0);
  case VK_ERROR_EXTENSION_NOT_PRESENT:
    // A requested extension isn't supported
    GFX_ASSERT(0);
  case VK_ERROR_LAYER_NOT_PRESENT:
    // A requested validation layer isn't available
    GFX_ASSERT(0);
  default:
    GFX_ASSERT(0);
  }

  // uint32_t num_extensions = 0;
  // vkEnumerateInstanceExtensionProperties(NULL, &num_extensions, NULL);
  // VkExtensionProperties *ext_properites =
  //   GFX_ALLOC(sizeof(VkExtensionProperties) * num_extensions);
  // vkEnumerateInstanceExtensionProperties(NULL, &num_extensions,
  // ext_properites);

  _GFX_GLFW_VK_INITIALIZED = true;
#endif
}

void gfx_glfw_shut(void) {
#if defined(GFX_OPENGL)
  GFX_ASSERT(_GFX_GLFW_GL_INITIALIZED);
  _GFX_GLFW_GL_INITIALIZED = false;
#elif defined(GFX_VULKAN)
  GFX_ASSERT(_GFX_GLFW_VK_INITIALIZED);
  GFX_ASSERT(_GFX_GLFW_VK_STATE);

  vkDestroySurfaceKHR(
    _GFX_GLFW_VK_STATE->instance, _GFX_GLFW_VK_STATE->surface, NULL);
  vkDestroyInstance(_GFX_GLFW_VK_STATE->instance, NULL);

  GFX_FREE(_GFX_GLFW_VK_STATE);

  _GFX_GLFW_VK_INITIALIZED = false;
#endif

  glfwTerminate();
}

#endif // GFX_GLFW_IMPL
#endif // GFX_GLUE_H_
