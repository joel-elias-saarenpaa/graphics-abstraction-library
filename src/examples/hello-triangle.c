#include "gfx/app/gfx_app.h"
#include "gfx/gfx_macros.h"
#include "gfx/platform/gfx_events.h"
#include "gfx/rendering/gfx_rendering.h"
#include <stddef.h>
#include <vecmath.h>

#include "triangle.glsl.h"

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

typedef struct {
  vec3_t pos;
  vec4_t col;
} vertex;
_Static_assert( offsetof( vertex, pos ) == 0, "pos offset mismatch" );
_Static_assert( offsetof( vertex, col ) == 12, "col offset mismatch" );

const vertex tri_verts[] = {
  { .pos = { 0.0f, -0.333f, 0.0f }, .col = { 1.0f, 0.0f, 0.0f, 1.0f } },
  { .pos = { 0.5f, 0.333f, 0.0f }, .col = { 0.0f, 1.0f, 0.0f, 1.0f } },
  { .pos = { -0.5f, 0.333f, 0.0f }, .col = { 0.0f, 0.0f, 1.0f, 1.0f } },
};

/* To align structs correctly, ensure the size divided by the alignment
 * is not a fraction, e.g.72 / 16 = 4.5 (not aligned), where 80 / 16 = 5.   */
typedef struct {
  mat44_t mvp;       /* column-major 4x4                     */
  uint64_t vertices; /* BDA pointer → Vertex[]               */
  uint32_t num_vertices;
  uint32_t _pad;
} root_t;
_Static_assert( sizeof( root_t ) % 8 == 0, "Root must be 8-byte aligned" );
_Static_assert( _Alignof( root_t ) >= 8, "Root alignment must be >= 8" );

typedef struct {
  vec3_t forward;
  vec3_t up;
  vec3_t pos;
} camera_t;

typedef struct {
  float time;
  camera_t cam;
  gfx_buffer vertex_buffer;
  gfx_shader triangle_shader;
  gfx_pipeline pipeline;
} app_data_t;

static app_data_t *app = NULL;

static mat44_t calculate_mvp( void ) {
  mat44_t cam_view = mat44_look_at_rh(
    app->cam.pos, vec3_add( app->cam.pos, app->cam.forward ), app->cam.up );

  float aspect = (float)WINDOW_WIDTH / (float)WINDOW_HEIGHT;
  float clip_near = 0.01f;
  float clip_far = 1000.0f;
  float view_height = 2.0f; // world units visible vertically
  float view_width = view_height * aspect;
  mat44_t cam_proj =
    mat44_ortho_rh( view_width, view_height, clip_near, clip_far );

  mat44_t model = mat44_rotation_axis( app->cam.up, app->time );
  mat44_t mvp = mat44_mul_mat44( mat44_mul_mat44( model, cam_view ), cam_proj );

  return mvp;
}

static void init( void ) {
  app = GFX_ALLOC( sizeof( app_data_t ) );
  *app = ( app_data_t ){ 0 };
  GFX_ASSERT( app );

  app->cam = ( camera_t ){
    .forward = { 0, 0, 1 },
    .up = { 0, 1, 0 },
    .pos = { 0, 0, -1 },
  };

  app->vertex_buffer = gfx_create_buffer( &( gfx_buffer_desc ){
    .data = tri_verts,
    .size = sizeof( tri_verts ),
  } );

  app->triangle_shader = gfx_create_shader( triangle_shader_desc() );

  app->pipeline = gfx_create_pipeline( &( gfx_pipeline_desc ){
    .shader = app->triangle_shader,
  } );
}

static void frame( const float dt ) {
  gfx_event_t e = { 0 };
  while ( gfx_poll_event( &e ) ) {
    if ( e.type == EVENT_KEY_DOWN && e.key.type == KEY_ESCAPE ) {
      gfx_app_request_quit();
    }
  }

  app->time += dt;

  gfx_bump_reset();

  gfx_begin_render( &( gfx_render ){
    .colors[0] = { /* ASSUMING SWAHCPAIN ALWAYS FOR NOW */ },
  } );

  gfx_bump_alloc_t root_alloc = gfx_bump_alloc( sizeof( root_t ), 8 );
  GFX_ASSERT( ( root_alloc.gpu_addr % 8 ) == 0 );
  root_t *r = (root_t *)root_alloc.cpu_ptr;

  *r = ( root_t ){
    .mvp = calculate_mvp(),
    .vertices = gfx_get_buffer_gpu_address( &app->vertex_buffer ),
    .num_vertices = 3, /* for shader read safety */
  };

  gfx_draw_desc d = { 0 };
  d.pipeline = app->pipeline;
  d.root_addr = root_alloc.gpu_addr;
  d.num_vertices = 3;
  d.num_instances = 1;

  gfx_draw( &d );

  gfx_end_render();
}

static void shut( void ) {
  gfx_destroy_buffer( &app->vertex_buffer );
  gfx_destroy_shader( &app->triangle_shader );
  gfx_destroy_pipeline( &app->pipeline );
  GFX_FREE( app );
}

gfx_app_config_t gfx_app_main( int argc, char **argv ) {
  return ( gfx_app_config_t ){
    .title = "Hello Triangle",
    .width = WINDOW_WIDTH,
    .height = WINDOW_HEIGHT,
    .init = init,
    .frame = frame,
    .shut = shut,
  };
}
