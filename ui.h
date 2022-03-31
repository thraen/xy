#pragma once

//// fuck not in header
#include "globals.h"
#include "matrix.h"

#include <GLFW/glfw3.h>

typedef struct Ui_State {
    int w;
    int h;
    int should_quit;
    int mouse_mode; /// fuck make a enum
    float throttle;

    vec3 camera_pos;
    quaternion camera_ori; 
} Ui_State;

static
void init_ui_state(Ui_State *ui) {
    *ui = {
        .should_quit = false,
        .mouse_mode  = 0,
        .camera_pos  = {0, 0, 0},
        .camera_ori  = {1.0, 0.0, 0.0, 0.0},
    };
}

static
void on_mouse_move( GLFWwindow* window,
                    double x, double y )
{
    Ui_State *ui = (Ui_State *) glfwGetWindowUserPointer(window);

    /// fuck out of window, etc
static double last_x = -1;
static double last_y = -1;

//     dbg("%4.1f, %4.1f  ", last_x, last_y);
//     dbg("%4.1f, %4.1f\n", x, y);

    if (ui->mouse_mode == 1) {
        double dx = (last_x - x); // / (float) ui->w;
        double dy = (last_y - y); // / (float) ui->h;

        //// fuck not recreate
        quaternion qrotx;
        eulerquat(0.001*dx, 0.0, 1.0, 0.0, qrotx);

        quaternion qroty;
        eulerquat(0.001*-dy, 1.0, 0.0, 0.0, qroty);

        mul_quat(qrotx, ui->camera_ori, ui->camera_ori);
        mul_quat(qroty, ui->camera_ori, ui->camera_ori);
    }

    last_x = x;
    last_y = y;

//     double cursor_x, cursor_y;
//     glfwGetCursorPos(window, &cursor_x, &cursor_y);
//     dbg("cursor_x %f, cursor_y %f", cursor_x, cursor_y);
}

static
void on_mouse_scroll( GLFWwindow* window,
                      double xoffset, double yoffset )
{
    Ui_State *ui = (Ui_State *) glfwGetWindowUserPointer(window);
//     dbg("on_mouse_scroll %f %f", xoffset, yoffset);
    ui->camera_pos[2] -= yoffset*0.30;
}

static
void on_mouse_button( GLFWwindow* window,
                      int button, int action, int mods )
{
    Ui_State *ui = (Ui_State *) glfwGetWindowUserPointer(window);
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        /// fuck make an enum
        ui->mouse_mode = 1;

        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        //         if (glfwRawMouseMotionSupported())
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
    else {
        ui->mouse_mode = 0;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
}

static
void on_key( GLFWwindow* window,
             int key, int scancode, int action, int mods )
{
    Ui_State *ui = (Ui_State *) glfwGetWindowUserPointer(window);
    if (key == GLFW_KEY_Q && action == GLFW_PRESS)
        ui->should_quit = 1;
    else
    if (key == GLFW_KEY_W && action != GLFW_RELEASE)
        ui->camera_pos[2] -= 0.10;

    if (key == GLFW_KEY_S && action != GLFW_RELEASE) // NOLINT
        ui->camera_pos[2] += 0.10;
    else
    if (key == GLFW_KEY_A && action != GLFW_RELEASE)
        ui->camera_pos[0] += 0.10;

    if (key == GLFW_KEY_D && action != GLFW_RELEASE) //NOLINT
        ui->camera_pos[0] -= 0.10;

    if (key == GLFW_KEY_SPACE)
        ui->throttle = 1.00 * (action != GLFW_RELEASE);

}
