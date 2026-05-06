@vs
#extension GL_EXT_buffer_reference2   : require
#extension GL_EXT_scalar_block_layout : require
#extension GL_ARB_gpu_shader_int64    : require

/* Vertex layout — mirrors the C Vertex struct.
 * stride = 28 bytes: vec3 position (12) + vec4 color (16) */
layout(buffer_reference, scalar, buffer_reference_align = 4)
readonly buffer TriangleVertex {
  float position[3];
  float color[4];
};

/* Root struct — mirrors TriangleRootData on the C side */
layout(buffer_reference, scalar, buffer_reference_align = 8)
readonly buffer TriangleRootData {
  mat4     mvp;
  uint64_t vertices;
  uint num_vertices;
};

layout(push_constant) uniform PC { uint64_t root; } pc;

layout(location=0) out vec4 v_color;

#define VERTEX_STRIDE 28ul

void main() {
  TriangleRootData data = TriangleRootData(pc.root);

  if (gl_VertexIndex >= data.num_vertices) {
    gl_Position = vec4(0.0); // Safety "discard"
    return;
  }

  TriangleVertex v = TriangleVertex(
    data.vertices + uint64_t(gl_VertexIndex) * VERTEX_STRIDE);

  v_color     = vec4(v.color[0], v.color[1], v.color[2], v.color[3]);
  gl_Position = data.mvp * vec4(v.position[0], v.position[1], v.position[2], 1.0);
}
@end

@fs
layout(location=0) in  vec4 v_color;
layout(location=0) out vec4 frag_color;

void main() {
  frag_color = v_color;
}
@end

