#include "gfx_sc_parser.h"

#include <fstream>
#include <sstream>
#include <algorithm>

_gfx_parsed_shader parse_shader_file(
  const std::string &filepath, std::string &error_log )
{
  _gfx_parsed_shader result;
  error_log.clear();

  // Extract shader name from filename
  size_t slash = filepath.find_last_of( "/\\" );
  size_t dot   = filepath.find_last_of( '.' );
  if ( dot != std::string::npos &&
       ( slash == std::string::npos || dot > slash ) )
  {
    result.shader_name =
      filepath.substr( slash == std::string::npos ? 0 : slash + 1,
        dot - ( slash == std::string::npos ? 0 : slash + 1 ) );
  }
  else
  {
    result.shader_name = filepath;
  }
  result.filename = filepath;

  // Read file
  std::ifstream file( filepath );
  if ( !file.is_open() )
  {
    error_log = "failed to open: " + filepath;
    return result;
  }

  std::string line;
  int line_number = 0;

  _gfx_parser_state state = _gfx_parser_state::Outside;

  _gfx_shader_block *current_block = nullptr;

  while ( std::getline( file, line ) )
  {
    line_number++;

    // Trim leading whitespace for directive checking
    size_t first_nonws = line.find_first_not_of( " \t" );
    std::string trimmed =
      ( first_nonws != std::string::npos ) ? line.substr( first_nonws ) : "";

    // Check for directives
    if ( trimmed.rfind( "@vs", 0 ) == 0 )
    {
      if ( state != _gfx_parser_state::Outside )
      {
        error_log = filepath + ":" + std::to_string( line_number ) +
                    ": @vs must be outside other blocks";
        return _gfx_parsed_shader();
      }
      state                            = _gfx_parser_state::InVertexBlock;
      current_block                    = &result.blocks.emplace_back();
      current_block->stage             = _gfx_shader_stage::Vertex;
      current_block->source_line_start = line_number;
      continue;
    }

    if ( trimmed.rfind( "@fs", 0 ) == 0 )
    {
      if ( state != _gfx_parser_state::Outside )
      {
        error_log = filepath + ":" + std::to_string( line_number ) +
                    ": @fs must be outside other blocks";
        return _gfx_parsed_shader();
      }
      state                            = _gfx_parser_state::InFragmentBlock;
      current_block                    = &result.blocks.emplace_back();
      current_block->stage             = _gfx_shader_stage::Fragment;
      current_block->source_line_start = line_number;
      continue;
    }

    if ( trimmed.rfind( "@cs", 0 ) == 0 )
    {
      if ( state != _gfx_parser_state::Outside )
      {
        error_log = filepath + ":" + std::to_string( line_number ) +
                    ": @cs must be outside other blocks";
        return _gfx_parsed_shader();
      }
      state                            = _gfx_parser_state::InComputeBlock;
      current_block                    = &result.blocks.emplace_back();
      current_block->stage             = _gfx_shader_stage::Compute;
      current_block->source_line_start = line_number;
      continue;
    }

    if ( trimmed.rfind( "@end", 0 ) == 0 )
    {
      if ( state == _gfx_parser_state::Outside )
      {
        error_log = filepath + ":" + std::to_string( line_number ) +
                    ": @end without matching @vs/@fs/@cs";
        return _gfx_parsed_shader();
      }
      state         = _gfx_parser_state::Outside;
      current_block = nullptr;
      continue;
    }

    if ( trimmed.rfind( "@ctype", 0 ) == 0 )
    {
      if ( state != _gfx_parser_state::Outside )
      {
        error_log = filepath + ":" + std::to_string( line_number ) +
                    ": @ctype must be outside blocks";
        return _gfx_parsed_shader();
      }
      // Parse "@ctype mat4 hmm_mat4"
      std::istringstream iss( trimmed );
      std::string directive, glsl_type, c_type;
      iss >> directive >> glsl_type >> c_type;
      if ( !glsl_type.empty() && !c_type.empty() )
      {
        result.ctype_map.push_back( { glsl_type, c_type } );
      }
      continue;
    }

    // Inside a block: accumulate source
    if ( state != _gfx_parser_state::Outside )
    {
      if ( current_block )
      {
        if ( current_block->source.empty() )
        {
          current_block->source =
            "#line " + std::to_string( line_number ) + "\n";
        }
        current_block->source += line + "\n";
      }
      continue;
    }
  }

  // Validation
  if ( state != _gfx_parser_state::Outside )
  {
    error_log = filepath + ":" + std::to_string( line_number ) +
                ": unclosed block (missing @end)";
    return _gfx_parsed_shader();
  }

  // Check valid combinations
  int vs_count = 0, fs_count = 0, cs_count = 0;
  for ( const auto &block : result.blocks )
  {
    if ( block.stage == _gfx_shader_stage::Vertex )
      vs_count++;
    else if ( block.stage == _gfx_shader_stage::Fragment )
      fs_count++;
    else if ( block.stage == _gfx_shader_stage::Compute )
      cs_count++;
  }

  if ( cs_count > 0 && ( vs_count > 0 || fs_count > 0 ) )
  {
    error_log = filepath + ": cannot mix @cs with @vs/@fs";
    return _gfx_parsed_shader();
  }

  if ( vs_count > 1 || fs_count > 1 || cs_count > 1 )
  {
    error_log = filepath + ": duplicate shader stages";
    return _gfx_parsed_shader();
  }

  if ( result.blocks.empty() )
  {
    error_log = filepath + ": no shader stages found (@vs/@fs/@cs)";
    return _gfx_parsed_shader();
  }

  // For render programs: must have both @vs and @fs
  if ( cs_count == 0 && ( vs_count == 0 || fs_count == 0 ) )
  {
    error_log = filepath + ": render program requires both @vs and @fs";
    return _gfx_parsed_shader();
  }

  return result;
}

bool _gfx_parsed_shader::has_vertex() const
{
  for ( const auto &b : blocks )
  {
    if ( b.stage == _gfx_shader_stage::Vertex )
      return true;
  }
  return false;
}

bool _gfx_parsed_shader::has_fragment() const
{
  for ( const auto &b : blocks )
  {
    if ( b.stage == _gfx_shader_stage::Fragment )
      return true;
  }
  return false;
}

bool _gfx_parsed_shader::has_compute() const
{
  for ( const auto &b : blocks )
  {
    if ( b.stage == _gfx_shader_stage::Compute )
      return true;
  }
  return false;
}
