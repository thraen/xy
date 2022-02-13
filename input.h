#pragma(once)

#include "globals.h"
#include <GLFW/glfw3.h>

static
void on_mouse_move( GLFWwindow* window,
                    double x, double y )
{
    dbg("x %f, y %f", x, y);

//     double cursor_x, cursor_y;
//     glfwGetCursorPos(window, &cursor_x, &cursor_y);
//     dbg("cursor_x %f, cursor_y %f", cursor_x, cursor_y);
}

static
void on_mouse_button( GLFWwindow* window,
                      int button, int action, int mods )
{
//     if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS)
//         popup_menu();
}

static void on_key( GLFWwindow* window,
                    int key, int scancode, int action, int mods )
{
//     if (key == GLFW_KEY_Q && action == GLFW_PRESS)
//         activate_airship();
}
