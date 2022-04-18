#include "globals.h"
#include "vulcrap.h"

#include "vulkan_init.h"

#include "ui.h"

#include "universe.h"
#include "socket.h"

///// fuck which of these we really need? some is in vulcra
#define VK_USE_PLATFORM_LINUX_KHR    //// #define VK_USE_PLATFORM_WIN32_KHR
#include <GLFW/glfw3.h>

static Ui_State ui_; // fuck why global?
static Universe universe_; // fuck why global?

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

    window_ = glfwCreateWindow(600, 600, "Vulkan", NULL, NULL);

    glfwSetWindowUserPointer(window_, &ui_);
    glfwSetFramebufferSizeCallback(window_, on_framebuffer_resize);
    glfwSetKeyCallback(window_, on_key);
    glfwSetMouseButtonCallback(window_, on_mouse_button);
    glfwSetCursorPosCallback(window_, on_mouse_move);
    glfwSetScrollCallback(window_, on_mouse_scroll);
}

int main(int argc, char **argv) {
    ///fuck rename
    // fuck parse args for enable-validation
    int enable_validation = 1;

    init_ui_state(&ui_);

    init_glfw_window(); /// fuck does this have to come first?

    init_universe(&universe_); /// fuck we perhaps need a separate one for client and server
//     int sock = init_client_sock(argc, argv);

    init_rendering(window_, enable_validation, &ui_, &universe_);


    //// history for init time:
    // 5b643e8f0f8c5e868f35952897523f5c1d43c55a 0.05 - 0.1 where 0.1  0.1 is after immidate restart, 0.05 when somethign happens between runs
    nfo("done initializing %f\n", glfwGetTime());

    while (ui_.not_quit && (!glfwWindowShouldClose(window_))) {
        glfwPollEvents(); 

// #define MYMTU 508 // what do I know
//         int ret;
//         char buf[MYMTU];
//         ret = cl_send(sock, MYMTU, buf);
//         ret = cl_recv(sock, MYMTU, buf, &universe_);

//         setvec3( ui_.throttle,
//                  ui_.throttle,
//                  ui_.throttle,
//                  universe_.things[3].F )

//         universe_.things[0].τ[ui_.tmp] = ui_.torque[0];
//         universe_.things[0].τ[ui_.tmp] = ui_.torque[1];
//         universe_.things[0].τ[ui_.tmp] = ui_.torque[2];

//             memcpy(&universe_.things[ui_.tmp].τ, &ui_.torque, sizeof(vec3));
        for (int i=0; i<universe_.n_things;++i) {
            memcpy(&universe_.things[i].τ, &ui_.torque, sizeof(vec3));
        }

//         make_thing(universe_, x, v, θ, ω)

        if (ui_.tmp) {
            vec3 fwd; 
//             conjugate_by(ui_.camera_ori, 
            vec3 dir;
            quat_rot_vec(ui_.camera_ori, (vec3) {0, 0, 20}, dir);
            make_thing(
                    &universe_, 
//                     (vec3) {0.2, 0.2, 0},
                    ui_.camera_pos,
                    dir,
                    (vec4) {1, 0, 0, 0},
                    (vec3) {40, 0, 20}
                    );
            ui_.tmp = 0;
            new_stuff(&universe_);
        }

//         universe_.things[0].τ[ui_.tmp] = ui_.throttle;

        evolve(&universe_);

        draw(&universe_);
    }

    vulkan_cleanup();

    glfwDestroyWindow(window_);
    glfwTerminate();
    return 0;
}
