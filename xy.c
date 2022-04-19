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

    /// need to call it on client also
    init_universe(&universe_);

    int sock = init_client_sock(argc, argv);

    init_rendering(window_, enable_validation, &ui_, &universe_);

    //// history for init time with builtin universe:
    // 5b643e8f0f8c5e868f35952897523f5c1d43c55a, universe included, 0.05 - 0.1 where 0.1  0.1 is after immidate restart, 0.05 when somethign happens between runs
    nfo("done initializing %f\n", glfwGetTime());

    Control control = { .thing = 1, .τ = {0, 0, 1.2}, .F = {0, 0, 0}, .pew = 0 };

    while (ui_.not_quit && (!glfwWindowShouldClose(window_))) {
        glfwPollEvents(); 

        int ret;
        ret = cl_send(sock, &control);
        ret = cl_recv(sock, &universe_);

//         for (int i=0; i<universe_.n_things;++i) {
//             memcpy(&universe_.things[i].τ, &ui_.torque, sizeof(vec3));
//         }
//         setvec3( ui_.throttle, ui_.throttle, ui_.throttle, universe_.things[3].F )
//         if (ui_.tmp) {
//             vec3 fwd; 
//             vec3 dir;
//             quat_rot_vec(ui_.camera_ori, (vec3) {0, 0, 20}, dir);
//             make_thing( &universe_, 
//                         ui_.camera_pos,
//                         dir,
//                         (vec4) {1, 0, 0, 0},
//                         (vec3) {40, 0, 20} );
//             ui_.tmp = 0;
//             new_stuff(&universe_);
//         }
//         evolve(&universe_);

//         dbg("n_things %d\n", universe_.n_things);
//         Thing *tit = &universe_.things;
//         for (int i=0; i<universe_.n_things;++i, ++tit) {
//             dbg("meshid %d", tit->mesh);
//             printvec3r(universe_.things[i].x); endl;
//         }

        draw(&universe_);
    }

    vulkan_cleanup();

    glfwDestroyWindow(window_);
    glfwTerminate();
    return 0;
}
