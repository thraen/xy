#version 450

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

void main() {
//     gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);
//     fragColor = colors[gl_VertexIndex];

    float a = ubo.M[0][0];
//     gl_Position = vec4(in_pos, 1.0);
    gl_Position = ubo.M*vec4(in_pos, 1.0);
    out_col = in_col;
    out_uv  = in_uv;
}

