#include <math.h>
#include <stdalign.h>
#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS
#include <stdio.h>  // fprint()
#include <stdint.h> // uint16_t
#include <time.h>   // srand(time), timespec

#define GFX_IMPL
#define GFX_DEBUG
#define GFX_OPENGL_CORE
// #define GFX_VULKAN
#include "gfx.h"

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <vecmath.h>

static void error_callback(int error, const char *description) {
  (void)error;
  fprintf(stderr, "Error: %s\n", description);
}

static void key_callback(
  GLFWwindow *window, int key, int scancode, int action, int mods) {
  (void)scancode;
  (void)mods;
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    glfwSetWindowShouldClose(window, GLFW_TRUE);
}

double get_time_seconds() {
  struct timespec ts;
  timespec_get(&ts, TIME_UTC);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

typedef struct {
  mat44_t view_proj;
} camera_t;

typedef struct {
  vec4_t pos;
  vec4_t color;
  vec4_t vel;
  vec4_t lifetime;
} particle_t;

typedef struct {
  float time;
  float dt;
  int num_particles;
  float gravity;
  float reset_y;
} particle_compute_params_t;

int main(void) {
  glfwSetErrorCallback(error_callback);

  if (!glfwInit())
    exit(EXIT_FAILURE);

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window = NULL;

  // Windowed
  const int window_w = 1600;
  const int window_h = 900;
  window             = glfwCreateWindow(
    window_w, window_h, "Compute-particles Example", NULL, NULL);
  if (!window) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  glfwSetKeyCallback(window, key_callback);

  glfwMakeContextCurrent(window);

  int version = gladLoadGL();
  if (version == 0) {
    printf("Failed to initialize OpenGL context\n");
    exit(EXIT_FAILURE);
  }

  glfwSwapInterval(1);

  gfx_init(&(gfx_config){
    .env = {.opengl = {}},
  });

  gfx_swapchain swapchain = {
    .opengl = {.framebuffer = 0},
  };

  srand(time(NULL));

  // right-handed directions:
  // right = +X (1,  0,  0)
  // up    = +Y (0,  1,  0)
  // dir   = -Z (0,  0, -1)

  vec3_t cam_pos        = {.x = 0, .y = 0, .z = 5}; // "eye"
  vec3_t cam_lookat_pos = {.x = 0, .y = 0, .z = 0}; // "at"
  float cam_dist        = vec3_distance(cam_pos, cam_lookat_pos);
  vec3_t cam_up_rh      = {.x = 0, .y = 1, .z = 0}; // right-handed "up"

  float fov       = vecmath_radians(60.0f);
  float aspect    = (float)window_w / (float)window_h;
  float clip_near = 0.01f;
  float clip_far  = 1000.0f;

  // Using right-handed matrices for OpenGL
  mat44_t cam_view = mat44_look_at_rh(cam_pos, cam_lookat_pos, cam_up_rh);
  mat44_t cam_proj = mat44_perspective_fov_rh(fov, aspect, clip_near, clip_far);
  mat44_t view_proj = mat44_mul_mat44(cam_view, cam_proj);

  camera_t cam = {.view_proj = view_proj};

  gfx_buffer camera_ssbo = gfx_make_buf(&(gfx_buffer_desc){
    .data  = &cam,
    .size  = sizeof(cam),
    .type  = GFX_TYPE_STORAGE,
    .usage = GFX_USAGE_DYNAMIC,
  });

  const int num_particles   = 128;
  const float reset_y       = -5.0f;
  size_t particle_data_size = sizeof(particle_t) * num_particles;

  // Using malloc, since stack allocation limit is likely 1MB
  particle_t *particle_data = malloc(particle_data_size);
  if (!particle_data)
    exit(EXIT_FAILURE);

  for (int i = 0; i < num_particles; i++) {
    particle_data[i].pos.x =
      (((float)rand() / RAND_MAX - 0.5f) * 2.0f) * (cam_dist + 1.5f);
    particle_data[i].pos.y = reset_y * 2;
    // (((float)rand() / RAND_MAX - 0.5f) * 2.0f) * (cam_dist - 1.0f);
    particle_data[i].pos.z = 0.0f;
    particle_data[i].pos.w = 1.0f;

    particle_data[i].color.x = (float)rand() / RAND_MAX;
    particle_data[i].color.y = (float)rand() / RAND_MAX;
    particle_data[i].color.z = (float)rand() / RAND_MAX;
    particle_data[i].color.w = 0.0f;

    particle_data[i].vel.x = 0;
    particle_data[i].vel.y = 0;
    particle_data[i].vel.z = 0;
    particle_data[i].vel.w = 0;

    particle_data[i].lifetime.x = 0;
    particle_data[i].lifetime.y = 0;
    particle_data[i].lifetime.z = 0;
    particle_data[i].lifetime.w = (float)rand();
  }

  gfx_buffer particle_ssbo = gfx_make_buf(&(gfx_buffer_desc){
    .data  = particle_data,
    .size  = particle_data_size,
    .type  = GFX_TYPE_STORAGE,
    .usage = GFX_USAGE_DYNAMIC,
  });

  // clang-format off
  uint32_t pixels[4*4] = {
    0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF, 0xFF808080,
    0xFF808080, 0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF,
    0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF, 0xFF808080,
    0xFF808080, 0xFFFFFFFF, 0xFF808080, 0xFFFFFFFF,
  };
  // clang-format on

  gfx_image grid_image = gfx_make_image(&(gfx_image_desc){
    .data         = &pixels,
    .size         = sizeof(pixels),
    .width        = 4,
    .height       = 4,
    .image_type   = GFX_IMAGETYPE_2D,
    .pixel_format = GFX_PIXELFORMAT_RGBA8,
  });

  gfx_view grid_texture_view = gfx_make_view(&(gfx_view_desc){
    .image     = grid_image,
    .view_type = GFX_VIEWTYPE_TEXTURE,
  });

  gfx_sampler grid_texture_sampler = gfx_make_sampler(&(gfx_sampler_desc){
    .min_filter    = GFX_FILTER_NEAREST,
    .mag_filter    = GFX_FILTER_NEAREST,
    .mipmap_filter = GFX_FILTER_NEAREST,
    .wrap_u        = GFX_WRAP_REPEAT,
    .wrap_v        = GFX_WRAP_REPEAT,
  });

  // clang-format off
  const float quad_vertices[] = {
    // positions          // colors (rgba)          // uvs
    -0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 0.0f, // bottom-left
     0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 0.0f, // bottom-right
     0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, // top-right
    -0.5f, -0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 0.0f, // bottom-left
     0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   1.0f, 1.0f, // top-right
    -0.5f,  0.5f, 0.0f,   1.0f, 1.0f, 1.0f, 1.0f,   0.0f, 1.0f,  // top-left
  };
  // clang-format on

  gfx_buffer quad_vertex_buffer = gfx_make_buf(&(gfx_buffer_desc){
    .data  = quad_vertices,
    .size  = sizeof(quad_vertices),
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_shader particle_compute_shader = gfx_make_shader(&(gfx_shader_desc){
    .compute = R"(
#version 460 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

uniform float time;
uniform float dt;
uniform int num_particles;
uniform float gravity;      // e.g., 9.8
uniform float reset_y;      // y threshold to reset

struct particle_t {
  vec4 pos;
  vec4 color;
  vec4 vel;
  vec4 lifetime;
};

layout (std430, binding = 0) buffer particles_ssbo {
  particle_t particles[];
};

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
    uint gid = gl_GlobalInvocationID.x;
    if (gid >= uint(num_particles)) return;

    particle_t p = particles[gid];

    // Update color 
    if(p.lifetime.x <= 0.01) {
      p.color.a = 0;
    }
    else {
      p.color.a = 1 - mix(0, p.lifetime.y, p.lifetime.x);
    }
    
    // Update lifetime
    p.lifetime.x += dt;

    // Apply gravity
    p.vel.y -= gravity * dt;

    // Update position
    p.pos.xy += p.vel.xy * dt;

    if (p.pos.y <= reset_y) {
      uint seed  = uint(p.lifetime.w); // lifetime.w == instance seed

      // Generate random wait time between 0 and x seconds
      float avg_fallspeed = 10.0;
      float wait = rand(seed);

      // Only reset particle if lifetime.x exceeded wait time
      if (p.lifetime.x >= wait) {
        p.pos.y       = -reset_y;
        p.vel.y       = -rand(seed + 1u) * avg_fallspeed;  // separate seed for velocity
        p.lifetime.x  = 0;
        p.lifetime.y  = 1.0;
        p.color.a     = 0;
      }
    }


    particles[gid] = p;
}

)",
    .uniform_blocks[0] =
      {
        // clang-format off
        .stage = GFX_SHADERSTAGE_COMPUTE,
        .size  = sizeof(particle_compute_params_t),
        .glsl_uniforms =
          {
            [0] = {.glsl_name = "time",          .format = GFX_UNIFORM_FORMAT_FLOAT},
            [1] = {.glsl_name = "dt",            .format = GFX_UNIFORM_FORMAT_FLOAT},
            [2] = {.glsl_name = "num_particles", .format = GFX_UNIFORM_FORMAT_INT},
            [3] = {.glsl_name = "gravity",       .format = GFX_UNIFORM_FORMAT_FLOAT},
            [4] = {.glsl_name = "reset_y",       .format = GFX_UNIFORM_FORMAT_FLOAT},

          },
      },
      // clang-format on 

    .shader_storages = {
      [0] = 
        {
          .stage = GFX_SHADERSTAGE_COMPUTE,
          .usage = GFX_READ_WRITE,
          .glsl_name = "particles_ssbo",
        },
      },
  });

  gfx_pipeline particle_compute_pipeline =
    gfx_make_pipeline(&(gfx_pipeline_desc){
      .is_compute = true,
      .shader     = particle_compute_shader,
    });

  
  gfx_shader geometry_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = R"(
#version 460 core

layout (location = 0) in vec3 v_pos;
layout (location = 1) in vec4 v_col0;
layout (location = 2) in vec2 v_texcoord0;

struct particle_t {
  vec4 pos;
  vec4 color;
  vec4 vel;
  vec4 lifetime;
};

layout (std430, binding = 0) buffer particles_ssbo {
  particle_t particles[];
};

layout (std430, binding = 1) buffer camera_ssbo {
    mat4 view_proj;
};

out vec2 uv;
out vec4 color;

void main() {
  vec4 v_pos4 = vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);
  vec4 p_pos  = particles[gl_InstanceID].pos;
  gl_Position = view_proj * (v_pos4 + p_pos);
  uv          = v_texcoord0;
  color       = v_col0 * particles[gl_InstanceID].color;
}
)",
    .frag = R"(
#version 460 core

uniform sampler2D tex;

in  vec2 uv;
in  vec4 color;

out vec4 frag_color;

void main() {
  frag_color = texture(tex, uv) * color;
}
)",
    .attributes =
      {
        [0] = {.glsl_name = "v_pos", .format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.glsl_name = "v_col0", .format = GFX_VERTEX_FORMAT_VEC4},
        [2] = {.glsl_name = "v_texcoord0", .format = GFX_VERTEX_FORMAT_VEC2},
      },
    .texture_samplers =
      {
        [0] =
          {
            .glsl_name    = "tex",
            .stage        = GFX_SHADERSTAGE_FRAGMENT,
            .view_slot = 0,
            .sampler_slot = 0,
          },
      },
    .shader_storages = {
      [0] = 
        {
          .stage = GFX_SHADERSTAGE_COMPUTE,
          .usage = GFX_READ_WRITE,
          .glsl_name = "particles_ssbo",
        },
      [1] = 
        {
          .stage = GFX_SHADERSTAGE_COMPUTE,
          .usage = GFX_READ_ONLY,
          .glsl_name = "camera_ssbo",
        },
      },
  });

  gfx_pipeline geometry_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = geometry_shader,
    .attributes = 
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.format = GFX_VERTEX_FORMAT_VEC4},
        [2] = {.format = GFX_VERTEX_FORMAT_VEC2},
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .colors[0] = {
      // How each color attachment stores its data in the framebuffer 
      .pixel_format = GFX_PIXELFORMAT_RGBA8,
      // Standard alpha blending
      .blend = { 
        .enabled = true,
        .src_factor_rgb   = GFX_BLEND_SRC_ALPHA,
        .dst_factor_rgb   = GFX_BLEND_ONE_MINUS_SRC_ALPHA,
        .op_rgb = GFX_BLEND_ADD,
        .src_factor_alpha = GFX_BLEND_ONE,
        .dst_factor_alpha = GFX_BLEND_ONE_MINUS_SRC_ALPHA,
        .op_alpha = GFX_BLEND_ADD,
      },
    },
  }); 

  double t0 = get_time_seconds();
  while (!glfwWindowShouldClose(window)) {
    double t1 = get_time_seconds();
    double dt = t1 - t0;
    t0        = t1;

    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    gfx_pass particle_compute_pass = {
      .is_compute = true,
    };
    gfx_begin_pass(&particle_compute_pass);
    gfx_use_pipeline(&particle_compute_pipeline);

    gfx_use_bindings(&(gfx_bindings){
      .storage_buffers[0] = particle_ssbo,
    });
    const int uniform_buffer_slot    = 0;
    particle_compute_params_t params = {
      .time          = (float)t1,
      .dt            = (float)dt,
      .num_particles = (int)num_particles,
      .gravity       = 9.8f,
      .reset_y       = reset_y,
    };
    gfx_use_uniforms(uniform_buffer_slot, &params, sizeof(params));
    const int local_size_x = 64;
    const int num_groups_x = (num_particles + local_size_x - 1) / local_size_x;
    gfx_dispatch(num_groups_x, 1, 1);
    gfx_end_pass(&particle_compute_pass);

    gfx_pass geometry_pass = {
      .width        = w,
      .height       = h,
      .color_format = GFX_PIXELFORMAT_RGBA8,
      .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .swapchain    = swapchain,
    };
    gfx_begin_pass(&geometry_pass);
    gfx_use_pipeline(&geometry_pipeline);
    gfx_use_bindings(&(gfx_bindings){
      .vertex_buffer = quad_vertex_buffer,
      .storage_buffers =
        {
          [0] = particle_ssbo,
          [1] = camera_ssbo,
        },
      .views[0]    = grid_texture_view,
      .samplers[0] = grid_texture_sampler,
    });
    const int instance_count = num_particles;
    gfx_draw(0, 6, instance_count); // instanced draw
    gfx_end_pass(&geometry_pass);

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
