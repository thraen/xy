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
layout(location = 1) in vec3 in_nor; // attention: doubles need to slots. location increments step 2 then
layout(location = 2) in vec2 in_uv;

layout(location = 0) out vec3 out_col;
layout(location = 1) out vec2 out_uv;


# define printvec4(v) debugPrintfEXT("% 1.2v4f\n", v);

# define print4vec4(v0, v1, v2, v3)  \
    debugPrintfEXT("% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[0], v1[0], v2[0], v3[0]);\
    debugPrintfEXT("% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[1], v1[1], v2[1], v3[1]);\
    debugPrintfEXT("% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[2], v1[2], v2[2], v3[2]);\
    debugPrintfEXT("% 1.2f  % 1.2f  % 1.2f  % 1.2f\n", v0[3], v1[3], v2[3], v3[3]);\

# define printmat4(m) print4vec4(m[0], m[1], m[2], m[3])

uint xorshift32(uint x)
{
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	return x;
}

float frand(uint n) {
    const uint seed = 6;
    uint r = seed +n;

    for (int i=0; i<n; i++) {
        r = xorshift32(r);
    }
//     return mod(10.1*r, 1.0);
    return 0.1*(r%10);
}



void main() {

//     gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
//     out_col = in_nor[gl_VertexIndex];

//     gl_Position = vec4(in_pos, 1.0);

    vec4 tmp = vec4(in_pos, 1.0);

    gl_Position = ubo.M*tmp;

//     gl_Position = ubo.V*tmp;

//     gl_Position = ubo.V* ubo.M *tmp;

//     gl_Position = ubo.P*ubo.M*tmp;

//     gl_Position = ubo.P*ubo.V*ubo.M*tmp;

//     printvec4(gl_Position);
//     debugPrintfEXT("% 1.2f  ", gl_Position.z);
//     vec4 fuck = ubo.M* vec4(1, 0, 0, 1);

//     if (in_pos.y < 0.0 && in_pos.x < -0.3 && in_nor.r > 0)  {
//         printmat4(ubo.M);
//     debugPrintfEXT("% 1.2f  ", 3.4);
//     }

//     const vec3 light = vec3(10,0,0);
//     vec3 d = (light - gl_Position.xyz) / abs(light - gl_Position.xyz);
//     vec4 bla = ubo.M*vec4(in_nor, 0);
//     float c = min(1,max(0.01, 30*dot(bla.xyz, d)));
//     out_col = vec3(c,c,c);

//     const float pi = 0.1429;
//     const float pa = 0.9348;
//     const float po = 0.3948;
//     float c1 = mod(gl_VertexIndex*pi,1.0);
//     float c2 = mod(gl_VertexIndex*pa,1.0);
//     float c3 = mod(gl_VertexIndex*po,1.0);

//     float c1 = frand(gl_VertexIndex);
//     float c2 = frand(gl_VertexIndex+1);
//     float c3 = frand(gl_VertexIndex+2);
//     out_col = vec3(c1,c2,c3);

//     float c = 1;

    out_col = in_nor;
    out_uv  = in_uv;
}

