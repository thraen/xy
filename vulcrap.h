#pragma once

#ifdef __cplusplus
extern "C" {
#endif


// void create_instance();
void init_glfw_window();

/// fwd dcl
typedef struct GLFWwindow GLFWwindow;
struct Ui_State;
struct Universe;

void init_rendering( GLFWwindow  *window,
                     int enable_validation,
                     const Ui_State *ui_state,
                     const Universe *u );

void draw(const Universe *);

void vulkan_cleanup();

#ifdef __cplusplus
}
#endif
