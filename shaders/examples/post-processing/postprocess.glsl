@vs
void main() {
  // Generates a triangle: (0,0), (2,0), (0,2) in UV space
  vec2 uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
  // Maps UV [0,2] to Clip Space [-1, 3] to cover the screen
  gl_Position = vec4(uv * 2.0 - 1.0, 0.0, 1.0);
}
@end

@fs
#extension GL_EXT_buffer_reference2    : require
#extension GL_EXT_scalar_block_layout  : require
#extension GL_ARB_gpu_shader_int64     : require
#extension GL_EXT_nonuniform_qualifier : require

layout(set = 0, binding = 0) uniform sampler samplers[];
layout(set = 0, binding = 1) uniform texture2D textures[];

layout(buffer_reference, scalar, buffer_reference_align = 4)
readonly buffer PostProcessRootData {
  float screen_w;
  float screen_h;
  float scan_intensity;
  float barrel_dist;
  float rgb_offset;
  float time;  
  uint  scene_tex; 
  uint  scene_samp;
};

layout(push_constant) uniform PC { uint64_t root; } pc;

layout(location = 0) out vec4 frag_color;

#define SCENE_TEX \
sampler2D(textures[nonuniformEXT(d.scene_tex)], samplers[nonuniformEXT(d.scene_samp)])

vec2 barrel(vec2 uv, float dist) {
  vec2 cc = uv - 0.5;
  float r = length(cc);
  cc *= mix(1.0, 1.0 + dist * r * r, r);
  return cc + 0.5;
}

void main() {
  PostProcessRootData d = PostProcessRootData(pc.root);
  
  vec2 f_uv = gl_FragCoord.xy / vec2(d.screen_w, d.screen_h);
  vec2 uv = barrel(f_uv, d.barrel_dist);

  float r = texture(SCENE_TEX, uv + vec2(d.rgb_offset, 0.0)).r;
  float g = texture(SCENE_TEX, uv).g;
  float b = texture(SCENE_TEX, uv - vec2(d.rgb_offset, 0.0)).b;
  
  float scanline = sin(uv.y * d.screen_h - d.time * 100.0);
  vec3 color = vec3(r, g, b) * (1.0 - d.scan_intensity * scanline);

  frag_color = vec4(color, 1.0);
}
@endend
