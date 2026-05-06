@vs
#extension GL_EXT_buffer_reference2                 : require
#extension GL_EXT_scalar_block_layout               : require
#extension GL_ARB_gpu_shader_int64                  : require

/* Index buffer — uint16_t array */
layout(buffer_reference, scalar, buffer_reference_align = 4)  // 4, not 2
readonly buffer IndexBuffer {
  uint idx[];   
};

/* Vertex — stride = 20 bytes: vec3 pos (12) + vec2 uv (8) */
layout(buffer_reference, scalar, buffer_reference_align = 4)
readonly buffer QuadVertex {
  float pos[3];
  float uv[2];
};

layout(buffer_reference, scalar, buffer_reference_align = 8)
readonly buffer GeometryRoot {
  mat4     mvp;
  uint64_t vertices;
  uint64_t indices;
  uint     num_indices;
  uint     sampler_idx;
  uint     texture_idx;
};

layout(push_constant) uniform PC { uint64_t root; } pc;
layout(location = 0) out vec2 v_uv;

#define VERTEX_STRIDE 20ul

void main() {
  GeometryRoot data = GeometryRoot(pc.root);

  // Bounds check on the index array
  if ( uint(gl_VertexIndex) >= data.num_indices ) {
    gl_Position = vec4(0.0);
    return;
  }

  // Resolve the index, then fetch the real vertex
  IndexBuffer ib  = IndexBuffer(data.indices);
  uint        vi  = uint(ib.idx[gl_VertexIndex]);
  QuadVertex  v   = QuadVertex(data.vertices + uint64_t(vi) * VERTEX_STRIDE);

  v_uv        = vec2(v.uv[0], v.uv[1]);
  gl_Position = data.mvp * vec4(v.pos[0], v.pos[1], v.pos[2], 1.0);
}
@end

@fs
#extension GL_EXT_buffer_reference2    : require
#extension GL_EXT_scalar_block_layout  : require
#extension GL_ARB_gpu_shader_int64     : require
#extension GL_EXT_nonuniform_qualifier : require

layout(buffer_reference, scalar, buffer_reference_align = 8)
readonly buffer GeometryRoot {
  mat4     mvp;
  uint64_t vertices;
  uint64_t indices;
  uint     num_indices;
  uint     sampler_idx;
  uint     texture_idx;
};

layout(push_constant) uniform PC { uint64_t root; } pc;

layout(set = 0, binding = 0) uniform sampler samplers[];
layout(set = 0, binding = 1) uniform texture2D textures[];

layout(location = 0) in  vec2 v_uv;
layout(location = 0) out vec4 frag_color;

void main() {
  GeometryRoot data = GeometryRoot(pc.root);
  vec4 col = texture(
    sampler2D(
      textures[nonuniformEXT(data.texture_idx)],
      samplers[nonuniformEXT(data.sampler_idx)]
    ),
    v_uv
  );
  frag_color = col;
}
@end

