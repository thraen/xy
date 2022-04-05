#version 450
layout(location = 0) in  vec3 in_col; // this is actually the normals
layout(location = 1) in  vec2 uv;

layout(location = 0) out vec4 out_col;
layout(binding = 1) uniform sampler2D samp;

void main() {
//     out_col = vec4(0.0, 1.0, 1.0, 1.0);

    out_col = vec4(in_col, 1.0);

//     out_col = vec4(0.5+0.5*sin(100*uv.x) + 0.5+0.5*sin(60*uv.y), uv.x, 1.0, 1.0);
//     out_col = vec4(uv, 0.0, 1.0);
//     out_col = texture(samp, uv);
}
