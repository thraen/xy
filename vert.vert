#version 450

#extension GL_EXT_debug_printf : enable

/// The strings resulting from a Debug Printf will, by default, be sent
/// to the debug callback which is either specified by the app, or by
/// default sent to stdout.
/// They are sent at the VK_DEBUG_REPORT_INFORMATION_BIT_EXT or
///                      VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT
/// level.
///  -> https://anki3d.org/debugprintf-vulkan/

layout(binding = 0) uniform UniformBufferObject {
    mat4 M;
    mat4 V;
    mat4 P;
} ubo;

layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_col; // attention: doubles need to slots. location increments step 2 then
layout(location = 2) in vec2 in_uv;

layout(location = 0) out vec3 out_col;
layout(location = 1) out vec2 out_uv;

// vec3 colors[3] = vec3[](
//     vec3(1.0, 0.0, 0.0),
//     vec3(0.0, 1.0, 0.0),
//     vec3(0.0, 0.0, 1.0)
// );

// vec2 positions[3] = vec2[](
//     vec2(0.0, -0.5),
//     vec2(0.5, 0.5),
//     vec2(-0.5, 0.5)
// );

# define _(m, i, j) m[j][i]
# define print4vec4(v0, v1, v2, v3)  \
    debugPrintfEXT("% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[0], v1[0], v2[0], v3[0]);\
    debugPrintfEXT("% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[1], v1[1], v2[1], v3[1]);\
    debugPrintfEXT("% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[2], v1[2], v2[2], v3[2]);\
    debugPrintfEXT("% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[3], v1[3], v2[3], v3[3]);\

# define printmat4(m) print4vec4(m[0], m[1], m[2], m[3])

void main() {

    mat4 m;
    m[0] = vec4(1.0,
                0.0,
                0.0,
                1.0);

//     _(m, 2,0) = 1;
//     m[0][2] = 1;

    m[1] = vec4(0.0,
                1.0,
                0.0,
                0.0);

    m[2] = vec4(0.0,
                0.0,
                1.0,
                0.0);

    m[3] = vec4(0.0,
                0.0,
                0.0,
                1.0);

    vec4 e1 = vec4(1.0, 0.0, 0.0, 0.0);

//     gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
//     fragColor = colors[gl_VertexIndex];

//     gl_Position = vec4(in_pos, 1.0);

//     gl_Position = ubo.M*vec4(in_pos, 1.0);


    vec4 tmp = vec4(in_pos, 1.0);
//     tmp.z += 0.9;
//     gl_Position = tmp;

//     gl_Position = tmp*ubo.M;
    gl_Position = ubo.M*tmp;

//     tmp.w += 3.1*tmp.z;

//     gl_Position = tmp;


//     debugPrintfEXT("%d % 1.2v4f\n", gl_VertexID, gl_Position );
//     debugPrintfEXT("% 1.1v3f % 1.2v4f\n", in_col, gl_Position );

    mat4 poop = ubo.P* ubo.M;
//     mat4 poop = ubo.M* ubo.P;

//     vec4 img = m*e1;

    vec4 fuck = ubo.M* vec4(1, 0, 0, 1);
    if (in_pos.y < 0.0 && in_pos.x < -0.3 && in_col.r > 0)  {
//         debugPrintfEXT("mat % 1.2v4f\n", ubo.M[0] );
//         debugPrintfEXT("fuk % 1.2v4f\n", ubo.P[0] );
        
//         debugPrintfEXT("mat % 1.2v4f\n", poop[0] );
//         debugPrintfEXT("mat % 1.2v4f\n", poop[1] );
//         debugPrintfEXT("mat % 1.2v4f\n", poop[2] );
//         debugPrintfEXT("mat % 1.2v4f\n", poop[3] );

        printmat4(poop);
//         print4vec4(m[0], m[1], m[2], m[3]);
//         debugPrintfEXT("mat % 1.2v4f\n", m[0] );
//         debugPrintfEXT("img % 1.2v4f\n", img );
    }


//
//     gl_Position = tmp;
//     gl_Position.w = 1.0;
//     gl_Position = gl_Position/gl_Position.w;

    out_col = in_col;
    out_uv  = in_uv;
}

