#pragma once

#include "gfx_sc_parser.h"

#include <vector>
#include <string>
#include <map>

enum class OutputLang
{
  SPIRV,
  HLSL5,
  MSL,
  GLSL430,
};

struct VertexAttrInfo
{
  std::string name;
  std::string semantic; // "POSITION", "TEXCOORD0", etc.
  int location;
  std::string glsl_type; // "vec3", "vec4", etc.
};

struct UniformBlockInfo
{
  std::string name;
  int binding;
  size_t size;
  std::vector<std::string> member_names;
  std::vector<std::string> member_types;
  std::vector<size_t> member_offsets;
};

struct CompiledStage
{
  _gfx_shader_stage stage;
  std::vector<uint32_t> spirv;
  std::vector<VertexAttrInfo> vertex_attrs; // only for vertex stage
  std::vector<UniformBlockInfo> uniform_blocks;

  std::string hlsl_source;
  std::string msl_source;
  std::string glsl_source;
};

struct CompiledShader
{
  std::string name;
  std::vector<CompiledStage> stages;
  std::vector<std::pair<std::string, std::string>>
    ctype_map; // glsl type → c type
};

// Compile parsed shader to SPIR-V and extract reflection
CompiledShader compile_shader(
  const _gfx_parsed_shader &parsed, std::string &error_log );
