#include "gfx_sc/gfx_sc_generator.h"

#include <algorithm>
#include <assert.h>
#include <cstdint>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// --- Merged reflection types (generator-local) -----------------------------

struct MergedDescriptor {
  std::string name;
  uint32_t binding;
  DescriptorKind kind;
  uint32_t count;
  uint32_t stage_mask;
  uint32_t block_size;
  std::vector<UniformMemberInfo> members;
};

struct MergedPushConstant {
  uint32_t size;
  uint32_t stage_mask;
};

// --- Merging helpers -------------------------------------------------------

static std::map<uint32_t, std::vector<MergedDescriptor>>
merge_descriptors( const CompiledShader &compiled ) {
  std::map<std::pair<uint32_t, uint32_t>, MergedDescriptor> by_key;

  for ( const auto &stage : compiled.stages ) {
    for ( const auto &d : stage.descriptors ) {
      auto key = std::make_pair( d.set, d.binding );
      auto it = by_key.find( key );
      if ( it == by_key.end() ) {
        MergedDescriptor m;
        m.name = d.name;
        m.binding = d.binding;
        m.kind = d.kind;
        m.count = d.count;
        m.stage_mask = d.stage_mask;
        m.block_size = d.block_size;
        m.members = d.members;
        by_key[key] = m;
      } else {
        it->second.stage_mask |= d.stage_mask;
      }
    }
  }

  std::map<uint32_t, std::vector<MergedDescriptor>> by_set;
  for ( auto &kv : by_key ) {
    by_set[kv.first.first].push_back( kv.second );
  }
  for ( auto &kv : by_set ) {
    std::sort( kv.second.begin(), kv.second.end(),
               []( const MergedDescriptor &a, const MergedDescriptor &b ) {
                 return a.binding < b.binding;
               } );
  }

  return by_set;
}

static MergedPushConstant
merge_push_constants( const CompiledShader &compiled ) {
  MergedPushConstant out = { 0, 0 };
  for ( const auto &stage : compiled.stages ) {
    if ( stage.push_constants.size > out.size )
      out.size = stage.push_constants.size;
    out.stage_mask |= stage.push_constants.stage_mask;
  }
  return out;
}

// --- C string mappers ------------------------------------------------------

static std::string descriptor_kind_to_c( DescriptorKind k ) {
  switch ( k ) {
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

static std::string stage_mask_to_c( uint32_t mask ) {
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
  for ( size_t i = 1; i < parts.size(); i++ ) {
    s += " | ";
    s += parts[i];
  }
  return s;
}

// Convert shader name to C identifier (uppercase with underscores)
static std::string to_c_identifier( const std::string &name ) {
  std::string result = name;
  std::transform( result.begin(), result.end(), result.begin(),
                  []( unsigned char c ) {
                    if ( std::isalnum( c ) )
                      return static_cast<char>( std::tolower( c ) );
                    return '_';
                  } );
  return result;
}

// Convert SPIR-V binary to hex array
static std::string spirv_to_hex_array( const std::vector<uint32_t> &spirv,
                                       const std::string &var_name ) {
  std::ostringstream oss;
  oss << "static const uint32_t " << var_name << "[] = {\n";

  for ( size_t i = 0; i < spirv.size(); i++ ) {
    if ( i % 8 == 0 )
      oss << "    ";

    oss << "0x" << std::hex << std::setfill( '0' ) << std::setw( 8 )
        << spirv[i];

    if ( i < spirv.size() - 1 )
      oss << ", ";

    if ( ( i + 1 ) % 8 == 0 && i < spirv.size() - 1 ) {
      oss << "\n";
    } else if ( i < spirv.size() - 1 ) {
      oss << " ";
    }
  }

  oss << "\n};\n";
  oss << "static const size_t " << var_name << "_size = sizeof(" << var_name
      << ");\n";

  return oss.str();
}

static std::string emit_glsl_sources( const CompiledShader &compiled,
                                      const std::string &name_base ) {
  std::ostringstream oss;
  oss << "#if defined(GFX_OPENGL)\n";

  for ( const auto &stage : compiled.stages ) {
    const char *stage_tag = stage.stage == _gfx_shader_stage::Vertex     ? "vs"
                            : stage.stage == _gfx_shader_stage::Fragment ? "fs"
                            : stage.stage == _gfx_shader_stage::Compute
                              ? "cs"
                              : nullptr;
    if ( !stage_tag )
      continue;

    // Escape the GLSL source into a C string literal.
    std::string escaped;
    escaped.reserve( stage.glsl_source.size() + 64 );
    for ( char c : stage.glsl_source ) {
      if ( c == '"' )
        escaped += "\\\"";
      else if ( c == '\\' )
        escaped += "\\\\";
      else if ( c == '\n' )
        escaped += "\\n\"\n    \"";
      else
        escaped += c;
    }

    oss << "static const char " << name_base << "_" << stage_tag
        << "_glsl[] =\n    \"" << escaped << "\";\n\n";
  }

  oss << "#endif  // GFX_OPENGL\n\n";
  return oss.str();
}

// Emit OpenGL uniform binding metadata
// (mirrors emit_descriptors but targets GL uniform block indices)
static std::string emit_opengl_bindings( const CompiledShader &compiled,
                                         const std::string &name_base ) {
  auto by_set = merge_descriptors( compiled );
  if ( by_set.empty() )
    return "";

  std::ostringstream oss;
  oss << "#if defined(GFX_OPENGL)\n";

  // OpenGL flattens descriptor sets — emit one table across all sets.
  // Bindings come from the layout(binding=N) SPIRV-Cross preserves.
  oss << "static const gfx_gl_binding " << name_base << "_gl_bindings[] = {\n";

  for ( const auto &kv : by_set ) {
    for ( const auto &d : kv.second ) {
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
  }

  oss << "};\n\n";
  oss << "#endif  // GFX_OPENGL\n\n";
  return oss.str();
}

static std::string
emit_opengl_shader_descriptor( const CompiledShader &compiled,
                               const std::string &name_base ) {
  std::ostringstream oss;
  oss << "#if defined(GFX_OPENGL)\n";
  oss << "static inline const gfx_shader_desc *" << name_base
      << "_shader_desc(void) {\n";
  oss << "    static const gfx_shader_desc desc = {\n";

  for ( const auto &stage : compiled.stages ) {
    if ( stage.stage != _gfx_shader_stage::Vertex )
      continue;
    oss << "        .has_vs            = true,\n";
    oss << "        .vs.glsl           = " << name_base << "_vs_glsl,\n";
    if ( !stage.vertex_attrs.empty() ) {
      oss << "        .vs.attrs          = " << name_base << "_vs_attrs,\n";
      oss << "        .vs.num_attrs      = " << stage.vertex_attrs.size()
          << ",\n";
    }
    break;
  }

  for ( const auto &stage : compiled.stages ) {
    if ( stage.stage != _gfx_shader_stage::Fragment )
      continue;
    oss << "        .has_fs            = true,\n";
    oss << "        .fs.glsl           = " << name_base << "_fs_glsl,\n";
    break;
  }

  for ( const auto &stage : compiled.stages ) {
    if ( stage.stage != _gfx_shader_stage::Compute )
      continue;
    oss << "        .has_cs            = true,\n";
    oss << "        .cs.glsl           = " << name_base << "_cs_glsl,\n";
    break;
  }

  auto by_set = merge_descriptors( compiled );
  if ( !by_set.empty() ) {
    // Count total bindings across all sets
    size_t total = 0;
    for ( const auto &kv : by_set )
      total += kv.second.size();
    oss << "        .gl_bindings       = " << name_base << "_gl_bindings,\n";
    oss << "        .num_gl_bindings   = " << total << ",\n";
  }

  oss << "    };\n";
  oss << "    return &desc;\n";
  oss << "}\n";
  oss << "#endif  // GFX_OPENGL\n\n";
  return oss.str();
}

// Emit SPIR-V blobs for all stages
static std::string emit_spirv_blobs( const CompiledShader &compiled,
                                     const std::string &name_base ) {
  std::ostringstream oss;

  for ( const auto &stage : compiled.stages ) {
    const char *stage_name = stage.stage == _gfx_shader_stage::Vertex     ? "vs"
                             : stage.stage == _gfx_shader_stage::Fragment ? "fs"
                             : stage.stage == _gfx_shader_stage::Compute
                               ? "cs"
                               : nullptr;
    if ( !stage_name ) {
      assert( 0 );
    }

    std::string var_name = name_base + "_" + stage_name + "_spirv";
    oss << "#if defined(GFX_VULKAN)\n";
    oss << spirv_to_hex_array( stage.spirv, var_name );
    oss << "#endif\n\n";
  }

  return oss.str();
}

std::string glsl_type_to_gfx_vertex_format_str( const std::string &glsl_type ) {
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
static std::string emit_vertex_attrs( const CompiledShader &compiled,
                                      const std::string &name_base ) {
  std::ostringstream oss;

  // Find vertex stage
  for ( const auto &stage : compiled.stages ) {
    if ( stage.stage != _gfx_shader_stage::Vertex )
      continue;

    if ( stage.vertex_attrs.empty() ) {
      return ""; // no attributes
    }

    std::string var_name = name_base + "_vs_attrs";
    oss << "static const gfx_vertex_attribute " << var_name << "[] = {\n";

    for ( const auto &attr : stage.vertex_attrs ) {
      oss << "    {\n";
      oss << "        .glsl_name = \"" << attr.name << "\",\n";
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

// --- Descriptor emission ---------------------------------------------------

static std::string emit_descriptors( const CompiledShader &compiled,
                                     const std::string &name_base ) {
  auto by_set = merge_descriptors( compiled );
  if ( by_set.empty() )
    return "";

  std::ostringstream oss;

  for ( const auto &kv : by_set ) {
    uint32_t set = kv.first;
    const std::vector<MergedDescriptor> &bs = kv.second;

    oss << "static const gfx_descriptor_binding " << name_base << "_set" << set
        << "_bindings[] = {\n";
    for ( const auto &d : bs ) {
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

  oss << "static const gfx_descriptor_set " << name_base << "_sets[] = {\n";
  for ( const auto &kv : by_set ) {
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

static std::string glsl_to_c_type(
  const std::string &glsl,
  const std::vector<std::pair<std::string, std::string>> &ctype_map ) {
  // Check user-defined mappings first
  for ( const auto &pair : ctype_map ) {
    if ( pair.first == glsl )
      return pair.second;
  }

  if ( glsl == "float" )
    return "float";
  if ( glsl == "int" )
    return "int32_t";
  if ( glsl == "uint" )
    return "uint32_t";
  if ( glsl == "bool" )
    return "uint32_t";
  if ( glsl == "vec2" )
    return "vec2_t";
  if ( glsl == "vec3" )
    return "vec3_t";
  if ( glsl == "vec4" )
    return "vec4_t";
  if ( glsl == "ivec2" )
    return "ivec2_t";
  if ( glsl == "ivec3" )
    return "ivec3_t";
  if ( glsl == "ivec4" )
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

static std::string emit_uniform_block_structs( const CompiledShader &compiled,
                                               const std::string &name_base ) {
  std::ostringstream oss;
  auto by_set = merge_descriptors( compiled );

  for ( const auto &kv : by_set ) {
    for ( const auto &d : kv.second ) {
      if ( d.kind != DescriptorKind::UniformBuffer &&
           d.kind != DescriptorKind::StorageBuffer )
        continue;
      if ( d.members.empty() )
        continue;

      // Clean struct name (e.g., triangle_TriangleRootData_t)
      std::string struct_name = name_base + "_" + d.name + "_t";

      oss << "typedef struct " << struct_name << " {\n";

      std::vector<UniformMemberInfo> sorted = d.members;
      std::sort( sorted.begin(), sorted.end(),
                 []( const UniformMemberInfo &a, const UniformMemberInfo &b ) {
                   return a.offset < b.offset;
                 } );

      uint32_t cursor = 0;
      int pad_idx = 0;

      for ( const auto &m : sorted ) {
        // Explicit padding for alignment
        if ( m.offset > cursor ) {
          uint32_t pad = m.offset - cursor;
          oss << "    uint8_t _pad" << pad_idx++ << "[" << pad << "];\n";
        }

        std::string c_type = glsl_to_c_type( m.glsl_type, compiled.ctype_map );

        if ( m.array_count > 1 ) {
          oss << "    " << c_type << " " << m.name << "[" << m.array_count
              << "];\n";
        } else {
          oss << "    " << c_type << " " << m.name << ";\n";
        }
        cursor = m.offset + m.size;
      }

      // Final padding to match block size
      if ( cursor < d.block_size ) {
        oss << "    uint8_t _pad" << pad_idx << "[" << ( d.block_size - cursor )
            << "];\n";
      }

      oss << "} " << struct_name << ";\n\n";

      // Alignment check
      oss << "_Static_assert(sizeof(" << struct_name << ") == " << d.block_size
          << ", \"" << struct_name
          << " size mismatch with shader block\");\n\n";
    }
  }
  return oss.str();
}

// --- Shader descriptor function --------------------------------------------

static std::string emit_shader_descriptor( const CompiledShader &compiled,
                                           const std::string &name_base ) {
  std::ostringstream oss;
  oss << "static inline const gfx_shader_desc *" << name_base
      << "_shader_desc(void) {\n";
  oss << "    static const gfx_shader_desc desc = {\n";

  for ( const auto &stage : compiled.stages ) {
    if ( stage.stage != _gfx_shader_stage::Vertex )
      continue;
    oss << "#if defined(GFX_VULKAN)\n";
    oss << "        .has_vs        = true,\n";
    oss << "        .vs.spirv      = " << name_base << "_vs_spirv,\n";
    oss << "        .vs.spirv_size = " << name_base << "_vs_spirv_size,\n";
    oss << "#endif\n";
    // if ( !stage.vertex_attrs.empty() ) {
    //   oss << "        .vs.attrs      = " << name_base << "_vs_attrs,\n";
    //   oss << "        .vs.num_attrs  = " << stage.vertex_attrs.size() <<
    //   ",\n";
    // }
    break;
  }

  for ( const auto &stage : compiled.stages ) {
    if ( stage.stage != _gfx_shader_stage::Fragment )
      continue;
    oss << "#if defined(GFX_VULKAN)\n";
    oss << "        .has_fs        = true,\n";
    oss << "        .fs.spirv      = " << name_base << "_fs_spirv,\n";
    oss << "        .fs.spirv_size = " << name_base << "_fs_spirv_size,\n";
    oss << "#endif\n";
    break;
  }

  for ( const auto &stage : compiled.stages ) {
    if ( stage.stage != _gfx_shader_stage::Compute )
      continue;
    oss << "#if defined(GFX_VULKAN)\n";
    oss << "        .has_cs        = true,\n";
    oss << "        .cs.spirv      = " << name_base << "_cs_spirv,\n";
    oss << "        .cs.spirv_size = " << name_base << "_cs_spirv_size,\n";
    oss << "#endif\n";
    break;
  }

  auto by_set = merge_descriptors( compiled );
  // if ( !by_set.empty() ) {
  //   oss << "        .sets          = " << name_base << "_sets,\n";
  //   oss << "        .num_sets      = " << by_set.size() << ",\n";
  // }

  MergedPushConstant pc = merge_push_constants( compiled );
  if ( pc.size > 0 ) {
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

// --- Set function emission -------------------------------------------------

static std::string emit_set_functions( const CompiledShader &compiled,
                                       const std::string &name_base ) {
  auto by_set = merge_descriptors( compiled );
  if ( by_set.empty() )
    return "";

  std::ostringstream oss;

  for ( const auto &kv : by_set ) {
    for ( const auto &d : kv.second ) {
      std::string fn_name = "gfx_set_" + name_base + "_" + d.name;

      uint32_t set_idx = kv.first;

      switch ( d.kind ) {
      case DescriptorKind::UniformBuffer:
      case DescriptorKind::StorageBuffer: {
        std::string struct_name = name_base + "_" + d.name + "_t";
        oss << "static inline void " << fn_name << "( const " << struct_name
            << " *v ) {\n";
        oss << "    gfx_use_uniforms( &( gfx_uniforms ){\n";
        oss << "        .set_idx     = " << set_idx << ",\n";
        oss << "        .binding_idx = " << d.binding << ",\n";
        oss << "        .data        = v,\n";
        oss << "        .size        = sizeof( *v ),\n";
        oss << "    } );\n";
        oss << "}\n\n";
        break;
      }

      case DescriptorKind::SampledImage:
      case DescriptorKind::SeparateImage: {
        oss << "static inline void " << fn_name
            << "( const gfx_image_sampler *v ) {\n";
        oss << "    gfx_use_image_sampler( &( gfx_image_binding ){\n";
        oss << "        .set_idx     = " << set_idx << ",\n";
        oss << "        .binding_idx = " << d.binding << ",\n";
        oss << "        .image       = v,\n";
        oss << "    } );\n";
        oss << "}\n\n";
        break;
      }

      case DescriptorKind::SeparateSampler: {
        oss << "static inline void " << fn_name
            << "( gfx_sampler sampler ) {\n";
        oss << "    gfx_use_sampler( &( gfx_sampler_binding ){\n";
        oss << "        .set_idx     = " << set_idx << ",\n";
        oss << "        .binding_idx = " << d.binding << ",\n";
        oss << "        .sampler     = sampler,\n";
        oss << "    } );\n";
        oss << "}\n\n";
        break;
      }

      case DescriptorKind::StorageImage: {
        oss << "static inline void " << fn_name << "( gfx_view view ) {\n";
        oss << "    gfx_use_storage_image( &( gfx_storage_image_binding ){\n";
        oss << "        .set_idx     = " << set_idx << ",\n";
        oss << "        .binding_idx = " << d.binding << ",\n";
        oss << "        .view        = view,\n";
        oss << "    } );\n";
        oss << "}\n\n";
        break;
      }

      case DescriptorKind::InputAttachment:
        // No ergonomic setter needed — input attachments are implicit in
        // render passes and not bound by the user directly.
        break;
      }
    }
  }

  return oss.str();
}

// --- Top-level generator ---------------------------------------------------

std::string generate_header( const CompiledShader &compiled, OutputLang lang,
                             std::string &error_log ) {
  error_log.clear();

  if ( compiled.stages.empty() ) {
    error_log = "no compiled stages";
    return "";
  }

  std::ostringstream header;

  std::string guard = to_c_identifier( compiled.name ) + "_glsl_h";
  std::transform( guard.begin(), guard.end(), guard.begin(), ::toupper );

  header << "// Generated by gfx_sc — DO NOT EDIT\n";
  header << "#pragma once\n";
  header << "#ifndef " << guard << "\n";
  header << "#define " << guard << "\n\n";
  header << "#include \"gfx/rendering/gfx_rendering.h\"\n\n";

  std::string name_base = to_c_identifier( compiled.name );

  switch ( lang ) {
  case OutputLang::SPIRV:
    header << emit_spirv_blobs( compiled, name_base );
    break;

    // case OutputLang::GLSL460:
    //   header << emit_glsl_sources( compiled, name_base );
    //   break;

  case OutputLang::GLSL460:
  case OutputLang::HLSL5:
  case OutputLang::MSL:
    header << "// Cross-compilation not yet implemented\n";
    break;
  }

  header << emit_vertex_attrs( compiled, name_base );
  header << emit_uniform_block_structs( compiled, name_base );

  // Descriptor tables and set-functions are always emitted;
  // the backend-specific blocks wrap only what differs.
  if ( lang == OutputLang::SPIRV ) {
    header << emit_shader_descriptor( compiled, name_base );
    // header << emit_descriptors( compiled, name_base );
    // header << emit_set_functions( compiled, name_base );
  } else if ( lang == OutputLang::GLSL460 ) {
    // header << emit_opengl_bindings( compiled, name_base );
    // header << emit_opengl_shader_descriptor( compiled, name_base );
    // header << emit_set_functions( compiled, name_base );
  }

  header << "#endif  // " << guard << "\n";

  return header.str();
}
