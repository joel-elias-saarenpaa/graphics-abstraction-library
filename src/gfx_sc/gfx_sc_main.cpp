#include <cstdio>
#include <cstring>
#include <string>
#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS

#include <fstream>
#include <string>

#include "gfx_sc_parser.h"
#include "gfx_sc_compiler.h"
#include "gfx_sc_generator.h"

void print_usage()
{
  fprintf(
    stderr, "usage: gfx_sc --input <file> --output <file> --lang <lang>\n" );
  fprintf( stderr, "  langs: spirv, hlsl5, msl, glsl430\n" );
}

int main( int argc, char **argv )
{
  (void)argc;
  (void)**argv;

  const char *input_path  = nullptr;
  const char *output_path = nullptr;
  const char *lang_str    = nullptr;

  // Parse command line arguments
  for ( int i = 1; i < argc; i++ )
  {
    if ( strcmp( argv[i], "--input" ) == 0 && i + 1 < argc )
    {
      input_path = argv[++i];
    }
    else if ( strcmp( argv[i], "--output" ) == 0 && i + 1 < argc )
    {
      output_path = argv[++i];
    }
    else if ( strcmp( argv[i], "--lang" ) == 0 && i + 1 < argc )
    {
      lang_str = argv[++i];
    }
  }

  if ( !input_path || !output_path || !lang_str )
  {
    print_usage();
    return EXIT_FAILURE;
  }

  // Parse language argument
  OutputLang lang;
  if ( strcmp( lang_str, "spirv" ) == 0 )
  {
    lang = OutputLang::SPIRV;
  }
  else if ( strcmp( lang_str, "hlsl5" ) == 0 )
  {
    lang = OutputLang::HLSL5;
  }
  else if ( strcmp( lang_str, "msl" ) == 0 )
  {
    lang = OutputLang::MSL;
  }
  else if ( strcmp( lang_str, "glsl430" ) == 0 )
  {
    lang = OutputLang::GLSL430;
  }
  else
  {
    fprintf( stderr, "error: unknown language '%s'\n", lang_str );
    return 1;
  }

  // Parse the shader file
  std::string parse_error;
  _gfx_parsed_shader parsed = parse_shader_file( input_path, parse_error );

  if ( parsed.blocks.empty() )
  {
    fprintf( stderr, "%s\n", parse_error.c_str() );
    return 1;
  }

  // Compile to SPIR-V
  std::string compile_error;
  CompiledShader compiled = compile_shader( parsed, compile_error );

  if ( compiled.stages.empty() )
  {
    fprintf( stderr, "%s\n", compile_error.c_str() );
    return 1;
  }

  // Generate header
  std::string header = generate_header( compiled, lang, compile_error );

  if ( header.empty() )
  {
    fprintf( stderr, "%s\n", compile_error.c_str() );
    return 1;
  }

  // Write output
  std::ofstream out( output_path );
  if ( !out.is_open() )
  {
    fprintf( stderr, "error: failed to open output file '%s'\n", output_path );
    return 1;
  }

  if ( !( out << header ) )
  {
    fprintf( stderr, "error: failed to write output file\n" );
    return 1;
  }

  out.close();

  printf( "gfx_sc: %s → %s [%s]\n", input_path, output_path, lang_str );

  return EXIT_SUCCESS;
}
