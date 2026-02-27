#ifndef PLATFORM_H_
#define PLATFORM_H_

#include <stdint.h> // uint32_t
#include <stdbool.h>

#ifndef PLAT_FILENAME
  #define PLAT_FILENAME                                                        \
    (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : __FILE__)
#endif

#ifndef PLAT_ASSERT
  #include <stdio.h>
  #include <string.h>
  #include <stdlib.h>

  #define PLAT_ASSERT(condition)                                               \
    do {                                                                       \
      if (!(condition)) {                                                      \
        fprintf(stderr, "[ASSERT_FAIL] [%s, %s, %d] (%s)\n", PLAT_FILENAME,    \
          __func__, __LINE__, #condition);                                     \
        abort();                                                               \
      }                                                                        \
    } while (0)
#endif

typedef struct _plat_window {
  uint32_t id;
} plat_window;

typedef struct _plat_window_config_t {

} plat_window_config_t;

// Compile-time constants
enum {
  PLAT_MAX_WINDOWS = 16,
};

void plat_init();
void plat_shut();

plat_window plat_make_window(const char *name, unsigned int w, unsigned int h);
void plat_del_window(plat_window plat_w);
void plat_load_gl(plat_window plat_w);
bool plat_is_window_open(plat_window plat_w);
void plat_begin_draw(plat_window plat_w, int *width, int *height);
void plat_end_draw(plat_window plat_w);
void plat_update_inputs();

#ifdef PLATFORM_IMPL

  #include <stdlib.h>
  #include <stdio.h>

  #ifdef PLATFORM_GLFW
    #include <glad/glad.h>
    #define GLFW_INCLUDE_NONE
    #include <GLFW/glfw3.h>

    #define PLAT_INVALID_WINDOW_ID PLAT_MAX_WINDOWS

typedef struct _plat_glfw_window_t {
  GLFWwindow *glfw_window;
} _plat_glfw_window_t;

typedef struct _glfw_platform_t {
  _plat_glfw_window_t windows[PLAT_MAX_WINDOWS];
  bool window_alive_idx[PLAT_MAX_WINDOWS];

} _platform_glfw_t;

static _platform_glfw_t *_glfw_plat;

static void error_callback(int error, const char *description) {
  (void)error;
  fprintf(stderr, "Error: %s\n", description);
}

void plat_init() {
  _glfw_plat = (_platform_glfw_t *)malloc(sizeof(_platform_glfw_t));

  for (int i = 0; i < PLAT_MAX_WINDOWS; i++) {
    _glfw_plat->windows[i]          = (_plat_glfw_window_t){0};
    _glfw_plat->window_alive_idx[i] = false;
  }

  glfwSetErrorCallback(error_callback);

  int init_success = glfwInit();
  PLAT_ASSERT(init_success == GLFW_TRUE);
}

void plat_shut() {
  PLAT_ASSERT(_glfw_plat);

  for (int i = 0; i < PLAT_MAX_WINDOWS; i++) {
    if (_glfw_plat->window_alive_idx[i]) {
      plat_del_window((plat_window){.id = i});
    }
  }

  free(_glfw_plat);
  glfwTerminate();
}

static void key_callback(
  GLFWwindow *window, int key, int scancode, int action, int mods) {
  (void)scancode;
  (void)mods;
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    glfwSetWindowShouldClose(window, GLFW_TRUE);
}

plat_window plat_make_window(const char *name, unsigned int w, unsigned int h) {
  PLAT_ASSERT(_glfw_plat);

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *glfw_window = glfwCreateWindow(w, h, name, NULL, NULL);
  if (!glfw_window) {
    return (plat_window){.id = PLAT_INVALID_WINDOW_ID};
  }

  glfwMakeContextCurrent(glfw_window);

  glfwSetKeyCallback(glfw_window, key_callback);

  glfwSwapInterval(1);

  for (int i = 0; i < PLAT_MAX_WINDOWS; i++) {
    if (!_glfw_plat->window_alive_idx[i]) {
      _glfw_plat->window_alive_idx[i] = true;

      _plat_glfw_window_t *w = &_glfw_plat->windows[i];

      // Initialize _plat_glfw_window_t
      *w             = (_plat_glfw_window_t){0};
      w->glfw_window = glfw_window;

      return (plat_window){.id = i};
    }
  }

  return (plat_window){.id = PLAT_INVALID_WINDOW_ID};
}

void plat_del_window(plat_window plat_w) {
  PLAT_ASSERT(_glfw_plat);
  PLAT_ASSERT(plat_w.id != PLAT_INVALID_WINDOW_ID);
  PLAT_ASSERT(_glfw_plat->window_alive_idx[plat_w.id]);

  _plat_glfw_window_t *w = &_glfw_plat->windows[plat_w.id];

  glfwDestroyWindow(w->glfw_window);

  *w = (_plat_glfw_window_t){0};

  _glfw_plat->window_alive_idx[plat_w.id] = false;
}

void plat_load_gl(plat_window plat_w) {
  PLAT_ASSERT(_glfw_plat);
  PLAT_ASSERT(plat_w.id != PLAT_INVALID_WINDOW_ID);
  PLAT_ASSERT(_glfw_plat->window_alive_idx[plat_w.id]);

  _plat_glfw_window_t *w = &_glfw_plat->windows[plat_w.id];

  glfwMakeContextCurrent(w->glfw_window);

  int version = gladLoadGL();
  PLAT_ASSERT(version != 0);

  glfwMakeContextCurrent(NULL);
}

bool plat_is_window_open(plat_window plat_w) {
  PLAT_ASSERT(_glfw_plat);
  PLAT_ASSERT(plat_w.id != PLAT_INVALID_WINDOW_ID);
  PLAT_ASSERT(_glfw_plat->window_alive_idx[plat_w.id]);

  _plat_glfw_window_t *w = &_glfw_plat->windows[plat_w.id];

  return !glfwWindowShouldClose(w->glfw_window);
}

void plat_begin_draw(plat_window plat_w, int *width, int *height) {
  PLAT_ASSERT(_glfw_plat);
  PLAT_ASSERT(plat_w.id != PLAT_INVALID_WINDOW_ID);
  PLAT_ASSERT(_glfw_plat->window_alive_idx[plat_w.id]);

  _plat_glfw_window_t *w = &_glfw_plat->windows[plat_w.id];
  glfwMakeContextCurrent(w->glfw_window);
  glfwGetFramebufferSize(w->glfw_window, width, height);
}

void plat_end_draw(plat_window plat_w) {
  PLAT_ASSERT(_glfw_plat);
  PLAT_ASSERT(plat_w.id != PLAT_INVALID_WINDOW_ID);
  PLAT_ASSERT(_glfw_plat->window_alive_idx[plat_w.id]);

  _plat_glfw_window_t *w = &_glfw_plat->windows[plat_w.id];
  glfwSwapBuffers(w->glfw_window);
}

void plat_update_inputs() {
  glfwPollEvents();
}

  #endif // PLATFORM_GLFW

#endif // PLATFORM_IMPL

#endif // PLATFORM_H_
