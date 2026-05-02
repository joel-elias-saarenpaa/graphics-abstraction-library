@vs
void main() {
    // Generates a triangle that covers the entire screen
    vec2 uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(uv * 2.0 - 1.0, 0.0, 1.0);
}
@end

@fs
layout(binding = 0) uniform sampler2D scene_color;

layout(binding = 1) uniform fs_params {
    float screen_width;
    float screen_height;

    float scanline_intensity;
    float barrel_distortion;
    float rgb_offset;

    float time;  
};

layout(location = 0) out vec4 frag_color;

vec2 barrel(vec2 coord) {
    vec2 cc = coord - 0.5;
    float r = length(cc);
    cc *= mix(1.0, 1.0 + barrel_distortion * r * r, r);
    return cc + 0.5;
}

void main() {
    vec2 uv = gl_FragCoord.xy / vec2(screen_width, screen_height);
    // vec4 scene_rgba = texture(scene_color, uv);
    
    // Post-processing
    vec2 distorted_uv = barrel(uv);

    // RGB offset for chromatic aberration
    float r = texture(scene_color, distorted_uv + vec2(rgb_offset, 0.0)).r;
    float g = texture(scene_color, distorted_uv).g;
    float b = texture(scene_color, distorted_uv - vec2(rgb_offset, 0.0)).b;
    vec3 color = vec3(r, g, b);
    
    // Scanline effect
    color *= 1.0 - scanline_intensity * sin(uv.y * screen_height - time * 100.0);
    
    frag_color = vec4(color, 1.0);
}
@end
