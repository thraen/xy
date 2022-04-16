#pragma once

// void create_instance();
void init_glfw_window();

typedef struct GLFWwindow GLFWwindow;
struct Ui_State;
struct Universe;

void init_rendering( GLFWwindow  *window,
                     int enable_validation,
                     const struct Ui_State *ui_state,
                     const struct Universe *u );

/// things added to the universe, we need to rerecord 
/// command buffers. 
//// fuck should that be in the interface? shouldn't that things be autoatically continously be detected by rendering
////      should it be in another thread?
void new_stuff(const struct Universe *u);

void draw(const struct Universe *);

void vulkan_cleanup();

