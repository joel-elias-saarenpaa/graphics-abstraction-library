@vs
// layout(binding=0) uniform vs_params {
//     mat4 mvp;
// };

layout(location=0) in vec3 position;
layout(location=1) in vec4 color;

layout(location=0) out vec4 v_color;

void main() {
    // gl_Position = mvp * vec4(position, 1.0);
    gl_Position = vec4(position, 1.0);
    v_color = color;
}
@end

@fs
layout(location=0) in vec4 v_color;
layout(location=0) out vec4 frag_color;

void main() {
    frag_color = v_color;
}
@end
