#pragma once

#include <string>
#include <vector>

enum class _gfx_output_language
{
};

enum class _gfx_shader_stage
{
  Vertex,
  Fragment,
  Compute,
};

struct _gfx_shader_block
{
  _gfx_shader_stage stage;
  std::string source;
  int source_line_start;
};

struct _gfx_parsed_shader
{
  std::string filename;
  std::string shader_name;
  std::vector<_gfx_shader_block> blocks;
  std::vector<std::pair<std::string, std::string>> ctype_map;

  bool has_vertex() const;
  bool has_fragment() const;
  bool has_compute() const;
};

enum class _gfx_parser_state
{
  Outside,
  InVertexBlock,
  InFragmentBlock,
  InComputeBlock,
};

_gfx_parsed_shader parse_shader_file(
  const std::string &filepath, std::string &error_log );
