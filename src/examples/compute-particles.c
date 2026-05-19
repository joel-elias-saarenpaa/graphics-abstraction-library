#include "gfx/app/gfx_app.h"
#include "gfx/gfx_macros.h"
#include "gfx/platform/gfx_events.h"
#include "gfx/rendering/gfx_rendering.h"
#include <stddef.h>
#include <vecmath.h>

#include "geometry.glsl.h"
#include "particles.glsl.h"

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define NUM_PARTICLES 128
#define RESET_Y -5.0f

typedef struct {
  vec4_t pos;
  vec4_t color;
  vec4_t vel;
  vec4_t lifetime;
} particle_t;

typedef struct {
  vec3_t pos;
  vec2_t uv;
} vertex;

const vertex quad_vertices[] = {
  { .pos = { -0.5f, -0.5f, 0.5f }, .uv = { 0.0f, 0.0f } }, // bottom-left
  { .pos = { 0.5f, -0.5f, 0.5f }, .uv = { 1.0f, 0.0f } },  // bottom-right
  { .pos = { 0.5f, 0.5f, 0.5f }, .uv = { 1.0f, 1.0f } },   // top-right
  { .pos = { -0.5f, 0.5f, 0.5f }, .uv = { 0.0f, 1.0f } },  // top-left
};

const uint32_t quad_indices[] = {
  0, 1, 2, // bottom-left, bottom-right, top-right
  2, 3, 0  // top-right, top-left, bottom-left
};

typedef struct {
  float time;
  float dt;
  int num_particles;
  float gravity;
  float reset_y;
  uint64_t particles_ptr;
} particles_root_t;
_Static_assert( sizeof( particles_root_t ) % 8 == 0,
                "Root must be 8-byte aligned" );
_Static_assert( _Alignof( particles_root_t ) >= 8,
                "Root alignment must be >= 8" );

typedef struct {
  mat44_t mvp;       /* column-major 4x4                     */
  uint64_t vertices; /* BDA pointer → Vertex[]               */
  uint64_t indices;
  uint32_t num_indices;
  uint64_t particles_ptr;
  // uint32_t sampler_idx;
  // uint32_t texture_idx;
  // uint32_t _pad[4];
} geometry_root_t;
_Static_assert( sizeof( geometry_root_t ) % 8 == 0,
                "Root must be 8-byte aligned" );
_Static_assert( _Alignof( geometry_root_t ) >= 8,
                "Root alignment must be >= 8" );

typedef struct {
  vec3_t forward;
  vec3_t up;
  vec3_t pos;
} camera_t;

typedef struct {
  int window_width;
  int window_height;
  float time;
  camera_t cam;
  gfx_buffer vertex_buffer;
  gfx_buffer index_buffer;
  gfx_buffer particle_buffer;
  gfx_shader triangle_shader;
  gfx_pipeline render_pipeline;
  gfx_shader geometry_shader;
  gfx_pipeline geometry_pipeline;
} app_data_t;

static app_data_t *app = NULL;

static mat44_t calculate_mvp( void ) {
  mat44_t cam_view = mat44_look_at_rh(
    app->cam.pos, vec3_add( app->cam.pos, app->cam.forward ), app->cam.up );

  float aspect = (float)app->window_width / (float)app->window_height;
  float clip_near = 0.01f;
  float clip_far = 1000.0f;
  float view_height = 10.0f; // world units visible vertically
  float view_width = view_height * aspect;
  mat44_t cam_proj =
    mat44_ortho_rh( view_width, view_height, clip_near, clip_far );

  mat44_t model = mat44_identity();
  mat44_t mvp = mat44_mul_mat44( mat44_mul_mat44( model, cam_view ), cam_proj );

  return mvp;
}

static void init( void ) {
  app = GFX_ALLOC( sizeof( app_data_t ) );
  *app = ( app_data_t ){ 0 };
  GFX_ASSERT( app );

  app->window_width = WINDOW_WIDTH;
  app->window_height = WINDOW_HEIGHT;

  app->cam = ( camera_t ){
    .forward = { 0, 0, 1 },
    .up = { 0, 1, 0 },
    .pos = { 0, 0, -1 },
  };

  size_t particle_data_size = sizeof( particle_t ) * NUM_PARTICLES;
  particle_t *particles = GFX_ALLOC( particle_data_size );
  GFX_ASSERT( particles );
  for ( int i = 0; i < NUM_PARTICLES; i++ ) {
    particles[i].pos.x = ( ( (float)rand() / RAND_MAX - 0.5f ) * 10 );
    particles[i].pos.y = RESET_Y;
    particles[i].pos.z = 0.0f;
    particles[i].pos.w = 1.0f;

    particles[i].color.x = (float)rand() / RAND_MAX;
    particles[i].color.y = (float)rand() / RAND_MAX;
    particles[i].color.z = (float)rand() / RAND_MAX;
    particles[i].color.w = 0.0f;

    particles[i].vel.x = 0;
    particles[i].vel.y = 0;
    particles[i].vel.z = 0;
    particles[i].vel.w = 0;

    particles[i].lifetime.x = 0;
    particles[i].lifetime.y = 0;
    particles[i].lifetime.z = 0;
    particles[i].lifetime.w = (float)rand();
  }
  app->particle_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = particles,
    .size = particle_data_size,
  } );
  GFX_FREE( particles );

  app->triangle_shader = gfx_create_shader( particles_shader_desc() );
  app->render_pipeline = gfx_create_pipeline( &( gfx_pipeline_desc ){
    .shader = app->triangle_shader,
  } );

  app->vertex_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = quad_vertices,
    .size = sizeof( quad_vertices ),
  } );
  app->index_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = quad_indices,
    .size = sizeof( quad_indices ),
  } );

  gfx_blend blend_alpha = ( gfx_blend ){
    .enabled = true,
    .src_factor_rgb = GFX_BLEND_SRC_ALPHA,
    .dst_factor_rgb = GFX_BLEND_ONE_MINUS_SRC_ALPHA,
    .op_rgb = GFX_BLEND_ADD,
    .src_factor_alpha = GFX_BLEND_ONE,
    .dst_factor_alpha = GFX_BLEND_ONE_MINUS_SRC_ALPHA,
    .op_alpha = GFX_BLEND_ADD,
  };

  app->geometry_shader = gfx_create_shader( geometry_shader_desc() );
  app->geometry_pipeline = gfx_create_pipeline( &( gfx_pipeline_desc ){
    .shader = app->geometry_shader,
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .blend = blend_alpha,
  } );
}

static void frame( const float dt ) {
  gfx_event_t e = { 0 };
  while ( gfx_poll_event( &e ) ) {
    if ( e.type == EVENT_KEY_DOWN && e.key.type == KEY_ESCAPE ) {
      gfx_app_request_quit();
    } else if ( e.type == EVENT_RESIZE ) {
      int w = e.resize.width;
      int h = e.resize.height;
      if ( w > 0 && h > 0 ) {
        app->window_width = w;
        app->window_height = h;
      }
    }
  }

  app->time += dt;

  gfx_bump_reset();

  gfx_bump_alloc_t p_root_alloc =
    gfx_bump_alloc( sizeof( particles_root_t ), 8 );
  particles_root_t *r = (particles_root_t *)p_root_alloc.cpu_ptr;

  *r = ( particles_root_t ){
    .time = app->time,
    .dt = dt,
    .num_particles = NUM_PARTICLES,
    .gravity = 9.8f,
    .reset_y = RESET_Y,
    .particles_ptr = gfx_get_buffer_gpu_address( &app->particle_buffer ),
  };

  gfx_begin_compute();
  const int local_size_x = 64;
  const int num_groups_x = ( NUM_PARTICLES + local_size_x - 1 ) / local_size_x;
  gfx_dispatch_desc dispatch = {
    .pipeline = app->render_pipeline,
    .root_addr = p_root_alloc.gpu_addr,
    .group_count_x = num_groups_x,
    .group_count_y = 1,
    .group_count_z = 1,
  };
  gfx_dispatch( &dispatch );
  gfx_end_compute();

  gfx_begin_swapchain_render( &( gfx_swapchain_render ){
    .clear_color = { 0, 0, 0, 1 },
    .load_action = GFX_LOAD_ACTION_CLEAR,
    .store_action = GFX_STORE_ACTION_STORE,
  } );

  gfx_bump_alloc_t g_root_alloc =
    gfx_bump_alloc( sizeof( geometry_root_t ), 8 );
  geometry_root_t *g_r = (geometry_root_t *)g_root_alloc.cpu_ptr;

  *g_r = ( geometry_root_t ){
    .mvp = calculate_mvp(),
    .vertices = gfx_get_buffer_gpu_address( &app->vertex_buffer ),
    .indices = gfx_get_buffer_gpu_address( &app->index_buffer ),
    .num_indices = 6, /* for shader read safety */
    // .sampler_idx = gfx_get_sampler_heap_idx( &app->grid_tex_sampler ),
    // .texture_idx = gfx_get_texture_heap_idx( &app->grid_tex_view ),
    .particles_ptr = gfx_get_buffer_gpu_address( &app->particle_buffer ),
  };

  gfx_draw_desc d = {
    .pipeline = app->geometry_pipeline,
    .root_addr = g_root_alloc.gpu_addr,
    .num_elements = 6,
    .num_instances = NUM_PARTICLES,
  };

  gfx_draw( &d );

  gfx_end_swapchain_render();
}

static void shut( void ) {
  gfx_destroy_buffer( &app->vertex_buffer );
  gfx_destroy_buffer( &app->index_buffer );
  gfx_destroy_buffer( &app->particle_buffer );
  gfx_destroy_shader( &app->triangle_shader );
  gfx_destroy_pipeline( &app->render_pipeline );
  gfx_destroy_shader( &app->geometry_shader );
  gfx_destroy_pipeline( &app->geometry_pipeline );
  GFX_FREE( app );
}

gfx_app_config_t gfx_app_main( int argc, char **argv ) {
  return ( gfx_app_config_t ){
    .title = "Compute Particles",
    .width = WINDOW_WIDTH,
    .height = WINDOW_HEIGHT,
    .init = init,
    .frame = frame,
    .shut = shut,
  };
}
