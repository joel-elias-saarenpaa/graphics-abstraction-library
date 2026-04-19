#include "gfx_sc_compiler.h"

#include <glslang/Public/ShaderLang.h>
#include <glslang/Public/ResourceLimits.h>
// #include <glslang/SPIRV/GlslangToSpv.h>
#include <SPIRV/GlslangToSpv.h>

#include <algorithm>
#include <sstream>

static bool g_glslang_initialized = false;

void ensure_glslang_initialized()
{
  if ( !g_glslang_initialized )
  {
    glslang::InitializeProcess();
    g_glslang_initialized = true;
  }
}

static EShLanguage shader_stage_to_esh( _gfx_shader_stage stage )
{
  switch ( stage )
  {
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
  std::vector<uint32_t> &spirv_out, std::string &error_log )
{
  ensure_glslang_initialized();

  EShLanguage stage = shader_stage_to_esh( block.stage );
  glslang::TShader shader( stage );

  const char *src_cstr = block.source.c_str();
  shader.setStrings( &src_cstr, 1 );

  // Configure for Vulkan SPIR-V output
  shader.setEnvInput(
    glslang::EShSourceGlsl, stage, glslang::EShClientVulkan, 450 );
  shader.setEnvClient( glslang::EShClientVulkan, glslang::EShTargetVulkan_1_2 );
  shader.setEnvTarget( glslang::EShTargetSpv, glslang::EShTargetSpv_1_5 );

  const int default_version     = 450;
  const bool forward_compatible = false;
  const EShMessages messages =
    (EShMessages)( EShMsgSpvRules | EShMsgVulkanRules | EShMsgDefault );

  // Parse and validate GLSL
  if ( !shader.parse( GetDefaultResources(), default_version,
         forward_compatible, messages ) )
  {
    error_log = "glslang parse failed:\n";
    error_log += shader.getInfoLog();
    error_log += "\n";
    error_log += shader.getInfoDebugLog();
    return false;
  }

  // Link (required even for single-stage compilation)
  glslang::TProgram program;
  program.addShader( &shader );
  if ( !program.link( messages ) )
  {
    error_log = "glslang link failed:\n";
    error_log += program.getInfoLog();
    return false;
  }

  // Emit SPIR-V
  glslang::SpvOptions spv_options;
  spv_options.generateDebugInfo = false;
  spv_options.disableOptimizer  = true;
  spv_options.optimizeSize      = false;

  glslang::GlslangToSpv(
    *program.getIntermediate( stage ), spirv_out, &spv_options );

  return true;
}

CompiledShader compile_shader(
  const _gfx_parsed_shader &parsed, std::string &error_log )
{
  error_log.clear();
  CompiledShader result;
  result.name      = parsed.shader_name;
  result.ctype_map = parsed.ctype_map;

  // Compile each block to SPIR-V
  for ( const auto &block : parsed.blocks )
  {
    CompiledStage stage;
    stage.stage = block.stage;

    if ( !compile_block_to_spirv( block, stage.spirv, error_log ) )
    {
      return CompiledShader(); // empty on error
    }

    // Extract reflection (simplified for now)
    // TODO: use SPIRV-Cross reflection API

    result.stages.push_back( stage );
  }

  return result;
}
