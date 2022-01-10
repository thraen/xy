#ifndef VULCRAP_H
#define VULCRAP_H

// void create_instance();
void init_glfw_window();
void init_graphics(bool enable_validation);

bool should_quit();

void poll_input();

void draw();

void cleanup();
#endif
