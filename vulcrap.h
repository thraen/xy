#pragma once

// void create_instance();
void init_glfw_window();


typedef struct GLFWwindow GLFWwindow;
struct Ui_State;

void init_rendering( GLFWwindow  *window,
                     bool enable_validation,
                     Ui_State *ui_state );

void draw();

void vulkan_cleanup();

