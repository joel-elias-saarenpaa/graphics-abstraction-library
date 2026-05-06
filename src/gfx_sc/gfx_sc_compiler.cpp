#include "gfx_sc/gfx_sc_compiler.h"

#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
// #include <glslang/SPIRV/GlslangToSpv.h>
// #include <SPIRV/GlslangToSpv.h>
#include <glslang/SPIRV/GlslangToSpv.h>
// #include <spirv_cross.hpp>
// #include <spirv_glsl.hpp>
#include <spirv_cross/spirv_cross.hpp>
#include <spirv_cross/spirv_glsl.hpp>

#include <algorithm>
#include <sstream>

static bool g_glslang_initialized = false;

void ensure_glslang_initialized() {
  if ( !g_glslang_initialized ) {
    glslang::InitializeProcess();
    g_glslang_initialized = true;
  }
}

static EShLanguage shader_stage_to_esh( _gfx_shader_stage stage ) {
  switch ( stage ) {
  case _gfx_shader_stage::Vertex:
    return EShLangVertex;
  case _gfx_shader_stage::Fragment:
    return EShLangFragment;
  case _gfx_shader_stage::Compute:
    return EShLangCompute;
  default:
    return EShLangVertex;
  }
}

// static const char *shader_stage_to_string( _gfx_shader_stage stage )
// {
//   switch ( stage )
//   {
//   case _gfx_shader_stage::Vertex:
//     return "vertex";
//   case _gfx_shader_stage::Fragment:
//     return "fragment";
//   case _gfx_shader_stage::Compute:
//     return "compute";
//   default:
//     return "unknown";
//   }
// }

// // Extract vertex attributes from SPIR-V reflection (simplified)
// // In a real implementation, you'd use SPIRV-Cross's reflection API
// static std::vector<VertexAttrInfo> extract_vertex_attrs(
//   const glslang::TProgram &program )
// {
//   (void)program;
//   std::vector<VertexAttrInfo> attrs;
//
//   // This is a simplified stub. A real implementation would use
//   // SPIRV-Cross's reflection API to extract attribute info from SPIR-V
//   // For now, return empty — we'll enhance this later
//
//   return attrs;
// }

// Compile a single shader block to SPIR-V
static bool compile_block_to_spirv( const _gfx_shader_block &block,
                                    std::vector<uint32_t> &spirv_out,
                                    std::string &error_log ) {
  ensure_glslang_initialized();

  EShLanguage stage = shader_stage_to_esh( block.stage );
  glslang::TShader shader( stage );

  const char *src_cstr = block.source.c_str();
  shader.setStrings( &src_cstr, 1 );

  // Configure for Vulkan SPIR-V output
  shader.setEnvInput( glslang::EShSourceGlsl, stage, glslang::EShClientVulkan,
                      450 );
  shader.setEnvClient( glslang::EShClientVulkan, glslang::EShTargetVulkan_1_3 );
  shader.setEnvTarget( glslang::EShTargetSpv, glslang::EShTargetSpv_1_5 );

  const int default_version = 450;
  const bool forward_compatible = false;
  const EShMessages messages =
    (EShMessages)( EShMsgSpvRules | EShMsgVulkanRules | EShMsgDefault );

  // Parse and validate GLSL
  if ( !shader.parse( GetDefaultResources(), default_version,
                      forward_compatible, messages ) ) {
    error_log = "glslang parse failed:\n";
    error_log += shader.getInfoLog();
    error_log += "\n";
    error_log += shader.getInfoDebugLog();
    return false;
  }

  // Link (required even for single-stage compilation)
  glslang::TProgram program;
  program.addShader( &shader );
  if ( !program.link( messages ) ) {
    error_log = "glslang link failed:\n";
    error_log += program.getInfoLog();
    return false;
  }

  // Emit SPIR-V
  glslang::SpvOptions spv_options;
  spv_options.generateDebugInfo = false;
  spv_options.disableOptimizer = true;
  spv_options.optimizeSize = false;

  // spv_options.generateDebugInfo = true; // Enables OpSource and debug names
  // spv_options.emitNonSemanticShaderDebugInfo =
  //   true; // Required for modern debuggers/tools
  // spv_options.emitNonSemanticShaderDebugSource =
  //   false; // Embeds source code inside SPIR-V
  //
  // spv_options.disableOptimizer = true; // Keep code readable for the debugger
  // spv_options.optimizeSize = false;

  glslang::GlslangToSpv( *program.getIntermediate( stage ), spirv_out,
                         &spv_options );

  return true;
}

static std::string spirtype_to_glsl_type( const spirv_cross::SPIRType &t ) {
  using BT = spirv_cross::SPIRType::BaseType;

  // Scalars
  if ( t.vecsize == 1 && t.columns == 1 ) {
    switch ( t.basetype ) {
    case BT::Float:
      return "float";
    case BT::Int:
      return "int";
    case BT::UInt:
      return "uint";
    case BT::Double:
      return "double";
    case BT::Boolean:
      return "bool";
    default:
      return "unknown";
    }
  }

  // Matrices
  if ( t.columns > 1 ) {
    if ( t.basetype == BT::Float ) {
      if ( t.columns == t.vecsize ) {
        if ( t.columns == 2 )
          return "mat2";
        if ( t.columns == 3 )
          return "mat3";
        if ( t.columns == 4 )
          return "mat4";
      }
      return "mat" + std::to_string( t.columns ) + "x" +
             std::to_string( t.vecsize );
    }
  }

  // Vectors
  const char *prefix = "";
  switch ( t.basetype ) {
  case BT::Float:
    prefix = "vec";
    break;
  case BT::Int:
    prefix = "ivec";
    break;
  case BT::UInt:
    prefix = "uvec";
    break;
  case BT::Double:
    prefix = "dvec";
    break;
  case BT::Boolean:
    prefix = "bvec";
    break;
  default:
    return "unknown";
  }
  return std::string( prefix ) + std::to_string( t.vecsize );
}

static void extract_vertex_attrs_from_resources(
  const spirv_cross::Compiler &compiler,
  const spirv_cross::ShaderResources &resources,
  std::vector<VertexAttrInfo> &out ) {
  for ( const auto &input : resources.stage_inputs ) {
    const spirv_cross::SPIRType &type = compiler.get_type( input.type_id );

    VertexAttrInfo attr;
    attr.name = input.name;
    attr.location =
      compiler.get_decoration( input.id, spv::DecorationLocation );
    attr.glsl_type = spirtype_to_glsl_type( type );

    // Matrix inputs consume `columns` consecutive locations.
    // Emit one entry per column so downstream binding code gets one
    // attribute description per slot.
    if ( type.columns > 1 ) {
      std::string col_type = "vec" + std::to_string( type.vecsize );
      for ( uint32_t c = 0; c < type.columns; ++c ) {
        VertexAttrInfo col;
        col.name = attr.name + "_col" + std::to_string( c );
        col.location = attr.location + (int)c;
        col.glsl_type = col_type;
        out.push_back( col );
      }
    } else {
      out.push_back( attr );
    }
  }

  std::sort( out.begin(), out.end(),
             []( const VertexAttrInfo &a, const VertexAttrInfo &b ) {
               return a.location < b.location;
             } );
}
static uint32_t array_count_from_type( const spirv_cross::SPIRType &type ) {
  // Non-array: type.array is empty
  if ( type.array.empty() )
    return 1;
  // Bindless/unsized arrays have size 0 in SPIR-V — treat as 1 for counting,
  // or flag specially if you want to support bindless.
  uint32_t count = type.array[0];
  return count == 0 ? 1 : count;
}

static void extract_block_members( const spirv_cross::Compiler &compiler,
                                   const spirv_cross::Resource &r,
                                   std::vector<UniformMemberInfo> &out ) {
  const spirv_cross::SPIRType &block_type = compiler.get_type( r.base_type_id );

  const uint32_t member_count = (uint32_t)block_type.member_types.size();
  for ( uint32_t i = 0; i < member_count; i++ ) {
    const spirv_cross::SPIRType &mtype =
      compiler.get_type( block_type.member_types[i] );

    UniformMemberInfo m;
    m.name = compiler.get_member_name( r.base_type_id, i );
    m.glsl_type = spirtype_to_glsl_type( mtype );
    m.offset = compiler.type_struct_member_offset( block_type, i );
    m.size =
      (uint32_t)compiler.get_declared_struct_member_size( block_type, i );

    // Array handling: SPIRType::array holds the dimensions.
    m.array_count =
      mtype.array.empty() ? 1 : ( mtype.array[0] == 0 ? 1 : mtype.array[0] );

    out.push_back( m );
  }
}

static void extract_descriptors( const spirv_cross::Compiler &compiler,
                                 const spirv_cross::ShaderResources &res,
                                 _gfx_shader_stage stage,
                                 std::vector<DescriptorBindingInfo> &out ) {
  const uint32_t stage_bit = 1u << static_cast<uint32_t>( stage );

  auto push = [&]( const spirv_cross::Resource &r, DescriptorKind kind,
                   bool has_block_size ) {
    const spirv_cross::SPIRType &type = compiler.get_type( r.type_id );

    DescriptorBindingInfo d;

    d.name = compiler.get_name( r.base_type_id );
    if ( d.name.empty() ) {
      d.name = r.name;
    }

    d.set = compiler.get_decoration( r.id, spv::DecorationDescriptorSet );
    d.binding = compiler.get_decoration( r.id, spv::DecorationBinding );
    d.count = array_count_from_type( type );
    d.kind = kind;
    d.stage_mask = stage_bit;
    d.block_size = has_block_size ? (uint32_t)compiler.get_declared_struct_size(
                                      compiler.get_type( r.base_type_id ) )
                                  : 0;

    if ( kind == DescriptorKind::UniformBuffer ||
         kind == DescriptorKind::StorageBuffer ) {
      extract_block_members( compiler, r, d.members );
    }

    out.push_back( d );
  };

  for ( const auto &r : res.uniform_buffers )
    push( r, DescriptorKind::UniformBuffer, true );
  for ( const auto &r : res.storage_buffers )
    push( r, DescriptorKind::StorageBuffer, true );
  for ( const auto &r : res.sampled_images )
    push( r, DescriptorKind::SampledImage, false );
  for ( const auto &r : res.separate_images )
    push( r, DescriptorKind::SeparateImage, false );
  for ( const auto &r : res.separate_samplers )
    push( r, DescriptorKind::SeparateSampler, false );
  for ( const auto &r : res.storage_images )
    push( r, DescriptorKind::StorageImage, false );
  for ( const auto &r : res.subpass_inputs )
    push( r, DescriptorKind::InputAttachment, false );
}

static void extract_push_constants( const spirv_cross::Compiler &compiler,
                                    const spirv_cross::ShaderResources &res,
                                    _gfx_shader_stage stage,
                                    PushConstantInfo &out ) {
  if ( res.push_constant_buffers.empty() ) {
    out.size = 0;
    out.stage_mask = 0;
    return;
  }

  // Vulkan allows only one push constant block per stage
  const auto &pc = res.push_constant_buffers[0];
  const spirv_cross::SPIRType &type = compiler.get_type( pc.base_type_id );

  out.size = (uint32_t)compiler.get_declared_struct_size( type );
  out.stage_mask = 1u << static_cast<uint32_t>( stage );
}

CompiledShader compile_shader( const _gfx_parsed_shader &parsed,
                               std::string &error_log ) {
  error_log.clear();
  CompiledShader result;
  result.name = parsed.shader_name;
  result.ctype_map = parsed.ctype_map;

  for ( const auto &block : parsed.blocks ) {
    CompiledStage stage;
    stage.stage = block.stage;

    if ( !compile_block_to_spirv( block, stage.spirv, error_log ) ) {
      return CompiledShader();
    }

    spirv_cross::Compiler compiler( stage.spirv );
    spirv_cross::ShaderResources resources = compiler.get_shader_resources();

    if ( block.stage == _gfx_shader_stage::Vertex ) {
      extract_vertex_attrs_from_resources( compiler, resources,
                                           stage.vertex_attrs );
    }

    extract_descriptors( compiler, resources, block.stage, stage.descriptors );
    extract_push_constants( compiler, resources, block.stage,
                            stage.push_constants );

    // // GLSL 4.6 cross-compilation
    // {
    //   spirv_cross::CompilerGLSL glsl_compiler( stage.spirv );
    //
    //   spirv_cross::CompilerGLSL::Options opts;
    //   opts.version = 460;
    //   opts.es = false;
    //   opts.enable_420pack_extension = true; // binding= layout qualifier
    //   opts.vertex.flip_vert_y = false;
    //   glsl_compiler.set_common_options( opts );
    //
    //   // Remap push constants → a regular UBO at a free binding slot.
    //   // We put it at binding 15 (set 0) — adjust if your app uses that slot.
    //   auto pc_resources = glsl_compiler.get_shader_resources();
    //   for ( const auto &pc : pc_resources.push_constant_buffers ) {
    //     glsl_compiler.add_header_line(
    //       "// push constants remapped to UBO binding 15" );
    //     glsl_compiler.unset_decoration( pc.id, spv::DecorationDescriptorSet
    //     ); glsl_compiler.set_decoration( pc.id, spv::DecorationBinding, 15 );
    //   }
    //
    //   try {
    //     stage.glsl_source = glsl_compiler.compile();
    //   } catch ( const spirv_cross::CompilerError &e ) {
    //     error_log = "SPIRV-Cross GLSL compile error: ";
    //     error_log += e.what();
    //     return CompiledShader();
    //   }
    // }

    result.stages.push_back( stage );
  }

  return result;
}

// CompiledShader compile_shader( const _gfx_parsed_shader &parsed,
//                                std::string &error_log ) {
//   error_log.clear();
//   CompiledShader result;
//   result.name = parsed.shader_name;
//   result.ctype_map = parsed.ctype_map;
//
//   // Compile each block to SPIR-V and extract reflection
//   for ( const auto &block : parsed.blocks ) {
//     CompiledStage stage;
//     stage.stage = block.stage;
//
//     if ( !compile_block_to_spirv( block, stage.spirv, error_log ) ) {
//       return CompiledShader(); // empty on error
//     }
//
//     // One compiler per stage, reused across all reflection passes
//     spirv_cross::Compiler compiler( stage.spirv );
//     spirv_cross::ShaderResources resources = compiler.get_shader_resources();
//
//     // Vertex attribute reflection (vertex stage only)
//     if ( block.stage == _gfx_shader_stage::Vertex ) {
//       extract_vertex_attrs_from_resources( compiler, resources,
//                                            stage.vertex_attrs );
//     }
//
//     // Descriptor reflection (all stages)
//     extract_descriptors( compiler, resources, block.stage, stage.descriptors
//     );
//
//     // Push constant reflection (all stages)
//     extract_push_constants( compiler, resources, block.stage,
//                             stage.push_constants );
//
//     result.stages.push_back( stage );
//   }
//
//   return result;
// }
