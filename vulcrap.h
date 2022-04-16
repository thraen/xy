#pragma once

// void create_instance();
void init_glfw_window();

/// fwd dcl
typedef struct GLFWwindow GLFWwindow;
struct Ui_State;
struct Universe;

void init_rendering( GLFWwindow  *window,
                     int enable_validation,
                     const struct Ui_State *ui_state,
                     const struct Universe *u );

void draw(const struct Universe *, int newstuff);

void vulkan_cleanup();

