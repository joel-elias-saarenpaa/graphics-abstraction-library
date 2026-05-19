@cs
#extension GL_EXT_buffer_reference2                 : require
#extension GL_EXT_scalar_block_layout               : require
#extension GL_ARB_gpu_shader_int64                  : require

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

struct particle_t {
  vec4 pos;
  vec4 color;
  vec4 vel;
  vec4 lifetime;
};

/* Particle buffer — accessed via device address */
layout(buffer_reference, scalar, buffer_reference_align = 16)
buffer ParticlesBuffer {
  particle_t particles[];
};

/* Compute Root — replacing uniform bindings */
layout(buffer_reference, scalar, buffer_reference_align = 8)
readonly buffer ComputeRoot {
  float    time;
  float    dt;
  int      num_particles;
  float    gravity;
  float    reset_y;
  uint64_t particles_ptr;
};

/* Push constant containing the 64-bit pointer to ComputeRoot */
layout(push_constant) uniform PC { uint64_t root; } pc;

uint hash(uvec2 v) {
  return uint((v.x * 73856093u) ^ (v.y * 19349663u));
}

float rand(uint seed) {
  seed = (seed ^ 61u) ^ (seed >> 16u);
  seed *= 9u;
  seed = seed ^ (seed >> 4u);
  seed *= 0x27d4eb2du;
  seed = seed ^ (seed >> 15u);
  return float(seed % 1000u) / 1000.0;
}

void main() {
    // Resolve the root block containing uniforms and pointers
    ComputeRoot data = ComputeRoot(pc.root);

    uint gid = gl_GlobalInvocationID.x;
    if (gid >= uint(data.num_particles)) return;

    // Resolve the SSBO using the 64-bit pointer
    ParticlesBuffer p_buf = ParticlesBuffer(data.particles_ptr);
    particle_t p = p_buf.particles[gid];

    // Update color 
    if(p.lifetime.x <= 0.01) {
      p.color.a = 0.0;
    }
    else {
      p.color.a = 1.0 - mix(0.0, p.lifetime.y, p.lifetime.x);
    }
    
    // Update lifetime
    p.lifetime.x += data.dt;

    // Apply gravity
    p.vel.y += data.gravity * data.dt;

    // Update position
    p.pos.xy += p.vel.xy * data.dt;

    if (p.pos.y >= data.reset_y) {
      uint seed  = uint(p.lifetime.w); // lifetime.w == instance seed

      // Generate random wait time between 0 and x seconds
      float avg_fallspeed = 10.0;
      float wait = rand(seed);

      // Only reset particle if lifetime.x exceeded wait time
      if (p.lifetime.x >= wait) {
        p.pos.y       = data.reset_y;
        p.vel.y       = rand(seed + 1u) * avg_fallspeed;  // separate seed for velocity
        p.lifetime.x  = 0.0;
        p.lifetime.y  = 1.0;
        p.color.a     = 0.0;
      }
    }

    // Write back to global memory
    p_buf.particles[gid] = p;
}
@end
