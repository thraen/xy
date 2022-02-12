
// #define GLM_FORCE_RADIANS
// #define GLM_FORCE_DEPTH_ZERO_TO_ONE
// #include <glm/vec4.hpp>
// #include <glm/mat4x4.hpp>

// #include <iostream>
// using namespace std;

#include "globals.h"
#include "vulcrap.h"

int main(int argc, char** argv) {
//     dbg("main\n");

    // fuck parse args for enable-validation
    init_graphics(false);

    while (!should_quit()) {
        poll_input();
        draw();
    }

    cleanup();
    return 0;
}
