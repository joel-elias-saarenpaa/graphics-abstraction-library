@vs
layout(binding=0) uniform vs_params {
    mat4 mvp;
};

layout(location=0) in vec3 position;
layout(location=1) in vec2 uv;

layout(location=0) out vec2 v_uv;

void main() {
    gl_Position = mvp * vec4(position, 1.0);
    v_uv = uv;
}
@end

@fs
layout(location=0) in vec2 v_uv;
layout(location=0) out vec4 frag_color;

layout(binding = 1) uniform sampler2D grid_sampler;

void main() {
    frag_color = texture(grid_sampler, v_uv);
}
@end
