
// #define GLM_FORCE_RADIANS
// #define GLM_FORCE_DEPTH_ZERO_TO_ONE
// #include <glm/vec4.hpp>
// #include <glm/mat4x4.hpp>

// #include <iostream>
// using namespace std;

#include "globals.h"
#include "vulcrap.h"

#include "vulkan_init.h"

#include "ui.h"

///// fuck which of these we really need? some is in vulcra
#define VK_USE_PLATFORM_LINUX_KHR    //// #define VK_USE_PLATFORM_WIN32_KHR
#include <GLFW/glfw3.h>

static Ui_State ui_state_;

//// fuck hm do we need them here?
static GLFWwindow* window_ = NULL;

static
void on_glfw_error(int error, const char* description) {
    nfo("GLFW error: %s\n", description);
}

static
void on_framebuffer_resize(GLFWwindow* window, int width, int height) {
    Ui_State *up = (Ui_State *) glfwGetWindowUserPointer(window);
    up->w = width; up->h = height;
}

/// fuck input output globals
void init_glfw_window() {
    dbg("init_glfw_window()\n");
    if (!glfwInit())
        err_exit("Cannot initialize GLFW.");
    if (!glfwVulkanSupported())
        err_exit("GLFW failed to find the Vulkan loader.");

    glfwSetErrorCallback(on_glfw_error);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE); /// forbid resizing, see below

    window_ = glfwCreateWindow(600, 600, "Vulkan", nullptr, nullptr);

    glfwSetWindowUserPointer(window_, &ui_state_);
    glfwSetFramebufferSizeCallback(window_, on_framebuffer_resize);
    glfwSetKeyCallback(window_, on_key);
    glfwSetMouseButtonCallback(window_, on_mouse_button);
    glfwSetCursorPosCallback(window_, on_mouse_move);
    glfwSetScrollCallback(window_, on_mouse_scroll);
}

int main(int argc, char** argv) {
    ///fuck rename
    // fuck parse args for enable-validation
    int enable_validation = true;

    ui_state_ = { .should_quit=false,
                  .mouse_mode = 0,
                  .camera_pos = {0, 0, 0},
                  .camera_ori = {1.0, 0.0, 0.0, 0.0},
    };

    init_glfw_window(); /// fuck does this have to come first?

    init_rendering(window_, enable_validation, &ui_state_);

    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents(); 
        draw();
    }

    vulkan_cleanup();

    glfwDestroyWindow(window_);
    glfwTerminate();
    return 0;
}
