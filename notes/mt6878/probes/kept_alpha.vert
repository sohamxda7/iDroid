// SPDX-License-Identifier: GPL-3.0-or-later
#version 450
layout(push_constant) uniform P { vec4 color; } p;
layout(location = 0) out vec4 color;
void main() {
    vec2 at = vec2(gl_VertexIndex == 1 ? 3.0 : -1.0, gl_VertexIndex == 2 ? 3.0 : -1.0);
    gl_Position = vec4(at, 0.0, 1.0);
    color = p.color;
}
