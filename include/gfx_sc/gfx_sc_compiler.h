#pragma once

#include "gfx_sc_parser.h"

#include <map>
#include <string>
#include <vector>

enum class OutputLang {
  SPIRV,
  HLSL5,
  MSL,
  GLSL460,
};

struct VertexAttrInfo {
  std::string name;
  int location;
  std::string glsl_type; // "vec3", "vec4", etc.
};

// struct UniformBlockInfo
// {
//   std::string name;
//   int binding;
//   size_t size;
//   std::vector<std::string> member_names;
//   std::vector<std::string> member_types;
//   std::vector<size_t> member_offsets;
// };

enum class DescriptorKind {
  UniformBuffer,
  StorageBuffer,
  SampledImage, // combined image+sampler
  SeparateImage,
  SeparateSampler,
  StorageImage,
  InputAttachment,
};

struct UniformMemberInfo {
  std::string name;      // "mvp"
  std::string glsl_type; // "mat4", "vec3", "float", etc.
  uint32_t offset;       // bytes from start of block
  uint32_t size;         // bytes (per element if array)
  uint32_t array_count;  // 1 if non-array
};

struct DescriptorBindingInfo {
  std::string name;
  uint32_t set;
  uint32_t binding;
  uint32_t count; // for arrays; 1 for non-arrays
  DescriptorKind kind;
  uint32_t stage_mask; // bit flags: 1<<Vertex | 1<<Fragment | 1<<Compute
  // optional, useful for UBOs/SSBOs:
  uint32_t block_size; // 0 for image/sampler resources

  // Only populated for UniformBuffer / StorageBuffer
  std::vector<UniformMemberInfo> members;
};

struct PushConstantInfo {
  uint32_t size;
  uint32_t stage_mask;
};

struct CompiledStage {
  _gfx_shader_stage stage;
  std::vector<uint32_t> spirv;
  std::vector<VertexAttrInfo> vertex_attrs; // only for vertex stage
  std::vector<DescriptorBindingInfo> descriptors;
  PushConstantInfo push_constants;

  std::string hlsl_source;
  std::string msl_source;
  std::string glsl_source;
};

struct CompiledShader {
  std::string name;
  std::vector<CompiledStage> stages;
  std::vector<std::pair<std::string, std::string>>
    ctype_map; // glsl type → c type
};

// Compile parsed shader to SPIR-V and extract reflection
CompiledShader compile_shader( const _gfx_parsed_shader &parsed,
                               std::string &error_log );
