#pragma once

#include "gfx_sc_compiler.h"

#include <string>

// Generate a C header file from compiled shader
std::string generate_header(
  const CompiledShader &compiled, OutputLang lang, std::string &error_log );
