#include "gfx_sc_generator.h"

#include <assert.h>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <algorithm>
#include <map>
#include <vector>
#include <utility>
#include <string>

// Convert shader name to C identifier (uppercase with underscores)
static std::string to_c_identifier( const std::string &name )
{
  std::string result = name;
  std::transform(
    result.begin(), result.end(), result.begin(), []( unsigned char c ) {
      if ( std::isalnum( c ) )
        return static_cast<char>( std::tolower( c ) );
      return '_';
    } );
  return result;
}

// Convert SPIR-V binary to hex array
static std::string spirv_to_hex_array(
  const std::vector<uint32_t> &spirv, const std::string &var_name )
{
  std::ostringstream oss;
  oss << "static const uint32_t " << var_name << "[] = {\n";

  for ( size_t i = 0; i < spirv.size(); i++ )
  {
    if ( i % 8 == 0 )
      oss << "    ";

    oss << "0x" << std::hex << std::setfill( '0' ) << std::setw( 8 )
        << spirv[i];

    if ( i < spirv.size() - 1 )
      oss << ", ";

    if ( ( i + 1 ) % 8 == 0 && i < spirv.size() - 1 )
    {
      oss << "\n";
    }
    else if ( i < spirv.size() - 1 )
    {
      oss << " ";
    }
  }

  oss << "\n};\n";
  oss << "static const size_t " << var_name << "_size = sizeof(" << var_name
      << ");\n";

  return oss.str();
}

// Emit SPIR-V blobs for all stages
static std::string emit_spirv_blobs(
  const CompiledShader &compiled, const std::string &name_base )
{
  std::ostringstream oss;

  for ( const auto &stage : compiled.stages )
  {
    const char *stage_name = stage.stage == _gfx_shader_stage::Vertex     ? "vs"
                             : stage.stage == _gfx_shader_stage::Fragment ? "fs"
                             : stage.stage == _gfx_shader_stage::Compute
                               ? "cs"
                               : nullptr;
    if ( !stage_name )
    {
      assert( 0 );
    }

    std::string var_name = name_base + "_" + stage_name + "_spirv";
    oss << "#if defined(GFX_VULKAN)\n";
    oss << spirv_to_hex_array( stage.spirv, var_name );
    oss << "#endif\n\n";
  }

  return oss.str();
}

std::string glsl_type_to_gfx_vertex_format_str( const std::string &glsl_type )
{
  if ( glsl_type == "float" )
    return "GFX_VERTEX_FORMAT_FLOAT";
  if ( glsl_type == "vec2" )
    return "GFX_VERTEX_FORMAT_VEC2";
  if ( glsl_type == "vec3" )
    return "GFX_VERTEX_FORMAT_VEC3";
  if ( glsl_type == "vec4" )
    return "GFX_VERTEX_FORMAT_VEC4";
  if ( glsl_type == "int" )
    return "GFX_VERTEX_FORMAT_INT";

  return "GFX_VERTEX_FORMAT_INVALID";
}

// Emit vertex attribute descriptors
static std::string emit_vertex_attrs(
  const CompiledShader &compiled, const std::string &name_base )
{
  std::ostringstream oss;

  // Find vertex stage
  for ( const auto &stage : compiled.stages )
  {
    if ( stage.stage != _gfx_shader_stage::Vertex )
      continue;

    if ( stage.vertex_attrs.empty() )
    {
      return ""; // no attributes
    }

    std::string var_name = name_base + "_vs_attrs";
    oss << "static const gfx_vertex_attribute " << var_name << "[] = {\n";

    for ( const auto &attr : stage.vertex_attrs )
    {
      oss << "    {\n";
      oss << "        .glsl_name = \"" << attr.name << "\",\n";
      // oss << "        .semantic = \"" << attr.semantic << "\",\n";
      oss << "        .format= "
          << glsl_type_to_gfx_vertex_format_str( attr.glsl_type ) << ",\n";
      oss << "        .location = " << attr.location << ",\n";
      oss << "    },\n";
    }

    oss << "};\n\n";
    break;
  }

  return oss.str();
}

// --- Merged reflection types (generator-local) -----------------------------

struct MergedDescriptor
{
  std::string name;
  uint32_t binding;
  DescriptorKind kind;
  uint32_t count;
  uint32_t stage_mask;
  uint32_t block_size;
  std::vector<UniformMemberInfo> members;
};

struct MergedPushConstant
{
  uint32_t size;
  uint32_t stage_mask;
};

// --- Merging helpers -------------------------------------------------------

// Merges per-stage descriptors into unique bindings with OR'd stage masks,
// organized by descriptor set number.
static std::map<uint32_t, std::vector<MergedDescriptor>> merge_descriptors(
  const CompiledShader &compiled )
{
  // (set, binding) -> merged
  std::map<std::pair<uint32_t, uint32_t>, MergedDescriptor> by_key;

  for ( const auto &stage : compiled.stages )
  {
    for ( const auto &d : stage.descriptors )
    {
      auto key = std::make_pair( d.set, d.binding );
      auto it  = by_key.find( key );
      if ( it == by_key.end() )
      {
        MergedDescriptor m;
        m.name       = d.name;
        m.binding    = d.binding;
        m.kind       = d.kind;
        m.count      = d.count;
        m.stage_mask = d.stage_mask;
        m.block_size = d.block_size;
        m.members    = d.members;
        by_key[key]  = m;
      }
      else
      {
        it->second.stage_mask |= d.stage_mask;
        // Optional sanity: same kind/count expected for shared bindings
      }
    }
  }

  // Group by set
  std::map<uint32_t, std::vector<MergedDescriptor>> by_set;
  for ( auto &kv : by_key )
  {
    by_set[kv.first.first].push_back( kv.second );
  }
  // Sort bindings within each set
  for ( auto &kv : by_set )
  {
    std::sort( kv.second.begin(), kv.second.end(),
      []( const MergedDescriptor &a, const MergedDescriptor &b ) {
        return a.binding < b.binding;
      } );
  }

  return by_set;
}

static MergedPushConstant merge_push_constants( const CompiledShader &compiled )
{
  MergedPushConstant out = { 0, 0 };
  for ( const auto &stage : compiled.stages )
  {
    if ( stage.push_constants.size > out.size )
      out.size = stage.push_constants.size;
    out.stage_mask |= stage.push_constants.stage_mask;
  }
  return out;
}

// --- C string mappers ------------------------------------------------------

static std::string descriptor_kind_to_c( DescriptorKind k )
{
  switch ( k )
  {
  case DescriptorKind::UniformBuffer:
    return "GFX_DESCRIPTOR_TYPE_UNIFORM_BUFFER";
  case DescriptorKind::StorageBuffer:
    return "GFX_DESCRIPTOR_TYPE_STORAGE_BUFFER";
  case DescriptorKind::SampledImage:
    return "GFX_DESCRIPTOR_TYPE_SAMPLED_IMAGE";
  case DescriptorKind::SeparateImage:
    return "GFX_DESCRIPTOR_TYPE_SEPARATE_IMAGE";
  case DescriptorKind::SeparateSampler:
    return "GFX_DESCRIPTOR_TYPE_SEPARATE_SAMPLER";
  case DescriptorKind::StorageImage:
    return "GFX_DESCRIPTOR_TYPE_STORAGE_IMAGE";
  case DescriptorKind::InputAttachment:
    return "GFX_DESCRIPTOR_TYPE_INPUT_ATTACHMENT";
  }
  return "GFX_DESCRIPTOR_TYPE_UNIFORM_BUFFER";
}

static std::string stage_mask_to_c( uint32_t mask )
{
  std::vector<const char *> parts;
  if ( mask & ( 1u << (uint32_t)_gfx_shader_stage::Vertex ) )
    parts.push_back( "GFX_STAGE_VERTEX_BIT" );
  if ( mask & ( 1u << (uint32_t)_gfx_shader_stage::Fragment ) )
    parts.push_back( "GFX_STAGE_FRAGMENT_BIT" );
  if ( mask & ( 1u << (uint32_t)_gfx_shader_stage::Compute ) )
    parts.push_back( "GFX_STAGE_COMPUTE_BIT" );
  if ( parts.empty() )
    return "0";
  std::string s = parts[0];
  for ( size_t i = 1; i < parts.size(); i++ )
  {
    s += " | ";
    s += parts[i];
  }
  return s;
}

// --- Descriptor emission ---------------------------------------------------

static std::string emit_descriptors(
  const CompiledShader &compiled, const std::string &name_base )
{
  auto by_set = merge_descriptors( compiled );
  if ( by_set.empty() )
    return "";

  std::ostringstream oss;

  // Per-set binding arrays
  for ( const auto &kv : by_set )
  {
    uint32_t set                            = kv.first;
    const std::vector<MergedDescriptor> &bs = kv.second;

    oss << "static const gfx_descriptor_binding " << name_base << "_set" << set
        << "_bindings[] = {\n";
    for ( const auto &d : bs )
    {
      oss << "    {\n";
      oss << "        .name        = \"" << d.name << "\",\n";
      oss << "        .binding     = " << d.binding << ",\n";
      oss << "        .type        = " << descriptor_kind_to_c( d.kind )
          << ",\n";
      oss << "        .count       = " << d.count << ",\n";
      oss << "        .stage_flags = " << stage_mask_to_c( d.stage_mask )
          << ",\n";
      oss << "        .block_size  = " << d.block_size << ",\n";
      oss << "    },\n";
    }
    oss << "};\n\n";
  }

  // Sets array
  oss << "static const gfx_descriptor_set " << name_base << "_sets[] = {\n";
  for ( const auto &kv : by_set )
  {
    oss << "    {\n";
    oss << "        .set          = " << kv.first << ",\n";
    oss << "        .bindings     = " << name_base << "_set" << kv.first
        << "_bindings,\n";
    oss << "        .num_bindings = " << kv.second.size() << ",\n";
    oss << "    },\n";
  }
  oss << "};\n\n";

  return oss.str();
}

static std::string glsl_to_c_type( const std::string &glsl )
{
  if ( glsl == "float" )
    return "float";
  if ( glsl == "int" )
    return "int32_t";
  if ( glsl == "uint" )
    return "uint32_t";
  if ( glsl == "bool" )
    return "uint32_t"; // GLSL bool is 4 bytes
  if ( glsl == "vec2" )
    return "vec2_t";
  if ( glsl == "vec3" )
    return "vec3_t";
  if ( glsl == "vec4" )
    return "vec4_t";
  if ( glsl == "vec2" )
    return "ivec2_t";
  if ( glsl == "vec3" )
    return "ivec3_t";
  if ( glsl == "vec4" )
    return "ivec4_t";
  if ( glsl == "mat2" )
    return "mat22_t";
  if ( glsl == "mat3" )
    return "mat33_t";
  if ( glsl == "mat4" )
    return "mat44_t";
  if ( glsl == "mat2x3" )
    return "mat23_t";
  return "/* unknown: " + glsl + " */ uint8_t";
}

static std::string emit_uniform_block_structs(
  const CompiledShader &compiled, const std::string &name_base )
{
  std::ostringstream oss;
  auto by_set = merge_descriptors( compiled );

  for ( const auto &kv : by_set )
  {
    for ( const auto &d : kv.second )
    {
      if ( d.kind != DescriptorKind::UniformBuffer &&
           d.kind != DescriptorKind::StorageBuffer )
        continue;
      if ( d.members.empty() )
        continue;

      // typedef struct triangle_vs_params_t { ... } triangle_vs_params_t;
      std::string struct_name = name_base + "_" + d.name + "_t";

      oss << "typedef struct " << struct_name << " {\n";

      // Members are already in declaration order from SPIRV-Cross.
      // We emit them in offset order to mirror the GLSL block layout.
      std::vector<UniformMemberInfo> sorted = d.members;
      std::sort( sorted.begin(), sorted.end(),
        []( const UniformMemberInfo &a, const UniformMemberInfo &b ) {
          return a.offset < b.offset;
        } );

      uint32_t cursor = 0;
      int pad_idx     = 0;

      for ( const auto &m : sorted )
      {
        // Insert padding if needed to match GLSL std140 offsets.
        if ( m.offset > cursor )
        {
          uint32_t pad = m.offset - cursor;
          oss << "    uint8_t _pad" << pad_idx++ << "[" << pad << "];\n";
        }

        // std::string c_type = glsl_to_c_type( m.glsl_type, compiled.ctype_map
        // );
        std::string c_type = glsl_to_c_type( m.glsl_type );

        if ( m.array_count > 1 )
        {
          oss << "    " << c_type << " " << m.name << "[" << m.array_count
              << "];\n";
        }
        else
        {
          oss << "    " << c_type << " " << m.name << ";\n";
        }

        cursor = m.offset + m.size;
      }

      // Trailing pad to match block_size (std140 rounds up to vec4).
      if ( cursor < d.block_size )
      {
        oss << "    uint8_t _pad" << pad_idx << "[" << ( d.block_size - cursor )
            << "];\n";
      }

      oss << "} " << struct_name << ";\n\n";

      // Compile-time size check so a stale generator gets caught early.
      oss << "_Static_assert(sizeof(" << struct_name << ") == " << d.block_size
          << ", \"" << struct_name << " size mismatch with shader\");\n\n";
    }
  }

  return oss.str();
}

// --- Shader descriptor function --------------------------------------------

static std::string emit_shader_descriptor(
  const CompiledShader &compiled, const std::string &name_base )
{
  std::ostringstream oss;
  oss << "static inline const gfx_shader_desc *" << name_base
      << "_shader_desc(void) {\n";
  oss << "    static const gfx_shader_desc desc = {\n";

  // Vertex stage
  for ( const auto &stage : compiled.stages )
  {
    if ( stage.stage != _gfx_shader_stage::Vertex )
      continue;
    oss << "#if defined(GFX_VULKAN)\n";
    oss << "        .has_vs        = true,\n";
    oss << "        .vs.spirv      = " << name_base << "_vs_spirv,\n";
    oss << "        .vs.spirv_size = " << name_base << "_vs_spirv_size,\n";
    oss << "#endif\n";
    if ( !stage.vertex_attrs.empty() )
    {
      oss << "        .vs.attrs      = " << name_base << "_vs_attrs,\n";
      oss << "        .vs.num_attrs  = " << stage.vertex_attrs.size() << ",\n";
    }
    break;
  }

  // Fragment stage
  for ( const auto &stage : compiled.stages )
  {
    if ( stage.stage != _gfx_shader_stage::Fragment )
      continue;
    oss << "#if defined(GFX_VULKAN)\n";
    oss << "        .has_fs        = true,\n";
    oss << "        .fs.spirv      = " << name_base << "_fs_spirv,\n";
    oss << "        .fs.spirv_size = " << name_base << "_fs_spirv_size,\n";
    oss << "#endif\n";
    break;
  }

  // Compute stage
  for ( const auto &stage : compiled.stages )
  {
    if ( stage.stage != _gfx_shader_stage::Compute )
      continue;
    oss << "#if defined(GFX_VULKAN)\n";
    oss << "        .has_cs        = true,\n";
    oss << "        .cs.spirv      = " << name_base << "_cs_spirv,\n";
    oss << "        .cs.spirv_size = " << name_base << "_cs_spirv_size,\n";
    oss << "#endif\n";
    break;
  }

  // Descriptor sets (merged across stages)
  auto by_set = merge_descriptors( compiled );
  if ( !by_set.empty() )
  {
    oss << "        .sets          = " << name_base << "_sets,\n";
    oss << "        .num_sets      = " << by_set.size() << ",\n";
  }

  // Push constants (merged across stages)
  MergedPushConstant pc = merge_push_constants( compiled );
  if ( pc.size > 0 )
  {
    oss << "        .push_constant = {\n";
    oss << "            .size        = " << pc.size << ",\n";
    oss << "            .stage_flags = " << stage_mask_to_c( pc.stage_mask )
        << ",\n";
    oss << "        },\n";
  }

  oss << "    };\n";
  oss << "    return &desc;\n";
  oss << "}\n\n";
  return oss.str();
}

// --- Top-level generator ---------------------------------------------------

std::string generate_header(
  const CompiledShader &compiled, OutputLang lang, std::string &error_log )
{
  error_log.clear();

  if ( compiled.stages.empty() )
  {
    error_log = "no compiled stages";
    return "";
  }

  std::ostringstream header;

  // Header guards and includes
  std::string guard = to_c_identifier( compiled.name ) + "_glsl_h";
  std::transform( guard.begin(), guard.end(), guard.begin(), ::toupper );

  header << "// Generated by gfx_sc — DO NOT EDIT\n";
  header << "#pragma once\n";
  header << "#ifndef " << guard << "\n";
  header << "#define " << guard << "\n\n";
  header << "#include \"gfx.h\"\n\n";

  std::string name_base = to_c_identifier( compiled.name );

  // Emit shader blobs based on target language
  switch ( lang )
  {
  case OutputLang::SPIRV:
    header << emit_spirv_blobs( compiled, name_base );
    break;

  case OutputLang::HLSL5:
  case OutputLang::MSL:
  case OutputLang::GLSL430:
    // TODO: implement cross-compilation and source emission
    header << "// Cross-compilation not yet implemented\n";
    break;
  }

  // Emit reflection data
  header << emit_vertex_attrs( compiled, name_base );
  header << emit_uniform_block_structs( compiled, name_base );
  header << emit_descriptors( compiled, name_base );
  header << emit_shader_descriptor( compiled, name_base );

  // Header guard closing
  header << "#endif  // " << guard << "\n";

  return header.str();
}
