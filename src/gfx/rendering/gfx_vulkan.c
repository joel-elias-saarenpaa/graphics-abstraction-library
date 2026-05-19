#ifndef GFX_VULKAN_H_
#define GFX_VULKAN_H_

#if defined( GFX_VULKAN )

#include "gfx/gfx_logging.h"
#include "gfx/platform/gfx_platform.h"
#include "gfx/rendering/gfx_rendering.h"

#include <vulkan/vulkan.h>

typedef struct {
  VkImage vk_image;
  VkDeviceMemory vk_mem;
  VkFormat vk_format;
  VkImageLayout vk_layout;
  VkExtent3D vk_extent;
} _gfx_image_t;

typedef struct {
  VkImageView vk_view;
  gfx_image image_ref;
  uint32_t heap_idx;
} _gfx_view_t;

typedef struct {
  VkSampler vk_sampler;
  uint32_t heap_idx;
} _gfx_sampler_t;

typedef struct {
  VkBuffer vk_buf;
  VkDeviceMemory vk_mem;
  VkDeviceAddress vk_addr;
} _gfx_buffer_t;

typedef struct {
  bool has_vs;
  bool has_fs;
  bool has_cs;

  union {
    struct {
      VkShaderModule vs;
      VkPipelineShaderStageCreateInfo vs_stage_create_info;
      VkShaderModule fs;
      VkPipelineShaderStageCreateInfo fs_stage_create_info;
    };
    struct {
      VkShaderModule cs;
      VkPipelineShaderStageCreateInfo cs_stage_create_info;
    };
  };

  gfx_push_constant_range push_constant; // size=0 means none
} _gfx_shader_t;

typedef struct {
  bool is_compute;
  VkPipeline vk_pipeline;
  VkPipelineLayout vk_layout;
  const _gfx_shader_t *shader;
} _gfx_pipeline_t;

typedef struct {
  const _gfx_platform_environment_t *e;

  /* Core Vulkan */
  VkInstance instance;
  VkDebugUtilsMessengerEXT debug_messenger;
  VkSurfaceKHR surface;
  VkPhysicalDevice phys_dev;
  VkDevice dev;
  VkQueue queue;
  uint32_t queue_family;

  /* Swapchain */
  VkSwapchainKHR swapchain;
  VkImage *sc_images;
  VkImageView *sc_views;
  uint32_t sc_count;
  VkFormat sc_format;
  VkExtent2D sc_extent;
  VkSemaphore *image_avail_semas; // Array of size sc_count
  VkSemaphore *render_done_semas; // Array of size sc_count
  uint32_t sc_img_idx;

  /* Bindless descriptor pool & set */
  VkDescriptorPool desc_pool;
  VkDescriptorSetLayout desc_layout;
  VkDescriptorSet desc_set;
  _gfx_heap_t texture_idx_heap;
  _gfx_heap_t sampler_idx_heap;

  /* Per-frame resources */
  struct {
    VkCommandPool cmd_pool;
    VkCommandBuffer cmd;
    VkFence in_flight;
    /* Per-frame bump allocator (host-visible, BDA-capable) */
    VkBuffer bump_buf;
    VkDeviceMemory bump_mem;
    gfx_bump_allocator_t bump;
  } frames[GFX_MAX_FRAMES_IN_FLIGHT];

  bool skip_frame;
  uint32_t frame_idx; /* 0 .. FRAMES_IN_FLIGHT-1 (ring) */
  uint64_t total_frames;

  /* Offscreen rendering */
  struct {
    gfx_color_attachment colors[GFX_MAX_COLOR_ATTACHMENTS];
    uint32_t num_color_attachments;
  } offscreen_render;

} _gfx_vk_state_t;

static _gfx_vk_state_t *_vk;

#define VK_CHECK( x )                                                          \
  do {                                                                         \
    VkResult _r = ( x );                                                       \
    if ( _r != VK_SUCCESS ) {                                                  \
      fprintf( stderr, "VkResult %d at line %d\n", _r, __LINE__ );             \
      exit( 1 );                                                               \
    }                                                                          \
  } while ( 0 )

VKAPI_ATTR VkBool32 VKAPI_CALL
vk_debug_cb( VkDebugUtilsMessageSeverityFlagBitsEXT sev,
             VkDebugUtilsMessageTypeFlagsEXT type,
             const VkDebugUtilsMessengerCallbackDataEXT *data, void *ud ) {
  GFX_UNUSED( ud );

  // 1. Determine the Message Type Prefix (General, Validation, Performance)
  const char *type_str = "[VK-Unknown]";
  if ( type & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT )
    type_str = "[VK-General]";
  if ( type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT )
    type_str = "[VK-Validation]";
  if ( type & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT )
    type_str = "[VK-Performance]";
  // If GPU-Assisted Validation is triggered, it usually comes through as a
  // Validation type.

  // 2. Map Severity to your Internal Logging Macros
  if ( sev & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT ) {
    _GFX_LOG_ERR( "%s %s", type_str, data->pMessage );
    GFX_ASSERT( 0 && "Vulkan Error Encountered" );
  } else if ( sev & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT ) {
    _GFX_LOG_WARN( "%s %s", type_str, data->pMessage );
  } else if ( sev & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT ) {
    _GFX_LOG_SUCCESS( "%s %s", type_str, data->pMessage );
  } else if ( sev & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT ) {
    _GFX_LOG_DEBUG( "%s %s", type_str, data->pMessage );
  }

  // Returning VK_TRUE would abort the call that triggered this message.
  // Almost always return VK_FALSE.
  return VK_FALSE;
}

static VkShaderStageFlags _gfx_vk_shader_stage_flags( uint32_t flags ) {
  VkShaderStageFlags out = 0;
  if ( flags & GFX_STAGE_VERTEX_BIT )
    out |= VK_SHADER_STAGE_VERTEX_BIT;
  if ( flags & GFX_STAGE_FRAGMENT_BIT )
    out |= VK_SHADER_STAGE_FRAGMENT_BIT;
  if ( flags & GFX_STAGE_COMPUTE_BIT )
    out |= VK_SHADER_STAGE_COMPUTE_BIT;
  return out;
}

static VkPrimitiveTopology _gfx_vk_primitive_topology( gfx_primitive_type t ) {
  switch ( t ) {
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
    return VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  }
}

static VkFormat _gfx_vk_pixel_format( gfx_pixel_format f ) {
  switch ( f ) {
  case GFX_PIXELFORMAT_INVALID:
    return VK_FORMAT_UNDEFINED;
  case GFX_PIXELFORMAT_NONE:
    return VK_FORMAT_UNDEFINED;
  case GFX_PIXELFORMAT_R8:
    return VK_FORMAT_R8_UNORM;
  case GFX_PIXELFORMAT_RG8:
    return VK_FORMAT_R8G8_UNORM;
  case GFX_PIXELFORMAT_RGBA8:
    return VK_FORMAT_R8G8B8A8_UNORM;
  case GFX_PIXELFORMAT_BGRA8:
    return VK_FORMAT_B8G8R8A8_UNORM;
  case GFX_PIXELFORMAT_R16F:
    return VK_FORMAT_R16_SFLOAT;
  case GFX_PIXELFORMAT_RG16F:
    return VK_FORMAT_R16G16_SFLOAT;
  case GFX_PIXELFORMAT_RGBA16F:
    return VK_FORMAT_R16G16B16A16_SFLOAT;
  case GFX_PIXELFORMAT_R32F:
    return VK_FORMAT_R32_SFLOAT;
  case GFX_PIXELFORMAT_RG32F:
    return VK_FORMAT_R32G32_SFLOAT;
  case GFX_PIXELFORMAT_RGBA32F:
    return VK_FORMAT_R32G32B32A32_SFLOAT;
  case GFX_PIXELFORMAT_DEPTH:
    return VK_FORMAT_D32_SFLOAT;
  case GFX_PIXELFORMAT_DEPTH_STENCIL:
    return VK_FORMAT_D24_UNORM_S8_UINT;
  case GFX_PIXELFORMAT_SRGB8A8:
    return VK_FORMAT_R8G8B8A8_SRGB;
  }
  return VK_FORMAT_UNDEFINED;
}

static VkAttachmentLoadOp _gfx_vk_load_op( gfx_load_action a ) {
  switch ( a ) {
  case GFX_LOAD_ACTION_CLEAR:
    return VK_ATTACHMENT_LOAD_OP_CLEAR;
  case GFX_LOAD_ACTION_LOAD:
    return VK_ATTACHMENT_LOAD_OP_LOAD;
  case GFX_LOAD_ACTION_INVALIDATE:
    return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  }
  return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
}

static VkAttachmentStoreOp _gfx_vk_store_op( gfx_store_action a ) {
  switch ( a ) {
  case GFX_STORE_ACTION_STORE:
    return VK_ATTACHMENT_STORE_OP_STORE;
  case GFX_STORE_ACTION_INVALIDATE:
    return VK_ATTACHMENT_STORE_OP_DONT_CARE;
  }
  return VK_ATTACHMENT_STORE_OP_DONT_CARE;
}

static VkFilter _gfx_vk_filter( gfx_filter f ) {
  switch ( f ) {
  case GFX_FILTER_NEAREST:
    return VK_FILTER_NEAREST;
  case GFX_FILTER_LINEAR:
    return VK_FILTER_LINEAR;
  }
  return VK_FILTER_LINEAR;
}

static VkSamplerMipmapMode _gfx_vk_mipmap_mode( gfx_filter f ) {
  switch ( f ) {
  case GFX_FILTER_NEAREST:
    return VK_SAMPLER_MIPMAP_MODE_NEAREST;
  case GFX_FILTER_LINEAR:
    return VK_SAMPLER_MIPMAP_MODE_LINEAR;
  }
  return VK_SAMPLER_MIPMAP_MODE_LINEAR;
}

static VkSamplerAddressMode _gfx_vk_wrap( gfx_wrap w ) {
  switch ( w ) {
  case GFX_WRAP_REPEAT:
    return VK_SAMPLER_ADDRESS_MODE_REPEAT;
  case GFX_WRAP_CLAMP_TO_EDGE:
    return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  case GFX_WRAP_CLAMP_TO_BORDER:
    return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
  case GFX_WRAP_MIRRORED_REPEAT:
    return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
  }
  return VK_SAMPLER_ADDRESS_MODE_REPEAT;
}

static VkCompareOp _gfx_vk_compare_op( gfx_compare_func f ) {
  switch ( f ) {
  case GFX_COMPARE_NEVER:
    return VK_COMPARE_OP_NEVER;
  case GFX_COMPARE_LESS:
    return VK_COMPARE_OP_LESS;
  case GFX_COMPARE_EQUAL:
    return VK_COMPARE_OP_EQUAL;
  case GFX_COMPARE_LEQUAL:
    return VK_COMPARE_OP_LESS_OR_EQUAL;
  case GFX_COMPARE_GREATER:
    return VK_COMPARE_OP_GREATER;
  case GFX_COMPARE_NEQUAL:
    return VK_COMPARE_OP_NOT_EQUAL;
  case GFX_COMPARE_GEQUAL:
    return VK_COMPARE_OP_GREATER_OR_EQUAL;
  case GFX_COMPARE_ALWAYS:
    return VK_COMPARE_OP_ALWAYS;
  }
  return VK_COMPARE_OP_ALWAYS;
}

static VkBlendFactor gfx_blend_factor_to_vk( gfx_blend_factor f ) {
  switch ( f ) {
  case GFX_BLEND_ZERO:
    return VK_BLEND_FACTOR_ZERO;
  case GFX_BLEND_ONE:
    return VK_BLEND_FACTOR_ONE;
  case GFX_BLEND_SRC_COLOR:
    return VK_BLEND_FACTOR_SRC_COLOR;
  case GFX_BLEND_ONE_MINUS_SRC_COLOR:
    return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
  case GFX_BLEND_SRC_ALPHA:
    return VK_BLEND_FACTOR_SRC_ALPHA;
  case GFX_BLEND_ONE_MINUS_SRC_ALPHA:
    return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
  case GFX_BLEND_DST_COLOR:
    return VK_BLEND_FACTOR_DST_COLOR;
  case GFX_BLEND_ONE_MINUS_DST_COLOR:
    return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
  case GFX_BLEND_DST_ALPHA:
    return VK_BLEND_FACTOR_DST_ALPHA;
  case GFX_BLEND_ONE_MINUS_DST_ALPHA:
    return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
  case GFX_BLEND_SRC_ALPHA_SATURATED:
    return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
  case GFX_BLEND_BLEND_COLOR:
    return VK_BLEND_FACTOR_CONSTANT_COLOR;
  case GFX_BLEND_ONE_MINUS_BLEND_COLOR:
    return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
  case GFX_BLEND_BLEND_ALPHA:
    return VK_BLEND_FACTOR_CONSTANT_ALPHA;
  case GFX_BLEND_ONE_MINUS_BLEND_ALPHA:
    return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
  default:
    return VK_BLEND_FACTOR_ONE;
  }
}

static VkBlendOp gfx_blend_op_to_vk( gfx_blend_operation op ) {
  switch ( op ) {
  case GFX_BLEND_ADD:
    return VK_BLEND_OP_ADD;
  case GFX_BLEND_SUBTRACT:
    return VK_BLEND_OP_SUBTRACT;
  case GFX_BLEND_REVERSE_SUBTRACT:
    return VK_BLEND_OP_REVERSE_SUBTRACT;
  case GFX_BLEND_MIN:
    return VK_BLEND_OP_MIN;
  case GFX_BLEND_MAX:
    return VK_BLEND_OP_MAX;
  default:
    return VK_BLEND_OP_ADD;
  }
}
static uint32_t _gfx_vk_find_memory( uint32_t type_bits,
                                     VkMemoryPropertyFlags props ) {
  VkPhysicalDeviceMemoryProperties mp;
  vkGetPhysicalDeviceMemoryProperties( _vk->phys_dev, &mp );
  for ( uint32_t i = 0; i < mp.memoryTypeCount; i++ )
    if ( ( type_bits >> i & 1 ) &&
         ( mp.memoryTypes[i].propertyFlags & props ) == props )
      return i;
  GFX_ASSERT( !"No suitable memory type" );
  return 0;
}

/* Create a buffer, optionally get its device address. */
static void
_gfx_vk_create_vk_buffer( VkDeviceSize size, VkBufferUsageFlags usage,
                          VkMemoryPropertyFlags mprops, VkBuffer *out_buf,
                          VkDeviceMemory *out_mem, VkDeviceAddress *out_addr ) {
  VkBufferCreateInfo bi = {
    .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
    .size = size,
    .usage = usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
  };
  VK_CHECK( vkCreateBuffer( _vk->dev, &bi, NULL, out_buf ) );

  VkMemoryRequirements mr;
  vkGetBufferMemoryRequirements( _vk->dev, *out_buf, &mr );

  VkMemoryAllocateFlagsInfo flags_info = {
    .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO,
    .flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT,
  };
  VkMemoryAllocateInfo ai = {
    .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
    .pNext = &flags_info,
    .allocationSize = mr.size,
    .memoryTypeIndex = _gfx_vk_find_memory( mr.memoryTypeBits, mprops ),
  };
  VK_CHECK( vkAllocateMemory( _vk->dev, &ai, NULL, out_mem ) );
  VK_CHECK( vkBindBufferMemory( _vk->dev, *out_buf, *out_mem, 0 ) );

  if ( out_addr ) {
    VkBufferDeviceAddressInfo addr_info = {
      .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
      .buffer = *out_buf,
    };
    *out_addr = vkGetBufferDeviceAddress( _vk->dev, &addr_info );
  }
}

/* One-shot command buffer for uploads. */
static VkCommandBuffer _gfx_vk_begin_once( void ) {
  VkCommandBufferAllocateInfo ai = {
    .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
    .commandPool = _vk->frames[0].cmd_pool,
    .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
    .commandBufferCount = 1,
  };
  VkCommandBuffer cb;
  vkAllocateCommandBuffers( _vk->dev, &ai, &cb );

  VkCommandBufferBeginInfo bi = {
    .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
    .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
  };
  vkBeginCommandBuffer( cb, &bi );
  return cb;
}

static void _gfx_vk_end_once( VkCommandBuffer cb ) {
  vkEndCommandBuffer( cb );
  VkSubmitInfo si = {
    .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
    .commandBufferCount = 1,
    .pCommandBuffers = &cb,
  };
  vkQueueSubmit( _vk->queue, 1, &si, VK_NULL_HANDLE );
  vkQueueWaitIdle( _vk->queue );
  vkFreeCommandBuffers( _vk->dev, _vk->frames[0].cmd_pool, 1, &cb );
}

void _gfx_vk_create_image( _gfx_image_t *image, const gfx_image_desc *desc ) {
  VkDeviceSize sz = desc->size;

  VkExtent3D extent = {
    desc->width,
    desc->height,
    1,
  };

  VkImageCreateInfo ici = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
    .imageType = VK_IMAGE_TYPE_2D, // TODO: get image type from desc
    .format = _gfx_vk_pixel_format( desc->pixel_format ),
    .extent = extent,
    .mipLevels = 1,
    .arrayLayers = 1,
    .samples = VK_SAMPLE_COUNT_1_BIT,
    .tiling = VK_IMAGE_TILING_OPTIMAL,
    .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
             VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
    .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
  };
  VK_CHECK( vkCreateImage( _vk->dev, &ici, NULL, &image->vk_image ) );

  image->vk_format = _gfx_vk_pixel_format( desc->pixel_format );
  image->vk_extent = extent;

  VkMemoryRequirements mr;
  vkGetImageMemoryRequirements( _vk->dev, image->vk_image, &mr );
  VkMemoryAllocateInfo ai = {
    .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
    .allocationSize = mr.size,
    .memoryTypeIndex = _gfx_vk_find_memory(
      mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT ),
  };
  VK_CHECK( vkAllocateMemory( _vk->dev, &ai, NULL, &image->vk_mem ) );
  VK_CHECK( vkBindImageMemory( _vk->dev, image->vk_image, image->vk_mem, 0 ) );

  if ( desc->data && desc->size > 0 ) {
    VkBuffer stg_buf;
    VkDeviceMemory stg_mem;
    _gfx_vk_create_vk_buffer( sz, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                              VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                              &stg_buf, &stg_mem, NULL );
    void *p;
    vkMapMemory( _vk->dev, stg_mem, 0, sz, 0, &p );
    memcpy( p, desc->data, sz );
    vkUnmapMemory( _vk->dev, stg_mem );

    VkCommandBuffer cb = _gfx_vk_begin_once();

    VkImageMemoryBarrier2 b1 = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
      .srcStageMask = VK_PIPELINE_STAGE_2_NONE,
      .srcAccessMask = VK_ACCESS_2_NONE,
      .dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT,
      .dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
      .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
      .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
      .image = image->vk_image,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VkDependencyInfo di1 = {
      .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
      .imageMemoryBarrierCount = 1,
      .pImageMemoryBarriers = &b1,
    };
    vkCmdPipelineBarrier2( cb, &di1 );

    VkBufferImageCopy region = {
      .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
      .imageExtent = { desc->width, desc->height, 1 },
    };
    vkCmdCopyBufferToImage( cb, stg_buf, image->vk_image,
                            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region );

    VkImageMemoryBarrier2 b2 = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
      .srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT,
      .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
      .dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
      .dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
      .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
      .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
      .image = image->vk_image,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VkDependencyInfo di2 = {
      .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
      .imageMemoryBarrierCount = 1,
      .pImageMemoryBarriers = &b2,
    };
    vkCmdPipelineBarrier2( cb, &di2 );

    _gfx_vk_end_once( cb );
    vkDestroyBuffer( _vk->dev, stg_buf, NULL );
    vkFreeMemory( _vk->dev, stg_mem, NULL );

    image->vk_layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  } else {
    image->vk_layout = VK_IMAGE_LAYOUT_UNDEFINED;
  }
}
void _gfx_vk_destroy_image( _gfx_image_t *image ) {
  vkDeviceWaitIdle( _vk->dev );
  vkDestroyImage( _vk->dev, image->vk_image, NULL );
  vkFreeMemory( _vk->dev, image->vk_mem, NULL );
}

void _gfx_vk_create_view( _gfx_view_t *view, const gfx_view_desc *desc ) {
  GFX_ASSERT( desc->image.id != GFX_INVALID_POOL_ID );
  _gfx_image_t *image =
    _GFX_POOL_GET( _pools[IMAGE_POOL], desc->image.id, _gfx_image_t );
  GFX_ASSERT( image );

  VkImageViewCreateInfo vi = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
    .image = image->vk_image,
    .viewType = VK_IMAGE_VIEW_TYPE_2D, // TODO: get viewtype from desc
    .format = image->vk_format,
    .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
  };
  VK_CHECK( vkCreateImageView( _vk->dev, &vi, NULL, &view->vk_view ) );

  uint32_t slot = _gfx_heap_alloc( &_vk->texture_idx_heap );
  GFX_ASSERT( slot != GFX_INVALID_HEAP_SLOT && "bindless texture heap full" );
  view->heap_idx = slot;

  /* Write specifically to the Texture Heap (binding 1) */
  VkDescriptorImageInfo img_info = {
    .imageView = view->vk_view,
    .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
  };
  VkWriteDescriptorSet write_img = {
    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
    .dstSet = _vk->desc_set,
    .dstBinding = 1,
    .dstArrayElement = slot, /* heap slot */
    .descriptorCount = 1,
    .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
    .pImageInfo = &img_info,
  };

  vkUpdateDescriptorSets( _vk->dev, 1, &write_img, 0, NULL ); // TODO: Make
  // create_view into create_view(s)

  view->image_ref = desc->image;
}
void _gfx_vk_destroy_view( _gfx_view_t *view ) {
  vkDeviceWaitIdle( _vk->dev );
  vkDestroyImageView( _vk->dev, view->vk_view, NULL );
  _gfx_heap_free( &_vk->texture_idx_heap, view->heap_idx );
  view->heap_idx = GFX_INVALID_HEAP_SLOT;
}
uint32_t _gfx_vk_get_texture_heap_idx( const _gfx_view_t *view ) {
  return view->heap_idx;
}

void _gfx_vk_create_sampler( _gfx_sampler_t *sampler,
                             const gfx_sampler_desc *desc ) {
  // VkBool32 anisotropy_enable = VK_FALSE;
  // float max_anisotropy = 1.0f;
  // if ( desc->max_anistropy > 1 ) {
  //   float device_max =
  //     _vk->physical_device_properties.limits.maxSamplerAnisotropy;
  //   max_anisotropy = (float)desc->max_anistropy > device_max
  //                      ? device_max
  //                      : (float)desc->max_anistropy;
  //   anisotropy_enable = VK_TRUE;
  // }

  VkBool32 compare_enable =
    desc->tex_compare != GFX_COMPARE_ALWAYS ? VK_TRUE : VK_FALSE;

  VkSamplerCreateInfo si = { 0 };
  si.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  si.magFilter = _gfx_vk_filter( desc->mag_filter );
  si.minFilter = _gfx_vk_filter( desc->min_filter );
  si.mipmapMode = _gfx_vk_mipmap_mode( desc->mipmap_filter );
  si.addressModeU = _gfx_vk_wrap( desc->wrap_u );
  si.addressModeV = _gfx_vk_wrap( desc->wrap_v );
  si.addressModeW = _gfx_vk_wrap( desc->wrap_w );

  // si.anisotropyEnable = anisotropy_enable;
  // si.maxAnisotropy = max_anisotropy;

  si.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
  si.unnormalizedCoordinates = VK_FALSE;

  si.compareEnable = compare_enable;

  si.compareOp = _gfx_vk_compare_op( desc->tex_compare );
  si.mipLodBias = 0.0f;
  si.minLod = desc->min_lod;
  si.maxLod = desc->max_lod;
  VK_CHECK( vkCreateSampler( _vk->dev, &si, NULL, &sampler->vk_sampler ) );

  uint32_t slot = _gfx_heap_alloc( &_vk->sampler_idx_heap );
  GFX_ASSERT( slot != GFX_INVALID_HEAP_SLOT && "bindless sampler heap full" );
  sampler->heap_idx = slot;

  /* Write specifically to the Sampler Heap (binding 0) */
  VkDescriptorImageInfo samp_info = {
    .sampler = sampler->vk_sampler,
  };
  VkWriteDescriptorSet write_samp = {
    .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
    .dstSet = _vk->desc_set,
    .dstBinding = 0,
    .dstArrayElement = slot, /* heap slot */
    .descriptorCount = 1,
    .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
    .pImageInfo = &samp_info,
  };

  vkUpdateDescriptorSets( _vk->dev, 1, &write_samp, 0, NULL );
}
void _gfx_vk_destroy_sampler( _gfx_sampler_t *sampler ) {
  vkDeviceWaitIdle( _vk->dev );
  vkDestroySampler( _vk->dev, sampler->vk_sampler, NULL );
  _gfx_heap_free( &_vk->sampler_idx_heap, sampler->heap_idx );
  sampler->heap_idx = GFX_INVALID_HEAP_SLOT;
}
uint32_t _gfx_vk_get_sampler_heap_idx( const _gfx_sampler_t *sampler ) {
  return sampler->heap_idx;
}

void _gfx_vk_create_buffer( _gfx_buffer_t *buffer,
                            const gfx_buffer_desc *desc ) {
  VkDeviceSize sz = desc->size;

  /* Staging buffer */
  VkBuffer stg_buf;
  VkDeviceMemory stg_mem;
  _gfx_vk_create_vk_buffer( sz, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                              VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                            &stg_buf, &stg_mem, NULL );
  void *p;
  vkMapMemory( _vk->dev, stg_mem, 0, sz, 0, &p );
  memcpy( p, desc->data, sz );
  vkUnmapMemory( _vk->dev, stg_mem );

  /* GPU-only buffer with SHADER_DEVICE_ADDRESS so we can get its BDA */
  _gfx_vk_create_vk_buffer(
    sz, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &buffer->vk_buf, &buffer->vk_mem,
    &buffer->vk_addr );

  VkCommandBuffer cb = _gfx_vk_begin_once();
  VkBufferCopy cp = { 0, 0, sz };
  vkCmdCopyBuffer( cb, stg_buf, buffer->vk_buf, 1, &cp );
  _gfx_vk_end_once( cb );

  vkDestroyBuffer( _vk->dev, stg_buf, NULL );
  vkFreeMemory( _vk->dev, stg_mem, NULL );
}
void _gfx_vk_destroy_buffer( _gfx_buffer_t *buffer ) {
  vkDeviceWaitIdle( _vk->dev );
  vkDestroyBuffer( _vk->dev, buffer->vk_buf, NULL );
  vkFreeMemory( _vk->dev, buffer->vk_mem, NULL );
}

VkShaderModule _gfx_vk_create_shader_module( const uint32_t *spirv,
                                             uint32_t spirv_size ) {
  GFX_ASSERT( spirv );
  GFX_ASSERT( spirv_size > 0 );

  VkShaderModuleCreateInfo create_info = { 0 };
  create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  create_info.codeSize = spirv_size;
  create_info.pCode = spirv;

  VkShaderModule module;
  VkResult result =
    vkCreateShaderModule( _vk->dev, &create_info, NULL, &module );
  GFX_ASSERT( result == VK_SUCCESS );

  return module;
}

void _gfx_vk_create_shader( _gfx_shader_t *shader,
                            const gfx_shader_desc *desc ) {
  // Shader modules + cached stage create infos
  VkPipelineShaderStageCreateInfo stage_info = { 0 };
  stage_info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stage_info.pName = "main";

  if ( desc->has_vs ) {
    shader->has_vs = true;
    shader->vs =
      _gfx_vk_create_shader_module( desc->vs.spirv, desc->vs.spirv_size );
    stage_info.stage = VK_SHADER_STAGE_VERTEX_BIT;
    stage_info.module = shader->vs;
    shader->vs_stage_create_info = stage_info;
  }
  if ( desc->has_fs ) {
    shader->has_fs = true;
    shader->fs =
      _gfx_vk_create_shader_module( desc->fs.spirv, desc->fs.spirv_size );
    stage_info.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stage_info.module = shader->fs;
    shader->fs_stage_create_info = stage_info;
  }
  if ( desc->has_cs ) {
    shader->has_cs = true;
    shader->cs =
      _gfx_vk_create_shader_module( desc->cs.spirv, desc->cs.spirv_size );
    stage_info.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    stage_info.module = shader->cs;
    shader->cs_stage_create_info = stage_info;
  }

  shader->push_constant = desc->push_constant;
}
void _gfx_vk_destroy_shader( _gfx_shader_t *shader ) {
  vkDeviceWaitIdle( _vk->dev );
  if ( shader->has_vs ) {
    GFX_ASSERT( shader->vs != VK_NULL_HANDLE );
    vkDestroyShaderModule( _vk->dev, shader->vs, NULL );
    shader->vs = VK_NULL_HANDLE;
  }
  if ( shader->has_fs ) {
    GFX_ASSERT( shader->fs != VK_NULL_HANDLE );
    vkDestroyShaderModule( _vk->dev, shader->fs, NULL );
    shader->fs = VK_NULL_HANDLE;
  }
  if ( shader->has_cs ) {
    GFX_ASSERT( shader->cs != VK_NULL_HANDLE );
    vkDestroyShaderModule( _vk->dev, shader->cs, NULL );
    shader->cs = VK_NULL_HANDLE;
  }
}

void _gfx_vk_create_pipeline( _gfx_pipeline_t *pipeline,
                              const gfx_pipeline_desc *desc ) {
  const _gfx_shader_t *shader = pipeline->shader;

  /* Push constant: a single 64-bit GPU pointer (the root struct address).
   * This is the ENTIRE binding model — one uint64_t replaces descriptor
   * sets, uniform buffers, vertex attribute descriptions, etc.           */
  VkPushConstantRange pc = {
    .stageFlags =
      _gfx_vk_shader_stage_flags( shader->push_constant.stage_flags ),
    .offset = 0,
    .size = shader->push_constant.size,
  };
  VkPipelineLayoutCreateInfo pli = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
    .setLayoutCount = 1,
    .pSetLayouts = &_vk->desc_layout, /* bindless textures only */
    .pushConstantRangeCount = 1,
    .pPushConstantRanges = &pc,
  };
  VK_CHECK(
    vkCreatePipelineLayout( _vk->dev, &pli, NULL, &pipeline->vk_layout ) );

  if ( shader->has_cs ) {
    VkComputePipelineCreateInfo compute_info = { 0 };
    compute_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    compute_info.stage = shader->cs_stage_create_info;
    compute_info.layout = pipeline->vk_layout;

    VK_CHECK( vkCreateComputePipelines( _vk->dev, VK_NULL_HANDLE, 1,
                                        &compute_info, NULL,
                                        &pipeline->vk_pipeline ) );

    pipeline->is_compute = true;
  } else {
    GFX_ASSERT( shader->has_vs );
    GFX_ASSERT( shader->has_fs );

    VkPipelineShaderStageCreateInfo stages[2] = {
      shader->vs_stage_create_info,
      shader->fs_stage_create_info,
    };

    // Viewport state: 1 viewport + 1 scissor, actual values set dynamically
    VkPipelineViewportStateCreateInfo viewport_state = { 0 };
    viewport_state.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewport_state.viewportCount = 1;
    viewport_state.scissorCount = 1;
    // pViewports and pScissors stay NULL because they're in dynamic state

    // Rasterization: fill mode, no culling (so users see both winding
    // orders)
    VkPipelineRasterizationStateCreateInfo rasterizer = { 0 };
    rasterizer.sType =
      VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode = VK_CULL_MODE_NONE; // relaxed for now
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable = VK_FALSE;
    rasterizer.lineWidth = 1.0f;

    // Multisample: 1 sample (no MSAA)
    VkPipelineMultisampleStateCreateInfo multisampling = { 0 };
    multisampling.sType =
      VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    multisampling.sampleShadingEnable = VK_FALSE;

    // Depth/stencil: disabled (no depth buffer yet)
    VkPipelineDepthStencilStateCreateInfo depth_stencil = { 0 };
    depth_stencil.sType =
      VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth_stencil.depthTestEnable = VK_FALSE;
    depth_stencil.depthWriteEnable = VK_FALSE;
    depth_stencil.depthCompareOp = VK_COMPARE_OP_ALWAYS;
    depth_stencil.depthBoundsTestEnable = VK_FALSE;
    depth_stencil.stencilTestEnable = VK_FALSE;

    // Color blending: opaque pass-through, write all channels
    VkPipelineColorBlendAttachmentState color_blend_attachment = { 0 };
    color_blend_attachment.blendEnable =
      desc->blend.enabled ? VK_TRUE : VK_FALSE;
    color_blend_attachment.srcColorBlendFactor =
      gfx_blend_factor_to_vk( desc->blend.src_factor_rgb );
    color_blend_attachment.dstColorBlendFactor =
      gfx_blend_factor_to_vk( desc->blend.dst_factor_rgb );
    color_blend_attachment.colorBlendOp =
      gfx_blend_op_to_vk( desc->blend.op_rgb );
    color_blend_attachment.srcAlphaBlendFactor =
      gfx_blend_factor_to_vk( desc->blend.src_factor_alpha );
    color_blend_attachment.dstAlphaBlendFactor =
      gfx_blend_factor_to_vk( desc->blend.dst_factor_alpha );
    color_blend_attachment.alphaBlendOp =
      gfx_blend_op_to_vk( desc->blend.op_alpha );
    color_blend_attachment.colorWriteMask =
      VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
      VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo color_blending = { 0 };
    color_blending.sType =
      VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    color_blending.logicOpEnable = VK_FALSE;
    color_blending.attachmentCount = 1;
    color_blending.pAttachments = &color_blend_attachment;

    // Dynamic state: viewport + scissor set at draw time
    VkDynamicState dynamic_states[] = {
      VK_DYNAMIC_STATE_VIEWPORT,
      VK_DYNAMIC_STATE_SCISSOR,
    };
    VkPipelineDynamicStateCreateInfo dynamic_state = { 0 };
    dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamic_state.dynamicStateCount =
      sizeof( dynamic_states ) / sizeof( dynamic_states[0] );
    dynamic_state.pDynamicStates = dynamic_states;

    /* No vertex input state — vertex data comes through BDA pointer! */
    VkPipelineVertexInputStateCreateInfo vi = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
    };

    VkPipelineInputAssemblyStateCreateInfo ia = {
      .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
      .topology = _gfx_vk_primitive_topology( desc->primitive ),
      .primitiveRestartEnable = VK_FALSE,
    };

    VkPipelineRenderingCreateInfo rendering_info = { 0 };
    rendering_info.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

    uint32_t num_color_attachments = 0;
    for ( uint32_t i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++ ) {
      if ( desc->color_attachments[i].pixel_format ==
           GFX_PIXELFORMAT_INVALID ) {
        continue;
      }
      num_color_attachments++;
    }

    // _GFX_LOG_DEBUG( "num_color_attachments: %i", num_color_attachments );
    VkFormat color_attachment_formats[GFX_MAX_COLOR_ATTACHMENTS];
    if ( num_color_attachments > 0 ) {
      uint32_t j = 0;
      for ( uint32_t i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++ ) {
        if ( desc->color_attachments[i].pixel_format ==
             GFX_PIXELFORMAT_INVALID ) {
          continue;
        }

        GFX_ASSERT( desc->color_attachments[i].pixel_format !=
                    GFX_PIXELFORMAT_INVALID );
        GFX_ASSERT( desc->color_attachments[i].pixel_format !=
                    GFX_PIXELFORMAT_NONE );

        VkFormat format =
          _gfx_vk_pixel_format( desc->color_attachments[i].pixel_format );

        GFX_ASSERT( format != VK_FORMAT_UNDEFINED );
        color_attachment_formats[j++] = format;
      }

      rendering_info.colorAttachmentCount = num_color_attachments;
      rendering_info.pColorAttachmentFormats = color_attachment_formats;

      // TODO: IMPLEMENT DEPTH AND STENCIL
      rendering_info.depthAttachmentFormat = VK_FORMAT_UNDEFINED;
      rendering_info.stencilAttachmentFormat = VK_FORMAT_UNDEFINED;
    } else { // Assume swapchain pipeline if no color attachments
      rendering_info.colorAttachmentCount = 1;
      rendering_info.pColorAttachmentFormats = &_vk->sc_format;
      rendering_info.depthAttachmentFormat = VK_FORMAT_UNDEFINED;
      rendering_info.stencilAttachmentFormat = VK_FORMAT_UNDEFINED;
    }

    // Assemble the pipeline
    VkGraphicsPipelineCreateInfo pipeline_info = { 0 };
    pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeline_info.pNext = &rendering_info;
    pipeline_info.stageCount = 2;
    pipeline_info.pStages = stages;
    pipeline_info.pVertexInputState = &vi; /* empty — BDA does the fetching */
    pipeline_info.pInputAssemblyState = &ia;
    pipeline_info.pViewportState = &viewport_state;
    pipeline_info.pRasterizationState = &rasterizer;
    pipeline_info.pMultisampleState = &multisampling;
    pipeline_info.pDepthStencilState = &depth_stencil;
    pipeline_info.pColorBlendState = &color_blending;
    pipeline_info.pDynamicState = &dynamic_state;
    pipeline_info.layout = pipeline->vk_layout;

    pipeline_info.renderPass = VK_NULL_HANDLE;         // dynamic rendering
    pipeline_info.subpass = 0;                         // unused
    pipeline_info.basePipelineHandle = VK_NULL_HANDLE; // no derivation

    VK_CHECK( vkCreateGraphicsPipelines( _vk->dev, VK_NULL_HANDLE, 1,
                                         &pipeline_info, NULL,
                                         &pipeline->vk_pipeline ) );
  }
}
void _gfx_vk_destroy_pipeline( _gfx_pipeline_t *pipeline ) {
  if ( pipeline->vk_pipeline != VK_NULL_HANDLE ) {
    vkDeviceWaitIdle( _vk->dev );
    vkDestroyPipelineLayout( _vk->dev, pipeline->vk_layout, NULL );
    vkDestroyPipeline( _vk->dev, pipeline->vk_pipeline, NULL );
  }
}

uint64_t _gfx_vk_get_buffer_gpu_address( const _gfx_buffer_t *buffer ) {
  return buffer->vk_addr;
}

gfx_bump_alloc_t _gfx_vk_bump_alloc( uint32_t size, uint32_t align ) {
  uint32_t fi = _vk->frame_idx;
  gfx_bump_allocator_t *b = &_vk->frames[fi].bump;
  uint32_t off = ( b->offset + align - 1 ) & ~( align - 1 );
  GFX_ASSERT( off + size <= b->capacity );
  b->offset = off + size;
  GFX_ASSERT( ( ( b->gpu_base_addr + off ) % align ) == 0 );
  return ( gfx_bump_alloc_t ){ b->cpu_base_ptr + off, b->gpu_base_addr + off };
}

void _gfx_vk_bump_reset( void ) {
  uint32_t fi = _vk->frame_idx;
  gfx_bump_allocator_t *b = &_vk->frames[fi].bump;
  GFX_ASSERT( b );
  b->offset = 0;
}

void _gfx_vk_create_instance( const _gfx_platform_environment_t *e ) {

  VkDebugUtilsMessengerCreateInfoEXT dbg = {
    .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
    .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
    .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                   VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                   VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
    .pfnUserCallback = vk_debug_cb,
  };

  uint32_t glfw_cnt;
  const char **env_exts = e->get_vk_required_instance_extensions( &glfw_cnt );
  GFX_ASSERT( env_exts );

  const char *exts[16];
  for ( uint32_t i = 0; i < glfw_cnt; i++ )
    exts[i] = env_exts[i];
  exts[glfw_cnt] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

  const char *layers[] = {
    "VK_LAYER_KHRONOS_validation",
  };

  /* Declare Vulkan 1.3 up front so the loader and validation layer treat
   * all promoted enum values (BDA flags, descriptor-indexing flags, etc.)
   * as core — without this the layer defaults to 1.0 and reports spurious
   * "requires extension VK_KHR_buffer_device_address" warnings even
   * though the features are enabled via VkPhysicalDeviceVulkan12Features.
   */
  VkApplicationInfo app_info = {
    .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
    .apiVersion = VK_API_VERSION_1_3,
  };
  VkInstanceCreateInfo ci = {
    .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
    .pNext = &dbg,
    .pApplicationInfo = &app_info,
    .enabledExtensionCount = glfw_cnt + 1,
    .ppEnabledExtensionNames = exts,
    .enabledLayerCount = 1,
    .ppEnabledLayerNames = layers,
  };
  VK_CHECK( vkCreateInstance( &ci, NULL, &_vk->instance ) );

  PFN_vkCreateDebugUtilsMessengerEXT fn =
    (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      _vk->instance, "vkCreateDebugUtilsMessengerEXT" );
  VK_CHECK( fn( _vk->instance, &dbg, NULL, &_vk->debug_messenger ) );
}
void _gfx_vk_destroy_instance( void ) {
  PFN_vkDestroyDebugUtilsMessengerEXT fn =
    (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      _vk->instance, "vkDestroyDebugUtilsMessengerEXT" );
  fn( _vk->instance, _vk->debug_messenger, NULL );
  vkDestroyInstance( _vk->instance, NULL );
}

void _gfx_vk_create_surface( const _gfx_platform_environment_t *e ) {
  _vk->surface = (void *)e->get_vk_surface( _vk->instance );
  GFX_ASSERT( (VkSurfaceKHR)_vk->surface );
}
void _gfx_vk_destroy_surface( void ) {
  vkDeviceWaitIdle( _vk->dev );
  vkDestroySurfaceKHR( _vk->instance, _vk->surface, NULL );
}

void _gfx_vk_select_physical_device( void ) {
  /* Pick a physical device that supports BDA + descriptor indexing */
  uint32_t cnt = 0;
  vkEnumeratePhysicalDevices( _vk->instance, &cnt, NULL );
  VkPhysicalDevice devs[cnt];
  vkEnumeratePhysicalDevices( _vk->instance, &cnt, devs );

  for ( uint32_t i = 0; i < cnt; i++ ) {
    VkPhysicalDeviceVulkan12Features f12 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
    };
    VkPhysicalDeviceFeatures2 f2 = {
      .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
      .pNext = &f12,
    };
    vkGetPhysicalDeviceFeatures2( devs[i], &f2 );
    if ( f12.bufferDeviceAddress && f12.descriptorIndexing ) {
      _vk->phys_dev = devs[i];
      VkPhysicalDeviceProperties props;
      vkGetPhysicalDeviceProperties( devs[i], &props );
      // printf( "[no-api] GPU: %s\n", props.deviceName );
      break;
    }
  }

  GFX_ASSERT( _vk->phys_dev && "No suitable GPU" );
}
void _gfx_vk_create_logical_device( void ) {
  /* Queue family */
  uint32_t qf_cnt;
  vkGetPhysicalDeviceQueueFamilyProperties( _vk->phys_dev, &qf_cnt, NULL );
  VkQueueFamilyProperties qf_props[qf_cnt];
  vkGetPhysicalDeviceQueueFamilyProperties( _vk->phys_dev, &qf_cnt, qf_props );

  _vk->queue_family = UINT32_MAX;
  for ( uint32_t i = 0; i < qf_cnt; i++ ) {
    VkBool32 present;
    vkGetPhysicalDeviceSurfaceSupportKHR( _vk->phys_dev, i, _vk->surface,
                                          &present );
    if ( ( qf_props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT ) && present ) {
      _vk->queue_family = i;
      break;
    }
  }
  GFX_ASSERT( _vk->queue_family != UINT32_MAX && "No graphics+present queue" );

  float prio = 1.0f;
  VkDeviceQueueCreateInfo qci = {
    .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
    .queueFamilyIndex = _vk->queue_family,
    .queueCount = 1,
    .pQueuePriorities = &prio,
  };

  VkPhysicalDeviceFeatures baseFeatures = { 0 };
  baseFeatures.shaderInt64 = VK_TRUE;

  /* All descriptor-indexing sub-features are promoted into Vulkan 1.2
   * and must live in VkPhysicalDeviceVulkan12Features ONLY — having both
   * VkPhysicalDeviceVulkan12Features and
   * VkPhysicalDeviceDescriptorIndexingFeatures in the pNext chain is a
   * spec violation (VUID-VkDeviceCreateInfo-pNext-02830).               */
  VkPhysicalDeviceVulkan12Features f12 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
    .pNext = NULL,
    .bufferDeviceAddress = VK_TRUE,
    .descriptorIndexing = VK_TRUE,
    .shaderSampledImageArrayNonUniformIndexing = VK_TRUE,
    .runtimeDescriptorArray = VK_TRUE,
    .descriptorBindingPartiallyBound = VK_TRUE,
    .descriptorBindingVariableDescriptorCount = VK_TRUE,
    .descriptorBindingSampledImageUpdateAfterBind = VK_TRUE,
  };
  VkPhysicalDeviceVulkan13Features f13 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
    .pNext = &f12,
    .dynamicRendering = VK_TRUE,
    .synchronization2 = VK_TRUE,
  };
  VkPhysicalDeviceFeatures2 features2 = {
    .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
    .pNext = &f13,
    .features = baseFeatures // This passes shaderInt64
  };

  const char *dev_exts[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
  VkDeviceCreateInfo dci = {
    .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
    .pNext = &features2,
    .queueCreateInfoCount = 1,
    .pQueueCreateInfos = &qci,
    .enabledExtensionCount = 1,
    .ppEnabledExtensionNames = dev_exts,
  };
  VK_CHECK( vkCreateDevice( _vk->phys_dev, &dci, NULL, &_vk->dev ) );
  vkGetDeviceQueue( _vk->dev, _vk->queue_family, 0, &_vk->queue );
}
void _gfx_vk_destroy_logical_device( void ) {
  vkDeviceWaitIdle( _vk->dev );
  vkDestroyDevice( _vk->dev, NULL );
}

void _gfx_vk_create_swapchain( const _gfx_platform_environment_t *e ) {
  VkSurfaceCapabilitiesKHR caps;
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR( _vk->phys_dev, _vk->surface,
                                             &caps );

  _vk->sc_format = VK_FORMAT_B8G8R8A8_UNORM;
  _vk->sc_extent = ( caps.currentExtent.width == UINT32_MAX )
                     ? ( VkExtent2D ){ e->width, e->height }
                     : caps.currentExtent;

  uint32_t img_count = caps.minImageCount + 1;
  if ( caps.maxImageCount && img_count > caps.maxImageCount )
    img_count = caps.maxImageCount;

  VkSwapchainCreateInfoKHR sci = {
    .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
    .surface = _vk->surface,
    .minImageCount = img_count,
    .imageFormat = _vk->sc_format,
    .imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
    .imageExtent = _vk->sc_extent,
    .imageArrayLayers = 1,
    .imageUsage =
      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
    .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
    .preTransform = caps.currentTransform,
    .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
    .presentMode = VK_PRESENT_MODE_FIFO_KHR,
    .clipped = VK_TRUE,
  };
  VK_CHECK( vkCreateSwapchainKHR( _vk->dev, &sci, NULL, &_vk->swapchain ) );

  vkGetSwapchainImagesKHR( _vk->dev, _vk->swapchain, &_vk->sc_count, NULL );
  _vk->sc_images = malloc( _vk->sc_count * sizeof( VkImage ) );
  _vk->sc_views = malloc( _vk->sc_count * sizeof( VkImageView ) );
  vkGetSwapchainImagesKHR( _vk->dev, _vk->swapchain, &_vk->sc_count,
                           _vk->sc_images );

  for ( uint32_t i = 0; i < _vk->sc_count; i++ ) {
    VkImageViewCreateInfo vi = {
      .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
      .image = _vk->sc_images[i],
      .viewType = VK_IMAGE_VIEW_TYPE_2D,
      .format = _vk->sc_format,
      .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    VK_CHECK( vkCreateImageView( _vk->dev, &vi, NULL, &_vk->sc_views[i] ) );
  }

  _vk->image_avail_semas = malloc( sizeof( VkSemaphore ) * _vk->sc_count );
  _vk->render_done_semas = malloc( sizeof( VkSemaphore ) * _vk->sc_count );

  VkSemaphoreCreateInfo si = { .sType =
                                 VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
  for ( uint32_t i = 0; i < _vk->sc_count; i++ ) {
    vkCreateSemaphore( _vk->dev, &si, NULL, &_vk->image_avail_semas[i] );
    vkCreateSemaphore( _vk->dev, &si, NULL, &_vk->render_done_semas[i] );
  }
}
void _gfx_vk_destroy_swapchain( void ) {
  vkDeviceWaitIdle( _vk->dev );
  for ( uint32_t i = 0; i < _vk->sc_count; i++ ) {
    vkDestroySemaphore( _vk->dev, _vk->render_done_semas[i], NULL );
    vkDestroySemaphore( _vk->dev, _vk->image_avail_semas[i], NULL );
  }
  for ( uint32_t i = 0; i < _vk->sc_count; i++ )
    vkDestroyImageView( _vk->dev, _vk->sc_views[i], NULL );
  vkDestroySwapchainKHR( _vk->dev, _vk->swapchain, NULL );
  GFX_FREE( _vk->sc_images );
  GFX_FREE( _vk->sc_views );
}

void _gfx_vk_recreate_swapchain( void ) {
  vkDeviceWaitIdle( _vk->dev );

  // Handle minimization, wait until window has size again
  _vk->e->suspend_while_minimized();

  _gfx_vk_destroy_swapchain();
  _gfx_vk_create_swapchain( _vk->e );
}

void _gfx_vk_create_per_frame_resoures( void ) {
  for ( int i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ ) {
    VkCommandPoolCreateInfo pi = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
      .queueFamilyIndex = _vk->queue_family,
    };
    VK_CHECK(
      vkCreateCommandPool( _vk->dev, &pi, NULL, &_vk->frames[i].cmd_pool ) );

    VkCommandBufferAllocateInfo ai = {
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = _vk->frames[i].cmd_pool,
      .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandBufferCount = 1,
    };
    VK_CHECK( vkAllocateCommandBuffers( _vk->dev, &ai, &_vk->frames[i].cmd ) );

    VkFenceCreateInfo fi = {
      .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
      .flags = VK_FENCE_CREATE_SIGNALED_BIT,
    };
    VK_CHECK( vkCreateFence( _vk->dev, &fi, NULL, &_vk->frames[i].in_flight ) );

    /* Per-frame bump allocator — HOST_VISIBLE | HOST_COHERENT for
     * direct CPU writes (analogous to Aaltonen's "gpuMalloc with
     * CPU-mapped memory")                                             */
    _gfx_vk_create_vk_buffer(
      BUMP_SIZE,
      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
      &_vk->frames[i].bump_buf, &_vk->frames[i].bump_mem, NULL );

    uint8_t *cpu_ptr;
    VK_CHECK( vkMapMemory( _vk->dev, _vk->frames[i].bump_mem, 0, BUMP_SIZE, 0,
                           (void **)&cpu_ptr ) );

    VkBufferDeviceAddressInfo bda = {
      .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
      .buffer = _vk->frames[i].bump_buf,
    };
    VkDeviceAddress gpu_addr = vkGetBufferDeviceAddress( _vk->dev, &bda );

    _vk->frames[i].bump = ( gfx_bump_allocator_t ){
      .cpu_base_ptr = cpu_ptr,
      .gpu_base_addr = gpu_addr,
      .offset = 0,
      .capacity = BUMP_SIZE,
    };
    // _GFX_LOG_DEBUG( "[no-api] Frame %d bump GPU base = 0x%016llx\n", i,
    //                 (unsigned long long)gpu_addr );
  }
}
void _gfx_vk_destroy_per_frame_resoures( void ) {
  vkDeviceWaitIdle( _vk->dev );
  for ( int i = 0; i < GFX_MAX_FRAMES_IN_FLIGHT; i++ ) {
    vkUnmapMemory( _vk->dev, _vk->frames[i].bump_mem );
    vkDestroyBuffer( _vk->dev, _vk->frames[i].bump_buf, NULL );
    vkFreeMemory( _vk->dev, _vk->frames[i].bump_mem, NULL );
    vkDestroyFence( _vk->dev, _vk->frames[i].in_flight, NULL );
    vkDestroyCommandPool( _vk->dev, _vk->frames[i].cmd_pool, NULL );
  }
}

void _gfx_vk_create_bindless_descriptors( void ) {
  _gfx_heap_init( &_vk->sampler_idx_heap, MAX_BINDLESS_SAMP );
  _gfx_heap_init( &_vk->texture_idx_heap, MAX_BINDLESS_TEX );

  /* Descriptor pool allocating capacity for both samplers and textures */
  VkDescriptorPoolSize pool_sizes[2] = {
    { VK_DESCRIPTOR_TYPE_SAMPLER, MAX_BINDLESS_SAMP },
    { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, MAX_BINDLESS_TEX },
  };
  VkDescriptorPoolCreateInfo pi = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
    .flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
    .maxSets = 1,
    .poolSizeCount = 2,
    .pPoolSizes = pool_sizes,
  };
  VK_CHECK( vkCreateDescriptorPool( _vk->dev, &pi, NULL, &_vk->desc_pool ) );

  /*
   * Layout:
   * set 0, binding 0 = sampler   samplers[] (Fixed capacity)
   * set 0, binding 1 = texture2D textures[] (Variable unbounded capacity)
   */
  VkDescriptorBindingFlags bind_flags[2] = {
    VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
      VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT,
    /* Variable count can only be applied to the HIGHEST numbered binding */
    VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
      VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
      VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT };

  VkDescriptorSetLayoutBindingFlagsCreateInfo bflags = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
    .bindingCount = 2,
    .pBindingFlags = bind_flags,
  };
  VkDescriptorSetLayoutBinding bindings[2] = {
    { 0, VK_DESCRIPTOR_TYPE_SAMPLER, MAX_BINDLESS_SAMP,
      VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
    { 1, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, MAX_BINDLESS_TEX,
      VK_SHADER_STAGE_FRAGMENT_BIT, NULL },
  };
  VkDescriptorSetLayoutCreateInfo li = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
    .pNext = &bflags,
    .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
    .bindingCount = 2,
    .pBindings = bindings,
  };
  VK_CHECK(
    vkCreateDescriptorSetLayout( _vk->dev, &li, NULL, &_vk->desc_layout ) );

  /* Allocate the single descriptor set (variable size applies to binding 1) */
  uint32_t var_count = MAX_BINDLESS_TEX; /* Applies to binding 1 */
  VkDescriptorSetVariableDescriptorCountAllocateInfo var_info = {
    .sType =
      VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO,
    .descriptorSetCount = 1,
    .pDescriptorCounts = &var_count,
  };
  VkDescriptorSetAllocateInfo ai = {
    .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
    .pNext = &var_info,
    .descriptorPool = _vk->desc_pool,
    .descriptorSetCount = 1,
    .pSetLayouts = &_vk->desc_layout,
  };
  VK_CHECK( vkAllocateDescriptorSets( _vk->dev, &ai, &_vk->desc_set ) );
}
void _gfx_vk_destroy_bindless_descriptors( void ) {
  vkDeviceWaitIdle( _vk->dev );
  vkDestroyDescriptorPool( _vk->dev, _vk->desc_pool, NULL );
  vkDestroyDescriptorSetLayout( _vk->dev, _vk->desc_layout, NULL );

  _gfx_heap_destroy( &_vk->sampler_idx_heap );
  _gfx_heap_destroy( &_vk->texture_idx_heap );
}

void _gfx_vk_rendering_begin_frame( void ) {
  int fi = _vk->frame_idx;
  VkFence fence = _vk->frames[fi].in_flight;

  vkWaitForFences( _vk->dev, 1, &fence, VK_TRUE, UINT64_MAX );
  vkResetFences( _vk->dev, 1, &fence );

  VkResult result = { 0 };
  result = vkAcquireNextImageKHR(
    _vk->dev, _vk->swapchain, UINT64_MAX,
    _vk->image_avail_semas[fi], // Use current frame's wait
    VK_NULL_HANDLE, &_vk->sc_img_idx );

  if ( result == VK_ERROR_OUT_OF_DATE_KHR ) {
    _GFX_LOG_WARN( "Swapchain out of date" );
    _gfx_vk_recreate_swapchain();
    _vk->skip_frame = true;
    return;
  } else if ( result == VK_SUBOPTIMAL_KHR ) {
    // We can still render, recreate after rendering
  }

  VkCommandBuffer cb = _vk->frames[fi].cmd;
  vkResetCommandBuffer( cb, 0 );

  VkCommandBufferBeginInfo bi = {
    .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
    .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
  };
  vkBeginCommandBuffer( cb, &bi );

  // Transition UNDEFINED -> PRESENT_SRC_KHR with a clear
  // so end_frame can always present, even with no passes
  VkImage sc_img = _vk->sc_images[_vk->sc_img_idx];

  VkClearColorValue clear = { { 0.0f, 0.0f, 0.0f, 1.0f } };
  VkImageSubresourceRange range = {
    .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
    .levelCount = 1,
    .layerCount = 1,
  };

  // UNDEFINED -> TRANSFER_DST
  VkImageMemoryBarrier2 to_clear = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
    .srcStageMask = VK_PIPELINE_STAGE_2_NONE,
    .srcAccessMask = 0,
    .dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
    .dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
    .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    .image = sc_img,
    .subresourceRange = range,
  };
  VkDependencyInfo dep = {
    .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
    .imageMemoryBarrierCount = 1,
    .pImageMemoryBarriers = &to_clear,
  };
  vkCmdPipelineBarrier2( cb, &dep );

  vkCmdClearColorImage( cb, sc_img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                        &clear, 1, &range );

  // TRANSFER_DST -> PRESENT_SRC
  VkImageMemoryBarrier2 to_present = {
    .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
    .srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
    .srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
    .dstStageMask = VK_PIPELINE_STAGE_2_NONE,
    .dstAccessMask = 0,
    .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
    .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
    .image = sc_img,
    .subresourceRange = range,
  };
  dep.pImageMemoryBarriers = &to_present;
  vkCmdPipelineBarrier2( cb, &dep );
}
void _gfx_vk_rendering_end_frame( void ) {
  uint32_t fi = _vk->frame_idx;
  VkFence fence = _vk->frames[fi].in_flight;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  vkEndCommandBuffer( cb );

  if ( _vk->skip_frame ) {
    _vk->skip_frame = false;
    return;
  }

  /* Submit */
  VkPipelineStageFlags wait_stage =
    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo si = {
    .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
    .waitSemaphoreCount = 1,
    .pWaitSemaphores = &_vk->image_avail_semas[fi],
    .pWaitDstStageMask = &wait_stage,
    .commandBufferCount = 1,
    .pCommandBuffers = &cb,
    .signalSemaphoreCount = 1,
    .pSignalSemaphores =
      &_vk->render_done_semas[_vk->sc_img_idx], // Signal specifically for this
                                                // image
  };

  VK_CHECK( vkQueueSubmit( _vk->queue, 1, &si, fence ) );

  VkPresentInfoKHR pi = {
    .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
    .waitSemaphoreCount = 1,
    .pWaitSemaphores = &_vk->render_done_semas[_vk->sc_img_idx],
    .swapchainCount = 1,
    .pSwapchains = &_vk->swapchain,
    .pImageIndices = &_vk->sc_img_idx,
  };
  VkResult present_result = vkQueuePresentKHR( _vk->queue, &pi );
  if ( present_result == VK_ERROR_OUT_OF_DATE_KHR ||
       present_result == VK_SUBOPTIMAL_KHR ) {
    _gfx_vk_recreate_swapchain();
  } else {
    VK_CHECK( present_result );
  }

  _vk->frame_idx = ( fi + 1 ) % GFX_MAX_FRAMES_IN_FLIGHT;
  _vk->total_frames++;
}

void _gfx_vk_begin_offscreen_render( const gfx_offscreen_render *r ) {
  int fi = _vk->frame_idx;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  uint32_t num_valid_color_attachments = 0;
  for ( uint32_t i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++ ) {
    if ( r->colors[i].view.id != GFX_INVALID_POOL_ID ) {
      num_valid_color_attachments++;
    }
  }

  GFX_ASSERT( num_valid_color_attachments > 0 &&
              "render pass must have valid color attachments" );

  gfx_color_attachment valid_color_attachments[num_valid_color_attachments];
  uint32_t w = 0;
  for ( uint32_t i = 0; i < GFX_MAX_COLOR_ATTACHMENTS; i++ ) {
    if ( r->colors[i].view.id != GFX_INVALID_POOL_ID ) {
      valid_color_attachments[w++] = r->colors[i];
    }
  }

  VkImageMemoryBarrier2 barriers[num_valid_color_attachments];
  memset( barriers, 0, sizeof( barriers ) );

  VkRenderingAttachmentInfo color_attachment_infos[num_valid_color_attachments];
  memset( color_attachment_infos, 0, sizeof( color_attachment_infos ) );

  VkExtent2D render_extents = { 0 };
  for ( uint32_t i = 0; i < num_valid_color_attachments; i++ ) {
    gfx_color_attachment color_attachment = r->colors[i];

    GFX_ASSERT( r->colors[i].view.id != GFX_INVALID_POOL_ID );
    _gfx_view_t *color_view =
      _GFX_POOL_GET( _pools[VIEW_POOL], r->colors[i].view.id, _gfx_view_t );
    GFX_ASSERT( color_view );
    VkImageView vk_color_view = color_view->vk_view;

    GFX_ASSERT( color_view->image_ref.id != GFX_INVALID_POOL_ID );
    _gfx_image_t *color_image = _GFX_POOL_GET(
      _pools[IMAGE_POOL], color_view->image_ref.id, _gfx_image_t );
    GFX_ASSERT( color_image );
    VkImage vk_color_image = color_image->vk_image;

    // Pick the extents from the first image
    if ( i == 0 ) {
      render_extents =
        ( VkExtent2D ){ .width = color_image->vk_extent.width,
                        .height = color_image->vk_extent.height };
    }

    // Barrier
    barriers[i].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    barriers[i].srcStageMask = VK_PIPELINE_STAGE_2_NONE;
    barriers[i].srcAccessMask = 0;
    barriers[i].dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    barriers[i].dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    barriers[i].oldLayout = color_image->vk_layout;
    barriers[i].newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barriers[i].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[i].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barriers[i].image = vk_color_image;
    barriers[i].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barriers[i].subresourceRange.levelCount = 1;
    barriers[i].subresourceRange.layerCount = 1;

    // Attachment infos
    color_attachment_infos[i].sType =
      VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    color_attachment_infos[i].imageView = vk_color_view;
    color_attachment_infos[i].imageLayout =
      VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color_attachment_infos[i].loadOp =
      _gfx_vk_load_op( color_attachment.load_action );
    color_attachment_infos[i].storeOp =
      _gfx_vk_store_op( color_attachment.store_action );
    color_attachment_infos[i].clearValue.color.float32[0] =
      color_attachment.clear_color.x;
    color_attachment_infos[i].clearValue.color.float32[1] =
      color_attachment.clear_color.y;
    color_attachment_infos[i].clearValue.color.float32[2] =
      color_attachment.clear_color.z;
    color_attachment_infos[i].clearValue.color.float32[3] =
      color_attachment.clear_color.w;

    _vk->offscreen_render.colors[i] = color_attachment;
  }
  _vk->offscreen_render.num_color_attachments = num_valid_color_attachments;

  VkDependencyInfo dep = { 0 };

  dep.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
  dep.imageMemoryBarrierCount = num_valid_color_attachments;
  dep.pImageMemoryBarriers = barriers;
  vkCmdPipelineBarrier2( cb, &dep );

  VkRenderingInfo rendering = { 0 };
  rendering.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
  rendering.renderArea.extent = render_extents;
  // extent
  rendering.layerCount = 1;
  rendering.colorAttachmentCount = num_valid_color_attachments;
  rendering.pColorAttachments = color_attachment_infos;
  vkCmdBeginRendering( cb, &rendering );

  // Set dynamic viewport and scissor
  VkViewport viewport = { 0 };
  viewport.x = 0.0f;
  viewport.y = 0.0f;
  viewport.width = (float)rendering.renderArea.extent.width;
  viewport.height = (float)rendering.renderArea.extent.height;
  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;
  vkCmdSetViewport( cb, 0, 1, &viewport );

  VkRect2D scissor = {
    .offset = { 0, 0 },
    .extent = rendering.renderArea.extent,
  };
  vkCmdSetScissor( cb, 0, 1, &scissor );
}
void _gfx_vk_end_offscreen_render( void ) {
  int fi = _vk->frame_idx;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  // End rendering
  vkCmdEndRendering( cb );

  const uint32_t num_color_attachments =
    _vk->offscreen_render.num_color_attachments;

  VkImageMemoryBarrier2 to_present[num_color_attachments];
  memset( to_present, 0, sizeof( to_present ) );

  for ( uint32_t i = 0; i < num_color_attachments; i++ ) {
    gfx_color_attachment color_attachment = _vk->offscreen_render.colors[i];

    _gfx_view_t *color_view =
      _GFX_POOL_GET( _pools[VIEW_POOL], color_attachment.view.id, _gfx_view_t );
    GFX_ASSERT( color_view );
    _gfx_image_t *color_image = _GFX_POOL_GET(
      _pools[IMAGE_POOL], color_view->image_ref.id, _gfx_image_t );
    GFX_ASSERT( color_image );
    VkImage vk_color_image = color_image->vk_image;

    to_present[i].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    to_present[i].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_present[i].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

    // TODO: Figure out better masks,
    // For example, can the user write the same images in two subsequent
    // passes?

    to_present[i].srcStageMask =
      VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    to_present[i].srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    to_present[i].dstStageMask =
      VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT; // or ALL_GRAPHICS
    to_present[i].dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    to_present[i].oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    to_present[i].newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    to_present[i].image = vk_color_image;
    to_present[i].subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    to_present[i].subresourceRange.levelCount = 1;
    to_present[i].subresourceRange.layerCount = 1;
  }

  VkDependencyInfo dep = { 0 };
  dep.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
  dep.imageMemoryBarrierCount = num_color_attachments;
  dep.pImageMemoryBarriers = to_present;
  vkCmdPipelineBarrier2( cb, &dep );

  memset( _vk->offscreen_render.colors, 0,
          sizeof( _vk->offscreen_render.colors ) );
  _vk->offscreen_render.num_color_attachments = 0;
}

void _gfx_vk_begin_swapchain_render( const gfx_swapchain_render *r ) {

  // ASUMMING SWAPCHAIN VIEW ALWAYS FOR NOW
  int fi = _vk->frame_idx;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  VkImageMemoryBarrier2 to_color = { 0 };
  to_color.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
  to_color.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
  to_color.srcAccessMask = 0;
  to_color.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  to_color.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
  to_color.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  to_color.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  to_color.image = _vk->sc_images[_vk->sc_img_idx];
  to_color.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  to_color.subresourceRange.levelCount = 1;
  to_color.subresourceRange.layerCount = 1;

  VkDependencyInfo dep = {
    .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
    .imageMemoryBarrierCount = 1,
    .pImageMemoryBarriers = &to_color,
  };

  vkCmdPipelineBarrier2( cb, &dep );

  VkRenderingAttachmentInfo ca = { 0 };
  ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
  ca.imageView = _vk->sc_views[_vk->sc_img_idx];
  ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  ca.loadOp = _gfx_vk_load_op( r->load_action );
  ca.storeOp = _gfx_vk_store_op( r->store_action );
  ca.clearValue.color.float32[0] = r->clear_color.x;
  ca.clearValue.color.float32[1] = r->clear_color.y;
  ca.clearValue.color.float32[2] = r->clear_color.z;
  ca.clearValue.color.float32[3] = r->clear_color.w;

  VkRenderingInfo ri = { 0 };
  ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
  ri.renderArea.extent = _vk->sc_extent;
  ri.layerCount = 1;
  ri.colorAttachmentCount = 1;
  ri.pColorAttachments = &ca;

  vkCmdBeginRendering( cb, &ri );

  VkViewport viewport = { 0 };
  viewport.x = 0.0f;
  viewport.y = 0.0f;
  viewport.width = (float)ri.renderArea.extent.width;
  viewport.height = (float)ri.renderArea.extent.height;
  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;
  vkCmdSetViewport( cb, 0, 1, &viewport );

  VkRect2D scissor = {
    .offset = { 0, 0 },
    .extent = ri.renderArea.extent,
  };
  vkCmdSetScissor( cb, 0, 1, &scissor );
}
void _gfx_vk_end_swapchain_render( void ) {
  // ASUMMING SWAPCHAIN VIEW ALWAYS FOR NOW

  int fi = _vk->frame_idx;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  vkCmdEndRendering( cb );

  // Transition swapchain image: COLOR_ATTACHMENT_OPTIMAL -> PRESENT_SRC_KHR
  VkImageMemoryBarrier2 to_present = { 0 };
  to_present.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
  to_present.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
  to_present.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
  to_present.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
  to_present.dstAccessMask = 0;
  to_present.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  to_present.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  to_present.image = _vk->sc_images[_vk->sc_img_idx];
  to_present.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  to_present.subresourceRange.levelCount = 1;
  to_present.subresourceRange.layerCount = 1;

  VkDependencyInfo dep = { 0 };
  dep.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
  dep.imageMemoryBarrierCount = 1;
  dep.pImageMemoryBarriers = &to_present;
  vkCmdPipelineBarrier2( cb, &dep );
}

void _gfx_vk_begin_compute( void ) {
  /*
   * No attachments → nothing to transition or begin.
   * A global memory barrier is inserted here so that any preceding
   * write (colour-attachment write, transfer, etc.) is visible to the
   * compute shader that is about to run.
   */
  int fi = _vk->frame_idx;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  VkMemoryBarrier2 mb = {
    .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
    .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
    .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
    .dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
    .dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT,
  };
  VkDependencyInfo dep = {
    .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
    .memoryBarrierCount = 1,
    .pMemoryBarriers = &mb,
  };
  vkCmdPipelineBarrier2( cb, &dep );
}

void _gfx_vk_end_compute( void ) {
  /*
   * Barrier so that compute writes are visible to everything that comes
   * after — the next graphics pass reading a storage image/buffer, a
   * transfer, etc.
   */
  int fi = _vk->frame_idx;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  VkMemoryBarrier2 mb = {
    .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
    .srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
    .srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT,
    .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
    .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
  };
  VkDependencyInfo dep = {
    .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
    .memoryBarrierCount = 1,
    .pMemoryBarriers = &mb,
  };
  vkCmdPipelineBarrier2( cb, &dep );
}

void _gfx_vk_dispatch( const gfx_dispatch_desc *desc ) {
  GFX_ASSERT( desc );
  GFX_ASSERT( desc->pipeline.id != GFX_INVALID_POOL_ID &&
              "valid pipeline must be set before dispatching" );
  GFX_ASSERT( desc->group_count_x > 0 );
  GFX_ASSERT( desc->group_count_y > 0 );
  GFX_ASSERT( desc->group_count_z > 0 );

  int fi = _vk->frame_idx;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  _gfx_pipeline_t *p =
    _GFX_POOL_GET( _pools[PIPELINE_POOL], desc->pipeline.id, _gfx_pipeline_t );
  GFX_ASSERT( p );
  GFX_ASSERT( p->is_compute &&
              "pipeline passed to dispatch must be a compute pipeline" );

  vkCmdBindPipeline( cb, VK_PIPELINE_BIND_POINT_COMPUTE, p->vk_pipeline );

  /* Same single bindless descriptor set, compute bind point */
  vkCmdBindDescriptorSets( cb, VK_PIPELINE_BIND_POINT_COMPUTE, p->vk_layout, 0,
                           1, &_vk->desc_set, 0, NULL );

  if ( desc->root_addr != 0 ) {
    const VkShaderStageFlags stage_flags =
      _gfx_vk_shader_stage_flags( p->shader->push_constant.stage_flags );
    vkCmdPushConstants( cb, p->vk_layout, stage_flags, 0, sizeof( uint64_t ),
                        &desc->root_addr );
  } else {
    GFX_ASSERT( 0 ); /* root_addr required — mirrors draw behaviour */
  }

  vkCmdDispatch( cb, desc->group_count_x, desc->group_count_y,
                 desc->group_count_z );
}

void _gfx_vk_draw( const gfx_draw_desc *desc ) {
  GFX_ASSERT( desc );
  GFX_ASSERT( desc->pipeline.id != GFX_INVALID_POOL_ID &&
              "valid pipeline must be set before drawing" );

  int fi = _vk->frame_idx;
  VkCommandBuffer cb = _vk->frames[fi].cmd;

  _gfx_pipeline_t *p =
    _GFX_POOL_GET( _pools[PIPELINE_POOL], desc->pipeline.id, _gfx_pipeline_t );
  GFX_ASSERT( p );

  vkCmdBindPipeline( cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p->vk_pipeline );

  /* Bind the ONLY descriptor set: the bindless texture heap */
  vkCmdBindDescriptorSets( cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p->vk_layout, 0,
                           1, &_vk->desc_set, 0, NULL );

  /* Push the single 64-bit root address as the entire push constant */
  if ( desc->root_addr != 0 /* assuming 0 == invalid */ ) {
    const VkShaderStageFlags shader_stage_flags =
      _gfx_vk_shader_stage_flags( p->shader->push_constant.stage_flags );
    vkCmdPushConstants(
      cb, p->vk_layout,
      shader_stage_flags /* stage is reflected from the pipeline shader */, 0,
      sizeof( uint64_t ) /* root_addr is always uint64_t */, &desc->root_addr );
  } else {
    GFX_ASSERT( 0 ); /* TODO: REMOVE THIS DEBUG ASSERT */
  }

  vkCmdDraw( cb, desc->num_elements, desc->num_instances, 0, 0 );
}

void _gfx_vk_init_backend( const _gfx_platform_environment_t *e ) {
  _vk = GFX_ALLOC( sizeof( _gfx_vk_state_t ) );
  GFX_ASSERT( _vk );
  *_vk = ( _gfx_vk_state_t ){ 0 };
  _vk->e = e;
  _gfx_vk_create_instance( e );
  _gfx_vk_create_surface( e );
  _gfx_vk_select_physical_device();
  _gfx_vk_create_logical_device();
  _gfx_vk_create_swapchain( e );
  _gfx_vk_create_per_frame_resoures();
  _gfx_vk_create_bindless_descriptors();
}

void _gfx_vk_shut_backend( void ) {
  vkDeviceWaitIdle( _vk->dev );
  _gfx_vk_destroy_bindless_descriptors();
  _gfx_vk_destroy_per_frame_resoures();
  _gfx_vk_destroy_swapchain();
  _gfx_vk_destroy_surface();
  _gfx_vk_destroy_logical_device();
  _gfx_vk_destroy_instance();

  GFX_FREE( _vk );
}

#endif // GFX_VULKAN

#endif // GFX_VULKAN_H_
