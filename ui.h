#pragma once

//// fuck not in header
#include "globals.h"
#include "matrix.h"

#include <GLFW/glfw3.h>

typedef struct Ui_State {
    int w;
    int h;
    int not_quit;
    int mouse_mode; /// fuck enum

    float throttle; //fuck, make vec3?
    vec3 torque;
    int tmp;

    vec3 camera_pos;
    quaternion camera_ori; 
    vec3 camera_v; // fuck remove?
} Ui_State;

static
void init_ui_state(Ui_State *ui) {
    *ui = (Ui_State) {
        .not_quit    = 1,
        .mouse_mode  = 0,
        .throttle    = 0.0,
        .torque      = {0, 0, 0},
        .tmp         = 0,
        .camera_pos  = {0, 0, -3.5},
//         .camera_ori  = {0.0, 0.0, 0.0, -1.0},
        .camera_ori  = {1.0, 0.0, 0.0, 0.0},
//         .camera_v    = {0.0, 0.0, 0.0}
    };
}


    ///fuck unify with ubo.V
static void blah(Ui_State *ui, float ds, int i) {
    mat4 tmp;
    load_id4(tmp);
    ////fuck we compute all directions, but need only one
    quatrot_mat4(ui->camera_ori, tmp, tmp);

    ui->camera_pos[0] += tmp[i][0]*ds;
    ui->camera_pos[1] += tmp[i][1]*ds;
    ui->camera_pos[2] += tmp[i][2]*ds; /// fuck: forward in z-direction is different than xy

//     ui->camera_pos[i] += ds;

    dbg("\ncam dir\n");
    printmat4(tmp);
    dbg("cam pos ");
    printvec3r(ui->camera_pos);endl;
}

static
void blub(Ui_State *ui, float ds) {

    vec4 axisz; setvec4(0, 0, 0, 1, axisz);
    conjugate_by(ui->camera_ori, axisz, axisz); /// comment this to have fps camera

    /// fuck this is in local coordinates.
    /// it should be in global coordinates
    quaternion qrotz;
    eulerquat(ds, axisz[1], axisz[2], axisz[3], qrotz);
//     eulerquat(ds, 0.0, 0.0, 1.0, qrotz);
    mul_quat(qrotz, ui->camera_ori, ui->camera_ori);
//     printvec4r(ui->camera_ori); endl;
}



static double last_x_ = -1;
static double last_y_ = -1;

static
void on_mouse_move( GLFWwindow* window,
                    double x, double y )
{
    Ui_State *ui = (Ui_State *) glfwGetWindowUserPointer(window);

    /// fuck out of window, etc

//     dbg("last %4.1f, %4.1f\n", last_x_, last_y_);
//     dbg(" now %4.1f, %4.1f\n", x, y);

    if (ui->mouse_mode == 1) {
        double dx = (last_x_ - x); // / (float) ui->w;
        double dy = (last_y_ - y); // / (float) ui->h;

//         if (fabs(dx) < 10) dx = 0;
//         if (fabs(dy) < 10) dy = 0;
//         dbg("delt %4.1f, %4.1f\n", dx, dy);

        //// We map 2d dx-mouse movement to rotation around local y-axis and
        //// apply it to (global) orientation
        ////  - determine rotation axis: rotate local z
        ////    by the current global orientation
        ////  - make momentary movement quaternion from this axis and angle = dx
        ////  - multiply current orientation with momentary dx-quaternion

        //// fuck not recreate
        vec4 axisy; setvec4(0, 0, 1, 0, axisy);
        conjugate_by(ui->camera_ori, axisy, axisy); /// comment this to have fps camera

        quaternion qrotz;
        eulerquat(0.001*-dx, axisy[1], axisy[2], axisy[3], qrotz);
        mul_quat(qrotz, ui->camera_ori, ui->camera_ori);


        //// like above: map y-mouse movement to rotation around local x-axis

        vec4 axisx; setvec4(0, 1, 0, 0, axisx);
        conjugate_by(ui->camera_ori, axisx, axisx);

        quaternion qrotx;
        eulerquat(0.001* dy, axisx[1], axisx[2], axisx[3], qrotx);
        mul_quat(qrotx, ui->camera_ori, ui->camera_ori);
    }
    last_x_ = x;
    last_y_ = y;
}

static
void on_mouse_scroll( GLFWwindow* window,
                      double xoffset, double yoffset )
{
    Ui_State *ui = (Ui_State *) glfwGetWindowUserPointer(window);
//     dbg("on_mouse_scroll %f %f", xoffset, yoffset);
//     ui->camera_pos[2] -= yoffset*0.30;
    blah(ui, yoffset*0.30, 2);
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
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);//fuck: this isn't disabled. so we can also set it up once at init?
    }
    else {
        ui->mouse_mode = 0;
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        // Next line is because after glfwSetInputMode(..NORMAL), the next 
        // x, y mouse event will be at the point of the visual cursor. 
        // This will be the place where the cursor was last seen - generally 
        // different from last_x set with GLFW_CURSOR_DISABLED.
        glfwGetCursorPos(window, &last_x_, &last_y_);
    }
}


static
void on_key( GLFWwindow* window,
             int key, int scancode, int action, int mods )
{
    Ui_State *ui = (Ui_State *) glfwGetWindowUserPointer(window);
    if ((key == GLFW_KEY_Q || key == GLFW_KEY_ESCAPE) && action == GLFW_PRESS)
        ui->not_quit = 0;
        
    ui->camera_v[2]= 0;
    if (key == GLFW_KEY_E  &&  action != GLFW_RELEASE)
        blah(ui, +0.1, 2);
    else
    if (key == GLFW_KEY_D  &&  action != GLFW_RELEASE) // NOLINT
        blah(ui, -0.1, 2);

    if (key == GLFW_KEY_T  &&  action != GLFW_RELEASE) // NOLINT
        blah(ui, +0.1, 1);
    else
    if (key == GLFW_KEY_G  &&  action != GLFW_RELEASE)
        blah(ui, -0.1, 1);

    if (key == GLFW_KEY_F  &&  action != GLFW_RELEASE) // NOLINT
        blah(ui, +0.1, 0);
    else
    if (key == GLFW_KEY_S  &&  action != GLFW_RELEASE)
        blah(ui, -0.1, 0);

    if (key == GLFW_KEY_W  &&  action != GLFW_RELEASE) // NOLINT
        blub(ui, -0.01);
    else
    if (key == GLFW_KEY_R  &&  action != GLFW_RELEASE)
        blub(ui, +0.01);


    if (key == GLFW_KEY_SPACE) //NOLINT
        ui->throttle = 1.00 * (action != GLFW_RELEASE);

    if (key == GLFW_KEY_J)
        ui->torque[0] = 50.0 * (action != GLFW_RELEASE);
    if (key == GLFW_KEY_K)
        ui->torque[1] = 50.0 * (action != GLFW_RELEASE);
    if (key == GLFW_KEY_L)
        ui->torque[2] = 50.0 * (action != GLFW_RELEASE);

    if (key == GLFW_KEY_O)
        ui->tmp = ((ui->tmp+1) %3);
}

