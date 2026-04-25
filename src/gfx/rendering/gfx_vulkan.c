#ifndef GFX_VULKAN_H_
#define GFX_VULKAN_H_

#include "rendering/gfx_rendering.h"
#include "gfx_logging.h"

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>

#if defined( GFX_GLFW )
#include "GLFW/glfw3.h"
#endif

// Resource Types

typedef struct
{
  VkBuffer vk_buf;
  VmaAllocation vma_allocation;

  VkDeviceSize requested_size;
  VkDeviceSize slot_size;
  uint32_t num_in_flight_slots;
  void *mapped_ptr; // NULL for immutable
  uint32_t memory_type_idx;
  bool is_host_coherent;
} _gfx_vk_buffer_t;
typedef _gfx_vk_buffer_t _gfx_buffer_t;

typedef struct
{
  float todo;
} _gfx_vk_image_t;
typedef _gfx_vk_image_t _gfx_image_t;

typedef struct
{
  VkImageView vk_view;
} _gfx_vk_view_t;
typedef _gfx_vk_view_t _gfx_view_t;

typedef struct
{
  float todo;
} _gfx_vk_texture_view_t;
typedef _gfx_vk_texture_view_t _vk_texture_view_t;

typedef struct
{
  float todo;
} _gfx_vk_sampler_t;
typedef _gfx_vk_sampler_t _gfx_sampler_t;

typedef struct
{
} _gfx_vk_swapchain_t;
typedef _gfx_vk_swapchain_t _gfx_swapchain_t;

// Shader Types

typedef struct
{
  float todo;
} _gfx_vk_shader_attribute_t;

typedef struct
{
  float todo;
} _gfx_vk_uniform_t;

typedef struct
{
  float todo;
} _gfx_vk_uniform_block_t;

typedef struct
{
  float todo;
} _gfx_vk_shader_storage_t;

typedef struct
{
  float todo;
} _gfx_vk_shader_image_t;

typedef struct
{
  bool has_vs;
  bool has_fs;
  bool has_cs;

  union
  {
    struct
    {
      VkShaderModule vs;
      VkPipelineShaderStageCreateInfo vs_stage_create_info;
      VkShaderModule fs;
      VkPipelineShaderStageCreateInfo fs_stage_create_info;

      const gfx_vertex_attribute *vs_attrs;
      uint32_t vs_num_attrs;
    };
    VkShaderModule cs;
    VkPipelineShaderStageCreateInfo cs_stage_create_info;
  };

  // Shared by both graphics and compute shaders
  VkPipelineLayout pipeline_layout;
  VkDescriptorSetLayout *set_layouts; // one per set
  uint32_t num_set_layouts;

  VkDescriptorSet *frame_sets;

} _gfx_vk_shader_t;
typedef _gfx_vk_shader_t _gfx_shader_t;

// Pipeline Types

typedef struct
{
  float todo;
} _gfx_vk_pipeline_attribute_t;

typedef struct
{
  bool is_compute;
  VkPipeline vk_pipeline;
  const _gfx_shader_t *shader;
} _gfx_vk_pipeline_t;
typedef _gfx_vk_pipeline_t _gfx_pipeline_t;

// Vulkan Backend - Vulkan State

#define _GFX_VK_FRAME_UNIFORM_RING_BUFFER_SIZE                                 \
  ( 16 * 1024 * 1024 ) // 16 MB per frame times GFX_MAX_FRAMES_IN_FLIGHT
typedef struct
{
  VkBuffer buffer;
  VmaAllocation allocation;
  void *mapped;
  uint32_t head;
  uint32_t capacity;
  VkDescriptorSet set;
} _gfx_vk_frame_uniform_ring;

typedef struct
{
#if defined( GFX_DEBUG )
  VkDebugUtilsMessengerEXT debug_messenger;
#endif

  VkInstance instance;
  VkSurfaceKHR surface;
  VkPhysicalDevice physical_device;
  VkPhysicalDeviceProperties physical_device_properties;
  VkDevice logical_device;
  uint32_t graphics_queue_family_idx;
  VkQueue graphics_queue;
  VkQueue present_queue;
  char single_queue;

  VmaAllocator vma_allocator;

  VkSwapchainKHR vk_swapchain;
  VkImage *vk_swapchain_images;
  uint32_t num_vk_swapchain_images;
  VkImageView *vk_swapchain_views;
  uint32_t num_vk_swapchain_views;
  VkFormat swapchain_format;
  VkExtent2D swapchain_extent;

  VkDescriptorPool descriptor_pool;

  uint32_t in_flight_frame_idx;
  uint32_t current_swapchain_image_idx;
  struct
  {
    VkCommandPool command_pool;
    VkCommandBuffer command_buffer;
    VkCommandBuffer stream_command_buffer;
    VkFence fence;
    VkSemaphore image_available;
    _gfx_vk_frame_uniform_ring ring;

    // Pending dynamic offsets accumulated by use_uniforms() for the next draw
    // call
    // Reset after each draw
    uint32_t pending_dynamic_offsets[GFX_MAX_SETS_PER_SHADER *
                                     GFX_MAX_UNIFORMBLOCK_BINDSLOTS];
    uint32_t pending_dynamic_offset_count;

  } in_flight_frames[GFX_MAX_FRAMES_IN_FLIGHT];

  VkSemaphore *render_finished_semaphores;
  uint32_t num_render_finished_semaphores;

  const _gfx_pipeline_t *current_pipeline;

} _gfx_vk_state_t;

static _gfx_vk_state_t *_VK;

// Vulkan Backend - Functions

VKAPI_ATTR VkBool32 VKAPI_CALL _gfx_vk_debug_callback(
  VkDebugUtilsMessageSeverityFlagBitsEXT severity,
  VkDebugUtilsMessageTypeFlagsEXT type,
  const VkDebugUtilsMessengerCallbackDataEXT *callback_data, void *user_data )
{
  GFX_UNUSED( user_data );

  const char *type_str = "";

  if ( type & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT )
    type_str = "GENERAL";
  else if ( type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT )
    type_str = "VALIDATION";
  else if ( type & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT )
    type_str = "PERFORMANCE";

  if ( severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT )
  {
    _GFX_LOG_ERR( "[VULKAN] [%s]\n    %s", type_str, callback_data->pMessage );
  }

  if ( severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT )
  {
    _GFX_LOG_WARN( "[VULKAN] [%s]\n    %s", type_str, callback_data->pMessage );
  }

  if ( severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT )
  {
    _GFX_LOG_DEBUG(
      "[VULKAN] [%s]\n    %s", type_str, callback_data->pMessage );
  }

  if ( severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT )
  {
    _GFX_LOG_DEBUG(
      "[VULKAN] [%s]\n    %s", type_str, callback_data->pMessage );
  }

  GFX_ASSERT( 0 );

  return VK_FALSE;
}
// Helpers

static inline VkDeviceSize _gfx_vk_align_up(
  VkDeviceSize value, VkDeviceSize alignment )
{
  GFX_ASSERT( alignment > 0 );
  GFX_ASSERT( ( alignment & ( alignment - 1 ) ) == 0 &&
              "alignment must be power of two" );
  return ( value + alignment - 1 ) & ~( alignment - 1 );
}

static inline VkDeviceSize _gfx_vk_device_size_max(
  VkDeviceSize a, VkDeviceSize b )
{
  return a > b ? a : b;
}

static const char *_gfx_vk_format_to_string( VkFormat format )
{
  switch ( format )
  {
  case VK_FORMAT_UNDEFINED:
    return "VK_FORMAT_UNDEFINED";
  case VK_FORMAT_R4G4_UNORM_PACK8:
    return "VK_FORMAT_R4G4_UNORM_PACK8";
  case VK_FORMAT_R4G4B4A4_UNORM_PACK16:
    return "VK_FORMAT_R4G4B4A4_UNORM_PACK16";
  case VK_FORMAT_B4G4R4A4_UNORM_PACK16:
    return "VK_FORMAT_B4G4R4A4_UNORM_PACK16";
  case VK_FORMAT_R5G6B5_UNORM_PACK16:
    return "VK_FORMAT_R5G6B5_UNORM_PACK16";
  case VK_FORMAT_B5G6R5_UNORM_PACK16:
    return "VK_FORMAT_B5G6R5_UNORM_PACK16";
  case VK_FORMAT_R5G5B5A1_UNORM_PACK16:
    return "VK_FORMAT_R5G5B5A1_UNORM_PACK16";
  case VK_FORMAT_B5G5R5A1_UNORM_PACK16:
    return "VK_FORMAT_B5G5R5A1_UNORM_PACK16";
  case VK_FORMAT_A1R5G5B5_UNORM_PACK16:
    return "VK_FORMAT_A1R5G5B5_UNORM_PACK16";
  case VK_FORMAT_R8_UNORM:
    return "VK_FORMAT_R8_UNORM";
  case VK_FORMAT_R8_SNORM:
    return "VK_FORMAT_R8_SNORM";
  case VK_FORMAT_R8_USCALED:
    return "VK_FORMAT_R8_USCALED";
  case VK_FORMAT_R8_SSCALED:
    return "VK_FORMAT_R8_SSCALED";
  case VK_FORMAT_R8_UINT:
    return "VK_FORMAT_R8_UINT";
  case VK_FORMAT_R8_SINT:
    return "VK_FORMAT_R8_SINT";
  case VK_FORMAT_R8_SRGB:
    return "VK_FORMAT_R8_SRGB";
  case VK_FORMAT_R8G8_UNORM:
    return "VK_FORMAT_R8G8_UNORM";
  case VK_FORMAT_R8G8_SNORM:
    return "VK_FORMAT_R8G8_SNORM";
  case VK_FORMAT_R8G8_UINT:
    return "VK_FORMAT_R8G8_UINT";
  case VK_FORMAT_R8G8_SINT:
    return "VK_FORMAT_R8G8_SINT";
  case VK_FORMAT_R8G8_SRGB:
    return "VK_FORMAT_R8G8_SRGB";
  case VK_FORMAT_R8G8B8_UNORM:
    return "VK_FORMAT_R8G8B8_UNORM";
  case VK_FORMAT_R8G8B8_SNORM:
    return "VK_FORMAT_R8G8B8_SNORM";
  case VK_FORMAT_R8G8B8_UINT:
    return "VK_FORMAT_R8G8B8_UINT";
  case VK_FORMAT_R8G8B8_SINT:
    return "VK_FORMAT_R8G8B8_SINT";
  case VK_FORMAT_R8G8B8_SRGB:
    return "VK_FORMAT_R8G8B8_SRGB";
  case VK_FORMAT_B8G8R8_UNORM:
    return "VK_FORMAT_B8G8R8_UNORM";
  case VK_FORMAT_B8G8R8_SNORM:
    return "VK_FORMAT_B8G8R8_SNORM";
  case VK_FORMAT_B8G8R8_UINT:
    return "VK_FORMAT_B8G8R8_UINT";
  case VK_FORMAT_B8G8R8_SINT:
    return "VK_FORMAT_B8G8R8_SINT";
  case VK_FORMAT_B8G8R8_SRGB:
    return "VK_FORMAT_B8G8R8_SRGB";
  case VK_FORMAT_R8G8B8A8_UNORM:
    return "VK_FORMAT_R8G8B8A8_UNORM";
  case VK_FORMAT_R8G8B8A8_SNORM:
    return "VK_FORMAT_R8G8B8A8_SNORM";
  case VK_FORMAT_R8G8B8A8_UINT:
    return "VK_FORMAT_R8G8B8A8_UINT";
  case VK_FORMAT_R8G8B8A8_SINT:
    return "VK_FORMAT_R8G8B8A8_SINT";
  case VK_FORMAT_R8G8B8A8_SRGB:
    return "VK_FORMAT_R8G8B8A8_SRGB";
  case VK_FORMAT_B8G8R8A8_UNORM:
    return "VK_FORMAT_B8G8R8A8_UNORM";
  case VK_FORMAT_B8G8R8A8_SNORM:
    return "VK_FORMAT_B8G8R8A8_SNORM";
  case VK_FORMAT_B8G8R8A8_UINT:
    return "VK_FORMAT_B8G8R8A8_UINT";
  case VK_FORMAT_B8G8R8A8_SINT:
    return "VK_FORMAT_B8G8R8A8_SINT";
  case VK_FORMAT_B8G8R8A8_SRGB:
    return "VK_FORMAT_B8G8R8A8_SRGB";
  case VK_FORMAT_A8B8G8R8_UNORM_PACK32:
    return "VK_FORMAT_A8B8G8R8_UNORM_PACK32";
  case VK_FORMAT_A8B8G8R8_SRGB_PACK32:
    return "VK_FORMAT_A8B8G8R8_SRGB_PACK32";
  case VK_FORMAT_A2R10G10B10_UNORM_PACK32:
    return "VK_FORMAT_A2R10G10B10_UNORM_PACK32";
  case VK_FORMAT_A2B10G10R10_UNORM_PACK32:
    return "VK_FORMAT_A2B10G10R10_UNORM_PACK32";
  case VK_FORMAT_R16_UNORM:
    return "VK_FORMAT_R16_UNORM";
  case VK_FORMAT_R16_SFLOAT:
    return "VK_FORMAT_R16_SFLOAT";
  case VK_FORMAT_R16G16_UNORM:
    return "VK_FORMAT_R16G16_UNORM";
  case VK_FORMAT_R16G16_SFLOAT:
    return "VK_FORMAT_R16G16_SFLOAT";
  case VK_FORMAT_R16G16B16_UNORM:
    return "VK_FORMAT_R16G16B16_UNORM";
  case VK_FORMAT_R16G16B16_SFLOAT:
    return "VK_FORMAT_R16G16B16_SFLOAT";
  case VK_FORMAT_R16G16B16A16_UNORM:
    return "VK_FORMAT_R16G16B16A16_UNORM";
  case VK_FORMAT_R16G16B16A16_SFLOAT:
    return "VK_FORMAT_R16G16B16A16_SFLOAT";
  case VK_FORMAT_R32_SFLOAT:
    return "VK_FORMAT_R32_SFLOAT";
  case VK_FORMAT_R32G32_SFLOAT:
    return "VK_FORMAT_R32G32_SFLOAT";
  case VK_FORMAT_R32G32B32_SFLOAT:
    return "VK_FORMAT_R32G32B32_SFLOAT";
  case VK_FORMAT_R32G32B32A32_SFLOAT:
    return "VK_FORMAT_R32G32B32A32_SFLOAT";
  case VK_FORMAT_B10G11R11_UFLOAT_PACK32:
    return "VK_FORMAT_B10G11R11_UFLOAT_PACK32";
  case VK_FORMAT_E5B9G9R9_UFLOAT_PACK32:
    return "VK_FORMAT_E5B9G9R9_UFLOAT_PACK32";
  default:
    return "UNKNOWN_VK_FORMAT";
  }
}

static const char *_gfx_vk_colorspace_to_string( VkColorSpaceKHR colorspace )
{
  switch ( colorspace )
  {
  case VK_COLOR_SPACE_SRGB_NONLINEAR_KHR:
    return "VK_COLOR_SPACE_SRGB_NONLINEAR_KHR";
  case VK_COLOR_SPACE_DISPLAY_P3_NONLINEAR_EXT:
    return "VK_COLOR_SPACE_DISPLAY_P3_NONLINEAR_EXT";
  case VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT:
    return "VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT";
  case VK_COLOR_SPACE_DISPLAY_P3_LINEAR_EXT:
    return "VK_COLOR_SPACE_DISPLAY_P3_LINEAR_EXT";
  case VK_COLOR_SPACE_DCI_P3_NONLINEAR_EXT:
    return "VK_COLOR_SPACE_DCI_P3_NONLINEAR_EXT";
  case VK_COLOR_SPACE_BT709_LINEAR_EXT:
    return "VK_COLOR_SPACE_BT709_LINEAR_EXT";
  case VK_COLOR_SPACE_BT709_NONLINEAR_EXT:
    return "VK_COLOR_SPACE_BT709_NONLINEAR_EXT";
  case VK_COLOR_SPACE_BT2020_LINEAR_EXT:
    return "VK_COLOR_SPACE_BT2020_LINEAR_EXT";
  case VK_COLOR_SPACE_HDR10_ST2084_EXT:
    return "VK_COLOR_SPACE_HDR10_ST2084_EXT";
  case VK_COLOR_SPACE_DOLBYVISION_EXT:
    return "VK_COLOR_SPACE_DOLBYVISION_EXT";
  case VK_COLOR_SPACE_HDR10_HLG_EXT:
    return "VK_COLOR_SPACE_HDR10_HLG_EXT";
  case VK_COLOR_SPACE_ADOBERGB_LINEAR_EXT:
    return "VK_COLOR_SPACE_ADOBERGB_LINEAR_EXT";
  case VK_COLOR_SPACE_ADOBERGB_NONLINEAR_EXT:
    return "VK_COLOR_SPACE_ADOBERGB_NONLINEAR_EXT";
  case VK_COLOR_SPACE_PASS_THROUGH_EXT:
    return "VK_COLOR_SPACE_PASS_THROUGH_EXT";
  case VK_COLOR_SPACE_EXTENDED_SRGB_NONLINEAR_EXT:
    return "VK_COLOR_SPACE_EXTENDED_SRGB_NONLINEAR_EXT";
  case VK_COLOR_SPACE_DISPLAY_NATIVE_AMD:
    return "VK_COLOR_SPACE_DISPLAY_NATIVE_AMD";
  default:
    return "UNKNOWN_VK_COLOR_SPACE";
  }
}

static VkDescriptorType _gfx_vk_descriptor_type( gfx_descriptor_type t )
{
  switch ( t )
  {
  case GFX_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
    return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
  case GFX_DESCRIPTOR_TYPE_STORAGE_BUFFER:
    return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  case GFX_DESCRIPTOR_TYPE_SAMPLED_IMAGE:
    return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  case GFX_DESCRIPTOR_TYPE_SEPARATE_IMAGE:
    return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
  case GFX_DESCRIPTOR_TYPE_SEPARATE_SAMPLER:
    return VK_DESCRIPTOR_TYPE_SAMPLER;
  case GFX_DESCRIPTOR_TYPE_STORAGE_IMAGE:
    return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
  case GFX_DESCRIPTOR_TYPE_INPUT_ATTACHMENT:
    return VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
  }
  GFX_ASSERT( 0 );
  return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
}

static VkShaderStageFlags _gfx_vk_shader_stage_flags( uint32_t flags )
{
  VkShaderStageFlags out = 0;
  if ( flags & GFX_STAGE_VERTEX_BIT )
    out |= VK_SHADER_STAGE_VERTEX_BIT;
  if ( flags & GFX_STAGE_FRAGMENT_BIT )
    out |= VK_SHADER_STAGE_FRAGMENT_BIT;
  if ( flags & GFX_STAGE_COMPUTE_BIT )
    out |= VK_SHADER_STAGE_COMPUTE_BIT;
  return out;
}

static VkFormat _gfx_vk_vertex_format( gfx_vertex_format fmt )
{
  switch ( fmt )
  {
  case GFX_VERTEX_FORMAT_FLOAT:
    return VK_FORMAT_R32_SFLOAT;
  case GFX_VERTEX_FORMAT_VEC2:
    return VK_FORMAT_R32G32_SFLOAT;
  case GFX_VERTEX_FORMAT_VEC3:
    return VK_FORMAT_R32G32B32_SFLOAT;
  case GFX_VERTEX_FORMAT_VEC4:
    return VK_FORMAT_R32G32B32A32_SFLOAT;
  case GFX_VERTEX_FORMAT_INT:
    return VK_FORMAT_R32_SINT;
  default:
    GFX_ASSERT( 0 );
    return VK_FORMAT_UNDEFINED;
  }
}

static VkPrimitiveTopology _gfx_vk_primitive_topology( gfx_primitive_type t )
{
  switch ( t )
  {
  case GFX_PRIMITIVE_POINTS:
    return VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
  case GFX_PRIMITIVE_LINES:
    return VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
  case GFX_PRIMITIVE_LINE_STRIP:
    return VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
  case GFX_PRIMITIVE_TRIANGLES:
    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  case GFX_PRIMITIVE_TRIANGLE_STRIP:
    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
  default:
    GFX_ASSERT( 0 );
    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  }
}

static VkAttachmentLoadOp _gfx_vk_load_op( gfx_load_action a )
{
  switch ( a )
  {
  case GFX_LOAD_ACTION_CLEAR:
    return VK_ATTACHMENT_LOAD_OP_CLEAR;
  case GFX_LOAD_ACTION_LOAD:
    return VK_ATTACHMENT_LOAD_OP_LOAD;
  case GFX_LOAD_ACTION_INVALIDATE:
    return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  }
  return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
}

static VkAttachmentStoreOp _gfx_vk_store_op( gfx_store_action a )
{
  switch ( a )
  {
  case GFX_STORE_ACTION_STORE:
    return VK_ATTACHMENT_STORE_OP_STORE;
  case GFX_STORE_ACTION_INVALIDATE:
    return VK_ATTACHMENT_STORE_OP_DONT_CARE;
  }
  return VK_ATTACHMENT_STORE_OP_DONT_CARE;
}

static VkBufferUsageFlags _gfx_vk_buffer_type( const gfx_buffer_type type )
{
  VkBufferUsageFlags usage_flags = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
  switch ( type )
  {
  case GFX_BUFFER_TYPE_VERTEX:
    usage_flags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    break;
  case GFX_BUFFER_TYPE_INDEX:
    usage_flags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    break;
  case GFX_BUFFER_TYPE_STORAGE:
    usage_flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                   VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    break;
  }
  return usage_flags;
}

static VmaMemoryUsage _gfx_vk_vma_buffer_usage( const gfx_buffer_usage usage )
{
  switch ( usage )
  {
  case GFX_BUFFER_USAGE_IMMUTABLE:
    // Uploaded once, then read many times by the GPU.
    // Strongly prefer device-local memory; data gets in via a
    // staging buffer + transfer command
    return VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;

  case GFX_BUFFER_USAGE_DYNAMIC:
    // Updated occasionally by the CPU, read by the GPU.
    // AUTO lets VMA pick BAR/ReBAR memory when available
    // (device-local + host-visible)
    return VMA_MEMORY_USAGE_AUTO;

  case GFX_BUFFER_USAGE_STREAM:
    // Rewritten every frame by the CPU. Prioritise fast CPU
    // writes over GPU read speed
    return VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
  }

  _GFX_LOG_WARN( "VMA_MEMORY_USAGE_UNKNOWN" );
  return VMA_MEMORY_USAGE_UNKNOWN;
}

// Resource Creation

_gfx_view_t *_gfx_vk_create_view( _gfx_view_t *view, const gfx_view_desc *desc )
{
  GFX_UNUSED( view );
  GFX_UNUSED( desc );
  GFX_ASSERT( view );
  GFX_ASSERT( desc );

  VkImageViewCreateInfo create_info = { 0 };
  create_info.sType                 = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  // create_info.image                 = /* desc->image (but vk)*/;

  VkImageView vk_view;
  VkResult result =
    vkCreateImageView( _VK->logical_device, &create_info, NULL, &vk_view );
  GFX_ASSERT( result == VK_SUCCESS );

  view->vk_view = vk_view;

  return view;
}

// Backend Management

void _gfx_vk_create_instance()
{
  uint32_t inst_ext_count        = 0;
  const char **pp_inst_ext_names = NULL;
  const char **owned_exts        = NULL;

#if defined( GFX_GLFW )
  pp_inst_ext_names = glfwGetRequiredInstanceExtensions( &inst_ext_count );
#else
#error "No platform surface extensions defined"
#endif

#if defined( GFX_DEBUG )
  {
    owned_exts = GFX_ALLOC( sizeof( char * ) * ( inst_ext_count + 1 ) );
    GFX_ASSERT( owned_exts );

    for ( uint32_t i = 0; i < inst_ext_count; i++ )
    {
      owned_exts[i] = pp_inst_ext_names[i];
    }
    owned_exts[inst_ext_count] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

    pp_inst_ext_names = owned_exts;
    inst_ext_count += 1;
  }
#endif

  GFX_ASSERT( inst_ext_count > 0 );
  GFX_ASSERT( pp_inst_ext_names );

  // Optional app info
  VkApplicationInfo app_info  = { 0 };
  app_info.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app_info.pApplicationName   = NULL;
  app_info.applicationVersion = VK_MAKE_VERSION( 1, 0, 0 );
  app_info.pEngineName        = NULL;
  app_info.engineVersion      = VK_MAKE_VERSION( 1, 0, 0 );
  app_info.apiVersion         = VK_API_VERSION_1_3;

#ifdef GFX_DEBUG
  const uint32_t num_requested_layers = 1;
  const char *validation_layers[]     = {
    "VK_LAYER_KHRONOS_validation",
  };

  uint32_t layer_count;
  vkEnumerateInstanceLayerProperties( &layer_count, NULL );

  VkLayerProperties available_layers[layer_count];
  vkEnumerateInstanceLayerProperties( &layer_count, available_layers );

  for ( uint32_t i = 0; i < num_requested_layers; i++ )
  {
    const char *layer_name = validation_layers[i];

    bool name_found = false;

    for ( uint32_t j = 0; j < layer_count; j++ )
    {
      VkLayerProperties layer_properties = available_layers[j];
      if ( strcmp( layer_name, layer_properties.layerName ) == 0 )
      {
        name_found = true;
        break;
      }
    }

    if ( name_found )
    {
      _GFX_LOG_DEBUG( "Found validation layer: '%s'", layer_name );
    }
    else
    {
      _GFX_LOG_WARN( "COULD NOT FIND VALIDATION LAYER '%s'!", layer_name );
    }

    GFX_ASSERT( name_found );
  }

  VkDebugUtilsMessengerCreateInfoEXT debug_create_info = {};
  debug_create_info.sType =
    VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
  debug_create_info.messageSeverity =
    VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT |
    VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
  debug_create_info.messageType =
    VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
    VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
    VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  debug_create_info.pfnUserCallback = _gfx_vk_debug_callback;

#endif

  // Tells the tulkan driver which extensions and validation layers to use
  // (not optional)
  VkInstanceCreateInfo create_info = { 0 };
  create_info.sType                = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  create_info.pApplicationInfo     = &app_info;
#if defined( GFX_DEBUG )
  create_info.pNext = &debug_create_info;
#endif
  create_info.enabledExtensionCount   = inst_ext_count;
  create_info.ppEnabledExtensionNames = pp_inst_ext_names;
#if defined( GFX_DEBUG )
  create_info.ppEnabledLayerNames = validation_layers;
  create_info.enabledLayerCount   = num_requested_layers;
#else
  create_info.enabledLayerCount = 0;
#endif

#ifdef GFX_DEBUG
  _GFX_LOG_DEBUG( "ext count: %u", inst_ext_count );
  for ( uint32_t i = 0; i < inst_ext_count; i++ )
  {
    _GFX_LOG_DEBUG( "ext[%u] = %s", i, pp_inst_ext_names[i] );
  }
#endif

  VkInstance instance;
  VkResult result = vkCreateInstance( &create_info, NULL, &instance );

  switch ( result )
  {
  case VK_SUCCESS:
    // Yay!
    break;
  case VK_ERROR_INCOMPATIBLE_DRIVER:
    // No Vulkan-compatible driver found
    GFX_ASSERT( 0 );
    break;
  case VK_ERROR_EXTENSION_NOT_PRESENT:
    // A requested extension isn't supported
    GFX_ASSERT( 0 );
    break;
  case VK_ERROR_LAYER_NOT_PRESENT:
    // A requested validation layer isn't available
    GFX_ASSERT( 0 );
    break;
  default:
    GFX_ASSERT( 0 );
    break;
  }

  _VK->instance = instance;

#if defined( GFX_DEBUG )
  PFN_vkCreateDebugUtilsMessengerEXT create_messenger =
    (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      _VK->instance, "vkCreateDebugUtilsMessengerEXT" );
  GFX_ASSERT( create_messenger );

  VkResult dbg_result = create_messenger(
    _VK->instance, &debug_create_info, NULL, &_VK->debug_messenger );
  GFX_ASSERT( dbg_result == VK_SUCCESS );
#endif

  if ( owned_exts )
  {
    GFX_FREE( owned_exts );
  }
}

void _gfx_vk_destroy_instance( void )
{
#if defined( GFX_DEBUG )
  PFN_vkDestroyDebugUtilsMessengerEXT destroy_messenger =
    (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      _VK->instance, "vkDestroyDebugUtilsMessengerEXT" );
  if ( destroy_messenger )
  {
    destroy_messenger( _VK->instance, _VK->debug_messenger, NULL );
  }
#endif

  vkDestroyInstance( _VK->instance, NULL );
}

void _gfx_vk_create_surface( const gfx_platform_environment_t *e )
{
  _VK->surface = e->get_vk_surface( _VK->instance );
}

void _gfx_vk_select_physical_device()
{
  uint32_t physical_device_count = 0;
  VkResult r0 =
    vkEnumeratePhysicalDevices( _VK->instance, &physical_device_count, NULL );
  GFX_ASSERT( r0 != VK_ERROR_OUT_OF_HOST_MEMORY );

  VkPhysicalDevice physical_devices[physical_device_count];

  VkResult r1 = vkEnumeratePhysicalDevices(
    _VK->instance, &physical_device_count, physical_devices );
  GFX_ASSERT( r1 != VK_ERROR_OUT_OF_HOST_MEMORY );

  VkPhysicalDeviceProperties phy_devis_props[physical_device_count];
  uint32_t discrete_gpu_list[physical_device_count];
  uint32_t discrete_gpu_count = 0;
  uint32_t intergrated_gpu_list[physical_device_count];
  uint32_t intergrated_gpu_count = 0;

  VkPhysicalDeviceMemoryProperties phy_devis_mem_props[physical_device_count];
  uint32_t phy_devis_mem_count[physical_device_count];
  VkDeviceSize phy_devis_mem_total[physical_device_count];

  for ( uint32_t i = 0; i < physical_device_count; i++ )
  {
    vkGetPhysicalDeviceProperties( physical_devices[i], &phy_devis_props[i] );
    if ( phy_devis_props[i].deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU )
    {
      discrete_gpu_list[discrete_gpu_count] = i;
      discrete_gpu_count++;
    }
    else if ( phy_devis_props[i].deviceType ==
              VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU )
    {
      intergrated_gpu_list[intergrated_gpu_count] = i;
      intergrated_gpu_count++;
    }

    vkGetPhysicalDeviceMemoryProperties(
      physical_devices[i], &phy_devis_mem_props[i] );
    phy_devis_mem_count[i] = phy_devis_mem_props[i].memoryHeapCount;
    phy_devis_mem_total[i] = 0;
    for ( uint32_t j = 0; j < phy_devis_mem_count[i]; j++ )
    {
      phy_devis_mem_total[i] += phy_devis_mem_props[i].memoryHeaps[j].size;
    }
  }

  VkDeviceSize max_mem_size    = 0;
  uint32_t phy_devi_best_index = 0;

  if ( discrete_gpu_count != 0 )
  {
    for ( uint32_t i = 0; i < discrete_gpu_count; i++ )
    {
      uint32_t idx = discrete_gpu_list[i];
      if ( phy_devis_mem_total[idx] > max_mem_size )
      {
        phy_devi_best_index = idx;
        max_mem_size        = phy_devis_mem_total[idx];
      }
    }
  }
  else if ( intergrated_gpu_count != 0 )
  {
    for ( uint32_t i = 0; i < intergrated_gpu_count; i++ )
    {
      if ( phy_devis_mem_total[i] > max_mem_size )
      {
        phy_devi_best_index = intergrated_gpu_list[i];
        max_mem_size        = phy_devis_mem_total[i];
      }
    }
  }

  GFX_ASSERT( physical_device_count != 0 );

  _GFX_LOG_DEBUG( "best device index:%u", phy_devi_best_index );
  _GFX_LOG_DEBUG(
    "device name:%s", phy_devis_props[phy_devi_best_index].deviceName );
  _GFX_LOG_DEBUG(
    "device type: %d", phy_devis_props[phy_devi_best_index].deviceType );
  _GFX_LOG_DEBUG(
    "memory total:%llu", phy_devis_mem_total[phy_devi_best_index] );

  _VK->physical_device            = physical_devices[phy_devi_best_index];
  _VK->physical_device_properties = phy_devis_props[phy_devi_best_index];
}

void _gfx_vk_create_logical_device( void )
{
  // -- Query queue families --
  uint32_t qf_prop_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(
    _VK->physical_device, &qf_prop_count, NULL );
  GFX_ASSERT( qf_prop_count > 0 );

  VkQueueFamilyProperties qf_props[qf_prop_count];
  vkGetPhysicalDeviceQueueFamilyProperties(
    _VK->physical_device, &qf_prop_count, qf_props );

  // -- Find max queue count across all families, so we can size ONE
  //    shared priorities array that outlives the loop below. --
  uint32_t max_q_in_any_family = 0;
  for ( uint32_t i = 0; i < qf_prop_count; i++ )
  {
    if ( qf_props[i].queueCount > max_q_in_any_family )
    {
      max_q_in_any_family = qf_props[i].queueCount;
    }
  }

  float q_priorities[max_q_in_any_family];
  for ( uint32_t i = 0; i < max_q_in_any_family; i++ )
  {
    q_priorities[i] = 1.0f;
  }

  // -- Build one VkDeviceQueueCreateInfo per family.
  //    All of them share the same priorities array; Vulkan only reads
  //    the first `queueCount` entries per family. --
  VkDeviceQueueCreateInfo dev_q_cre_infos[qf_prop_count];
  for ( uint32_t i = 0; i < qf_prop_count; i++ )
  {
    dev_q_cre_infos[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    dev_q_cre_infos[i].pNext = NULL;
    dev_q_cre_infos[i].flags = 0;
    dev_q_cre_infos[i].queueFamilyIndex = i;
    dev_q_cre_infos[i].queueCount       = qf_props[i].queueCount;
    dev_q_cre_infos[i].pQueuePriorities = q_priorities;
  }

  _GFX_LOG_DEBUG( "using %u queue families.", qf_prop_count );

  // Before creating the device, check that dynamic rendering extension is
  // supported
  uint32_t ext_count = 0;
  vkEnumerateDeviceExtensionProperties(
    _VK->physical_device, NULL, &ext_count, NULL );
  VkExtensionProperties ext_props[ext_count];
  vkEnumerateDeviceExtensionProperties(
    _VK->physical_device, NULL, &ext_count, ext_props );

  bool has_dynamic_rendering = false;
  for ( uint32_t i = 0; i < ext_count; i++ )
  {
    if ( strcmp( ext_props[i].extensionName, "VK_KHR_dynamic_rendering" ) == 0 )
    {
      has_dynamic_rendering = true;
      break;
    }
  }
  GFX_ASSERT( has_dynamic_rendering );

  // -- Device extensions. String literals have static storage duration,
  //    so no lifetime dance needed. --
  static const char *const dev_exts[] = {
    "VK_KHR_swapchain",
    // "VK_KHR_dynamic_rendering", // Enabled in 1.3
  };
  const uint32_t dev_ext_count =
    (uint32_t)( sizeof( dev_exts ) / sizeof( dev_exts[0] ) );

  VkPhysicalDeviceFeatures phy_devi_feat;
  vkGetPhysicalDeviceFeatures( _VK->physical_device, &phy_devi_feat );

  VkPhysicalDeviceVulkan13Features vk13_features = { 0 };
  vk13_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
  vk13_features.dynamicRendering = VK_TRUE;
  vk13_features.synchronization2 = VK_TRUE;

  VkDeviceCreateInfo dev_cre_info      = { 0 };
  dev_cre_info.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  dev_cre_info.pNext                   = &vk13_features;
  dev_cre_info.queueCreateInfoCount    = qf_prop_count;
  dev_cre_info.pQueueCreateInfos       = dev_q_cre_infos;
  dev_cre_info.enabledLayerCount       = 0;
  dev_cre_info.ppEnabledLayerNames     = NULL;
  dev_cre_info.enabledExtensionCount   = dev_ext_count;
  dev_cre_info.ppEnabledExtensionNames = dev_exts;
  dev_cre_info.pEnabledFeatures        = &phy_devi_feat;

  VkDevice dev = VK_NULL_HANDLE;
  VkResult result =
    vkCreateDevice( _VK->physical_device, &dev_cre_info, NULL, &dev );

  if ( result != VK_SUCCESS )
  {
    _GFX_LOG_ERR( "vkCreateDevice failed with VkResult=%d", (int)result );

    _VK->logical_device = VK_NULL_HANDLE;
    return;
  }

  _VK->logical_device = dev;

  _GFX_LOG_DEBUG( "logical device created." );

  // -- Pick best graphics-capable queue family (highest queueCount). --
  uint32_t qf_graph_list[qf_prop_count];
  uint32_t qf_graph_count = 0;
  for ( uint32_t i = 0; i < qf_prop_count; i++ )
  {
    if ( ( qf_props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT ) != 0 )
    {
      qf_graph_list[qf_graph_count++] = i;
    }
  }
  GFX_ASSERT( qf_graph_count > 0 );

  uint32_t max_q_count   = 0;
  uint32_t qf_best_index = UINT32_MAX;
  for ( uint32_t i = 0; i < qf_graph_count; i++ )
  {
    uint32_t fam = qf_graph_list[i];
    if ( qf_props[fam].queueCount > max_q_count )
    {
      max_q_count   = qf_props[fam].queueCount;
      qf_best_index = fam;
    }
  }
  GFX_ASSERT( qf_best_index != UINT32_MAX );

  _GFX_LOG_DEBUG( "best queue family index: %u", qf_best_index );

  _VK->graphics_queue_family_idx = qf_best_index;

  // -- Fetch graphics and present queue handles.
  //    NOTE: We're assuming graphics family == present family here.
  //    Proper present support requires a VkSurfaceKHR — add that check
  //    once the surface is created. --
  vkGetDeviceQueue( dev, qf_best_index, 0, &_VK->graphics_queue );

  char single_queue = 1;
  if ( qf_props[qf_best_index].queueCount < 2 )
  {
    _VK->present_queue = _VK->graphics_queue;

    _GFX_LOG_DEBUG( "using single queue for graphics+present." );
  }
  else
  {
    single_queue = 0;
    vkGetDeviceQueue( dev, qf_best_index, 1, &_VK->present_queue );

    _GFX_LOG_DEBUG( "using separate queues for graphics and present." );
  }
  _VK->single_queue = single_queue;
}

void _gfx_vk_destroy_logical_device( void )
{
  GFX_ASSERT( _VK );

  if ( _VK->logical_device != VK_NULL_HANDLE )
  {
    vkDestroyDevice( _VK->logical_device, NULL );
    _VK->logical_device = VK_NULL_HANDLE;
  }

  _VK->graphics_queue = VK_NULL_HANDLE;
  _VK->present_queue  = VK_NULL_HANDLE;
}

void _gfx_vk_create_swapchain( const gfx_platform_environment_t *e )
{
  uint32_t width  = e->width;
  uint32_t height = e->height;

  // Verify surface support
  VkBool32 physical_surface_supported;
  vkGetPhysicalDeviceSurfaceSupportKHR( _VK->physical_device,
    _VK->graphics_queue_family_idx, _VK->surface, &physical_surface_supported );
  GFX_ASSERT( physical_surface_supported );

  VkSwapchainCreateInfoKHR create_info = { 0 };
  // VkStructureType                  sType;
  // const void*                      pNext;
  // VkSwapchainCreateFlagsKHR        flags;
  // VkSurfaceKHR                     surface;
  // uint32_t                         minImageCount;
  // VkFormat                         imageFormat;
  // VkColorSpaceKHR                  imageColorSpace;
  // VkExtent2D                       imageExtent;
  // uint32_t                         imageArrayLayers;
  // VkImageUsageFlags                imageUsage;
  // VkSharingMode                    imageSharingMode;
  // uint32_t                         queueFamilyIndexCount;
  // const uint32_t*                  pQueueFamilyIndices;
  // VkSurfaceTransformFlagBitsKHR    preTransform;
  // VkCompositeAlphaFlagBitsKHR      compositeAlpha;
  // VkPresentModeKHR                 presentMode;
  // VkBool32                         clipped;

  //
  // fetch surface capabilities
  //
  VkSurfaceCapabilitiesKHR surface_capabilities;
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
    _VK->physical_device, _VK->surface, &surface_capabilities );

  _GFX_LOG_DEBUG( "fetched caps from surface." );

  char extent_suitable = 1;

  VkExtent2D actual_extent;
  actual_extent.width  = width;
  actual_extent.height = height;
  if ( surface_capabilities.currentExtent.width != width ||
       surface_capabilities.currentExtent.height != height )
  {
    extent_suitable = 0;

    _GFX_LOG_DEBUG(
      "actual extent size doesn't match framebuffers, resizing..." );

    actual_extent.width = width > surface_capabilities.maxImageExtent.width
                            ? surface_capabilities.maxImageExtent.width
                            : width;

    actual_extent.width = width < surface_capabilities.minImageExtent.width
                            ? surface_capabilities.minImageExtent.width
                            : width;

    actual_extent.height = height > surface_capabilities.maxImageExtent.height
                             ? surface_capabilities.maxImageExtent.height
                             : height;

    actual_extent.height = height < surface_capabilities.minImageExtent.height
                             ? surface_capabilities.minImageExtent.height
                             : height;
  }

  // Fetch surface formats
  uint32_t surface_format_count;
  vkGetPhysicalDeviceSurfaceFormatsKHR(
    _VK->physical_device, _VK->surface, &surface_format_count, NULL );
  VkSurfaceFormatKHR surface_formats[surface_format_count];
  vkGetPhysicalDeviceSurfaceFormatsKHR( _VK->physical_device, _VK->surface,
    &surface_format_count, surface_formats );

  _GFX_LOG_DEBUG( "fetched %d surface formats.", surface_format_count );

  for ( uint32_t i = 0; i < surface_format_count; i++ )
  {
    _GFX_LOG_DEBUG( "[%u] format: %s  colorspace: %s", i,
      _gfx_vk_format_to_string( surface_formats[i].format ),
      _gfx_vk_colorspace_to_string( surface_formats[i].colorSpace ) );
  }

  // TODO: Figure out correct format and colorspace
  VkFormat image_format             = surface_formats[0].format;
  VkColorSpaceKHR image_color_space = surface_formats[0].colorSpace;

  // Fetch surface present mode
  uint32_t presentation_mode_count;
  vkGetPhysicalDeviceSurfacePresentModesKHR(
    _VK->physical_device, _VK->surface, &presentation_mode_count, NULL );
  VkPresentModeKHR presentation_modes[presentation_mode_count];
  vkGetPhysicalDeviceSurfacePresentModesKHR( _VK->physical_device, _VK->surface,
    &presentation_mode_count, presentation_modes );

  _GFX_LOG_DEBUG( "fetched %d present modes.", presentation_mode_count );

  char mailbox_mode_supported = 0;
  for ( uint32_t i = 0; i < presentation_mode_count; i++ )
  {
#ifdef GFX_DEBUG
    const char *mode_name;
    switch ( presentation_modes[i] )
    {
    case VK_PRESENT_MODE_IMMEDIATE_KHR:
      mode_name = "IMMEDIATE";
      break;
    case VK_PRESENT_MODE_MAILBOX_KHR:
      mode_name = "MAILBOX";
      break;
    case VK_PRESENT_MODE_FIFO_KHR:
      mode_name = "FIFO";
      break;
    case VK_PRESENT_MODE_FIFO_RELAXED_KHR:
      mode_name = "FIFO_RELAXED";
      break;
    case VK_PRESENT_MODE_SHARED_DEMAND_REFRESH_KHR:
      mode_name = "SHARED_DEMAND_REFRESH";
      break;
    case VK_PRESENT_MODE_SHARED_CONTINUOUS_REFRESH_KHR:
      mode_name = "SHARED_CONTINUOUS_REFRESH";
      break;
    case VK_PRESENT_MODE_FIFO_LATEST_READY_KHR:
      mode_name = "FIFO_LATEST_READY";
      break;
    default:
      mode_name = "UNKNOWN";
      break;
    }
    _GFX_LOG_DEBUG( "present mode: %s (%d)", mode_name, presentation_modes[i] );
#endif

    if ( presentation_modes[i] == VK_PRESENT_MODE_MAILBOX_KHR )
    {
      _GFX_LOG_DEBUG( "mailbox present mode supported." );
      mailbox_mode_supported = 1;
    }
  }

  VkExtent2D swapchain_extent =
    extent_suitable ? surface_capabilities.currentExtent : actual_extent;

  create_info.sType         = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  create_info.pNext         = NULL;
  create_info.flags         = 0;
  create_info.surface       = _VK->surface;
  create_info.minImageCount = surface_capabilities.minImageCount + 1;

  create_info.imageFormat     = image_format;
  create_info.imageColorSpace = image_color_space;

  create_info.imageExtent      = swapchain_extent;
  create_info.imageArrayLayers = 1;
  create_info.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  create_info.imageSharingMode =
    _VK->single_queue ? VK_SHARING_MODE_EXCLUSIVE : VK_SHARING_MODE_CONCURRENT;
  create_info.queueFamilyIndexCount = _VK->single_queue ? 0 : 2;
  uint32_t qf_indices[2]            = { 0, 1 };
  create_info.pQueueFamilyIndices   = _VK->single_queue ? NULL : qf_indices;
  create_info.preTransform          = surface_capabilities.currentTransform;
  create_info.compositeAlpha        = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  create_info.presentMode = mailbox_mode_supported ? VK_PRESENT_MODE_MAILBOX_KHR
                                                   : VK_PRESENT_MODE_FIFO_KHR;
  create_info.clipped     = VK_TRUE;
  create_info.oldSwapchain = VK_NULL_HANDLE;

  // Swapchain
  VkSwapchainKHR vk_swapchain;
  VkResult result = vkCreateSwapchainKHR(
    _VK->logical_device, &create_info, NULL, &vk_swapchain );
  GFX_ASSERT( result == VK_SUCCESS );

  // Images
  uint32_t num_swapchain_images;
  vkGetSwapchainImagesKHR(
    _VK->logical_device, vk_swapchain, &num_swapchain_images, NULL );
  GFX_ASSERT( num_swapchain_images > 0 );

  _VK->vk_swapchain_images =
    GFX_ALLOC( sizeof( VkImage ) * num_swapchain_images );

  vkGetSwapchainImagesKHR( _VK->logical_device, vk_swapchain,
    &num_swapchain_images, _VK->vk_swapchain_images );

  // Views
  _VK->vk_swapchain_views =
    GFX_ALLOC( sizeof( VkImageView ) * num_swapchain_images );
  for ( uint32_t i = 0; i < num_swapchain_images; i++ )
  {
    VkImageViewCreateInfo create_info = { 0 };
    create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    create_info.image = _VK->vk_swapchain_images[i];

    create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    create_info.format   = image_format;

    create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

    create_info.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
    create_info.subresourceRange.baseMipLevel   = 0;
    create_info.subresourceRange.levelCount     = 1;
    create_info.subresourceRange.baseArrayLayer = 0;
    create_info.subresourceRange.layerCount     = 1;

    VkResult result = vkCreateImageView(
      _VK->logical_device, &create_info, NULL, &_VK->vk_swapchain_views[i] );
    GFX_ASSERT( result == VK_SUCCESS );
  }

  _VK->vk_swapchain            = vk_swapchain;
  _VK->num_vk_swapchain_images = num_swapchain_images;
  _VK->num_vk_swapchain_views  = num_swapchain_images;
  _VK->swapchain_format        = image_format;
  _VK->swapchain_extent        = swapchain_extent;

  _GFX_LOG_DEBUG( "Swapchain created!" );
}

void _gfx_vk_destroy_swapchain( void )
{
  vkDestroySwapchainKHR( _VK->logical_device, _VK->vk_swapchain, NULL );

  GFX_ASSERT( _VK->num_vk_swapchain_views );
  for ( uint32_t i = 0; i < _VK->num_vk_swapchain_views; i++ )
  {
    if ( _VK->vk_swapchain_views[i] != VK_NULL_HANDLE )
    {
      vkDestroyImageView(
        _VK->logical_device, _VK->vk_swapchain_views[i], NULL );
      _VK->vk_swapchain_views[i] = VK_NULL_HANDLE;
    }
  }

  GFX_FREE( _VK->vk_swapchain_views );
  GFX_FREE( _VK->vk_swapchain_images );
  _VK->vk_swapchain_views      = NULL;
  _VK->vk_swapchain_images     = NULL;
  _VK->num_vk_swapchain_views  = 0;
  _VK->num_vk_swapchain_images = 0;
  _VK->vk_swapchain            = VK_NULL_HANDLE;
}

void _gfx_vk_create_vma_allocator( void )
{
  VmaVulkanFunctions vulkan_functions    = { 0 };
  vulkan_functions.vkGetInstanceProcAddr = &vkGetInstanceProcAddr;
  vulkan_functions.vkGetDeviceProcAddr   = &vkGetDeviceProcAddr;

  VmaAllocatorCreateInfo create_info = { 0 };
  create_info.flags            = VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
  create_info.vulkanApiVersion = VK_API_VERSION_1_3;
  create_info.physicalDevice   = _VK->physical_device;
  create_info.device           = _VK->logical_device;
  create_info.instance         = _VK->instance;
  create_info.pVulkanFunctions = &vulkan_functions;

  VkResult result = vmaCreateAllocator( &create_info, &_VK->vma_allocator );
  GFX_ASSERT( result == VK_SUCCESS );
  GFX_ASSERT( _VK->vma_allocator != VK_NULL_HANDLE );
}

void _gfx_vk_destroy_vma_allocator( void )
{
  GFX_ASSERT( _VK->vma_allocator );
  vmaDestroyAllocator( _VK->vma_allocator );
}

void _gfx_vk_create_frame_uniform_rings( void )
{
  VkResult result = { 0 };

  VkDescriptorPoolSize descriptor_pool_sizes[] = {
    {
     .type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
     .descriptorCount = GFX_MAX_SHADERS * GFX_MAX_FRAMES_IN_FLIGHT *
                         GFX_MAX_SETS_PER_SHADER *
                         GFX_MAX_UNIFORMBLOCK_BINDSLOTS, },
    // TODO: Add more entries for samplers, storage buffers, etc.
    // They follow the same maxSets * bindings_per_set pattern
  };

  VkDescriptorPoolCreateInfo descriptor_pool_info = { 0 };
  descriptor_pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  descriptor_pool_info.maxSets =
    GFX_MAX_SHADERS * GFX_MAX_FRAMES_IN_FLIGHT * GFX_MAX_SETS_PER_SHADER;
  descriptor_pool_info.poolSizeCount =
    sizeof( descriptor_pool_sizes ) / sizeof( descriptor_pool_sizes[0] );
  descriptor_pool_info.pPoolSizes = descriptor_pool_sizes;
  descriptor_pool_info.flags      = 0;

  result = vkCreateDescriptorPool(
    _VK->logical_device, &descriptor_pool_info, NULL, &_VK->descriptor_pool );
  GFX_ASSERT( result == VK_SUCCESS );

  for ( size_t i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ )
  {
    VkBufferCreateInfo ubo_info = {
      .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
      .size  = _GFX_VK_FRAME_UNIFORM_RING_BUFFER_SIZE,
      .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
    };

    VmaAllocationCreateInfo allocInfo = {
      .usage = VMA_MEMORY_USAGE_AUTO,
      .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
               VMA_ALLOCATION_CREATE_MAPPED_BIT,
    };

    _gfx_vk_frame_uniform_ring *ring = &_VK->in_flight_frames[i].ring;

    VmaAllocationInfo info;
    result = vmaCreateBuffer( _VK->vma_allocator, &ubo_info, &allocInfo,
      &ring->buffer, &ring->allocation, &info );
    GFX_ASSERT( result == VK_SUCCESS );

    ring->mapped   = info.pMappedData;
    ring->head     = 0;
    ring->capacity = _GFX_VK_FRAME_UNIFORM_RING_BUFFER_SIZE;
  }
}

void _gfx_vk_destroy_frame_uniform_rings( void )
{
  for ( int i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ )
  {
    _gfx_vk_frame_uniform_ring *ring = &_VK->in_flight_frames[i].ring;
    vmaDestroyBuffer( _VK->vma_allocator, ring->buffer, ring->allocation );
  }
  vkDestroyDescriptorPool(
    _VK->logical_device, _VK->descriptor_pool, NULL ); // frees all sets
}

void _gfx_vk_create_command_objects( void )
{
  VkResult result = { 0 };

  for ( size_t i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ )
  {
    VkCommandPoolCreateInfo cmd_pool_info = { 0 };
    cmd_pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cmd_pool_info.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT |
                          VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cmd_pool_info.queueFamilyIndex = _VK->graphics_queue_family_idx;
    result = vkCreateCommandPool( _VK->logical_device, &cmd_pool_info, NULL,
      &_VK->in_flight_frames[i].command_pool );
    GFX_ASSERT( result == VK_SUCCESS );

    VkCommandBufferAllocateInfo cmd_alloc_info = { 0 };
    cmd_alloc_info.sType       = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmd_alloc_info.commandPool = _VK->in_flight_frames[i].command_pool;
    cmd_alloc_info.level       = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmd_alloc_info.commandBufferCount = 1;
    result = vkAllocateCommandBuffers( _VK->logical_device, &cmd_alloc_info,
      &_VK->in_flight_frames[i].command_buffer );
    GFX_ASSERT( result == VK_SUCCESS );
    result = vkAllocateCommandBuffers( _VK->logical_device, &cmd_alloc_info,
      &_VK->in_flight_frames[i].stream_command_buffer );
    GFX_ASSERT( result == VK_SUCCESS );
  }
}

void _gfx_vk_destroy_command_objects( void )
{
  for ( size_t i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ )
  {
    // Wait for GPU to finish using these resources (safe guard)
    if ( _VK->in_flight_frames[i].fence != VK_NULL_HANDLE )
    {
      vkWaitForFences( _VK->logical_device, 1, &_VK->in_flight_frames[i].fence,
        VK_TRUE, UINT64_MAX );
    }

    // Command buffers are implicitly freed when destroying the pool,
    // but can be freed explicitly if desired:
    /*
    vkFreeCommandBuffers(
      _VK->logical_device,
      _VK->in_flight_frames[i].command_pool,
      1,
      &_VK->in_flight_frames[i].command_buffer
    );
    vkFreeCommandBuffers(
      _VK->logical_device,
      _VK->in_flight_frames[i].command_pool,
      1,
      &_VK->in_flight_frames[i].stream_command_buffer
    );
    */

    // Destroy command pool (frees command buffers)
    if ( _VK->in_flight_frames[i].command_pool )
    {
      vkDestroyCommandPool(
        _VK->logical_device, _VK->in_flight_frames[i].command_pool, NULL );
      _VK->in_flight_frames[i].command_pool = VK_NULL_HANDLE;
    }
  }
}

void _gfx_vk_create_sync_objects( void )
{
  VkResult result = { 0 };

  for ( size_t i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ )
  {

    VkFenceCreateInfo fence_info = { 0 };
    fence_info.sType             = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence_info.flags =
      VK_FENCE_CREATE_SIGNALED_BIT; // so first frame doesn't deadlock
    result = vkCreateFence(
      _VK->logical_device, &fence_info, NULL, &_VK->in_flight_frames[i].fence );
    GFX_ASSERT( result == VK_SUCCESS );

    VkSemaphoreCreateInfo sem_info = { 0 };
    sem_info.sType                 = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    result = vkCreateSemaphore( _VK->logical_device, &sem_info, NULL,
      &_VK->in_flight_frames[i].image_available );
    GFX_ASSERT( result == VK_SUCCESS );
  }

  GFX_ASSERT( _VK->num_vk_swapchain_images > 0 );
  _VK->render_finished_semaphores =
    GFX_ALLOC( sizeof( VkSemaphore ) * _VK->num_vk_swapchain_images );
  for ( uint32_t i = 0; i < _VK->num_vk_swapchain_images; i++ )
  {
    _VK->render_finished_semaphores[i] = VK_NULL_HANDLE;
  }

  _VK->num_render_finished_semaphores = _VK->num_vk_swapchain_images;

  _VK->num_render_finished_semaphores = _VK->num_vk_swapchain_images;
  for ( uint32_t i = 0; i < _VK->num_vk_swapchain_images; i++ )
  {
    VkSemaphoreCreateInfo sem_info = { 0 };
    sem_info.sType                 = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    result = vkCreateSemaphore( _VK->logical_device, &sem_info, NULL,
      &_VK->render_finished_semaphores[i] );
    GFX_ASSERT( result == VK_SUCCESS );
  }

  _VK->current_swapchain_image_idx = 0;
  _VK->in_flight_frame_idx         = 0;
}

void _gfx_vk_destroy_sync_objects( void )
{
  for ( size_t i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ )
  {
    // Wait for GPU to finish using these resources (safe guard)
    if ( _VK->in_flight_frames[i].fence != VK_NULL_HANDLE )
    {
      vkWaitForFences( _VK->logical_device, 1, &_VK->in_flight_frames[i].fence,
        VK_TRUE, UINT64_MAX );
    }

    // Destroy synchronization primitives
    if ( _VK->in_flight_frames[i].image_available != VK_NULL_HANDLE )
    {
      vkDestroySemaphore(
        _VK->logical_device, _VK->in_flight_frames[i].image_available, NULL );
      _VK->in_flight_frames[i].image_available = VK_NULL_HANDLE;
    }

    if ( _VK->in_flight_frames[i].fence != VK_NULL_HANDLE )
    {
      vkDestroyFence(
        _VK->logical_device, _VK->in_flight_frames[i].fence, NULL );
      _VK->in_flight_frames[i].fence = VK_NULL_HANDLE;
    }
  }

  GFX_ASSERT( _VK->render_finished_semaphores );
  for ( size_t i = 0; i < _VK->num_render_finished_semaphores; i++ )
  {
    if ( _VK->render_finished_semaphores[i] != VK_NULL_HANDLE )
    {
      vkDestroySemaphore(
        _VK->logical_device, _VK->render_finished_semaphores[i], NULL );
      _VK->render_finished_semaphores[i] = VK_NULL_HANDLE;
    }
  }
  GFX_FREE( _VK->render_finished_semaphores );
}

void _gfx_vk_destroy_surface( void )
{
  vkDestroySurfaceKHR( _VK->instance, _VK->surface, NULL );
}

VkShaderModule _gfx_vk_create_shader_module(
  const uint32_t *spirv, uint32_t spirv_size )
{
  GFX_ASSERT( spirv );
  GFX_ASSERT( spirv_size > 0 );

  VkShaderModuleCreateInfo create_info = { 0 };
  create_info.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  create_info.codeSize = spirv_size;
  create_info.pCode    = spirv;

  VkShaderModule module;
  VkResult result =
    vkCreateShaderModule( _VK->logical_device, &create_info, NULL, &module );
  GFX_ASSERT( result == VK_SUCCESS );

  return module;
}

void _gfx_vk_destroy_shader_module( VkShaderModule module )
{
  vkDestroyShaderModule( _VK->logical_device, module, NULL );
}

void _gfx_vk_create_shader( _gfx_shader_t *shader, const gfx_shader_desc *desc )
{
  GFX_ASSERT( shader );
  GFX_ASSERT( desc );

  VkResult result = { 0 };
  GFX_UNUSED( result );

  // Shader modules + cached stage create infos
  VkPipelineShaderStageCreateInfo stage_info = { 0 };
  stage_info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stage_info.pName = "main";

  if ( desc->has_vs )
  {
    shader->has_vs = true;
    shader->vs =
      _gfx_vk_create_shader_module( desc->vs.spirv, desc->vs.spirv_size );
    stage_info.stage             = VK_SHADER_STAGE_VERTEX_BIT;
    stage_info.module            = shader->vs;
    shader->vs_stage_create_info = stage_info;
    shader->vs_attrs             = desc->vs.attrs;
    shader->vs_num_attrs         = desc->vs.num_attrs;
  }
  if ( desc->has_fs )
  {
    shader->has_fs = true;
    shader->fs =
      _gfx_vk_create_shader_module( desc->fs.spirv, desc->fs.spirv_size );
    stage_info.stage             = VK_SHADER_STAGE_FRAGMENT_BIT;
    stage_info.module            = shader->fs;
    shader->fs_stage_create_info = stage_info;
  }
  if ( desc->has_cs )
  {
    GFX_ASSERT( 0 );

    shader->has_cs = true;
    shader->cs =
      _gfx_vk_create_shader_module( desc->cs.spirv, desc->cs.spirv_size );
    stage_info.stage             = VK_SHADER_STAGE_COMPUTE_BIT;
    stage_info.module            = shader->cs;
    shader->cs_stage_create_info = stage_info;
  }

  // Descriptor set layouts
  shader->num_set_layouts = desc->num_sets;
  shader->set_layouts =
    desc->num_sets > 0
      ? GFX_ALLOC( sizeof( VkDescriptorSetLayout ) * desc->num_sets )
      : NULL;

  for ( uint32_t i = 0; i < desc->num_sets; i++ )
  {
    const gfx_descriptor_set *set = &desc->sets[i];

    VkDescriptorSetLayoutBinding vk_bindings[set->num_bindings];
    memset( vk_bindings, 0, sizeof( vk_bindings ) );

    for ( uint32_t b = 0; b < set->num_bindings; b++ )
    {
      const gfx_descriptor_binding *binding = &set->bindings[b];
      vk_bindings[b].binding                = binding->binding;
      vk_bindings[b].descriptorType  = _gfx_vk_descriptor_type( binding->type );
      vk_bindings[b].descriptorCount = binding->count;
      vk_bindings[b].stageFlags =
        _gfx_vk_shader_stage_flags( binding->stage_flags );
      // TODO: Enable user's immutable samplers (like linear clamp)
      vk_bindings[b].pImmutableSamplers = NULL;
    }

    VkDescriptorSetLayoutCreateInfo descriptor_layout_info = { 0 };
    descriptor_layout_info.sType =
      VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    descriptor_layout_info.bindingCount = set->num_bindings;
    descriptor_layout_info.pBindings    = vk_bindings;

    VkResult descriptor_layout_result =
      vkCreateDescriptorSetLayout( _VK->logical_device, &descriptor_layout_info,
        NULL, &shader->set_layouts[i] );
    GFX_ASSERT( descriptor_layout_result == VK_SUCCESS );
  }

  // Pipeline layout
  VkPushConstantRange push_range = { 0 };
  bool has_push                  = desc->push_constant.size > 0;
  if ( has_push )
  {
    push_range.stageFlags =
      _gfx_vk_shader_stage_flags( desc->push_constant.stage_flags );
    push_range.offset = 0;
    push_range.size   = desc->push_constant.size;
  }

  VkPipelineLayoutCreateInfo pipeline_layout_info = { 0 };
  pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  pipeline_layout_info.setLayoutCount         = shader->num_set_layouts;
  pipeline_layout_info.pSetLayouts            = shader->set_layouts;
  pipeline_layout_info.pushConstantRangeCount = has_push ? 1 : 0;
  pipeline_layout_info.pPushConstantRanges    = has_push ? &push_range : NULL;

  VkResult pipeline_layout_result = vkCreatePipelineLayout( _VK->logical_device,
    &pipeline_layout_info, NULL, &shader->pipeline_layout );
  GFX_ASSERT( pipeline_layout_result == VK_SUCCESS );

  // Allocate sets
  if ( desc->num_sets > 0 )
  {
    shader->frame_sets =
      GFX_ALLOC( sizeof( VkDescriptorSet ) * GFX_MAX_FRAMES_IN_FLIGHT *
                 shader->num_set_layouts );
    for ( uint32_t i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ )
    {
      // Allocate one set per layout for this frame.
      VkDescriptorSetAllocateInfo alloc_info = { 0 };
      alloc_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
      alloc_info.descriptorPool     = _VK->descriptor_pool;
      alloc_info.descriptorSetCount = shader->num_set_layouts;
      alloc_info.pSetLayouts        = shader->set_layouts;

      VkResult result = vkAllocateDescriptorSets( _VK->logical_device,
        &alloc_info, &shader->frame_sets[i * shader->num_set_layouts] );
      GFX_ASSERT( result == VK_SUCCESS );

      // Build writes for every dynamic UBO binding in every set.
      // Worst-case bound: every binding in every set is a dynamic UBO.
      uint32_t total_bindings = 0;
      for ( uint32_t s = 0; s < desc->num_sets; s++ )
      {
        total_bindings += desc->sets[s].num_bindings;
      }

      VkWriteDescriptorSet *writes =
        GFX_ALLOC( sizeof( VkWriteDescriptorSet ) * total_bindings );
      VkDescriptorBufferInfo *infos =
        GFX_ALLOC( sizeof( VkDescriptorBufferInfo ) * total_bindings );
      uint32_t write_count = 0;

      _gfx_vk_frame_uniform_ring *ring = &_VK->in_flight_frames[i].ring;

      for ( uint32_t s = 0; s < desc->num_sets; s++ )
      {
        const gfx_descriptor_set *set = &desc->sets[s];
        for ( uint32_t b = 0; b < set->num_bindings; b++ )
        {
          const gfx_descriptor_binding *bd = &set->bindings[b];

          // Only dynamic UBOs are backed by the ring. Other types
          // (samplers, storage images, etc.) get written elsewhere.
          if ( bd->type != GFX_DESCRIPTOR_TYPE_UNIFORM_BUFFER )
            continue;

          VkDeviceSize range =
            _VK->physical_device_properties.limits.maxUniformBufferRange;
          if ( range > _GFX_VK_FRAME_UNIFORM_RING_BUFFER_SIZE )
          {
            range = _GFX_VK_FRAME_UNIFORM_RING_BUFFER_SIZE;
          }

          infos[write_count] = (VkDescriptorBufferInfo){
            .buffer = ring->buffer,
            .offset = 0,
            .range  = range,
          };

          writes[write_count] = (VkWriteDescriptorSet){
            .sType      = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet     = shader->frame_sets[i * shader->num_set_layouts + s],
            .dstBinding = bd->binding,
            .dstArrayElement = 0,
            .descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
            .descriptorCount = 1,
            .pBufferInfo     = &infos[write_count],
          };
          write_count++;
        }
      }

      // Submit all writes for this frame in one batched call.
      if ( write_count > 0 )
      {
        vkUpdateDescriptorSets(
          _VK->logical_device, write_count, writes, 0, NULL );
      }

      GFX_FREE( writes );
      GFX_FREE( infos );
    }
  }
}

void _gfx_vk_destroy_shader( _gfx_shader_t *shader )
{
  GFX_UNUSED( shader );
  GFX_ASSERT( shader );

  // Pipeline layout references the descriptor set layouts
  if ( shader->pipeline_layout != VK_NULL_HANDLE )
  {
    vkDestroyPipelineLayout(
      _VK->logical_device, shader->pipeline_layout, NULL );
  }

  // Descriptor set layouts
  for ( uint32_t i = 0; i < shader->num_set_layouts; i++ )
  {
    if ( shader->set_layouts[i] != VK_NULL_HANDLE )
    {
      vkDestroyDescriptorSetLayout(
        _VK->logical_device, shader->set_layouts[i], NULL );
    }
  }
  if ( shader->set_layouts )
  {
    GFX_FREE( shader->set_layouts );
  }

  // Shader modules
  if ( shader->has_vs )
  {
    _gfx_vk_destroy_shader_module( shader->vs );
  }
  if ( shader->has_fs )
  {
    _gfx_vk_destroy_shader_module( shader->fs );
  }
  if ( shader->has_cs )
  {
    _gfx_vk_destroy_shader_module( shader->cs );
  }
}

void _gfx_vk_create_pipeline(
  _gfx_pipeline_t *pipeline, const gfx_pipeline_desc *desc )
{
  GFX_ASSERT( pipeline );
  GFX_ASSERT( desc );
  GFX_ASSERT( desc->shader.id != GFX_INVALID_POOL_ID );

  *pipeline             = (_gfx_pipeline_t){ 0 };
  pipeline->is_compute  = false;
  pipeline->vk_pipeline = VK_NULL_HANDLE;

  const _gfx_shader_t *shader =
    _GFX_POOL_GET( _GFX_POOL_SHADERS, desc->shader.id, _gfx_shader_t );
  GFX_ASSERT( shader );

  if ( shader->has_cs ) // Compute pipeline
  {
    GFX_ASSERT( 0 );

    VkComputePipelineCreateInfo compute_info = { 0 };
    compute_info.sType  = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    compute_info.stage  = shader->cs_stage_create_info;
    compute_info.layout = shader->pipeline_layout;

    VkResult result = vkCreateComputePipelines( _VK->logical_device,
      VK_NULL_HANDLE, 1, &compute_info, NULL, &pipeline->vk_pipeline );
    GFX_ASSERT( result == VK_SUCCESS );

    pipeline->is_compute = true;
  }
  else // Graphics pipeline
  {
    GFX_ASSERT( shader->has_vs );
    GFX_ASSERT( shader->has_fs );

    VkPipelineShaderStageCreateInfo stages[2] = {
      shader->vs_stage_create_info,
      shader->fs_stage_create_info,
    };

    // "When someone binds a vertex buffer, read it like this"

    uint32_t num_buffers = 0;
    for ( uint32_t i = 0; i < GFX_MAX_VERTEXBUFFER_BINDSLOTS; i++ )
    {
      if ( desc->layout.buffers[i].stride <= 0 )
      {
        continue;
      }

      num_buffers++;
    }
    GFX_ASSERT( num_buffers > 0 );

    // Vertex bindings: one VkVertexInputBindingDescription per vertex buffer
    VkVertexInputBindingDescription vk_bindings[num_buffers];
    memset( vk_bindings, 0, sizeof( vk_bindings ) );

    uint32_t valid_buf_i = 0;
    for ( uint32_t i = 0; i < GFX_MAX_VERTEXBUFFER_BINDSLOTS; i++ )
    {
      // Buffers with stride <= 0 are invalid
      if ( desc->layout.buffers[i].stride <= 0 )
      {
        continue;
      }

      const gfx_vertex_buffer_layout_state *buf = &desc->layout.buffers[i];

      vk_bindings[valid_buf_i]         = (VkVertexInputBindingDescription){ 0 };
      vk_bindings[valid_buf_i].binding = buf->buffer_index;
      vk_bindings[valid_buf_i].stride  = buf->stride;
      vk_bindings[valid_buf_i].inputRate =
        buf->step_func == GFX_VERTEXSTEP_PER_INSTANCE
          ? VK_VERTEX_INPUT_RATE_INSTANCE
          : VK_VERTEX_INPUT_RATE_VERTEX;

      valid_buf_i++;
    }

    // Vertex attributes:

    // one VkVertexInputAttributeDescription per shader
    // input
    // Iterate reflected attrs from the shader. For each, look up the
    // caller's layout to find which buffer and offset it lives at.

    // shader->vs_attrs are sorted using layout location in the header
    // generation using the shader compiler tool

    uint32_t num_attrs = shader->vs_num_attrs;
    const gfx_vertex_attr_state *layout_attrs[num_attrs];
    for ( uint32_t i = 0; i < num_attrs; i++ )
    {
      layout_attrs[i] = NULL;
    }

    uint32_t valid_desc_attr_i = 0;
    for ( uint32_t i = 0; i < GFX_MAX_VERTEX_ATTRIBUTES; i++ )
    {
      const gfx_vertex_attr_state *layout_attr_i = &desc->layout.attrs[i];
      if ( layout_attr_i->format == GFX_VERTEX_FORMAT_INVALID )
      {
        continue;
      }

      // Location must reference one of the shader's attrs
      GFX_ASSERT( layout_attr_i->layout_location < num_attrs );
      // No duplicate locations
      GFX_ASSERT( layout_attrs[layout_attr_i->layout_location] == NULL );
      layout_attrs[layout_attr_i->layout_location] = layout_attr_i;
      valid_desc_attr_i++;
    }

    // If count matches, locations are unique, and all < num_attrs,
    // then every slot [0, num_attrs) is filled. No explicit gap check needed.
    GFX_ASSERT( num_attrs == valid_desc_attr_i );

    VkVertexInputAttributeDescription vk_attrs[num_attrs];
    memset( vk_attrs, 0, sizeof( vk_attrs ) );

    for ( uint32_t i = 0; i < num_attrs; i++ )
    {
      const gfx_vertex_attribute *sa           = &shader->vs_attrs[i];
      const gfx_vertex_attr_state *layout_attr = layout_attrs[sa->location];
      GFX_ASSERT( layout_attr->format == sa->format );

      vk_attrs[i]          = (VkVertexInputAttributeDescription){ 0 };
      vk_attrs[i].location = sa->location;
      vk_attrs[i].binding  = layout_attr->buffer_index;
      vk_attrs[i].format   = _gfx_vk_vertex_format( sa->format );
      vk_attrs[i].offset   = layout_attr->offset;
    }

    // -- Viewport state: 1 viewport + 1 scissor, actual values set dynamically
    // --
    VkPipelineViewportStateCreateInfo viewport_state = { 0 };
    viewport_state.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.scissorCount  = 1;
    // pViewports and pScissors stay NULL because they're in dynamic state

    // -- Rasterization: fill mode, no culling (so users see both winding
    // orders) --
    VkPipelineRasterizationStateCreateInfo rasterizer = { 0 };
    rasterizer.sType =
      VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable        = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode             = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode                = VK_CULL_MODE_NONE; // relaxed for now
    rasterizer.frontFace               = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable         = VK_FALSE;
    rasterizer.lineWidth               = 1.0f;

    // -- Multisample: 1 sample (no MSAA) --
    VkPipelineMultisampleStateCreateInfo multisampling = { 0 };
    multisampling.sType =
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    multisampling.sampleShadingEnable  = VK_FALSE;

    // -- Depth/stencil: disabled (no depth buffer yet) --
    VkPipelineDepthStencilStateCreateInfo depth_stencil = { 0 };
    depth_stencil.sType =
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth_stencil.depthTestEnable       = VK_FALSE;
    depth_stencil.depthWriteEnable      = VK_FALSE;
    depth_stencil.depthCompareOp        = VK_COMPARE_OP_ALWAYS;
    depth_stencil.depthBoundsTestEnable = VK_FALSE;
    depth_stencil.stencilTestEnable     = VK_FALSE;

    // -- Color blending: opaque pass-through, write all channels --
    VkPipelineColorBlendAttachmentState color_blend_attachment = { 0 };
    color_blend_attachment.blendEnable                         = VK_FALSE;
    color_blend_attachment.colorWriteMask =
      VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
      VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo color_blending = { 0 };
    color_blending.sType =
      VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blending.logicOpEnable   = VK_FALSE;
    color_blending.attachmentCount = 1;
    color_blending.pAttachments    = &color_blend_attachment;

    // -- Dynamic state: viewport + scissor set at draw time --
    VkDynamicState dynamic_states[] = {
      VK_DYNAMIC_STATE_VIEWPORT,
      VK_DYNAMIC_STATE_SCISSOR,
    };
    VkPipelineDynamicStateCreateInfo dynamic_state = { 0 };
    dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic_state.dynamicStateCount =
      sizeof( dynamic_states ) / sizeof( dynamic_states[0] );
    dynamic_state.pDynamicStates = dynamic_states;

    // -- Your existing vertex input / input assembly / rendering info --
    VkPipelineVertexInputStateCreateInfo vertex_input = { 0 };
    vertex_input.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertex_input.vertexBindingDescriptionCount   = num_buffers;
    vertex_input.pVertexBindingDescriptions      = vk_bindings;
    vertex_input.vertexAttributeDescriptionCount = num_attrs;
    vertex_input.pVertexAttributeDescriptions    = vk_attrs;

    VkPipelineInputAssemblyStateCreateInfo input_assembly = { 0 };
    input_assembly.sType =
      VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    input_assembly.topology = _gfx_vk_primitive_topology( desc->primitive );
    input_assembly.primitiveRestartEnable = VK_FALSE;

    VkPipelineRenderingCreateInfo rendering_info = { 0 };
    rendering_info.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    rendering_info.colorAttachmentCount = 1;
    // TODO: Get color format from pipeline desc
    rendering_info.pColorAttachmentFormats = &_VK->swapchain_format;
    rendering_info.depthAttachmentFormat   = VK_FORMAT_UNDEFINED;
    rendering_info.stencilAttachmentFormat = VK_FORMAT_UNDEFINED;

    // -- Assemble the pipeline --
    VkGraphicsPipelineCreateInfo pipeline_info = { 0 };
    pipeline_info.sType      = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeline_info.pNext      = &rendering_info;
    pipeline_info.stageCount = 2;
    pipeline_info.pStages    = stages;
    pipeline_info.pVertexInputState   = &vertex_input;
    pipeline_info.pInputAssemblyState = &input_assembly;
    pipeline_info.pViewportState      = &viewport_state;
    pipeline_info.pRasterizationState = &rasterizer;
    pipeline_info.pMultisampleState   = &multisampling;
    pipeline_info.pDepthStencilState  = &depth_stencil;
    pipeline_info.pColorBlendState    = &color_blending;
    pipeline_info.pDynamicState       = &dynamic_state;
    pipeline_info.layout              = shader->pipeline_layout;

    pipeline_info.renderPass         = VK_NULL_HANDLE; // dynamic rendering
    pipeline_info.subpass            = 0;              // unused
    pipeline_info.basePipelineHandle = VK_NULL_HANDLE; // no derivation

    VkResult result = vkCreateGraphicsPipelines( _VK->logical_device,
      VK_NULL_HANDLE, 1, &pipeline_info, NULL, &pipeline->vk_pipeline );
    GFX_ASSERT( result == VK_SUCCESS );
  }

  pipeline->shader = shader;

  // // Pipeline layout (empty for now — no descriptor sets or push
  // // constants).
  // // TODO: Revisit when you add uniforms/textures/storage buffers.
  // VkPipelineLayoutCreateInfo layout_info = { 0 };
  // layout_info.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  // layout_info.setLayoutCount = 0;
  // layout_info.pSetLayouts    = NULL;
  // layout_info.pushConstantRangeCount = 0;
  // layout_info.pPushConstantRanges    = NULL;
  //
  // VkResult result = vkCreatePipelineLayout(
  //   _VK->logical_device, &layout_info, NULL, &pipeline->layout );
  // GFX_ASSERT( result == VK_SUCCESS );
  //
  // // Compute pipeline path
  // if ( shader->has_cs )
  // {
  //   VkComputePipelineCreateInfo compute_info = { 0 };
  //   compute_info.sType  = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
  //   compute_info.stage  = shader->cs_stage_create_info;
  //   compute_info.layout = pipeline->layout;
  //
  //   result = vkCreateComputePipelines( _VK->logical_device, VK_NULL_HANDLE,
  //   1,
  //     &compute_info, NULL, &pipeline->pipeline );
  //   GFX_ASSERT( result == VK_SUCCESS );
  //
  //   pipeline->is_compute = true;
  //   return;
  // }
  //
  // // Graphics pipeline path
  // GFX_ASSERT( shader->has_vs && shader->has_fs );
  //
  // VkPipelineShaderStageCreateInfo stages[2] = {
  //   shader->vs_stage_create_info,
  //   shader->fs_stage_create_info,
  // };
  //
  // // Vertex input, empty for now (triangle in shader, no vertex buffers)
  // VkPipelineVertexInputStateCreateInfo vertex_input = { 0 };
  // vertex_input.sType =
  //   VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  // vertex_input.vertexBindingDescriptionCount   = 0;
  // vertex_input.vertexAttributeDescriptionCount = 0;
  //
  // VkPipelineInputAssemblyStateCreateInfo input_assembly = { 0 };
  // input_assembly.sType =
  //   VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  // input_assembly.topology               =
  // VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; input_assembly.primitiveRestartEnable
  // = VK_FALSE;
  //
  // // Viewport + scissor as dynamic state — avoids baking swapchain size in
  // VkPipelineViewportStateCreateInfo viewport_state = { 0 };
  // viewport_state.sType =
  // VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  // viewport_state.viewportCount = 1;
  // viewport_state.scissorCount  = 1;
  //
  // VkPipelineRasterizationStateCreateInfo rasterizer = { 0 };
  // rasterizer.sType =
  // VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
  // rasterizer.depthClampEnable        = VK_FALSE;
  // rasterizer.rasterizerDiscardEnable = VK_FALSE;
  // rasterizer.polygonMode             = VK_POLYGON_MODE_FILL;
  // rasterizer.cullMode                = VK_CULL_MODE_BACK_BIT;
  // rasterizer.frontFace               = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  // rasterizer.depthBiasEnable         = VK_FALSE;
  // rasterizer.lineWidth               = 1.0f;
  //
  // VkPipelineMultisampleStateCreateInfo multisampling = { 0 };
  // multisampling.sType =
  //   VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  // multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  // multisampling.sampleShadingEnable  = VK_FALSE;
  //
  // VkPipelineColorBlendAttachmentState color_blend_attachment = { 0 };
  // color_blend_attachment.colorWriteMask =
  //   VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
  //   VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  // color_blend_attachment.blendEnable = VK_FALSE;
  //
  // VkPipelineColorBlendStateCreateInfo color_blending = { 0 };
  // color_blending.sType =
  //   VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  // color_blending.logicOpEnable   = VK_FALSE;
  // color_blending.attachmentCount = 1;
  // color_blending.pAttachments    = &color_blend_attachment;
  //
  // VkDynamicState dynamic_states[] = {
  //   VK_DYNAMIC_STATE_VIEWPORT,
  //   VK_DYNAMIC_STATE_SCISSOR,
  // };
  // VkPipelineDynamicStateCreateInfo dynamic_state = { 0 };
  // dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  // dynamic_state.dynamicStateCount = 2;
  // dynamic_state.pDynamicStates    = dynamic_states;
  //
  // VkGraphicsPipelineCreateInfo pipeline_info = { 0 };
  // pipeline_info.sType      = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  // pipeline_info.stageCount = 2;
  // pipeline_info.pStages    = stages;
  // pipeline_info.pVertexInputState   = &vertex_input;
  // pipeline_info.pInputAssemblyState = &input_assembly;
  // pipeline_info.pViewportState      = &viewport_state;
  // pipeline_info.pRasterizationState = &rasterizer;
  // pipeline_info.pMultisampleState   = &multisampling;
  // pipeline_info.pDepthStencilState  = NULL; // no depth/stencil for now
  // pipeline_info.pColorBlendState    = &color_blending;
  // pipeline_info.pDynamicState       = &dynamic_state;
  // pipeline_info.layout              = pipeline->layout;
  // pipeline_info.renderPass          = VK_NULL_HANDLE; // TODO: needs render
  // pass pipeline_info.subpass             = 0;
  // pipeline_info.basePipelineHandle  = VK_NULL_HANDLE;
  //
  // result = vkCreateGraphicsPipelines( _VK->logical_device, VK_NULL_HANDLE, 1,
  //   &pipeline_info, NULL, &pipeline->pipeline );
  // GFX_ASSERT( result == VK_SUCCESS );
  //
  // pipeline->is_compute = false;
}

void _gfx_vk_destroy_pipeline( _gfx_pipeline_t *pipeline )
{
  GFX_ASSERT( pipeline );

  if ( pipeline->vk_pipeline != VK_NULL_HANDLE )
  {
    vkDeviceWaitIdle( _VK->logical_device );
    vkDestroyPipeline( _VK->logical_device, pipeline->vk_pipeline, NULL );
  }
}

void _gfx_vk_create_buffer( _gfx_buffer_t *buf, const gfx_buffer_desc *desc )
{
  GFX_ASSERT( buf );
  GFX_ASSERT( desc );

  const bool is_immutable = ( desc->usage == GFX_BUFFER_USAGE_IMMUTABLE );
  const uint32_t num_in_flight_slots =
    is_immutable ? 1u : GFX_MAX_FRAMES_IN_FLIGHT;

  // Per-slot alignment
  // Align each slot so dynamic offsets work regardless of buffer type.
  // Pulling both UBO and SSBO alignment keeps the helper generic; if you know
  // the buffer is strictly one type, you can trim this.
  const VkPhysicalDeviceLimits *limits =
    &_VK->physical_device_properties.limits;

  VkDeviceSize alignment = 1;

  // if ( desc->type & GFX_BUFFER_TYPE_UNIFORM )
  //   alignment = _gfx_vk_device_size_max( alignment,
  //      limits->minUniformBufferOffsetAlignment
  //     );

  if ( desc->type & GFX_BUFFER_TYPE_STORAGE )
  {
    alignment = _gfx_vk_device_size_max(
      alignment, limits->minStorageBufferOffsetAlignment );
  }

  // Non-coherent atom size matters if flushing non-coherent memory
  if ( !is_immutable )
  {
    alignment =
      _gfx_vk_device_size_max( alignment, limits->nonCoherentAtomSize );
  }

  const VkDeviceSize slot_size =
    _gfx_vk_align_up( (VkDeviceSize)desc->size, alignment );
  const VkDeviceSize total_size = slot_size * num_in_flight_slots;

  // Buffer create info
  VkBufferCreateInfo create_info = { 0 };
  create_info.sType              = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  create_info.size               = total_size;
  create_info.usage              = _gfx_vk_buffer_type( desc->type );
  create_info.sharingMode        = VK_SHARING_MODE_EXCLUSIVE;

  // Allocation create info
  VmaAllocationCreateInfo alloc_info = { 0 };
  alloc_info.usage                   = _gfx_vk_vma_buffer_usage( desc->usage );

  if ( !is_immutable )
  {
    alloc_info.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                       VMA_ALLOCATION_CREATE_MAPPED_BIT;
  }

  // Create
  VmaAllocationInfo allocation_info = { 0 };
  VkResult result = vmaCreateBuffer( _VK->vma_allocator, &create_info,
    &alloc_info, &buf->vk_buf, &buf->vma_allocation, &allocation_info );
  GFX_ASSERT( result == VK_SUCCESS );
  GFX_ASSERT( buf->vk_buf != VK_NULL_HANDLE );

  // Cache per-slot metadata
  buf->requested_size      = (VkDeviceSize)desc->size; // logical size per slot
  buf->slot_size           = slot_size;                // aligned size per slot
  buf->num_in_flight_slots = num_in_flight_slots;
  buf->mapped_ptr          = is_immutable ? NULL : allocation_info.pMappedData;
  buf->memory_type_idx     = allocation_info.memoryType;

  // Cache whether the memory is host-coherent so writes can skip flushes
  // Host-coherence means that the CPU and the GPU can automatically see each
  // other's writes to the memory without having to do anything
  VkMemoryPropertyFlags mem_flags = 0;
  vmaGetMemoryTypeProperties(
    _VK->vma_allocator, allocation_info.memoryType, &mem_flags );
  buf->is_host_coherent =
    ( mem_flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT ) != 0;

  // Upload initial data
  if ( desc->data )
  {
    if ( is_immutable )
    {
      // // Device-local memory: upload via staging buffer
      // VkBufferCreateInfo staging_create_info = { 0 };
      // staging_create_info.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
      // staging_create_info.size        = (VkDeviceSize)desc->size;
      // staging_create_info.usage       = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
      // staging_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
      //
      // VmaAllocationCreateInfo staging_alloc_info = { 0 };
      // staging_alloc_info.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
      // staging_alloc_info.flags =
      //   VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
      //   VMA_ALLOCATION_CREATE_MAPPED_BIT;
      //
      // VkBuffer staging_buf             = VK_NULL_HANDLE;
      // VmaAllocation staging_allocation = VK_NULL_HANDLE;
      // VmaAllocationInfo staging_info   = { 0 };
      //
      // VkResult result = vmaCreateBuffer( _VK->vma_allocator,
      //   &staging_create_info, &staging_alloc_info, &staging_buf,
      //   &staging_allocation, &staging_info );
      // GFX_ASSERT( result == VK_SUCCESS );
      //
      // // Copy into staging
      // memcpy( staging_info.pMappedData, desc->data, desc->size );
      //
      // // Flush staging if non-coherent
      // VkMemoryPropertyFlags staging_mem_flags = 0;
      // vmaGetMemoryTypeProperties(
      //   _VK->vma_allocator, staging_info.memoryType, &staging_mem_flags );
      // if ( !( staging_mem_flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT ) )
      // {
      //   vmaFlushAllocation(
      //     _VK->vma_allocator, staging_allocation, 0, VK_WHOLE_SIZE );
      // }
      //
      // // Submit a transfer command
      // VkCommandBuffer cmd = _gfx_vk_begin_transient_cmd();
      //
      // VkBufferCopy region = { 0 };
      // region.srcOffset    = 0;
      // region.dstOffset    = 0;
      // region.size         = (VkDeviceSize)desc->size;
      // vkCmdCopyBuffer( cmd, staging_buf, buf->vk_buf, 1, &region );
      //
      // _gfx_vk_end_transient_cmd( cmd ); // submit + wait (fence/idle)
      //
      // vmaDestroyBuffer( _VK->vma_allocator, staging_buf, staging_allocation
      // );
    }
    else
    {
      // Host-visible memory: already mapped, write slot 0 directly
      GFX_ASSERT( buf->mapped_ptr );
      memcpy( buf->mapped_ptr, desc->data, desc->size );

      if ( !buf->is_host_coherent )
      {
        vmaFlushAllocation( _VK->vma_allocator, buf->vma_allocation,
          0,                // offset into slot 0
          buf->slot_size ); // flush only the first slot
      }
    }
  }
}

void _gfx_vk_destroy_buffer( _gfx_buffer_t *buf )
{
  GFX_ASSERT( buf );
  GFX_ASSERT( buf->vk_buf != VK_NULL_HANDLE );
  GFX_ASSERT( _VK->vma_allocator != VK_NULL_HANDLE );
  GFX_ASSERT( buf->vma_allocation != VK_NULL_HANDLE );

  // IMPORTANT: the GPU must not be using this buffer when we free it.
  // The caller is responsible for ensuring that. Typically by waiting on
  // the fences for all in-flight frames or by deferring destruction until
  // GFX_MAX_FRAMES_IN_FLIGHT frames after the last use

  // vmaDestroyBuffer handles both the VkBuffer and the VmaAllocation,
  // and also unmaps persistently-mapped allocations automatically.
  vmaDestroyBuffer( _VK->vma_allocator, buf->vk_buf, buf->vma_allocation );

  buf->vk_buf              = VK_NULL_HANDLE;
  buf->vma_allocation      = VK_NULL_HANDLE;
  buf->mapped_ptr          = NULL;
  buf->requested_size      = 0;
  buf->slot_size           = 0;
  buf->num_in_flight_slots = 0;
  buf->memory_type_idx     = 0;
  buf->is_host_coherent    = false;
}

static inline VkDeviceSize _gfx_vk_buffer_slot_offset(
  const _gfx_buffer_t *buf, uint32_t frame_index )
{
  return buf->slot_size * ( frame_index % buf->num_in_flight_slots );
}

void _gfx_vk_buffer_write( _gfx_buffer_t *buf, uint32_t frame_index,
  const void *src, size_t size, size_t dst_offset )
{
  GFX_ASSERT( buf->mapped_ptr && "buffer is not host-visible (immutable?)" );
  GFX_ASSERT( dst_offset + size <= buf->requested_size );

  const VkDeviceSize slot_off = _gfx_vk_buffer_slot_offset( buf, frame_index );
  memcpy( (char *)buf->mapped_ptr + slot_off + dst_offset, src, size );

  if ( !buf->is_host_coherent )
  {
    // Slot size is already aligned to nonCoherentAtomSize at creation time.
    vmaFlushAllocation(
      _VK->vma_allocator, buf->vma_allocation, slot_off, buf->slot_size );
  }
}

void _gfx_vk_rendering_begin_frame( void )
{
  uint32_t slot = _VK->in_flight_frame_idx;

  // Wait for the GPU to finish whatever used this slot last time
  // THIS REQUIRES VK_FENCE_CREATE_SIGNALED_BIT !!!
  vkWaitForFences( _VK->logical_device, 1, &_VK->in_flight_frames[slot].fence,
    VK_TRUE, UINT64_MAX );
  vkResetFences( _VK->logical_device, 1, &_VK->in_flight_frames[slot].fence );

  _VK->in_flight_frames[slot].ring.head                    = 0;
  _VK->in_flight_frames[slot].pending_dynamic_offset_count = 0;
  _VK->current_pipeline                                    = NULL;
}

void _gfx_vk_rendering_end_frame( void )
{
}

void _gfx_vk_begin_swap( const gfx_swap *swap )
{
  GFX_UNUSED( swap );
  GFX_ASSERT( swap );

  GFX_ASSERT( _VK->in_flight_frames );

  uint32_t slot       = _VK->in_flight_frame_idx;
  VkCommandBuffer cmd = _VK->in_flight_frames[slot].command_buffer;

  // Reset this slot's command pool (bulk-resets its command buffer too)
  vkResetCommandPool(
    _VK->logical_device, _VK->in_flight_frames[slot].command_pool, 0 );

  //  Acquire the next swapchain image and update
  //  _VK->current_swapchain_image_idx
  VkResult acquire_result = vkAcquireNextImageKHR( _VK->logical_device,
    _VK->vk_swapchain, UINT64_MAX, _VK->in_flight_frames[slot].image_available,
    VK_NULL_HANDLE, &_VK->current_swapchain_image_idx );
  if ( acquire_result == VK_ERROR_OUT_OF_DATE_KHR )
  {
    // _gfx_vk_recreate_swapchain(); // TODO
    _GFX_LOG_WARN( "NO SWAPCHAIN RECREATE FUNCTION IMPLEMENTED YET!!" );
    return; // skip this frame entirely
  }
  if ( acquire_result != VK_SUCCESS && acquire_result != VK_SUBOPTIMAL_KHR )
  {
    GFX_ASSERT( false );
  }
  uint32_t swap_img_idx = _VK->current_swapchain_image_idx;

  // Begin recording this frame's command buffer
  VkCommandBufferBeginInfo begin_info = { 0 };
  begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer( cmd, &begin_info );

  VkImageMemoryBarrier2 to_color = { 0 };
  to_color.sType                 = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
  to_color.srcStageMask          = VK_PIPELINE_STAGE_2_NONE;
  to_color.srcAccessMask         = 0;
  to_color.dstStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  to_color.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
  // to_color.oldLayout     = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  to_color.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  to_color.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  to_color.image     = _VK->vk_swapchain_images[swap_img_idx];
  to_color.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  to_color.subresourceRange.levelCount = 1;
  to_color.subresourceRange.layerCount = 1;

  VkDependencyInfo dep = {
    .sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
    .imageMemoryBarrierCount = 1,
    .pImageMemoryBarriers    = &to_color,
  };

  vkCmdPipelineBarrier2( cmd, &dep );

  const vec4_t clear_value = swap->clear_color;

  VkRenderingAttachmentInfo att   = { 0 };
  att.sType                       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
  att.imageView                   = _VK->vk_swapchain_views[swap_img_idx];
  att.imageLayout                 = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  att.loadOp                      = _gfx_vk_load_op( swap->load_action );
  att.storeOp                     = _gfx_vk_store_op( swap->store_action );
  att.clearValue.color.float32[0] = clear_value.x;
  att.clearValue.color.float32[1] = clear_value.y;
  att.clearValue.color.float32[2] = clear_value.z;
  att.clearValue.color.float32[3] = clear_value.w;

  VkRenderingInfo rendering      = { 0 };
  rendering.sType                = VK_STRUCTURE_TYPE_RENDERING_INFO;
  rendering.renderArea.extent    = _VK->swapchain_extent;
  rendering.layerCount           = 1;
  rendering.colorAttachmentCount = 1;
  rendering.pColorAttachments    = &att;

  vkCmdBeginRendering( cmd, &rendering );

  //  Set dynamic viewport and scissor
  VkViewport viewport = { 0 };
  viewport.x          = 0.0f;
  viewport.y          = 0.0f;
  viewport.width      = (float)rendering.renderArea.extent.width;
  viewport.height     = (float)rendering.renderArea.extent.height;
  viewport.minDepth   = 0.0f;
  viewport.maxDepth   = 1.0f;
  vkCmdSetViewport( cmd, 0, 1, &viewport );

  VkRect2D scissor = {
    .offset = { 0, 0 },
      .extent = rendering.renderArea.extent
  };
  vkCmdSetScissor( cmd, 0, 1, &scissor );
}

void _gfx_vk_end_swap( const gfx_swap *swap )
{
  GFX_UNUSED( swap );
  GFX_ASSERT( swap );

  uint32_t slot       = _VK->in_flight_frame_idx;
  VkCommandBuffer cmd = _VK->in_flight_frames[slot].command_buffer;
  uint32_t img_idx    = _VK->current_swapchain_image_idx;

  // End rendering
  vkCmdEndRendering( cmd );

  // Transition swapchain image: COLOR_ATTACHMENT_OPTIMAL -> PRESENT_SRC_KHR
  VkImageMemoryBarrier2 to_present = { 0 };
  to_present.sType                 = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
  to_present.srcStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  to_present.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
  to_present.dstStageMask  = VK_PIPELINE_STAGE_2_NONE;
  to_present.dstAccessMask = 0;
  to_present.oldLayout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  to_present.newLayout     = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  to_present.image         = _VK->vk_swapchain_images[img_idx];
  to_present.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  to_present.subresourceRange.levelCount = 1;
  to_present.subresourceRange.layerCount = 1;

  VkDependencyInfo dep = {
    .sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
    .imageMemoryBarrierCount = 1,
    .pImageMemoryBarriers    = &to_present,
  };
  vkCmdPipelineBarrier2( cmd, &dep );

  // End command buffer
  vkEndCommandBuffer( cmd );

  // Submit (wait on image_available, signal render_finished + fence)
  VkSemaphore render_finished_sem =
    _VK->render_finished_semaphores[_VK->current_swapchain_image_idx];

  VkSemaphoreSubmitInfo wait_sem = { 0 };
  wait_sem.sType                 = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
  wait_sem.semaphore             = _VK->in_flight_frames[slot].image_available;
  wait_sem.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

  VkSemaphoreSubmitInfo signal_sem = { 0 };
  signal_sem.sType                 = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
  signal_sem.semaphore             = render_finished_sem;
  signal_sem.stageMask             = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;

  VkCommandBufferSubmitInfo cmd_submit = { 0 };
  cmd_submit.sType         = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
  cmd_submit.commandBuffer = cmd;

  VkSubmitInfo2 submit            = { 0 };
  submit.sType                    = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
  submit.waitSemaphoreInfoCount   = 1;
  submit.pWaitSemaphoreInfos      = &wait_sem;
  submit.commandBufferInfoCount   = 1;
  submit.pCommandBufferInfos      = &cmd_submit;
  submit.signalSemaphoreInfoCount = 1;
  submit.pSignalSemaphoreInfos    = &signal_sem;

  vkQueueSubmit2(
    _VK->graphics_queue, 1, &submit, _VK->in_flight_frames[slot].fence );

  // Present
  VkPresentInfoKHR present   = { 0 };
  present.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  present.waitSemaphoreCount = 1;
  present.pWaitSemaphores    = &render_finished_sem;
  present.swapchainCount     = 1;
  present.pSwapchains        = &_VK->vk_swapchain;
  present.pImageIndices      = &img_idx;

  VkResult present_result = vkQueuePresentKHR( _VK->present_queue, &present );

  if ( present_result == VK_ERROR_OUT_OF_DATE_KHR ||
       present_result == VK_SUBOPTIMAL_KHR )
  {
    // _gfx_vk_recreate_swapchain();
    _GFX_LOG_WARN( "NO SWAPCHAIN RECREATE FUNCTION IMPLEMENTED YET!!" );
  }
  else if ( present_result != VK_SUCCESS )
  {
    GFX_ASSERT( false );
  }

  // Advance to the next in-flight slot
  // ONLY advance if frame actually submitted + presented
  if ( present_result == VK_SUCCESS )
  {
    _VK->in_flight_frame_idx =
      ( _VK->in_flight_frame_idx + 1 ) % GFX_MAX_FRAMES_IN_FLIGHT;
  }
}

void _gfx_vk_use_pipeline( const _gfx_pipeline_t *p )
{
  GFX_UNUSED( p );
  GFX_ASSERT( p );

  VkCommandBuffer cmd =
    _VK->in_flight_frames[_VK->in_flight_frame_idx].command_buffer;

  VkPipelineBindPoint bindpoint = p->is_compute
                                    ? VK_PIPELINE_BIND_POINT_COMPUTE
                                    : VK_PIPELINE_BIND_POINT_GRAPHICS;

  GFX_ASSERT( p->vk_pipeline != VK_NULL_HANDLE );
  vkCmdBindPipeline( cmd, bindpoint, p->vk_pipeline );

  _VK->current_pipeline = p;

  // Each new pipeline starts a fresh uniform-binding cycle
  _VK->in_flight_frames[_VK->in_flight_frame_idx].pending_dynamic_offset_count =
    0;
}

void _gfx_vk_use_graphics_bindings( const gfx_graphics_bindings *binds )
{

  VkCommandBuffer cmd =
    _VK->in_flight_frames[_VK->in_flight_frame_idx].command_buffer;

  uint32_t current_start_idx = 0;
  uint32_t count             = 0;

  for ( uint32_t i = 0; i < GFX_MAX_VERTEXBUFFER_BINDSLOTS; i++ )
  {
    bool valid = binds->vertex_buffers[i].id != GFX_INVALID_POOL_ID;

    if ( valid )
    {
      count++;
    }

    bool is_last = ( i == GFX_MAX_VERTEXBUFFER_BINDSLOTS - 1 );

    if ( ( !valid || is_last ) && count > 0 )
    {
      uint32_t end           = valid && is_last ? i : ( i - 1 );
      uint32_t binding_count = end - current_start_idx + 1;

      GFX_ASSERT( binding_count > 0 );

      VkBuffer buffers[binding_count];
      VkDeviceSize offsets[binding_count];

      uint32_t k = 0;
      for ( uint32_t j = current_start_idx; j <= end; j++ )
      {
        GFX_ASSERT( binds->vertex_buffers[j].id != GFX_INVALID_POOL_ID );

        _gfx_buffer_t *buffer = _GFX_POOL_GET(
          _GFX_POOL_BUFFERS, binds->vertex_buffers[j].id, _gfx_buffer_t );

        GFX_ASSERT( buffer && buffer->vk_buf != VK_NULL_HANDLE );

        buffers[k] = buffer->vk_buf;

        // Usually 0 or a provided offset
        offsets[k] = 0;
        // offsets[k] = _VK->in_flight_frame_idx * buffer->slot_size;

        k++;
      }

      vkCmdBindVertexBuffers(
        cmd, current_start_idx, binding_count, buffers, offsets );

      count             = 0;
      current_start_idx = i + 1;
    }
  }
}

void _gfx_vk_use_uniforms( const gfx_uniforms *u )
{
  GFX_ASSERT( u );
  GFX_ASSERT( u->data );
  GFX_ASSERT( u->size > 0 );
  GFX_ASSERT( _VK->current_pipeline &&
              "use_pipeline must be called before use_uniforms" );

  const uint32_t frame             = _VK->in_flight_frame_idx;
  _gfx_vk_frame_uniform_ring *ring = &_VK->in_flight_frames[frame].ring;

  const VkPhysicalDeviceLimits *limits =
    &_VK->physical_device_properties.limits;

  // 1. Align the ring head up to the device's required alignment for
  //    dynamic UBO offsets.
  const VkDeviceSize align = limits->minUniformBufferOffsetAlignment;
  uint32_t aligned_offset =
    (uint32_t)_gfx_vk_align_up( (VkDeviceSize)ring->head, align );

  // 2. Sanity checks: doesn't exceed the per-binding device limit, and
  //    fits in the ring.
  GFX_ASSERT( u->size <= limits->maxUniformBufferRange );
  GFX_ASSERT( aligned_offset + u->size <= ring->capacity &&
              "uniform ring overflow — increase "
              "_GFX_VK_FRAME_UNIFORM_RING_BUFFER_SIZE" );

  // 3. Copy the user's struct into the mapped ring memory.
  memcpy( (char *)ring->mapped + aligned_offset, u->data, u->size );

  // 4. Advance the head past this allocation.
  ring->head = aligned_offset + (uint32_t)u->size;

  // 5. Stash the offset for the next draw call.
  uint32_t *slot = &_VK->in_flight_frames[frame].pending_dynamic_offset_count;
  GFX_ASSERT(
    *slot < GFX_MAX_SETS_PER_SHADER * GFX_MAX_UNIFORMBLOCK_BINDSLOTS );
  _VK->in_flight_frames[frame].pending_dynamic_offsets[*slot] = aligned_offset;
  ( *slot )++;
}

void _gfx_vk_draw( uint32_t base_element, uint32_t num_elements,
  uint32_t base_instance, uint32_t num_instances )
{
  GFX_ASSERT(
    _VK->current_pipeline && "use_pipeline must be called before draw" );

  const uint32_t frame     = _VK->in_flight_frame_idx;
  VkCommandBuffer cmd      = _VK->in_flight_frames[frame].command_buffer;
  const _gfx_pipeline_t *p = _VK->current_pipeline;
  const _gfx_shader_t *sh  = p->shader;

  GFX_ASSERT( sh );

  // Bind descriptor sets if the shader has any. The sets were allocated
  // and pre-pointed at the rings during _gfx_vk_create_shader, so we
  // just hand over the right frame's slice plus the dynamic offsets we
  // accumulated from use_uniforms calls.
  if ( sh->num_set_layouts > 0 )
  {
    VkPipelineBindPoint bindpoint = p->is_compute
                                      ? VK_PIPELINE_BIND_POINT_COMPUTE
                                      : VK_PIPELINE_BIND_POINT_GRAPHICS;

    vkCmdBindDescriptorSets( cmd, bindpoint, sh->pipeline_layout,
      0,                                            // first set
      sh->num_set_layouts,                          // set count
      &sh->frame_sets[frame * sh->num_set_layouts], // sets for this frame
      _VK->in_flight_frames[frame].pending_dynamic_offset_count,
      _VK->in_flight_frames[frame].pending_dynamic_offsets );
  }

  vkCmdDraw( cmd, num_elements, num_instances, base_element, base_instance );

  // Each draw consumes its pending offsets. The next use_uniforms cycle
  // starts fresh.
  _VK->in_flight_frames[frame].pending_dynamic_offset_count = 0;
}

// void _gfx_vk_begin_pass( const gfx_pass *pass )
// {
//   GFX_UNUSED( pass );
//   GFX_ASSERT( pass );
//
//   uint32_t slot       = _VK->in_flight_frame_idx;
//   VkCommandBuffer cmd = _VK->in_flight_frames[slot].command_buffer;
//
//   // 3. Acquire the next swapchain image
//   VkResult acquire_result = vkAcquireNextImageKHR( _VK->logical_device,
//     _VK->vk_swapchain, UINT64_MAX,
//     _VK->in_flight_frames[slot].image_available, VK_NULL_HANDLE,
//     &_VK->current_swapchain_image_idx );
//   GFX_ASSERT(
//     acquire_result == VK_SUCCESS || acquire_result == VK_SUBOPTIMAL_KHR );
//
//   // 5. Transition swapchain image: UNDEFINED -> COLOR_ATTACHMENT_OPTIMAL
//   uint32_t img_idx                = _VK->current_swapchain_image_idx;
//   VkImageMemoryBarrier2 to_render = { 0 };
//   to_render.sType                 = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
//   to_render.srcStageMask          = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
//   to_render.srcAccessMask         = 0;
//   to_render.dstStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
//   to_render.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
//   to_render.oldLayout     = VK_IMAGE_LAYOUT_UNDEFINED;
//   to_render.newLayout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
//   to_render.srcQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
//   to_render.dstQueueFamilyIndex             = VK_QUEUE_FAMILY_IGNORED;
//   to_render.image                           =
//   _VK->vk_swapchain_images[img_idx]; to_render.subresourceRange.aspectMask =
//   VK_IMAGE_ASPECT_COLOR_BIT; to_render.subresourceRange.baseMipLevel   = 0;
//   to_render.subresourceRange.levelCount     = 1;
//   to_render.subresourceRange.baseArrayLayer = 0;
//   to_render.subresourceRange.layerCount     = 1;
//
//   VkDependencyInfo dep_to_render        = { 0 };
//   dep_to_render.sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
//   dep_to_render.imageMemoryBarrierCount = 1;
//   dep_to_render.pImageMemoryBarriers    = &to_render;
//
//   vkCmdPipelineBarrier2( cmd, &dep_to_render );
//
//   // 6. Begin dynamic rendering
//   VkRenderingAttachmentInfo color_attachments[GFX_MAX_COLOR_ATTACHMENTS];
//   uint32_t num_color_attachments = 0;
//
//   for ( uint32_t i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++ )
//   {
//     if ( pass->color_attachments[i].view.id == GFX_INVALID_POOL_ID )
//     {
//       continue;
//     }
//
//     num_color_attachments++;
//   }
//
//   // For a swapchain pass, there's one attachment; for offscreen passes,
//   // iterate through the pass->attachments.
//   for ( uint32_t i = 0; i < num_attachments_in_use; i++ )
//   {
//     const gfx_color_attachment_action *action = &pass->action.colors[i];
//
//     VkRenderingAttachmentInfo *att = &color_attachments[i];
//     memset( att, 0, sizeof( *att ) );
//     att->sType       = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
//     att->imageView   = /* swapchain view or offscreen view */;
//     att->imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
//     att->loadOp      = _gfx_vk_load_op( action->load_action );
//     att->storeOp     = _gfx_vk_store_op( action->store_action );
//     att->clearValue.color.float32[0] = action->clear_value[0];
//     att->clearValue.color.float32[1] = action->clear_value[1];
//     att->clearValue.color.float32[2] = action->clear_value[2];
//     att->clearValue.color.float32[3] = action->clear_value[3];
//
//     num_color_attachments++;
//   }
//
//   VkRenderingInfo rendering      = { 0 };
//   rendering.sType                = VK_STRUCTURE_TYPE_RENDERING_INFO;
//   rendering.renderArea.extent    = _VK->swapchain_extent;
//   rendering.layerCount           = 1;
//   rendering.colorAttachmentCount = num_color_attachments;
//   rendering.pColorAttachments    = color_attachments;
//
//   vkCmdBeginRendering( cmd, &rendering );
// }

void _gfx_vk_diagnose_vma_leaks( void )
{
  _GFX_LOG_WARN( "VMA Diagnostic" );

  // Check what's allocated
  VmaTotalStatistics stats;
  vmaCalculateStatistics( _VK->vma_allocator, &stats );

  // Access the total statistics (VmaDetailedStatistics)
  _GFX_LOG_WARN(
    "VMA Total allocations: %llu", stats.total.statistics.allocationCount );
  _GFX_LOG_WARN(
    "VMA Total allocated bytes: %llu", stats.total.statistics.allocationBytes );
  _GFX_LOG_WARN( "VMA Total unused ranges: %u", stats.total.unusedRangeCount );
  _GFX_LOG_WARN(
    "VMA Allocation size min: %llu", stats.total.allocationSizeMin );
  _GFX_LOG_WARN(
    "VMA Allocation size max: %llu", stats.total.allocationSizeMax );

  if ( stats.total.statistics.allocationCount > 0 )
  {
    _GFX_LOG_WARN(
      "WARNING: %llu VMA allocations still live! These are the culprits:",
      stats.total.statistics.allocationCount );

    // Print per-memory-type info
    for ( uint32_t i = 0; i < VK_MAX_MEMORY_TYPES; i++ )
    {
      if ( stats.memoryType[i].statistics.allocationCount > 0 )
      {
        _GFX_LOG_WARN( "  Memory type %u: %llu allocations, %llu bytes", i,
          stats.memoryType[i].statistics.allocationCount,
          stats.memoryType[i].statistics.allocationBytes );
      }
    }

    // Print per-heap info
    for ( uint32_t i = 0; i < VK_MAX_MEMORY_HEAPS; i++ )
    {
      if ( stats.memoryHeap[i].statistics.allocationCount > 0 )
      {
        _GFX_LOG_WARN( "  Memory heap %u: %llu allocations, %llu bytes", i,
          stats.memoryHeap[i].statistics.allocationCount,
          stats.memoryHeap[i].statistics.allocationBytes );
      }
    }
  }
  else
  {
    _GFX_LOG_DEBUG( "VMA is clean. All allocations freed!" );
  }
}

void _gfx_vk_init_backend( const gfx_platform_environment_t *e )
{
  GFX_UNUSED( e );
  GFX_ASSERT( e );

  _VK = GFX_ALLOC( sizeof( _gfx_vk_state_t ) );
  GFX_ASSERT( _VK );

  _gfx_vk_create_instance();
  _gfx_vk_create_surface( e );
  _gfx_vk_select_physical_device();
  _gfx_vk_create_logical_device();
  _gfx_vk_create_swapchain( e );
  _gfx_vk_create_vma_allocator();
  _gfx_vk_create_sync_objects();
  _gfx_vk_create_command_objects();
  _gfx_vk_create_frame_uniform_rings();
}

void _gfx_vk_shut_backend( void )
{
  GFX_ASSERT( _VK );
  GFX_ASSERT( _VK->logical_device != VK_NULL_HANDLE );
  vkDeviceWaitIdle( _VK->logical_device );

  _gfx_vk_destroy_frame_uniform_rings();
  _gfx_vk_destroy_command_objects();
  _gfx_vk_destroy_sync_objects();
  _gfx_vk_destroy_swapchain();

  _gfx_vk_diagnose_vma_leaks();
  _gfx_vk_destroy_vma_allocator();

  _gfx_vk_destroy_logical_device();
  _gfx_vk_destroy_surface();
  _gfx_vk_destroy_instance();

  GFX_FREE( _VK );
  _VK = NULL;
}

#endif // GFX_VULKAN_H_
