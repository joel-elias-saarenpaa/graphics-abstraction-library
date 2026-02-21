#include <stdlib.h> // exit(), EXIT_FAILURE, EXIT_SUCCESS
#include <stdio.h>  // fprint()
#include <stdint.h> // uint16_t
#include <time.h>

#define GFX_IMPL
#define GFX_DEBUG
#define GFX_OPENGL_CORE
// #define GFX_VULKAN
#include "gfx.h"

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <vecmath.h>

static float cam_yaw               = 0.0f;
static float cam_pitch             = 0.0f;
static float cam_distance          = 800.0f;
static float original_cam_distance = 800.0f;
static float cam_distance_target   = 800.0f;
static vec3_t original_cam_target  = {278.0f, 273.0f, 279.6f};
static vec3_t cam_target           = {278.0f, 273.0f, 279.6f};

static double last_mouse_x = 0, last_mouse_y = 0;
static bool dragging_orbit = false;

typedef struct {
  vec3_t pos;
  vec3_t normal;
} vertex_t;

typedef struct {
  vertex_t vertices[3];
} triangle_t;

typedef struct {
  mat44_t view;
  mat44_t proj;
} cam_uniforms_t;

// Cornell Box geometry

// clang-format off

// Each triangle is 9 floats: v0(xyz) v1(xyz) v2(xyz)
// Quads are split into 2 triangles (0,1,2) and (0,2,3)
// Material indices: 0=white, 1=green, 2=red, 3=light

// Helper macro: quad (4 vertices) -> 2 triangles
// Layout per row: x0,y0,z0, x1,y1,z1, x2,y2,z2, x3,y3,z3
// Triangle 1: v0,v1,v2  Triangle 2: v0,v2,v3


// Total vertices: 96 (32 triangles x 3 vertices)
// Normals are precalculated face normals
static const vertex_t cornell_box_vertices[] = {
  // FLOOR (mat=0)
  [0]  = {.pos={552.8f,0.0f,  0.0f}, .normal={0.000000f, 1.000000f,  0.000000f}}, // tri1
  [1]  = {.pos={  0.0f,0.0f,  0.0f}, .normal={0.000000f, 1.000000f,  0.000000f}},
  [2]  = {.pos={  0.0f,0.0f,559.2f}, .normal={0.000000f, 1.000000f,  0.000000f}},
  [3]  = {.pos={  0.0f,0.0f,559.2f}, .normal={0.000000f, 1.000000f,  0.000000f}}, // tri2
  [4]  = {.pos={549.6f,0.0f,559.2f}, .normal={0.000000f, 1.000000f,  0.000000f}},
  [5]  = {.pos={552.8f,0.0f,  0.0f}, .normal={0.000000f, 1.000000f,  0.000000f}},

  // LIGHT (mat=3)
  [6]  = {.pos={343.0f,548.8f,227.0f}, .normal={0.000000f,-1.000000f, 0.000000f}}, // tri1
  [7]  = {.pos={343.0f,548.8f,332.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  [8]  = {.pos={213.0f,548.8f,332.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  [9]  = {.pos={213.0f,548.8f,332.0f}, .normal={0.000000f,-1.000000f, 0.000000f}}, // tri2
  [10] = {.pos={213.0f,548.8f,227.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  [11] = {.pos={343.0f,548.8f,227.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},

  // CEILING (mat=0)
  [12] = {.pos={556.0f,548.8f,  0.0f}, .normal={0.000000f,-1.000000f, 0.000000f}}, // tri1
  [13] = {.pos={556.0f,548.8f,559.2f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  [14] = {.pos={  0.0f,548.8f,559.2f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  [15] = {.pos={  0.0f,548.8f,559.2f}, .normal={0.000000f,-1.000000f, 0.000000f}}, // tri2
  [16] = {.pos={  0.0f,548.8f,  0.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},
  [17] = {.pos={556.0f,548.8f,  0.0f}, .normal={0.000000f,-1.000000f, 0.000000f}},

  // BACK WALL (mat=0)
  [18] = {.pos={549.6f,  0.0f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}}, // tri1
  [19] = {.pos={  0.0f,  0.0f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}},
  [20] = {.pos={  0.0f,548.8f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}},
  [21] = {.pos={  0.0f,548.8f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}}, // tri2
  [22] = {.pos={556.0f,548.8f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}},
  [23] = {.pos={549.6f,  0.0f,559.2f}, .normal={0.000000f, 0.000000f,-1.000000f}},

  // RIGHT WALL (green, mat=1)
  [24] = {.pos={0.0f,  0.0f,559.2f}, .normal={1.000000f, 0.000000f, 0.000000f}}, // tri1
  [25] = {.pos={0.0f,  0.0f,  0.0f}, .normal={1.000000f, 0.000000f, 0.000000f}},
  [26] = {.pos={0.0f,548.8f,  0.0f}, .normal={1.000000f, 0.000000f, 0.000000f}},
  [27] = {.pos={0.0f,548.8f,  0.0f}, .normal={1.000000f, 0.000000f, 0.000000f}}, // tri2
  [28] = {.pos={0.0f,548.8f,559.2f}, .normal={1.000000f, 0.000000f, 0.000000f}},
  [29] = {.pos={0.0f,  0.0f,559.2f}, .normal={1.000000f, 0.000000f, 0.000000f}},

  // LEFT WALL (red, mat=2)
  [30] = {.pos={552.8f,  0.0f,  0.0f}, .normal={-0.999916f, 0.011661f,-0.005722f}}, // tri1
  [31] = {.pos={549.6f,  0.0f,559.2f}, .normal={-0.999916f, 0.011661f,-0.005722f}},
  [32] = {.pos={556.0f,548.8f,559.2f}, .normal={-0.999916f, 0.011661f,-0.005722f}},
  [33] = {.pos={556.0f,548.8f,559.2f}, .normal={-0.999983f, 0.005831f, 0.000000f}}, // tri2
  [34] = {.pos={556.0f,548.8f,  0.0f}, .normal={-0.999983f, 0.005831f, 0.000000f}},
  [35] = {.pos={552.8f,  0.0f,  0.0f}, .normal={-0.999983f, 0.005831f, 0.000000f}},

  // SHORT BLOCK top (mat=0)
  [36] = {.pos={130.0f,165.0f, 65.0f}, .normal={0.000000f, 1.000000f, 0.000000f}}, // tri1
  [37] = {.pos={ 82.0f,165.0f,225.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  [38] = {.pos={240.0f,165.0f,272.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  [39] = {.pos={240.0f,165.0f,272.0f}, .normal={0.000000f, 1.000000f, 0.000000f}}, // tri2
  [40] = {.pos={290.0f,165.0f,114.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  [41] = {.pos={130.0f,165.0f, 65.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},

  // SHORT BLOCK right (mat=0)
  [42] = {.pos={290.0f,  0.0f,114.0f}, .normal={0.953400f, 0.000000f, 0.301709f}}, // tri1
  [43] = {.pos={290.0f,165.0f,114.0f}, .normal={0.953400f, 0.000000f, 0.301709f}},
  [44] = {.pos={240.0f,165.0f,272.0f}, .normal={0.953400f, 0.000000f, 0.301709f}},
  [45] = {.pos={240.0f,165.0f,272.0f}, .normal={0.953400f, 0.000000f, 0.301709f}}, // tri2
  [46] = {.pos={240.0f,  0.0f,272.0f}, .normal={0.953400f, 0.000000f, 0.301709f}},
  [47] = {.pos={290.0f,  0.0f,114.0f}, .normal={0.953400f, 0.000000f, 0.301709f}},

  // SHORT BLOCK front (mat=0)
  [48] = {.pos={130.0f,  0.0f, 65.0f}, .normal={0.292826f, 0.000000f,-0.956166f}}, // tri1
  [49] = {.pos={130.0f,165.0f, 65.0f}, .normal={0.292826f, 0.000000f,-0.956166f}},
  [50] = {.pos={290.0f,165.0f,114.0f}, .normal={0.292826f, 0.000000f,-0.956166f}},
  [51] = {.pos={290.0f,165.0f,114.0f}, .normal={0.292826f, 0.000000f,-0.956166f}}, // tri2
  [52] = {.pos={290.0f,  0.0f,114.0f}, .normal={0.292826f, 0.000000f,-0.956166f}},
  [53] = {.pos={130.0f,  0.0f, 65.0f}, .normal={0.292826f, 0.000000f,-0.956166f}},

  // SHORT BLOCK left (mat=0)
  [54] = {.pos={ 82.0f,  0.0f,225.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}}, // tri1
  [55] = {.pos={ 82.0f,165.0f,225.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}},
  [56] = {.pos={130.0f,165.0f, 65.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}},
  [57] = {.pos={130.0f,165.0f, 65.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}}, // tri2
  [58] = {.pos={130.0f,  0.0f, 65.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}},
  [59] = {.pos={ 82.0f,  0.0f,225.0f}, .normal={-0.957826f, 0.000000f,-0.287348f}},

  // SHORT BLOCK back (mat=0)
  [60] = {.pos={240.0f,  0.0f,272.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}}, // tri1
  [61] = {.pos={240.0f,165.0f,272.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}},
  [62] = {.pos={ 82.0f,165.0f,225.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}},
  [63] = {.pos={ 82.0f,165.0f,225.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}}, // tri2
  [64] = {.pos={ 82.0f,  0.0f,225.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}},
  [65] = {.pos={240.0f,  0.0f,272.0f}, .normal={-0.285121f, 0.000000f, 0.958492f}},

  // TALL BLOCK top (mat=0)
  [66] = {.pos={423.0f,330.0f,247.0f}, .normal={0.000000f, 1.000000f, 0.000000f}}, // tri1
  [67] = {.pos={265.0f,330.0f,296.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  [68] = {.pos={314.0f,330.0f,456.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  [69] = {.pos={314.0f,330.0f,456.0f}, .normal={0.000000f, 1.000000f, 0.000000f}}, // tri2
  [70] = {.pos={472.0f,330.0f,406.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},
  [71] = {.pos={423.0f,330.0f,247.0f}, .normal={0.000000f, 1.000000f, 0.000000f}},

  // TALL BLOCK right (mat=0)
  [72] = {.pos={423.0f,  0.0f,247.0f}, .normal={0.955649f, 0.000000f,-0.294508f}}, // tri1
  [73] = {.pos={423.0f,330.0f,247.0f}, .normal={0.955649f, 0.000000f,-0.294508f}},
  [74] = {.pos={472.0f,330.0f,406.0f}, .normal={0.955649f, 0.000000f,-0.294508f}},
  [75] = {.pos={472.0f,330.0f,406.0f}, .normal={0.955649f, 0.000000f,-0.294508f}}, // tri2
  [76] = {.pos={472.0f,  0.0f,406.0f}, .normal={0.955649f, 0.000000f,-0.294508f}},
  [77] = {.pos={423.0f,  0.0f,247.0f}, .normal={0.955649f, 0.000000f,-0.294508f}},

  // TALL BLOCK back (mat=0)
  [78] = {.pos={472.0f,  0.0f,406.0f}, .normal={0.301709f, 0.000000f, 0.953400f}}, // tri1
  [79] = {.pos={472.0f,330.0f,406.0f}, .normal={0.301709f, 0.000000f, 0.953400f}},
  [80] = {.pos={314.0f,330.0f,456.0f}, .normal={0.301709f, 0.000000f, 0.953400f}},
  [81] = {.pos={314.0f,330.0f,456.0f}, .normal={0.301709f, 0.000000f, 0.953400f}}, // tri2
  [82] = {.pos={314.0f,  0.0f,456.0f}, .normal={0.301709f, 0.000000f, 0.953400f}},
  [83] = {.pos={472.0f,  0.0f,406.0f}, .normal={0.301709f, 0.000000f, 0.953400f}},

  // TALL BLOCK left (mat=0)
  [84] = {.pos={314.0f,  0.0f,456.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}}, // tri1
  [85] = {.pos={314.0f,330.0f,456.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}},
  [86] = {.pos={265.0f,330.0f,296.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}},
  [87] = {.pos={265.0f,330.0f,296.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}}, // tri2
  [88] = {.pos={265.0f,  0.0f,296.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}},
  [89] = {.pos={314.0f,  0.0f,456.0f}, .normal={-0.956166f, 0.000000f, 0.292826f}},

  // TALL BLOCK front (mat=0)
  [90] = {.pos={265.0f,  0.0f,296.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}}, // tri1
  [91] = {.pos={265.0f,330.0f,296.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}},
  [92] = {.pos={423.0f,330.0f,247.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}},
  [93] = {.pos={423.0f,330.0f,247.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}}, // tri2
  [94] = {.pos={423.0f,  0.0f,247.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}},
  [95] = {.pos={265.0f,  0.0f,296.0f}, .normal={-0.296209f, 0.000000f,-0.955123f}},
};

// Per triangle
static const int cornell_box_material_indices[] = {
  0, 0,       // floor
  3, 3,       // light
  0, 0,       // ceiling
  0, 0,       // back wall
  1, 1,       // right wall (green)
  2, 2,       // left wall (red)
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // short block (5 faces x 2 tris)
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  // tall block  (5 faces x 2 tris)
};

// Total triangles
static const int cornell_box_triangle_count = sizeof(cornell_box_material_indices) / sizeof(int);

// Total vertices
static const int cornell_box_vertex_count = sizeof(cornell_box_vertices) / sizeof(vertex_t);

// Materials: albedo RGB + emission RGB
// Index: 0=white, 1=green, 2=red, 3=light
static const float cornell_box_materials[][6] = {
  { 0.73f, 0.73f, 0.73f,   0.0f,  0.0f,  0.0f },  // 0: white
  { 0.12f, 0.45f, 0.15f,   0.0f,  0.0f,  0.0f },  // 1: green
  { 0.65f, 0.05f, 0.05f,   0.0f,  0.0f,  0.0f },  // 2: red
  { 0.73f, 0.73f, 0.73f,  15.0f, 15.0f, 15.0f },  // 3: light
};

// clang-format on 

cam_uniforms_t get_camera_state(GLFWwindow* window, int w, int h, float dt){
  double mouse_x, mouse_y;

  glfwGetCursorPos(window, &mouse_x, &mouse_y);

  // Orbital drag 
  if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS ||
      glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS ||
      glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
    if (dragging_orbit) {
      float dx = (float)(mouse_x - last_mouse_x) * 0.3f;
      float dy = (float)(mouse_y - last_mouse_y) * 0.3f;
      cam_yaw += dx;
      cam_pitch += dy;
      cam_pitch = fmaxf(-89.0f, fminf(89.0f, cam_pitch));
    }
    dragging_orbit = true;
  } else {
    dragging_orbit = false;
  }
  last_mouse_x = mouse_x;
  last_mouse_y = mouse_y;

  float fov        = vecmath_radians(60.0f);
  float aspect     = (float)w / (float)h;
  mat44_t cam_proj = mat44_perspective_fov_rh(fov, aspect, 0.1f, 10000.0f);

  float yaw_r   = vecmath_radians(cam_yaw);
  float pitch_r = vecmath_radians(cam_pitch);

  // Lerp zoom
  float lerp_speed = 1.0f - powf(0.001f, (float)dt);
  cam_distance =
    cam_distance + (cam_distance_target - cam_distance) * lerp_speed;

  // Reset
  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
    cam_distance        = original_cam_distance;
    cam_distance_target = original_cam_distance;
    cam_target          = original_cam_target;
    cam_pitch           = 0;
    cam_yaw             = 0;
    pitch_r             = 0;
    yaw_r               = 0;
  }

  const vec3_t world_up = {0.0f, 1.0f, 0.0f};

  vec3_t cam_pos = {
    .x = cam_target.x + cam_distance * cosf(pitch_r) * sinf(yaw_r),
    .y = cam_target.y + cam_distance * sinf(pitch_r),
    .z = cam_target.z - cam_distance * cosf(pitch_r) * cosf(yaw_r),
  };

  mat44_t cam_view = mat44_look_at_rh(cam_pos, cam_target, world_up);

  cam_uniforms_t cam_uniforms = {
    .proj = cam_proj,
    .view = cam_view,
  };

  return cam_uniforms;
}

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


static void scroll_callback(
  GLFWwindow *window, double xoffset, double yoffset) {
  (void)xoffset;
  float *dist_target = (float *)glfwGetWindowUserPointer(window);
  float step         = 200.0f;
  *dist_target -= (float)yoffset * step;
  *dist_target = fmaxf(10.0f, *dist_target); // don't go negative
}

GLFWwindow *make_glfw_window(const char *title, int window_w, int window_h) {
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWmonitor *monitor    = glfwGetPrimaryMonitor();
  const GLFWvidmode *mode = glfwGetVideoMode(monitor);
  glfwWindowHint(GLFW_RED_BITS, mode->redBits);
  glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
  glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
  glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

  GLFWwindow *window = NULL;

  const int window_mode = 0;
  switch (window_mode) {
  case 0: {
    // Windowed fullscreen
    window_w = mode->width;
    window_h = mode->height;
    break;
  }
  case 1: {
    // Windowed
    monitor = NULL;
    break;
  }
  }
  window = glfwCreateWindow(window_w, window_h, title, monitor, NULL);

  if (window) {
    glfwMakeContextCurrent(window);

    int version = gladLoadGL();
    if (version == 0) {
      printf("Failed to initialize OpenGL context\n");
      glfwDestroyWindow(window);
      return NULL;
    }
    glfwSetKeyCallback(window, key_callback);

    glfwSetWindowUserPointer(window, &cam_distance_target);
    glfwSetScrollCallback(window, scroll_callback);

    glfwSwapInterval(1); // vsync
  }

  return window;
}

double get_time_seconds() {
  struct timespec ts;
  timespec_get(&ts, TIME_UTC);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(void) {
  glfwSetErrorCallback(error_callback);

  if (!glfwInit())
    exit(EXIT_FAILURE);

  GLFWwindow *window = make_glfw_window("Path Tracing Example", 1600, 900);
  if (!window) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  gfx_init(&(gfx_config){.env = {.opengl = {0}}});

  gfx_buffer cornell_box_vbuf = gfx_make_buf(&(gfx_buffer_desc){
    .data  = cornell_box_vertices,
    .size  = sizeof(cornell_box_vertices),
    .type  = GFX_TYPE_VERTEX,
    .usage = GFX_USAGE_STATIC,
  });

  gfx_shader cornell_box_directlight_shader = gfx_make_shader(&(gfx_shader_desc){
    .vert = "#version 460 core\n"
            "layout (location = 0) in vec3 v_pos;\n"
            "layout (location = 1) in vec3 v_normal;\n"
            "uniform mat4 view;\n"
            "uniform mat4 proj;\n"
            "out vec3 pos;\n"
            "out vec3 normal;\n"
            "void main()\n"
            "{\n"
            "   vec4 mvp_pos = proj * view * vec4(v_pos.x, v_pos.y, v_pos.z, 1.0);\n"
            "   gl_Position = mvp_pos;\n"
            "   pos    = v_pos;\n"
            "   normal = v_normal;\n"
            "}\0",
    .frag = "#version 460 core\n"
            "in vec3 pos;\n"
            "in vec3 normal;\n"
            "out vec4 FragColor;\n"
            "void main()\n"
            "{\n"
            "   vec3 lightCol = vec3(1.0, 0.9, 0.7);\n"
            "   vec3 lightPos = vec3(278.0, 548.8, 279.5);\n"
            "   vec3 toLight  = lightPos - pos;\n"
            "   float dist    = length(toLight);\n"
            "   vec3 lightDir = toLight / dist;\n"
            "   float ndotl   = max(dot(normal, lightDir), 0.0);\n"
            "   ndotl         = mix(0.1, 1.0, ndotl);\n"
            "\n"
            "   float falloff = 1.0 / (1.0 + dist * 0.0001);\n"
            "\n"
            "   vec3 baseCol  = vec3(1.0, 1.0, 1.0);\n"
            "   vec3 ambient  = vec3(0.05, 0.07, 0.1);\n"
            "   vec3 diffuse  = baseCol * lightCol * ndotl * falloff;\n"
            "\n"
            "   FragColor     = vec4(ambient + diffuse, 1);\n"
            "}\n\0",
    .attributes =
      {
        [0] =
          {
            .glsl_name = "v_pos",
            .format    = GFX_VERTEX_FORMAT_VEC3,
          },
        [1] =
          {
            .glsl_name = "v_normal",
            .format    = GFX_VERTEX_FORMAT_VEC3,
          },
      },
    .uniform_blocks[0] = {
      .stage = GFX_SHADERSTAGE_FRAGMENT,
      .size = sizeof(mat44_t)*2,
      .glsl_uniforms = {
        [0] = {.glsl_name = "view", .format = GFX_UNIFORM_FORMAT_MAT4},
        [1] = {.glsl_name = "proj", .format = GFX_UNIFORM_FORMAT_MAT4},
      },
    },
  });

  gfx_pipeline cornell_box_directlight_pipeline = gfx_make_pipeline(&(gfx_pipeline_desc){
    .shader = cornell_box_directlight_shader,
    .attributes =
      {
        [0] = {.format = GFX_VERTEX_FORMAT_VEC3},
        [1] = {.format = GFX_VERTEX_FORMAT_VEC3},
      },
    .primitive = GFX_PRIMITIVE_TRIANGLES,
    .depth = {
      .is_test = true,
      .is_write = true,
      .pixel_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .compare_func = GFX_COMPARE_LEQUAL,
    },
    .cull = GFX_CULL_BACK,
    .polygon_offset = true,
    .polygon_offset_factor = 1.0f,
    .polygon_offset_units = 1.0f,
  });

  double t0 = get_time_seconds();
  while (!glfwWindowShouldClose(window)) {
    double t1 = get_time_seconds();
    double dt = t1 - t0;
    t0        = t1;

    int w, h;
    glfwGetFramebufferSize(window, &w, &h);

    gfx_pass pass = {
      .width        = w,
      .height       = h,
      .color_format = GFX_PIXELFORMAT_RGBA8,
      .depth_format = GFX_PIXELFORMAT_DEPTH_STENCIL,
      .swapchain    = {.opengl = {.framebuffer = 0}},
    };
    gfx_begin_pass(&pass);
    gfx_use_pipeline(&cornell_box_directlight_pipeline);

    const cam_uniforms_t cam_uniforms = get_camera_state(window, w, h, dt);
    gfx_use_uniforms(0, &cam_uniforms, sizeof(cam_uniforms));
    gfx_use_bindings(&(gfx_bindings){
      .vertex_buffer = cornell_box_vbuf,
    });
    gfx_draw(0, cornell_box_vertex_count, 1);
    gfx_end_pass(&pass);

    gfx_flush();

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  gfx_shut();

  glfwDestroyWindow(window);
  glfwTerminate();
  exit(EXIT_SUCCESS);
} // end of "main"
