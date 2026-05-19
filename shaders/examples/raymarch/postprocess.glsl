@vs
/* Fullscreen triangle, no vertex buffer required */
void main() {
  vec2 uv = vec2( ( gl_VertexIndex << 1 ) & 2, gl_VertexIndex & 2 );
  gl_Position = vec4( uv * 2.0 - 1.0, 0.0, 1.0 );
}
@end

@fs
#extension GL_EXT_buffer_reference2    : require
#extension GL_EXT_scalar_block_layout  : require
#extension GL_ARB_gpu_shader_int64     : require
#extension GL_EXT_nonuniform_qualifier : require

layout( set = 0, binding = 0 ) uniform sampler    samplers[];
layout( set = 0, binding = 1 ) uniform texture2D  textures[];

layout( buffer_reference, scalar, buffer_reference_align = 4 )
readonly buffer PostProcessRoot {
  float  screen_w;
  float  screen_h;
  uint   scene_tex;
  uint   scene_samp;
};

layout( push_constant ) uniform PC { uint64_t root; } pc;
layout( location = 0 ) out vec4 frag_color;

/* Helper macro — builds a combined sampler2D from bindless indices */
#define SCENE_TEX \
  sampler2D( textures[nonuniformEXT( d.scene_tex )], samplers[nonuniformEXT( d.scene_samp )] )

void main() {
  PostProcessRoot d = PostProcessRoot( pc.root );

  vec2 f_uv = gl_FragCoord.xy / vec2( d.screen_w, d.screen_h );
  vec4 scene_rgba = texture( SCENE_TEX, f_uv );
  frag_color = scene_rgba;
}
@end
