#define GFX_GLFW_IMPL
#define GFX_DEBUG
// #define GFX_OPENGL
#define GFX_VULKAN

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

#if defined( GFX_OPENGL )
#define GLFW_INCLUDE_NONE
#elif defined( GFX_VULKAN )
#define GLFW_INCLUDE_VULKAN
#endif

#include <GLFW/glfw3.h>
#endif

typedef struct
{
  GLFWwindow *window;
  int width;
  int height;
  gfx_pixel_format format;
} gfx_glfw_swapchain_desc;

GLFWwindow *gfx_glfw_create_window( const uint32_t w, const uint32_t h,
  const char *title, GLFWmonitor *monitor, GLFWwindow *share );
void gfx_glfw_destroy_window( GLFWwindow *window );

gfx_swapchain_desc gfx_glfw_swapchain( const gfx_glfw_swapchain_desc *desc );

void gfx_glfw_initialize( void );
void gfx_glfw_shut( void );

// IMPLEMENTATION

#ifdef GFX_GLFW_IMPL

#if defined( GFX_OPENGL )

static bool _GFX_GLFW_GL_INITIALIZED;

static void _gfx_glfw_gl_swap( void *user_data )
{
  glfwSwapBuffers( (GLFWwindow *)user_data );
}

static void _gfx_glfw_gl_createctx( void *user_data )
{
  glfwMakeContextCurrent( (GLFWwindow *)user_data );
}

#elif defined( GFX_VULKAN )

#endif

GLFWwindow *gfx_glfw_create_window( const uint32_t w, const uint32_t h,
  const char *title, GLFWmonitor *monitor, GLFWwindow *share )
{

#if defined( GFX_OPENGL )
  GFX_ASSERT( _GFX_GLFW_GL_INITIALIZED );
  glfwWindowHint( GLFW_CONTEXT_VERSION_MAJOR, 4 );
  glfwWindowHint( GLFW_CONTEXT_VERSION_MINOR, 6 );
  glfwWindowHint( GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE );
#elif defined( GFX_VULKAN )
  glfwWindowHint( GLFW_CLIENT_API, GLFW_NO_API );

  // Because handling resized windows takes special care that we'll look into
  // later, disable it for now with another window hint call:
  glfwWindowHint( GLFW_RESIZABLE, GLFW_FALSE );
#endif

  GLFWwindow *window = glfwCreateWindow( w, h, title, monitor, share );
  GFX_ASSERT( window );

#if defined( GFX_OPENGL )
  glfwMakeContextCurrent( window );
  const int version = gladLoadGL();
  GFX_ASSERT( version != 0 );

  glfwSwapInterval( 1 );
#elif defined( GFX_VULKAN )

#endif

  return window;
}

void gfx_glfw_destroy_window( GLFWwindow *window )
{
  glfwDestroyWindow( window );
}

gfx_swapchain_desc gfx_glfw_swapchain( const gfx_glfw_swapchain_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  gfx_swapchain_desc _desc = { 0 };
  _desc.width              = desc->width;
  _desc.height             = desc->height;
  _desc.format             = desc->format;

  GFX_ASSERT( _GFX_IS_INITIALIZED );

#if defined( GFX_OPENGL )
  _desc.opengl.user_data = desc->window;
  _desc.opengl.present   = _gfx_glfw_gl_swap;
  _desc.opengl.createctx = _gfx_glfw_gl_createctx;
#elif defined( GFX_VULKAN )
  VkSurfaceKHR surface;
  VkResult result = glfwCreateWindowSurface(
    _gfx_vk_state->instance, desc->window, NULL, &surface );
  GFX_ASSERT( result == VK_SUCCESS );

  _desc.vulkan.surface = surface;
#endif

  return _desc;
}

void gfx_glfw_init( gfx_environment_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  glfwInit();

#if defined( GFX_OPENGL )
  GFX_ASSERT( !_GFX_GLFW_GL_INITIALIZED );
  _GFX_GLFW_GL_INITIALIZED = true;
#elif defined( GFX_VULKAN )

  uint32_t inst_ext_count = 0;
  const char **pp_inst_ext_names =
    glfwGetRequiredInstanceExtensions( &inst_ext_count );

  GFX_ASSERT( pp_inst_ext_names );

  desc->backend.vulkan.required_instance_extensions      = pp_inst_ext_names;
  desc->backend.vulkan.required_instance_extension_count = inst_ext_count;

  gfx_init( desc );

#endif
}

void gfx_glfw_shut( void )
{
#if defined( GFX_OPENGL )
  GFX_ASSERT( _GFX_GLFW_GL_INITIALIZED );
  _GFX_GLFW_GL_INITIALIZED = false;
#elif defined( GFX_VULKAN )
  // vkDestroySurfaceKHR(
  //   _GFX_GLFW_VK_STATE->instance, _GFX_GLFW_VK_STATE->surface, NULL );
  // vkDestroyInstance( _GFX_GLFW_VK_STATE->instance, NULL );
#endif

  gfx_shut();
  glfwTerminate();
}

void gfx_glfw_begin_frame( GLFWwindow *window )
{
  GFX_UNUSED( window );
#if defined( GFX_OPENGL )
  glfwMakeContextCurrent( window );
#elif defined( GFX_VULKAN )
  glfwPollEvents();
#endif
}

void gfx_glfw_end_frame()
{
#if defined( GFX_OPENGL )
  glfwSwapBuffers( (GLFWwindow *)user_data );
  glfwPollEvents();
#elif defined( GFX_VULKAN )
#endif
}

#endif // GFX_GLFW_IMPL
#endif // GFX_GLUE_H_
