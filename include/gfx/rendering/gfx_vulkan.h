#ifndef GFX_VULKAN_H_
#define GFX_VULKAN_H_

#include "rendering/gfx_rendering.h"
#include "gfx_logging.h"
#include <vulkan/vulkan.h>

static bool _GFX_VK_IS_VALID_INSTANCE;
static bool _GFX_VK_IS_VALID_PHYSICAL_DEVICE;
static bool _GFX_VK_IS_VALID_LOGICAL_DEVICE;

// Resource Types

typedef struct
{
  float todo;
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
  VkSurfaceKHR vk_surface;
  VkSwapchainKHR vk_swapchain;
  VkImage *vk_swapchain_images;
  uint32_t num_vk_swapchain_images;
  VkImageView *vk_swapchain_views;
  uint32_t num_vk_swapchain_views;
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
  float todo;
} _gfx_vk_shader_t;
typedef _gfx_vk_shader_t _gfx_shader_t;

// Pipeline Types

typedef struct
{
  float todo;
} _gfx_vk_pipeline_attribute_t;

typedef struct
{
  float todo;
} _gfx_vk_render_pipeline_t;
typedef _gfx_vk_render_pipeline_t _gfx_render_pipeline_t;

typedef struct
{
  float todo;
} _gfx_vk_compute_pipeline_t;
typedef _gfx_vk_compute_pipeline_t _gfx_compute_pipeline_t;

// Vulkan Backend - Vulkan State

typedef struct
{
  VkInstance instance;
  VkPhysicalDevice physical_device;
  VkDevice logical_device;
  uint32_t graphics_queue_family;
  VkQueue graphics_queue;
  VkQueue present_queue;
  char single_queue;
} _gfx_vk_state_t;

static _gfx_vk_state_t *_gfx_vk_state;

// Vulkan Backend - Functions

// Helpers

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
  VkResult result = vkCreateImageView(
    _gfx_vk_state->logical_device, &create_info, NULL, &vk_view );
  GFX_ASSERT( result == VK_SUCCESS );

  view->vk_view = vk_view;

  return view;
}

void _gfx_vk_destroy_view( _gfx_view_t *view )
{
  GFX_UNUSED( view );
  GFX_ASSERT( view );

  // vkDestroyImageView( _gfx_vk_state->physical_device, imageView, nullptr );
}

_gfx_swapchain_t *_gfx_vk_create_swapchain(
  _gfx_swapchain_t *sc, const gfx_swapchain_desc *desc )
{
  GFX_UNUSED( sc );
  GFX_ASSERT( sc );

  // Verify surface support
  VkBool32 physical_surface_supported;
  vkGetPhysicalDeviceSurfaceSupportKHR( _gfx_vk_state->physical_device,
    _gfx_vk_state->graphics_queue_family, desc->vulkan.surface,
    &physical_surface_supported );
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
  vkGetPhysicalDeviceSurfaceCapabilitiesKHR( _gfx_vk_state->physical_device,
    desc->vulkan.surface, &surface_capabilities );

  _GFX_LOG_DEBUG( "fetched caps from surface." );

  char extent_suitable = 1;

  VkExtent2D actual_extent;
  actual_extent.width  = desc->width;
  actual_extent.height = desc->height;
  if ( surface_capabilities.currentExtent.width != desc->width ||
       surface_capabilities.currentExtent.height != desc->height )
  {
    extent_suitable = 0;

    _GFX_LOG_DEBUG(
      "actual extent size doesn't match framebuffers, resizing..." );

    actual_extent.width =
      desc->width > surface_capabilities.maxImageExtent.width
        ? surface_capabilities.maxImageExtent.width
        : desc->width;

    actual_extent.width =
      desc->width < surface_capabilities.minImageExtent.width
        ? surface_capabilities.minImageExtent.width
        : desc->width;

    actual_extent.height =
      desc->height > surface_capabilities.maxImageExtent.height
        ? surface_capabilities.maxImageExtent.height
        : desc->height;

    actual_extent.height =
      desc->height < surface_capabilities.minImageExtent.height
        ? surface_capabilities.minImageExtent.height
        : desc->height;
  }

  // Fetch surface formats
  uint32_t surface_format_count;
  vkGetPhysicalDeviceSurfaceFormatsKHR( _gfx_vk_state->physical_device,
    desc->vulkan.surface, &surface_format_count, NULL );
  VkSurfaceFormatKHR surface_formats[surface_format_count];
  vkGetPhysicalDeviceSurfaceFormatsKHR( _gfx_vk_state->physical_device,
    desc->vulkan.surface, &surface_format_count, surface_formats );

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
  vkGetPhysicalDeviceSurfacePresentModesKHR( _gfx_vk_state->physical_device,
    desc->vulkan.surface, &presentation_mode_count, NULL );
  VkPresentModeKHR presentation_modes[presentation_mode_count];
  vkGetPhysicalDeviceSurfacePresentModesKHR( _gfx_vk_state->physical_device,
    desc->vulkan.surface, &presentation_mode_count, presentation_modes );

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

  create_info.sType         = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  create_info.pNext         = NULL;
  create_info.flags         = 0;
  create_info.surface       = desc->vulkan.surface;
  create_info.minImageCount = surface_capabilities.minImageCount + 1;

  create_info.imageFormat     = image_format;
  create_info.imageColorSpace = image_color_space;

  create_info.imageExtent =
    extent_suitable ? surface_capabilities.currentExtent : actual_extent;
  create_info.imageArrayLayers      = 1;
  create_info.imageUsage            = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  create_info.imageSharingMode      = _gfx_vk_state->single_queue
                                        ? VK_SHARING_MODE_EXCLUSIVE
                                        : VK_SHARING_MODE_CONCURRENT;
  create_info.queueFamilyIndexCount = _gfx_vk_state->single_queue ? 0 : 2;
  uint32_t qf_indices[2]            = { 0, 1 };
  create_info.pQueueFamilyIndices =
    _gfx_vk_state->single_queue ? NULL : qf_indices;
  create_info.preTransform   = surface_capabilities.currentTransform;
  create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  create_info.presentMode = mailbox_mode_supported ? VK_PRESENT_MODE_MAILBOX_KHR
                                                   : VK_PRESENT_MODE_FIFO_KHR;
  create_info.clipped     = VK_TRUE;
  create_info.oldSwapchain = VK_NULL_HANDLE;

  // Swapchain
  VkSwapchainKHR vk_swapchain;
  VkResult result = vkCreateSwapchainKHR(
    _gfx_vk_state->logical_device, &create_info, NULL, &vk_swapchain );
  GFX_ASSERT( result == VK_SUCCESS );

  // Images
  uint32_t num_swapchain_images;
  vkGetSwapchainImagesKHR(
    _gfx_vk_state->logical_device, vk_swapchain, &num_swapchain_images, NULL );
  GFX_ASSERT( num_swapchain_images > 0 );

  sc->vk_swapchain_images =
    GFX_ALLOC( sizeof( VkImage ) * num_swapchain_images );

  vkGetSwapchainImagesKHR( _gfx_vk_state->logical_device, vk_swapchain,
    &num_swapchain_images, sc->vk_swapchain_images );

  // Views
  sc->vk_swapchain_views =
    GFX_ALLOC( sizeof( VkImageView ) * num_swapchain_images );
  for ( uint32_t i = 0; i < num_swapchain_images; i++ )
  {
    VkImageViewCreateInfo create_info = { 0 };
    create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    create_info.image = sc->vk_swapchain_images[i];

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

    VkResult result = vkCreateImageView( _gfx_vk_state->logical_device,
      &create_info, NULL, &sc->vk_swapchain_views[i] );
    GFX_ASSERT( result == VK_SUCCESS );
  }

  sc->vk_surface              = desc->vulkan.surface;
  sc->vk_swapchain            = vk_swapchain;
  sc->num_vk_swapchain_images = num_swapchain_images;
  sc->num_vk_swapchain_views  = num_swapchain_images;

  _GFX_LOG_DEBUG( "Swapchain created!" );

  return sc;
}

void _gfx_vk_destroy_swapchain( _gfx_swapchain_t *sc )
{
  GFX_UNUSED( sc );
  GFX_ASSERT( sc );

  vkDestroySurfaceKHR( _gfx_vk_state->instance, sc->vk_surface, NULL );

  GFX_ASSERT( sc->num_vk_swapchain_views );
  for ( uint32_t i = 0; i < sc->num_vk_swapchain_views; i++ )
  {
    GFX_ASSERT( sc->vk_swapchain_views[i] );
    vkDestroyImageView(
      _gfx_vk_state->logical_device, sc->vk_swapchain_views[i], NULL );
  }
}

gfx_view _gfx_vk_swapchain_acquire( const _gfx_swapchain_t *sc )
{
  GFX_UNUSED( sc );
  GFX_ASSERT( sc );

  return (gfx_view){ 0 };
}

// Backend Management

void _gfx_vk_create_instance(
  uint32_t inst_ext_count, const char **pp_inst_ext_names )
{
  GFX_ASSERT( inst_ext_count > 0 );
  GFX_ASSERT( pp_inst_ext_names );

  // Optional app info
  VkApplicationInfo app_info  = { 0 };
  app_info.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app_info.pApplicationName   = "My App"; // or NULL, but set it explicitly
  app_info.applicationVersion = VK_MAKE_VERSION( 1, 0, 0 );
  app_info.pEngineName        = "No Engine";
  app_info.engineVersion      = VK_MAKE_VERSION( 1, 0, 0 );
  app_info.apiVersion         = VK_API_VERSION_1_0;
  app_info.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  // app_info.pApplicationName   = title;
  app_info.applicationVersion = VK_MAKE_VERSION( 1, 0, 0 );
  app_info.pEngineName        = "No Engine";
  app_info.engineVersion      = VK_MAKE_VERSION( 1, 0, 0 );
  app_info.apiVersion         = VK_API_VERSION_1_0;

  // Tells the tulkan driver which extensions and validation layers to use
  // (not optional)
  VkInstanceCreateInfo create_info    = { 0 };
  create_info.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  create_info.pApplicationInfo        = &app_info;
  create_info.enabledExtensionCount   = inst_ext_count;
  create_info.ppEnabledExtensionNames = pp_inst_ext_names;
  create_info.enabledLayerCount       = 0;
  create_info.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  create_info.pApplicationInfo        = &app_info;
  create_info.enabledLayerCount = 0; // Validation layers are disabled for now

#ifdef GFX_DEBUG
  _GFX_LOG_DEBUG( "ext count: %u", inst_ext_count );
  for ( uint32_t i = 0; i < inst_ext_count; i++ )
  {
    _GFX_LOG_DEBUG( "ext[%u] = %s", i, pp_inst_ext_names[i] );
  }

  // TEMPORARY: disable overlay layers to test if they're filtering present
  // modes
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
  case VK_ERROR_EXTENSION_NOT_PRESENT:
    // A requested extension isn't supported
    GFX_ASSERT( 0 );
  case VK_ERROR_LAYER_NOT_PRESENT:
    // A requested validation layer isn't available
    GFX_ASSERT( 0 );
  default:
    GFX_ASSERT( 0 );
  }

  _gfx_vk_state->instance = instance;

  _GFX_VK_IS_VALID_INSTANCE = true;
}

void _gfx_vk_select_physical_device()
{
  GFX_ASSERT( _GFX_VK_IS_VALID_INSTANCE );

  uint32_t physical_device_count = 0;
  VkResult r0                    = vkEnumeratePhysicalDevices(
    _gfx_vk_state->instance, &physical_device_count, NULL );
  GFX_ASSERT( r0 != VK_ERROR_OUT_OF_HOST_MEMORY );

  VkPhysicalDevice physical_devices[physical_device_count];

  VkResult r1 = vkEnumeratePhysicalDevices(
    _gfx_vk_state->instance, &physical_device_count, physical_devices );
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

  _gfx_vk_state->physical_device = physical_devices[phy_devi_best_index];

  _GFX_VK_IS_VALID_PHYSICAL_DEVICE = true;
}

void _gfx_vk_create_logical_device( void )
{
  GFX_ASSERT( _GFX_VK_IS_VALID_INSTANCE );
  GFX_ASSERT( _GFX_VK_IS_VALID_PHYSICAL_DEVICE );

  // -- Query queue families --
  uint32_t qf_prop_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(
    _gfx_vk_state->physical_device, &qf_prop_count, NULL );
  GFX_ASSERT( qf_prop_count > 0 );

  VkQueueFamilyProperties qf_props[qf_prop_count];
  vkGetPhysicalDeviceQueueFamilyProperties(
    _gfx_vk_state->physical_device, &qf_prop_count, qf_props );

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

  // -- Device extensions. String literals have static storage duration,
  //    so no lifetime dance needed. --
  static const char *const dev_exts[] = {
    "VK_KHR_swapchain",
  };
  const uint32_t dev_ext_count =
    (uint32_t)( sizeof( dev_exts ) / sizeof( dev_exts[0] ) );

  // -- Enable all supported device features (simple default; revisit later). --
  VkPhysicalDeviceFeatures phy_devi_feat;
  vkGetPhysicalDeviceFeatures( _gfx_vk_state->physical_device, &phy_devi_feat );

  VkDeviceCreateInfo dev_cre_info;
  dev_cre_info.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  dev_cre_info.pNext                   = NULL;
  dev_cre_info.flags                   = 0;
  dev_cre_info.queueCreateInfoCount    = qf_prop_count;
  dev_cre_info.pQueueCreateInfos       = dev_q_cre_infos;
  dev_cre_info.enabledLayerCount       = 0;
  dev_cre_info.ppEnabledLayerNames     = NULL;
  dev_cre_info.enabledExtensionCount   = dev_ext_count;
  dev_cre_info.ppEnabledExtensionNames = dev_exts;
  dev_cre_info.pEnabledFeatures        = &phy_devi_feat;

  VkDevice dev = VK_NULL_HANDLE;
  VkResult result =
    vkCreateDevice( _gfx_vk_state->physical_device, &dev_cre_info, NULL, &dev );

  if ( result != VK_SUCCESS )
  {
    _GFX_LOG_ERR( "vkCreateDevice failed with VkResult=%d", (int)result );

    _gfx_vk_state->logical_device = VK_NULL_HANDLE;
    return;
  }

  _gfx_vk_state->logical_device = dev;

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

  _gfx_vk_state->graphics_queue_family = qf_best_index;

  // -- Fetch graphics and present queue handles.
  //    NOTE: We're assuming graphics family == present family here.
  //    Proper present support requires a VkSurfaceKHR — add that check
  //    once the surface is created. --
  vkGetDeviceQueue( dev, qf_best_index, 0, &_gfx_vk_state->graphics_queue );

  char single_queue = 1;
  if ( qf_props[qf_best_index].queueCount < 2 )
  {
    _gfx_vk_state->present_queue = _gfx_vk_state->graphics_queue;

    _GFX_LOG_DEBUG( "using single queue for graphics+present." );
  }
  else
  {
    single_queue = 0;
    vkGetDeviceQueue( dev, qf_best_index, 1, &_gfx_vk_state->present_queue );

    _GFX_LOG_DEBUG( "using separate queues for graphics and present." );
  }
  _gfx_vk_state->single_queue = single_queue;

  _GFX_VK_IS_VALID_LOGICAL_DEVICE = true;
}

void _gfx_vk_init_backend( const gfx_render_environment_desc *desc )
{
  GFX_UNUSED( desc );
  GFX_ASSERT( desc );

  _gfx_vk_state = GFX_ALLOC( sizeof( _gfx_vk_state_t ) );
  GFX_ASSERT( _gfx_vk_state );

  _gfx_vk_create_instance(
    desc->backend.vulkan.required_instance_extension_count,
    desc->backend.vulkan.required_instance_extensions );
  _gfx_vk_select_physical_device();
  _gfx_vk_create_logical_device();
}

void _gfx_vk_shut_backend( void )
{
  GFX_ASSERT( _gfx_vk_state );

  vkDestroyInstance( _gfx_vk_state->instance, NULL );

  GFX_FREE( _gfx_vk_state );

  _GFX_VK_IS_VALID_INSTANCE        = false;
  _GFX_VK_IS_VALID_PHYSICAL_DEVICE = false;
  _GFX_VK_IS_VALID_LOGICAL_DEVICE  = false;
}

#endif // GFX_VULKAN_H_
