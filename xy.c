#include "globals.h"
#include "vulcrap.h"

#include "vulkan_init.h"

#include "ui.h"

#include "universe.h"
#include "socket.h"

///// fuck which of these we really need? some is in vulcra
#define VK_USE_PLATFORM_LINUX_KHR    //// #define VK_USE_PLATFORM_WIN32_KHR
#include <GLFW/glfw3.h>

static
void on_glfw_error(int error, const char* description) {
    nfo("GLFW error: %s\n", description);
}

static
void on_framebuffer_resize(GLFWwindow* window, int width, int height) {
    Ui_State *up = (Ui_State *) glfwGetWindowUserPointer(window);
    up->w = width; up->h = height;
}

static 
GLFWwindow *init_glfw_window(Ui_State *ui) {
    dbg("init_glfw_window()\n");
    if (!glfwInit())
        err_exit("Cannot initialize GLFW.");
    if (!glfwVulkanSupported())
        err_exit("GLFW failed to find the Vulkan loader.");

    glfwSetErrorCallback(on_glfw_error);
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE); /// forbid resizing, see below

    GLFWwindow *win = glfwCreateWindow(600, 600, "Vulkan", NULL, NULL);

    glfwSetWindowUserPointer(win, ui);
    glfwSetFramebufferSizeCallback(win, on_framebuffer_resize);
    glfwSetKeyCallback(win, on_key);
    glfwSetMouseButtonCallback(win, on_mouse_button);
    glfwSetCursorPosCallback(win, on_mouse_move);
    glfwSetScrollCallback(win, on_mouse_scroll);
    return win;
}

void ui_control( const Universe *u, 
                 Ui_State *ui, Control *c )
{
    int i = ui->tmp;
    if (i < u->n_things) { /// fuck provisiorisch
        c->thing = i;
        const Thing *t = &u->things[i];

//         cpvec3(t->x, ui->camera_pos);
        
        quat_rot_vec(ui->camera_ori, e₃, c->F);
        mulgleich_v3(ui->throttle*10, c->F);
    }
}

int main(int argc, char **argv) {
    int enable_validation = 1;

    Ui_State ui;
    Universe universe;
    Control control = { .thing = 0, .τ = {0, 0, 0}, .F = {0, 0, 0}, .pew = 0 };

    /// we need to call it here on the client also
    init_universe(&universe);

    init_ui_state(&ui);

    GLFWwindow *window = init_glfw_window(&ui); /// fuck does this have to come first?

    int sock = init_client_sock(argc, argv);

    init_rendering(window, enable_validation, &ui, &universe);

    //// history for init time with builtin universe:
    // 5b643e8f0f8c5e868f35952897523f5c1d43c55a, universe included, 0.05 - 0.1 where 0.1  0.1 is after immidate restart, 0.05 when somethign happens between runs
    nfo("done initializing %f\n", glfwGetTime());


    while (ui.not_quit && (!glfwWindowShouldClose(window))) {

        /// fuck the order of 1.poll events, 2.get server update 3. apply control to it
        /// is probably wrong?
        glfwPollEvents(); 

        int ret;
        ret = cl_send(sock, &control);
        ret = cl_recv(sock, &universe);

        ui_control(&universe, &ui, &control);
//         for (int i=0; i<universe.n_things;++i) {
//             memcpy(&universe.things[i].τ, &ui.torque, sizeof(vec3));
//         }
//         setvec3( ui.throttle, ui.throttle, ui.throttle, universe.things[3].F )
//         if (ui.tmp) {
//             vec3 fwd; 
//             vec3 dir;
//             quat_rot_vec(ui.camera_ori, (vec3) {0, 0, 20}, dir);
//             make_thing( &universe, 
//                         ui.camera_pos,
//                         dir,
//                         (vec4) {1, 0, 0, 0},
//                         (vec3) {40, 0, 20} );
//             ui.tmp = 0;
//             new_stuff(&universe);
//         }
//         evolve(&universe);

//         dbg("n_things %d\n", universe.n_things);
//         Thing *tit = &universe.things;
//         for (int i=0; i<universe.n_things;++i, ++tit) {
//             dbg("meshid %d", tit->mesh);
//             printvec3r(universe.things[i].x); endl;
//         }

        draw(&universe);
    }

    vulkan_cleanup();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
